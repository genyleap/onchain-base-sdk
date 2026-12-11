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
