module;

#include <cstdint>
#include <expected>
#include <memory>
#include <variant>

export module onchain.evm.transaction.signing;

import onchain.core;
import onchain.crypto;
import onchain.evm.transaction;

export namespace onchain::evm::transaction::signing {

/**
 * @brief Distinct value representing an unsigned transaction signing digest.
 * @note This is a passive value, not evidence of approval or a signed transaction hash.
 */
struct SigningDigest final {
    core::Hash256 value;
};

/** @brief Preserve the originating preparation or cryptographic provider error. */
using DigestError = std::variant<transaction::Error, crypto::Error>;

/**
 * @brief Immutable owning snapshot of a validated unsigned transaction and intended signer.
 * @note Copies share immutable storage; no default construction, assignment, or mutable views.
 * This is not simulation evidence, approval, proof of signer ownership, or authorization.
 */
class PreparedTransaction final {
public:
    /** @brief Capture canonical preimage and digest using the explicitly selected provider. */
    [[nodiscard]] static auto capture(
        const core::UInt256& expectedChainId,
        const transaction::Fields& fields,
        const core::Address& expectedSigner,
        const crypto::KeccakProvider& provider) -> std::expected<PreparedTransaction, DigestError>;

    PreparedTransaction(const PreparedTransaction&) noexcept = default;
    auto operator=(const PreparedTransaction&) -> PreparedTransaction& = delete;

    /** @brief Return the validated chain ID. */
    [[nodiscard]] auto chainId() const noexcept -> core::UInt256;

    /** @brief Return the caller-selected expected signer, not a verified identity. */
    [[nodiscard]] auto expectedSigner() const noexcept -> core::Address;

    /** @brief Return the signing digest by value. */
    [[nodiscard]] auto signingDigest() const noexcept -> SigningDigest;

    /** @brief Return an independent owning copy of the canonical unsigned bytes. */
    [[nodiscard]] auto preimage() const -> transaction::Preimage;

    /** @brief True only for handles to the same immutable capture, including copies. */
    [[nodiscard]] auto sameCapture(const PreparedTransaction& other) const noexcept -> bool;

private:
    struct State final {
        core::UInt256 chainId;
        core::Address expectedSigner;
        SigningDigest signingDigest;
        transaction::Preimage preimage;
    };

    explicit PreparedTransaction(std::shared_ptr<const State> state) noexcept;

    std::shared_ptr<const State> m_state;
};

/** @brief Caller-observed block identity; not independent proof of canonicality. */
struct BlockObservation final {
    core::UInt256 chainId;
    std::uint64_t number{};
    core::Hash256 hash;

    [[nodiscard]] auto operator==(const BlockObservation&) const noexcept -> bool = default;
};

enum class SimulationOutcome {
    Unknown,
    Succeeded,
    Reverted
};

enum class ApprovalDecision {
    Undecided,
    Approve,
    Reject
};

/** @brief Rejected evidence, approval, or subsequent block observation. */
enum class ApprovalError {
    ChainMismatch,
    SimulationUnsuccessful,
    SnapshotMismatch,
    NotApproved,
    BlockChanged
};

/**
 * @brief Caller-attested successful simulation bound to one exact immutable capture and block.
 * @note Recording does not run a simulation or independently verify provider evidence.
 */
class SimulationEvidence final {
public:
    [[nodiscard]] static auto record(
        const PreparedTransaction& prepared,
        const BlockObservation& block,
        SimulationOutcome outcome) noexcept -> std::expected<SimulationEvidence, ApprovalError>;

    [[nodiscard]] auto prepared() const noexcept -> PreparedTransaction;
    [[nodiscard]] auto block() const noexcept -> BlockObservation;

private:
    SimulationEvidence(const PreparedTransaction& prepared, const BlockObservation& block) noexcept;

    PreparedTransaction m_prepared;
    BlockObservation m_block;
};

/**
 * @brief Explicit caller approval of the same successful simulation capture at the same block.
 * @note No signing or submission. Caller must authenticate observations and approval input.
 * A changed block requires fresh simulation and approval, even if only its height changed.
 */
class ApprovedTransaction final {
public:
    [[nodiscard]] static auto approve(
        const PreparedTransaction& prepared,
        const SimulationEvidence& evidence,
        const BlockObservation& current,
        ApprovalDecision decision) noexcept -> std::expected<ApprovedTransaction, ApprovalError>;

    [[nodiscard]] auto prepared() const noexcept -> PreparedTransaction;
    [[nodiscard]] auto evidence() const noexcept -> SimulationEvidence;

    /** @brief Compare a newly supplied observation with the approved block, fail closed. */
    [[nodiscard]] auto checkCurrent(const BlockObservation& current) const noexcept
        -> std::expected<void, ApprovalError>;

private:
    explicit ApprovedTransaction(const SimulationEvidence& evidence) noexcept;

    SimulationEvidence m_evidence;
};

/**
 * @brief Prepare and hash the exact unsigned type-2 preimage with a caller-selected provider.
 * @param expectedChainId Explicit expected chain, not independent network evidence.
 * @param fields Borrowed unsigned fields; calldata is not retained.
 * @param provider Explicitly trusted Ethereum Keccak-256 implementation.
 * @return The owning digest, or the original preparation/provider error.
 * @note Invalid fields never reach the provider. No signer, approval, network or submission
 * is involved. Allocation and exceptional provider failures may throw.
 */
[[nodiscard]] auto deriveSigningDigest(
    const core::UInt256& expectedChainId,
    const transaction::Fields& fields,
    const crypto::KeccakProvider& provider) -> std::expected<SigningDigest, DigestError>;

}
