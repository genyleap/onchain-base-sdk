#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <filesystem>
#include <fstream>
#include <memory>
#include <print>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

#include <boost/version.hpp>
#include <dlfcn.h>
#include <link.h>
#include <openssl/crypto.h>
#include <openssl/evp.h>
#include <openssl/ssl.h>

import onchain.core;
import onchain.crypto;
import onchain.crypto.keccak;
import onchain.transport.https;

namespace {

namespace fs = std::filesystem;

namespace crypto = onchain::crypto;

namespace transport = onchain::transport;

constexpr std::size_t maximumImages{128};

constexpr std::uintmax_t maximumFileBytes{256 * 1024 * 1024};

struct Images final {
    std::vector<fs::path> paths;
};

/** @brief Inspect only this process's loader state, without exposing load addresses. */
int collectImage(dl_phdr_info* info, std::size_t, void* context) noexcept
{
    auto& images = *static_cast<Images*>(context);
    try {
        const std::string_view name{info->dlpi_name};
        if (name.empty() || name == "linux-vdso.so.1") {
            return 0;
        }
        if (images.paths.size() >= maximumImages || name.size() > 4096) {
            return 1;
        }
        const fs::path path{name};
        if (!path.is_absolute()) {
            return 1;
        }
        images.paths.push_back(path);
        return 0;
    } catch (...) {
        return 1;
    }
}

void require(bool condition)
{
    if (!condition) {
        throw std::runtime_error{"Runtime evidence collection failed"};
    }
}

template <typename Function>
auto symbolFile(Function symbol) -> fs::path
{
    Dl_info info{};
    // POSIX/Linux loader interface; this conversion is not a portable C++ API.
    require(::dladdr(reinterpret_cast<const void*>(symbol), &info) != 0 && info.dli_fname);
    return fs::canonical(info.dli_fname);
}

auto digest(const fs::path& path) -> std::string
{
    require(fs::is_regular_file(path));
    const auto size = fs::file_size(path);
    require(size <= maximumFileBytes);
    std::ifstream input{path, std::ios::binary};
    require(input.is_open());
    std::unique_ptr<EVP_MD_CTX, decltype(&EVP_MD_CTX_free)> context{
        EVP_MD_CTX_new(), EVP_MD_CTX_free};
    require(context && EVP_DigestInit_ex(context.get(), EVP_sha256(), nullptr) == 1);
    std::array<char, 16384> buffer{};
    std::uintmax_t total{};
    while (input.read(buffer.data(), static_cast<std::streamsize>(buffer.size())) ||
           input.gcount() != 0) {
        const auto count = static_cast<std::size_t>(input.gcount());
        require(count <= maximumFileBytes - total);
        require(EVP_DigestUpdate(context.get(), buffer.data(), count) == 1);
        total += count;
    }
    require(input.eof() && !input.bad() && total == size && fs::file_size(path) == size);
    std::array<unsigned char, EVP_MAX_MD_SIZE> bytes{};
    unsigned int written{};
    require(EVP_DigestFinal_ex(context.get(), bytes.data(), &written) == 1 && written == 32);
    constexpr std::string_view hex{"0123456789abcdef"};
    std::string output;
    output.reserve(64);
    for (const auto byte : std::span{bytes}.first<32>()) {
        output.push_back(hex[byte >> 4U]);
        output.push_back(hex[byte & 0x0fU]);
    }
    return output;
}

void report(std::string_view kind, const fs::path& path)
{
    const auto name = path.string();
    require(std::ranges::none_of(name, [](unsigned char character) {
        return character < 32 || character == 127;
    }));
    std::println("{}\t{}\t{}", kind, digest(path), name);
}

}

int main(int argc, char** argv)
{
    static_assert(OPENSSL_VERSION_NUMBER >= 0x30500000L);
    static_assert(BOOST_VERSION == 108300);
    if (argc != 5) {
        return 2;
    }
    try {
        require(OpenSSL_version_num() >= 0x30500000L);
        const auto ssl = symbolFile(&SSL_CTX_new);
        const auto libcrypto = symbolFile(&OpenSSL_version_num);
        if (!fs::equivalent(ssl, argv[2]) || !fs::equivalent(libcrypto, argv[3])) {
            std::println("OpenSSL runtime selection mismatch");
            return 3;
        }
        const auto client = transport::HttpsTransport::create(
            {.address = "127.0.0.1", .hostname = "example.invalid", .caFile = argv[1]});
        require(client.has_value());
        constexpr std::string_view text{"abc"};
        const crypto::EthashKeccak keccak{};
        const auto hash = keccak.digest(std::as_bytes(std::span{text}));
        require(
            hash &&
            hash->toHex() == "0x4e03657aea45a94fc7d47ba826c8d667c0d1e6e33a64a036ec44f58fa12d6c45");
        Images images;
        require(::dl_iterate_phdr(collectImage, &images) == 0);
        for (auto& path : images.paths) {
            path = fs::canonical(path);
        }
        std::ranges::sort(images.paths);
        const auto duplicates = std::ranges::unique(images.paths);
        images.paths.erase(duplicates.begin(), duplicates.end());
        require(
            std::ranges::find(images.paths, ssl) != images.paths.end() &&
            std::ranges::find(images.paths, libcrypto) != images.paths.end());
        std::println(
            "OpenSSL headers: {}; runtime: {}; Boost headers: {}",
            OPENSSL_VERSION_TEXT,
            OpenSSL_version(OPENSSL_VERSION),
            BOOST_LIB_VERSION);
        report("EXECUTABLE", fs::canonical("/proc/self/exe"));
        report("LINK_INPUT", fs::canonical(argv[4]));
        for (const auto& path : images.paths) {
            report("LOADED_IMAGE_FILE", path);
        }
        std::println("Observed image file hashes only; provenance NOT VERIFIED");
    } catch (const std::exception& error) {
        std::println("{}", error.what());
        return 1;
    }
}
