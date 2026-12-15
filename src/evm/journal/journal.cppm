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
 * @brief Full-width identity for passive user-operation recovery.
 * @note EntryPoint nonces are uint256, unlike ordinary transaction nonces.
 * The journal never stores a signature or an executable operation.
 */
struct UserOperationKey final {
    /** @brief Independently selected chain. */
    core::UInt256 chainId;
    /** @brief EntryPoint contract address. */
    core::Address entryPoint;
    /** @brief Smart account address. */
    core::Address sender;
    /** @brief Complete keyed nonce, without truncation. */
    core::UInt256 nonce;

    [[nodiscard]] bool operator==(const UserOperationKey&) const noexcept = default;
};

/** @brief Durable identity for receipt reconciliation, not a submission authorization. */
struct UserOperationRecord final {
    /** @brief Exclusive reservation identity. */
    UserOperationKey key;
    /** @brief Locally established user operation digest. */
    core::Hash256 userOpHash;
    /** @brief Expected sponsor, absent for self-funded operations. */
    std::optional<core::Address> paymaster;

    [[nodiscard]] bool operator==(const UserOperationRecord&) const noexcept = default;
};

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

    /** @brief Success only after native durable commit. No automatic retry. */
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

    /**
     * @brief Durably reserve a user operation's chain/EntryPoint/sender/nonce.
     * @param record Independently established identity of the attempted operation.
     * @note Call before external dispatch. Exclusive creation rejects duplicates
     * even for the same hash. Unknown commit must be reconciled read-only.
     * Uses a separate versioned format from ordinary transaction records.
     * Caller serializes access as required by the borrowed Keccak provider.
     * May block and allocate; provider exceptions may propagate.
     */
    [[nodiscard]] auto reserve(const UserOperationRecord& record)
        -> std::expected<void, signing::JournalError>;

    /**
     * @brief Recover a reserved user operation identity after a restart.
     * @param key Independently known full nonce and account domain.
     * @return Identity, absence, or a storage/integrity failure.
     * @note A missing record is not proof of non-delivery. A corrupt record
     * blocks reuse. No signed payload, automatic retry or network access.
     */
    [[nodiscard]] auto load(const UserOperationKey& key) const
        -> std::expected<std::optional<UserOperationRecord>, signing::JournalError>;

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
