module;

#include <cstddef>
#include <cstdint>
#include <expected>
#include <memory>
#include <optional>
#include <span>
#include <string_view>

module onchain.evm.transaction.journal:backend;

import onchain.core;
import onchain.crypto;
import onchain.evm.transaction.signing;

namespace onchain::evm::transaction::journal::backend {

struct Directory;
struct RecordFile;

struct DirectoryDeleter final {
    void operator()(Directory* directory) const noexcept;
};

struct RecordDeleter final {
    void operator()(RecordFile* file) const noexcept;
};

using DirectoryOwner = std::unique_ptr<Directory, DirectoryDeleter>;
using RecordOwner = std::unique_ptr<RecordFile, RecordDeleter>;

// A borrowed directory, or the descriptor of the original Linux compatibility API.
struct DirectoryView final {
    const Directory* directory{};
    int legacy{-1};
};

[[nodiscard]] auto openDirectory(std::string_view directory)
    -> std::expected<DirectoryOwner, signing::JournalError>;
[[nodiscard]] bool privateDirectory(DirectoryView directory) noexcept;
[[nodiscard]] auto openNew(DirectoryView directory, std::string_view name)
    -> std::expected<RecordOwner, signing::JournalError>;
[[nodiscard]] auto openExisting(DirectoryView directory, std::string_view name)
    -> std::expected<std::optional<RecordOwner>, signing::JournalError>;
[[nodiscard]] bool privateRecord(const RecordFile& file) noexcept;
[[nodiscard]] bool writeRecord(RecordFile& file, std::span<const std::uint8_t> bytes) noexcept;
[[nodiscard]] auto readRecord(RecordFile& file, std::span<std::uint8_t> bytes) noexcept
    -> std::expected<std::size_t, signing::JournalError>;
[[nodiscard]] bool commitRecord(DirectoryView directory, RecordFile& file) noexcept;

[[nodiscard]] auto reserveRecord(
    DirectoryView directory,
    const crypto::KeccakProvider& provider,
    const signing::RecoveryRecord& record) -> std::expected<void, signing::JournalError>;
[[nodiscard]] auto loadRecord(
    DirectoryView directory,
    const crypto::KeccakProvider& provider,
    const core::UInt256& chain,
    const core::Address& sender,
    std::uint64_t nonce)
    -> std::expected<std::optional<signing::RecoveryRecord>, signing::JournalError>;

}
