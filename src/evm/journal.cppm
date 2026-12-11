module;

#include <cstdint>
#include <expected>
#include <memory>
#include <optional>
#include <string_view>

export module onchain.evm.transaction.journal;

import onchain.core;
import onchain.crypto;
import onchain.evm.transaction.signing;

export namespace onchain::evm::transaction::journal {

/**
 * @brief Native local-filesystem attempt journal; no implicit directory creation.
 * @note Caller supplies a trusted, durably created private directory (platform-specific access policy),
 * a local filesystem honoring exclusive creation and durable synchronization, and a trusted
 * Keccak provider that outlives this object. Directory ancestors and storage
 * authenticity are caller responsibilities. Never remove reservation files
 * automatically; incomplete records block future attempts too.
 */
class FileJournal final : public signing::AttemptJournal {
public:
    [[nodiscard]] static auto open(
        std::string_view directory,
        const crypto::KeccakProvider& provider)
        -> std::expected<std::unique_ptr<FileJournal>, signing::JournalError>;

    ~FileJournal() override;
    FileJournal(const FileJournal&) = delete;
    auto operator=(const FileJournal&) -> FileJournal& = delete;

    /** @brief Success only after file and directory sync. No automatic retry. */
    [[nodiscard]] auto reserve(const signing::RecoveryRecord& record)
        -> std::expected<void, signing::JournalError> override;

    /**
     * @brief Read passive identity by chain/sender/nonce; missing file is not proof of non-delivery.
     * @note Invalid or incomplete records are errors, not absent reservations.
     */
    [[nodiscard]] auto load(
        const core::UInt256& chain,
        const core::Address& sender,
        std::uint64_t nonce) const
        -> std::expected<std::optional<signing::RecoveryRecord>, signing::JournalError>;

private:
    struct State;
    explicit FileJournal(std::unique_ptr<State> state) noexcept;

    std::unique_ptr<State> m_state;
};

// Compatibility surface: the original Linux API and object layout remain unchanged.
/**
 * @brief Linux local-filesystem attempt journal; no implicit directory creation.
 * @note Caller supplies a trusted, durably created private directory (0700),
 * a local filesystem honoring exclusive creation and fsync, and a trusted
 * Keccak provider that outlives this object. Directory ancestors and storage
 * authenticity are caller responsibilities. Never remove reservation files
 * automatically; incomplete records block future attempts too.
 */
class LinuxJournal final : public signing::AttemptJournal {
public:
    [[nodiscard]] static auto open(
        std::string_view directory,
        const crypto::KeccakProvider& provider)
        -> std::expected<std::unique_ptr<LinuxJournal>, signing::JournalError>;

    ~LinuxJournal() override;
    LinuxJournal(const LinuxJournal&) = delete;
    auto operator=(const LinuxJournal&) -> LinuxJournal& = delete;

    /** @brief Success only after file and directory sync. No automatic retry. */
    [[nodiscard]] auto reserve(const signing::RecoveryRecord& record)
        -> std::expected<void, signing::JournalError> override;

    /**
     * @brief Read passive identity by chain/sender/nonce; missing file is not proof of non-delivery.
     * @note Invalid or incomplete records are errors, not absent reservations.
     */
    [[nodiscard]] auto load(
        const core::UInt256& chain,
        const core::Address& sender,
        std::uint64_t nonce) const
        -> std::expected<std::optional<signing::RecoveryRecord>, signing::JournalError>;

private:
    LinuxJournal(int directory, const crypto::KeccakProvider& provider) noexcept;

    int m_directory;
    const crypto::KeccakProvider& m_provider;
};

}
