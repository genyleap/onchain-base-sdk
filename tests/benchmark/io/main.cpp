#include <algorithm>
#include <array>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <expected>
#include <filesystem>
#include <optional>
#include <print>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>
#include <thread>
#include <utility>

#include <sys/resource.h>

#include "support/https_fixture.hpp"

import onchain.core;
import onchain.crypto;
import onchain.crypto.keccak;
import onchain.evm.transaction.signing;
import onchain.evm.transaction.journal;
import onchain.transport;
import onchain.transport.https;

namespace {

namespace core = onchain::core;

namespace crypto = onchain::crypto;

namespace signing = onchain::evm::transaction::signing;

namespace transport = onchain::transport;

namespace fs = std::filesystem;

using Clock = std::chrono::steady_clock;

using onchain::evm::transaction::journal::FileJournal;

using onchain::test::https::Fixture;

constexpr std::size_t samples{15};

constexpr std::size_t journalBatch{16};

void require(bool condition)
{
    if (!condition) {
        throw std::runtime_error{"Benchmark fixture or result check failed"};
    }
}

struct TempDirectory final {
    fs::path path;

    TempDirectory()
    {
        std::array<char, 32> pattern{"onchain-io-XXXXXX"};
        const auto* created = ::mkdtemp(pattern.data());
        require(created != nullptr);
        path = fs::absolute(created);
    }

    ~TempDirectory()
    {
        std::error_code error{};
        fs::remove_all(path, error);
    }

    TempDirectory(const TempDirectory&) = delete;
    auto operator=(const TempDirectory&) -> TempDirectory& = delete;
};

auto elapsed(Clock::time_point start, std::size_t operations) -> double
{
    return std::chrono::duration<double, std::nano>{Clock::now() - start}.count() /
           static_cast<double>(operations);
}

void report(std::string_view workload, std::array<double, samples> timings)
{
    std::ranges::sort(timings);
    std::println(
        "{},min/median/max_ns={:.1f}/{:.1f}/{:.1f}",
        workload,
        timings.front(),
        timings[samples / 2],
        timings.back());
}

auto record(
    const core::UInt256& chain,
    const core::Address& sender,
    std::uint64_t nonce,
    const crypto::EthashKeccak& provider) -> signing::RecoveryRecord
{
    signing::RecoveryRecord::Bytes bytes{};
    constexpr std::array<std::uint8_t, 5> header{0x4f, 0x42, 0x54, 0x58, 1};
    std::ranges::copy(header, bytes.begin());
    std::ranges::copy(chain.bytes(), bytes.begin() + 5);
    std::ranges::copy(sender.bytes(), bytes.begin() + 37);
    for (std::size_t i{}; i < 8; ++i) {
        bytes[64 - i] = static_cast<std::uint8_t>((nonce >> (8 * i)) & 0xffU);
    }
    bytes[96] = 1;
    const auto hash = provider.digest(std::as_bytes(std::span{bytes}.first<97>()));
    require(hash.has_value());
    std::ranges::copy(hash->bytes(), bytes.begin() + 97);
    const auto decoded = signing::RecoveryRecord::decode(bytes, provider);
    require(decoded.has_value());
    return *decoded;
}

void journalBenchmark(const fs::path& directory)
{
    const crypto::EthashKeccak provider{};
    const auto chain = core::UInt256::fromQuantity("0x14a34");
    const auto sender = core::Address::fromHex("0x1111111111111111111111111111111111111111");
    require(chain && sender);
    const auto journal = FileJournal::open(directory.string(), provider);
    require(journal.has_value());
    std::array<double, samples> reserveTimes{};
    std::array<double, samples> loadTimes{};
    std::uint64_t nonce{};
    for (std::size_t sample{}; sample < samples + 2; ++sample) {
        std::array<std::optional<signing::RecoveryRecord>, journalBatch> records{};
        for (auto& value : records) {
            value.emplace(record(*chain, *sender, nonce++, provider));
        }
        auto start = Clock::now();
        for (const auto& value : records) {
            require((*journal)->reserve(*value).has_value());
        }
        const auto reserve = elapsed(start, journalBatch);
        start = Clock::now();
        for (const auto& value : records) {
            const auto loaded = (*journal)->load(*chain, *sender, value->identity().nonce);
            require(loaded && *loaded && (**loaded).identity() == value->identity());
        }
        const auto load = elapsed(start, journalBatch);
        if (sample >= 2) {
            reserveTimes[sample - 2] = reserve;
            loadTimes[sample - 2] = load;
        }
    }
    report("journal_reserve_16", reserveTimes);
    report("journal_load_16", loadTimes);
}

void httpsBenchmark(const fs::path& certificate, std::size_t bytes)
{
    std::array<double, samples> timings{};
    const std::string body(bytes, 'x');
    const std::string wire =
        "HTTP/1.1 200 OK\r\nContent-Length: " + std::to_string(body.size()) + "\r\n\r\n" + body;
    constexpr std::string_view payload{"{}"};
    for (std::size_t sample{}; sample < samples + 2; ++sample) {
        // Ephemeral test certificate generation and fixture setup are not timed.
        Fixture server{wire, certificate};
        require(server.good);
        std::optional<transport::Result> result{};
        std::size_t calls{};
        const auto start = Clock::now();
        auto client = transport::HttpsTransport::create(
            {.address = "127.0.0.1",
             .hostname = "localhost",
             .target = "/rpc",
             .port = server.port(),
             .caFile = certificate.string()});
        const auto request = transport::Request::create(
            std::string{payload},
            {.deadline = Clock::now() + std::chrono::seconds{5}, .replyLimit = 8192},
            Clock::now());
        require(client && request);
        require((*client)
                    ->submit(
                        *request,
                        [&](transport::Result value) noexcept {
                            ++calls;
                            result.emplace(std::move(value));
                        })
                    .has_value());
        const auto deadline = Clock::now() + std::chrono::seconds{5};
        while (calls == 0 && Clock::now() < deadline) {
            (*client)->poll();
            server.poll();
            std::this_thread::yield();
        }
        require(
            calls == 1 && result && *result && **result == body && server.read &&
            server.request.get().body() == payload && (*client)->idle());
        const auto duration = elapsed(start, 1);
        if (sample >= 2) {
            timings[sample - 2] = duration;
        }
    }
    report(bytes == 4 ? "https_4" : "https_4096", timings);
}

}

int main()
{
    static_assert(OPENSSL_VERSION_NUMBER >= 0x30500000L);
    try {
        require(OpenSSL_version_num() >= 0x30500000L);
        std::println("OpenSSL: {}", OpenSSL_version(OPENSSL_VERSION));
        const TempDirectory journalDirectory{};
        journalBenchmark(journalDirectory.path);
        const TempDirectory tlsDirectory{};
        httpsBenchmark(tlsDirectory.path / "ca.pem", 4);
        httpsBenchmark(tlsDirectory.path / "ca.pem", 4096);

        struct rusage usage {};

        require(::getrusage(RUSAGE_SELF, &usage) == 0);
        std::println("process_peak_rss_kib={}", usage.ru_maxrss);
    } catch (const std::exception& error) {
        std::println(stderr, "{}", error.what());
        return 1;
    }
}
