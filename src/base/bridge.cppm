module;

#include <cstddef>
#include <cstdint>
#include <expected>
#include <optional>
#include <span>
#include <variant>
#include <vector>

export module onchain.base.bridge;

import onchain.core;
import onchain.crypto;
import onchain.encoding.abi;
import onchain.evm.contract;
import onchain.evm.events;

export namespace onchain::base::bridge {

enum class Error {
    UnsupportedRoute,
    InvalidIdentity,
    InvalidAmount,
    SizeLimit,
    HashMismatch,
    UnsupportedOutputVersion,
    EmptyProof,
    InvalidProof,
    ProofMismatch,
    InvalidObservation,
    ObservationMismatch
};

using Failure = std::variant<Error, evm::contract::Error, encoding::abi::Error, crypto::Error>;

/** @brief Independently authenticated bridge deployments in local/remote order. */
struct Route final {
    evm::contract::Target local;
    evm::contract::Target remote;
};

struct TokenPair final {
    core::Address local;
    core::Address remote;
};

/** @brief Owning passive call with exact native transaction value, not approval. */
struct Transfer final {
    evm::contract::Call call;
    evm::contract::Target remoteBridge;
    core::UInt256 value;
};

inline constexpr std::size_t maximumExtraData{16 * 1024};
inline constexpr std::size_t maximumWithdrawalData{128 * 1024};

/** @brief Prepare ETH bridge call in either direction; amount is wei.
 * @note Caller authenticates deployments, recipient and relay gas. No dispatch,
 * fee estimate or delivery guarantee. Zero amount/gas rejected by local policy.
 */
[[nodiscard]] auto bridgeETHTo(const Route& route, const core::Address& recipient,
    const core::UInt256& amount, std::uint32_t minimumGas,
    std::span<const std::uint8_t> extraData) -> std::expected<Transfer, Failure>;

/** @brief Prepare ERC20 bridge call with zero native value and exact raw units.
 * @note Caller verifies token pairing, allowances/burn semantics and supported
 * token behavior. No automatic approval. Rebasing/fee-on-transfer out of scope.
 */
[[nodiscard]] auto bridgeERC20To(const Route& route, const TokenPair& tokens,
    const core::Address& recipient, const core::UInt256& amount, std::uint32_t minimumGas,
    std::span<const std::uint8_t> extraData) -> std::expected<Transfer, Failure>;

/** @brief Exact OP withdrawal fields, borrowed data for synchronous hashing. */
struct Withdrawal final {
    core::UInt256 nonce;
    core::Address sender;
    core::Address target;
    core::UInt256 value;
    core::UInt256 gasLimit;
    std::span<const std::uint8_t> data;
};

/** @brief Protocol withdrawal hash; does not itself bind chain or prove inclusion. */
[[nodiscard]] auto hashWithdrawal(const Withdrawal& withdrawal, const crypto::KeccakProvider& provider)
    -> std::expected<core::Hash256, Failure>;

/** @brief Read sentMessages on independently authenticated Base message passer. */
[[nodiscard]] auto sentMessages(evm::contract::Target passer, const core::Hash256& hash)
    -> std::expected<evm::contract::Call, Failure>;

/** @brief Read finalizedWithdrawals on independently authenticated Ethereum portal.
 * @note True is a portal observation, not proof of successful target execution.
 */
[[nodiscard]] auto finalizedWithdrawals(evm::contract::Target portal, const core::Hash256& hash)
    -> std::expected<evm::contract::Call, Failure>;

[[nodiscard]] auto decodeFlag(std::span<const std::uint8_t> result)
    -> std::expected<bool, encoding::abi::Error>;

/** @brief Explicit L2 message passer and L1 Portal2 v1.8 reference deployments.
 * @note Caller authenticates the exact ABI, proxy implementation and chain pair.
 */
struct PortalRoute final {
    evm::contract::Target passer;
    evm::contract::Target portal;
};

/** @brief Owning, hash-correlated withdrawal event observation.
 * @note The source log and route must be authenticated by the caller.
 * Does not establish canonical inclusion, finality or execution.
 */
struct ObservedWithdrawal final {
    evm::contract::Target passer;
    evm::events::LogPosition position;
    core::Hash256 hash;
    core::UInt256 nonce;
    core::Address sender;
    core::Address target;
    core::UInt256 value;
    core::UInt256 gasLimit;
    std::vector<std::uint8_t> data;
};

/** @brief Decode a nonremoved MessagePassed log and recompute its withdrawal hash.
 * @note Caller authenticates log inclusion, deployment and block. Strict ABI,
 * exact emitter/chain/topic matching and bounded payload; no network activity.
 */
[[nodiscard]] auto decodeMessagePassed(const PortalRoute& route,
    const evm::events::LogPosition& position, const core::Address& emitter,
    bool removed, std::span<const core::Hash256> topics,
    std::span<const std::uint8_t> data, const crypto::KeccakProvider& provider)
    -> std::expected<ObservedWithdrawal, Failure>;

/** @brief Correlated flag result for one explicit block and withdrawal identity.
 * @note Construct only from the corresponding successful read; failure is not false.
 */
struct FlagObservation final {
    evm::contract::Target contract;
    evm::events::BlockPosition block;
    core::Hash256 withdrawalHash;
    bool value;
};

/** @brief Successful, caller-correlated Portal2 readiness check at an explicit L1 block.
 * @note Absence means readiness unknown. Never infer not-ready from an arbitrary revert.
 */
struct ReadinessObservation final {
    evm::contract::Target portal;
    evm::events::BlockPosition block;
    core::Hash256 withdrawalHash;
    core::Address proofSubmitter;
};

enum class WithdrawalStatus {
    Sent,
    ReadyAtObservation,
    FinalizedFlag
};

/** @brief Reconcile restart observations with a retained source event.
 * @note Require independently authenticated canonical ancestry between source log
 * and L2 observation; compare heights and same-height hashes locally. L1 reads
 * must share an exact block when readiness is provided. A finalized flag does
 * not imply successful target execution. No dispatch, retry or authorization.
 */
[[nodiscard]] auto reconcileWithdrawal(const PortalRoute& route,
    const ObservedWithdrawal& withdrawal, const FlagObservation& sent,
    const FlagObservation& finalized, const core::Address& expectedProofSubmitter,
    const std::optional<ReadinessObservation>& readiness,
    const crypto::KeccakProvider& provider) -> std::expected<WithdrawalStatus, Failure>;

/** @brief OP output-root proof version zero; no proof of canonical state implied. */
struct OutputRootProof final {
    core::Hash256 version;
    core::Hash256 stateRoot;
    core::Hash256 messagePasserStorageRoot;
    core::Hash256 latestBlockHash;
};

/** @brief Protocol root commitment, restricted to output-root version zero. */
[[nodiscard]] auto hashOutputRootV0(const OutputRootProof& proof,
    const crypto::KeccakProvider& provider) -> std::expected<core::Hash256, Failure>;

inline constexpr std::size_t maximumProofNodes{256};
inline constexpr std::size_t maximumProofBytes{128 * 1024};

/**
 * @brief Verify an existing sentMessages membership witness against a trusted
 * version-zero output commitment and authenticated message passer code hash.
 * @param route Independently authenticated chain pair and contract identities.
 * @param withdrawalHash Independently computed withdrawal hash.
 * @param outputRoot Output-root fields for the selected L2 block.
 * @param expectedOutputRoot Independently authenticated output commitment.
 * @param expectedCodeHash Independently authenticated message passer code hash.
 * @param accountProof Ordered account trie nodes from the selected state root.
 * @param storageProof Ordered storage trie nodes for sentMessages[withdrawalHash].
 * @param provider Explicitly trusted Ethereum Keccak provider.
 * @note Requires membership and the canonical storage value one. Proofs are
 * bounded, read-only and borrowed for the call. No proof construction, network
 * dispatch, authorization, game selection, finality or proxy implementation
 * attestation. The caller must authenticate the root and storage layout;
 * a proxy code hash alone does not establish implementation identity.
 */
[[nodiscard]] auto verifySentMessageV0(const PortalRoute& route,
    const core::Hash256& withdrawalHash, const OutputRootProof& outputRoot,
    const core::Hash256& expectedOutputRoot, const core::Hash256& expectedCodeHash,
    std::span<const std::vector<std::uint8_t>> accountProof,
    std::span<const std::vector<std::uint8_t>> storageProof,
    const crypto::KeccakProvider& provider) -> std::expected<void, Failure>;

/** @brief Passive Portal2 proveWithdrawalTransaction call, reference op-contracts v1.8.
 * @note Match withdrawal and output-root hashes against independently supplied observations.
 * Proof nodes are opaque caller-supplied trie evidence, bounded but not verified here.
 * Caller must verify game identity, proof validity, canonicality and authorization.
 * No signing, dispatch or proof construction. Transaction value must be zero.
 */
[[nodiscard]] auto proveWithdrawalV180(const PortalRoute& route, const Withdrawal& withdrawal,
    const core::Hash256& expectedWithdrawalHash, const core::UInt256& disputeGameIndex,
    const OutputRootProof& outputRoot, const core::Hash256& expectedOutputRoot,
    std::span<const std::vector<std::uint8_t>> proofNodes,
    const crypto::KeccakProvider& provider) -> std::expected<evm::contract::Call, Failure>;

/** @brief Passive Portal2 external-proof finalization call with explicit proof submitter.
 * @note No claim of readiness or successful recipient execution. Value must be zero.
 */
[[nodiscard]] auto finalizeWithdrawalV180(const PortalRoute& route, const Withdrawal& withdrawal,
    const core::Hash256& expectedWithdrawalHash, const core::Address& proofSubmitter,
    const crypto::KeccakProvider& provider) -> std::expected<evm::contract::Call, Failure>;

/** @brief Read-only checkWithdrawal(hash, proofSubmitter) plan for Portal2 v1.8.
 * @note A correlated successful eth_call with empty return data indicates only
 * the selected portal's check at the observed block, not future readiness.
 */
[[nodiscard]] auto checkWithdrawalV180(const PortalRoute& route, const core::Hash256& hash,
    const core::Address& proofSubmitter) -> std::expected<evm::contract::Call, Failure>;

}
