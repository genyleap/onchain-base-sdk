module;

#include <cstdint>
#include <expected>
#include <variant>

export module onchain.payment.x402.approval;

import onchain.core;
import onchain.crypto;
import onchain.payment.x402.authorization;
import onchain.payment.x402.digest;

export namespace onchain::payment::x402::approval {

/** @brief Caller-attested nonce state at one observed block. */
enum class NonceState {
    Unknown,
    Unused,
    Used
};

/** @brief Independent caller observation, not proof of canonical chain state.
 * @note All fields must come from the same authenticated block observation.
 */
struct Observation final {
    core::UInt256 chainId{};
    std::uint64_t blockNumber{};
    core::Hash256 blockHash{core::Hash256::Bytes{}};
    std::uint64_t blockUnixSeconds{};
    core::Address asset{core::Address::Bytes{}};
    core::Address payer{core::Address::Bytes{}};
    core::Hash256 nonce{core::Hash256::Bytes{}};
    core::Hash256 domainSeparator{core::Hash256::Bytes{}};
    NonceState nonceState{NonceState::Unknown};

    /** @brief Compare the entire observation, including its block identity. */
    [[nodiscard]] bool operator==(const Observation&) const noexcept = default;
};

/** @brief Independent current constraints; borrowed during each operation.
 * @note Maximum observation age is a caller-selected positive bound in seconds.
 */
struct Policy final {
    authorization::Policy authorization{};
    std::uint32_t maximumObservationAgeSeconds{};
};

/** @brief Reviewed caller-selected bounds, excluding the advancing clock. */
struct Limits final {
    core::UInt256 maximumAmount{};
    std::uint32_t maximumTimeoutSeconds{};
    std::uint32_t maximumBackdateSeconds{};
    std::uint32_t maximumObservationAgeSeconds{};

    /** @brief Compare the exact reviewed bounds. */
    [[nodiscard]] bool operator==(const Limits&) const noexcept = default;
};

/** @brief Explicit caller decision on the exact review displayed to the user. */
enum class Decision {
    Undecided,
    Approve,
    Reject
};

/** @brief Local approval and observation failures. */
enum class Error {
    InvalidObservation,
    ObservationMismatch,
    DomainMismatch,
    NonceUnavailable,
    InvalidBlockTime,
    StaleObservation,
    NotApproved,
    ObservationChanged,
    PolicyChanged,
    ClockRollback
};

/** @brief Preserve preparation, cryptographic and local approval failures. */
using Failure = std::variant<authorization::Failure, crypto::Error, Error>;

/** @brief Owning immutable review of the precise payment intent and digest.
 * @note Resource identity remains in the prepared snapshot, not in EIP-712.
 * No signature or independent proof of the observation. Caller authenticates
 * evidence and the explicitly selected provider. Copies retain the review.
 */
class Review final {
public:
    /** @brief Revalidate the capture and independent observation, then derive
     * the digest and compare the observed deployed domain separator.
     * @note Inputs are borrowed synchronously. Allocation/provider exceptions
     * may propagate. No I/O or signer invocation.
     */
    [[nodiscard]] static auto capture(
        const authorization::PreparedAuthorization& prepared,
        const Observation& observation, const Policy& policy,
        const crypto::KeccakProvider& provider) -> std::expected<Review, Failure>;

    Review(const Review&) = default;
    auto operator=(const Review&) -> Review& = delete;

    /** @brief Return an independent owning copy of the authorization. */
    [[nodiscard]] auto prepared() const -> authorization::PreparedAuthorization;

    /** @brief Return the exact digest shown for review. */
    [[nodiscard]] auto hashes() const noexcept -> digest::AuthorizationDigest;

    /** @brief Return the caller-attested observation by value. */
    [[nodiscard]] Observation observation() const noexcept;

    /** @brief Return the independent bounds bound to this review. */
    [[nodiscard]] Limits limits() const noexcept;

private:
    friend class ApprovedAuthorization;

    Review(const authorization::PreparedAuthorization& prepared,
           digest::AuthorizationDigest hashes, Observation observation,
           Limits limits, std::uint64_t reviewedAt);

    authorization::PreparedAuthorization m_prepared;
    digest::AuthorizationDigest m_hashes;
    Observation m_observation;
    Limits m_limits;
    std::uint64_t m_reviewedAt{};
};

/** @brief Local explicit approval bound to one immutable review.
 * @note Not a capability token, proof of human identity, signature or replay
 * protection. Caller must authenticate the decision and current observations.
 * A changed block or observation requires a fresh review and approval.
 */
class ApprovedAuthorization final {
public:
    /** @brief Accept only explicit approval of this review under current policy.
     * @note Allocation may throw; no signer, network or settlement.
     */
    [[nodiscard]] static auto approve(
        const Review& review, const Observation& current,
        const Policy& policy, Decision decision)
        -> std::expected<ApprovedAuthorization, Failure>;

    ApprovedAuthorization(const ApprovedAuthorization&) = default;
    auto operator=(const ApprovedAuthorization&) -> ApprovedAuthorization& = delete;

    /** @brief Recheck exact observation, monotonic caller time and policy.
     * @note No independent chain query; caller must supply fresh evidence.
     * Allocation may throw.
     */
    [[nodiscard]] auto checkCurrent(const Observation& current, const Policy& policy) const
        -> std::expected<void, Failure>;

    /** @brief Return a copy of the exact approved review. */
    [[nodiscard]] Review review() const;

private:
    ApprovedAuthorization(const Review& review, std::uint64_t approvedAt);

    Review m_review;
    std::uint64_t m_approvedAt{};
};

}
