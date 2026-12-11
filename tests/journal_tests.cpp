#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <expected>
#include <filesystem>
#include <fstream>
#include <optional>
#include <span>
#include <string>
#include <system_error>

#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

import onchain.core;
import onchain.crypto;
import onchain.evm.transaction.signing;
import onchain.evm.transaction.journal;

namespace {

namespace fs = std::filesystem;
namespace crypto = onchain::crypto;
namespace signing = onchain::evm::transaction::signing;
using onchain::core::Address;
using onchain::core::Hash256;
using onchain::core::UInt256;
using onchain::evm::transaction::journal::FileJournal;
using signing::JournalError;
using signing::RecoveryRecord;

class Checksum final : public crypto::KeccakProvider {
public:
    [[nodiscard]] auto digest(std::span<const std::byte> bytes) const
        -> std::expected<Hash256, crypto::Error> override
    {
        if (fail) {
            return std::unexpected{crypto::Error::ProviderFailure};
        }
        Hash256::Bytes hash{};
        for (std::size_t i{}; i < bytes.size(); ++i) {
            hash[i % hash.size()] ^= std::to_integer<std::uint8_t>(bytes[i]);
        }
        return Hash256{hash};
    }

    bool fail{};
};

struct TempDirectory final {
    fs::path path;

    ~TempDirectory()
    {
        std::error_code error;
        fs::remove_all(path, error);
    }
};

auto record(
    const UInt256& chain,
    const Address& sender,
    std::uint8_t nonce,
    std::uint8_t hashByte,
    const Checksum& checksum) -> std::optional<RecoveryRecord>
{
    RecoveryRecord::Bytes bytes{};
    constexpr std::array<std::uint8_t, 5> header{0x4f, 0x42, 0x54, 0x58, 1};
    std::ranges::copy(header, bytes.begin());
    std::ranges::copy(chain.bytes(), bytes.begin() + 5);
    std::ranges::copy(sender.bytes(), bytes.begin() + 37);
    bytes[64] = nonce;
    bytes[96] = hashByte;
    const auto digest = checksum.digest(std::as_bytes(std::span{bytes}.first<97>()));
    if (!digest) {
        return std::nullopt;
    }
    std::ranges::copy(digest->bytes(), bytes.begin() + 97);
    const auto decoded = RecoveryRecord::decode(bytes, checksum);
    return decoded ? std::optional{*decoded} : std::nullopt;
}

auto childResult(pid_t child) -> int
{
    int status{};
    if (child <= 0 || ::waitpid(child, &status, 0) != child || !WIFEXITED(status)) {
        return -1;
    }
    return WEXITSTATUS(status);
}

}

int main()
{
    std::array<char, 40> pattern{"/tmp/onchain-journal-XXXXXX"};
    const auto* root = ::mkdtemp(pattern.data());
    if (!root) {
        return 1;
    }
    const TempDirectory temporary{root};
    const auto directory = temporary.path / "private";
    if (::mkdir(directory.c_str(), 0700) != 0) {
        return 2;
    }
    const auto chain = UInt256::fromQuantity("0x14a34");
    const auto sender = Address::fromHex("0x1111111111111111111111111111111111111111");
    Checksum checksum;
    if (!chain || !sender) {
        return 3;
    }
    const auto first = record(*chain, *sender, 7, 1, checksum);
    const auto conflict = record(*chain, *sender, 7, 2, checksum);
    const auto second = record(*chain, *sender, 8, 3, checksum);
    const auto interrupted = record(*chain, *sender, 9, 4, checksum);
    if (!first || !conflict || !second || !interrupted) {
        return 4;
    }
    const auto symlink = temporary.path / "alias";
    if (::symlink(directory.c_str(), symlink.c_str()) != 0 ||
        FileJournal::open(symlink.string(), checksum) ||
        FileJournal::open((temporary.path / "missing").string(), checksum)) {
        return 5;
    }
    if (::chmod(directory.c_str(), 0755) != 0 || FileJournal::open(directory.string(), checksum) ||
        ::chmod(directory.c_str(), 0700) != 0) {
        return 6;
    }
    {
        const auto opened = FileJournal::open(directory.string(), checksum);
        if (!opened) {
            return 7;
        }
        const auto missing = (*opened)->load(*chain, *sender, 7);
        if (!missing || *missing) {
            return 8;
        }
        checksum.fail = true;
        const auto rejected = (*opened)->reserve(*first);
        checksum.fail = false;
        if (rejected || rejected.error() != JournalError::InvalidRecord ||
            !fs::is_empty(directory) || !(*opened)->reserve(*first)) {
            return 9;
        }
        const auto duplicate = (*opened)->reserve(*conflict);
        if (duplicate || duplicate.error() != JournalError::AlreadyReserved) {
            return 10;
        }
    }
    // New process, fresh open and exit without running destructors.
    const auto child = ::fork();
    if (child == 0) {
        const auto opened = FileJournal::open(directory.string(), checksum);
        if (!opened) {
            ::_exit(1);
        }
        const auto loaded = (*opened)->load(*chain, *sender, 7);
        if (!loaded || !*loaded || (**loaded).identity() != first->identity()) {
            ::_exit(2);
        }
        ::_exit((*opened)->reserve(*second) ? 0 : 3);
    }
    if (childResult(child) != 0) {
        return 11;
    }
    const auto opened = FileJournal::open(directory.string(), checksum);
    if (!opened) {
        return 12;
    }
    // The compatibility class must read the exact same on-disk format.
#if defined(__linux__)
    const auto legacy = onchain::evm::transaction::journal::LinuxJournal::open(
        directory.string(), checksum);
    if (!legacy) {
        return 21;
    }
    const auto legacyLoaded = (*legacy)->load(*chain, *sender, 8);
    if (!legacyLoaded || !*legacyLoaded || (**legacyLoaded).identity() != second->identity()) {
        return 22;
    }
#endif
    const auto loaded = (*opened)->load(*chain, *sender, 8);
    if (!loaded || !*loaded || (**loaded).identity() != second->identity()) {
        return 13;
    }
    // Two independent processes compete for one new nonce.
    const auto racing = record(*chain, *sender, 10, 5, checksum);
    const auto racingConflict = record(*chain, *sender, 10, 6, checksum);
    if (!racing || !racingConflict) {
        return 14;
    }
    int start[2]{};
    if (::pipe(start) != 0) {
        return 15;
    }
    const auto launch = [&](const RecoveryRecord& candidate) {
        const auto pid = ::fork();
        if (pid == 0) {
            static_cast<void>(::close(start[1]));
            char token{};
            if (::read(start[0], &token, 1) != 1) {
                ::_exit(3);
            }
            static_cast<void>(::close(start[0]));
            const auto journal = FileJournal::open(directory.string(), checksum);
            if (!journal) {
                ::_exit(4);
            }
            const auto result = (*journal)->reserve(candidate);
            ::_exit(result ? 0 : result.error() == JournalError::AlreadyReserved ? 1 : 2);
        }
        return pid;
    };
    const auto left = launch(*racing);
    const auto right = launch(*racingConflict);
    static_cast<void>(::close(start[0]));
    const auto released = ::write(start[1], "xx", 2);
    static_cast<void>(::close(start[1]));
    const auto leftResult = childResult(left);
    const auto rightResult = childResult(right);
    if (released != 2 ||
        !((leftResult == 0 && rightResult == 1) || (leftResult == 1 && rightResult == 0))) {
        return 16;
    }
    const auto winner = (*opened)->load(*chain, *sender, 10);
    if (!winner || !*winner ||
        (**winner).identity() !=
            (leftResult == 0 ? racing->identity() : racingConflict->identity())) {
        return 17;
    }
    // Simulate an interrupted write by shortening an existing reservation.
    // This is a controlled test fixture, not a storage repair operation.
    if (!(*opened)->reserve(*interrupted)) {
        return 18;
    }
    fs::path partial;
    for (const auto& entry : fs::directory_iterator(directory)) {
        if (entry.path().filename().string().ends_with("-0000000000000009")) {
            partial = entry.path();
        }
    }
    if (partial.empty()) {
        return 19;
    }
    fs::resize_file(partial, 17);
    const auto damaged = (*opened)->load(*chain, *sender, 9);
    const auto blocked = (*opened)->reserve(*interrupted);
    if (damaged || damaged.error() != JournalError::InvalidRecord || blocked ||
        blocked.error() != JournalError::AlreadyReserved) {
        return 20;
    }
    return 0;
}
