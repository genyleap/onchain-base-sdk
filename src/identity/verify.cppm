module;

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <span>
#include <string>
#include <string_view>
#include <variant>

export module onchain.identity.verify;

import onchain.core;
import onchain.crypto;
import onchain.identity.siwe;
import onchain.identity.siwe.challenge;
import onchain.identity.siwe.account;
import onchain.base.finality;
import onchain.encoding.json;
import onchain.encoding.abi;
import onchain.evm.contract;

export namespace onchain::identity::verify {

/** @brief Local response budget, not a service protocol limit. */
inline constexpr std::size_t maximumResponseSize{16 * 1024};

/** @brief Caller-selected testnet inspection context and freshness bound. */
struct OnchainInspectionPolicy final {
    std::uint64_t chainId;
    std::uint64_t nowUnixSeconds;
    std::uint64_t maximumRemainingSeconds;
};

enum class OnchainInspectionError {
    InvalidPolicy,
    SizeLimit,
    UnsupportedStatus,
    InvalidSchema,
    Expired,
    LifetimeExceeded
};

using OnchainInspectionFailure = std::variant<OnchainInspectionError, encoding::json::Error>;

/** @brief Structural observation only; deliberately excludes identity and signature bytes. */
struct OnchainObservation final {
    std::uint64_t expiration;
    std::uint64_t remainingSeconds;
};

/**
 * @brief Inspect the documented successful Onchain verification envelope.
 * @note Restricted local profile: caller declares Base Sepolia, strict three-field
 * JSON, nonzero bytes32 identity and 65-byte hex signature encoding, integer
 * uint40 expiration strictly after caller time and within caller freshness bound
 * (1 to 3600 seconds). No cryptographic checks, signature or identity output.
 * The service does not echo wallet, contract, policy hash or chain. This does
 * not establish origin, association, signer trust, eligibility or authorization.
 * Non-200 responses fail without interpreting undocumented error body shapes.
 */
[[nodiscard]] auto inspectOnchainResponse(
    std::uint16_t status,
    std::string_view body,
    const OnchainInspectionPolicy& policy)
    -> std::expected<OnchainObservation, OnchainInspectionFailure>;

/** @brief Independently selected registry, wallet, consumer and current block context. */
struct RegistryPolicy final {
    OnchainInspectionPolicy response;
    evm::contract::Target registry;
    core::Address consumer;
    core::Address wallet;
    base::finality::BlockPosition block;
    std::uint64_t blockUnixSeconds;
    std::uint64_t maximumBlockAgeSeconds;
};

enum class RegistryError {
    InvalidPolicy,
    InvalidBlockTime,
    NotCurrentHead,
    ObservationMismatch,
    Rejected
};

using RegistryFailure = std::variant<
    OnchainInspectionFailure,
    RegistryError,
    crypto::Error,
    encoding::abi::Error,
    evm::contract::Error,
    base::finality::Error>;

/** @brief Owning read plan, not transaction or execution authority. */
struct RegistryRead final {
    evm::contract::Call call;
    base::finality::BlockPosition block;
};

/** @brief Borrowed successful provider result, correlated to the full read plan. */
struct RegistryReply final {
    const RegistryRead& read;
    std::span<const std::uint8_t> data;
};

/** @brief Historical positive registry result; not proof of eligibility at dispatch. */
struct RegistryObservation final {
    evm::contract::Target registry;
    core::Address consumer;
    core::Address wallet;
    core::Hash256 identityHash;
    base::finality::BlockPosition block;
    base::finality::Status finality;
    std::uint64_t expiration;
};

/**
 * @brief Prepare an explicit Base Sepolia registry isValidVerification view read.
 * @note Restricted ABI candidate from published SignerRegistry implementation.
 * Caller independently authenticates registry implementation, consumer policy,
 * response association, clock and coherent current heads. Requires exact unsafe
 * head and bounded age (1..3600 seconds), canonical low-S 65-byte signature
 * with v=27/28 and valid response expiry. No RPC, signing or transaction.
 * Inputs borrowed synchronously; output owns calldata; allocation may throw.
 */
[[nodiscard]] auto prepareRegistryRead(
    std::uint16_t status,
    std::string_view body,
    const RegistryPolicy& policy,
    const base::finality::Heads& heads) -> std::expected<RegistryRead, RegistryFailure>;

/**
 * @brief Recompute exact call and validate a correlated, canonical ABI true reply.
 * @note Caller authenticates successful eth_call, exact block identity, block
 * timestamp, current heads and deployed registry/consumer code and policy.
 * False, revert (not a successful reply), empty/malformed bytes, changed block
 * or calldata never establish a positive result. No deduplication or dispatch
 * authority; registry acceptance is historical and may change before execution.
 * No implicit I/O or retries. Do not log identity hashes or signature bytes.
 */
[[nodiscard]] auto confirmRegistryRead(
    std::uint16_t status,
    std::string_view body,
    const RegistryPolicy& policy,
    const base::finality::Heads& heads,
    const RegistryReply& reply) -> std::expected<RegistryObservation, RegistryFailure>;

/** @brief Documented single-provider request scope. */
enum class Provider {
    X,
    Coinbase,
    Instagram,
    TikTok
};

/** @brief Explicit comparison in the bounded Verify trait catalog. */
enum class Operation {
    Equal,
    Greater,
    GreaterEqual,
    Less,
    LessEqual,
    In
};

/** @brief Caller-owned expected trait; canonical boolean, unsigned decimal or bounded URI text.
 * @note String values use unreserved ASCII; In is supported for X verified_type
 * with a comma-separated list of distinct documented values in exact policy order.
 */
struct Trait final {
    std::string_view name;
    Operation operation;
    std::string_view value;
};

/** @brief Independent backend policy; all borrowed fields live through validation. */
struct RequestPolicy final {
    siwe::Policy identity;
    Provider provider;
    std::string_view action;
    std::span<const Trait> traits;
    std::string_view statement{};
};

/** @brief Local policy and resource validation failure. */
enum class RequestError {
    SizeLimit,
    InvalidPolicy,
    InvalidResources,
    ResourceMismatch
};

using RequestFailure = std::variant<RequestError, siwe::Error>;

/**
 * @brief Validate the restricted SIWE prefix and exact Verify resource set.
 * @note Requires a single final Resources section, one provider and action,
 * and exactly the expected bounded traits. Resource order is immaterial;
 * duplicates and unknown entries fail. The optional caller-owned statement
 * must match exactly; SIWE accepts UTC seconds or exactly three fractional
 * digits and projects to a conservative whole-second validity interval.
 * String traits use the restricted URI text profile. Original full bytes are owned
 * by the returned passive message, which is NOT signature verification.
 * Caller must verify the complete original signature and consume replay
 * state before backend dispatch. No credentials, I/O or authorization.
 */
[[nodiscard]] auto validateRequest(std::string_view input, const RequestPolicy& policy)
    -> std::expected<siwe::Message, RequestFailure>;

/** @brief Local cryptographic verification failures. */
enum class SignatureError {
    ChecksumMismatch,
    AccountMismatch
};

using SignatureFailure = std::variant<RequestFailure, crypto::Error, SignatureError>;

/** @brief Independent testnet consumer and relying-party expectations. */
struct OnchainRequestPolicy final {
    siwe::Policy identity;
    core::Address consumer;
};

/**
 * @brief Validate a restricted Base Verify Onchain SIWE request.
 * @note Base Sepolia only, required service statement and exactly one
 * eip155:84532 resource matching the consumer address. This local profile
 * requires explicit signed expiration and canonical lowercase resource
 * address spelling; no optional fields or additional resources.
 * Returns exact original bytes; no signature verification or authorization.
 */
[[nodiscard]] auto validateOnchainRequest(
    std::string_view input,
    const OnchainRequestPolicy& policy) -> std::expected<siwe::Message, RequestFailure>;

using OnchainPreparationFailure =
    std::variant<SignatureFailure, siwe::account::Failure, siwe::challenge::Error>;

/** @brief Owned passive POST body and independently matched testnet context. */
struct PreparedOnchainRequest final {
    std::string body;
    core::Address consumer;
    siwe::account::Result account;
};

/**
 * @brief Validate exact request, recover EOA, inspect current account evidence,
 * prepare JSON and consume the issued challenge once.
 * @note Caller authenticates providers, clock, scope, contract selection,
 * account evidence and durable store. No dispatch, signing, smart-wallet
 * verification, service signer trust, attestation validation or authorization.
 * No body returned on any failure or uncertain commit; no automatic retry.
 */
[[nodiscard]] auto prepareOnchainRequest(
    std::string_view input,
    const OnchainRequestPolicy& policy,
    const crypto::Signature& signature,
    const crypto::KeccakProvider& keccak,
    const crypto::RecoveryProvider& recovery,
    const siwe::account::Observation& observation,
    const base::finality::Heads& heads,
    std::chrono::seconds maximumAge,
    const siwe::challenge::Scope& scope,
    siwe::challenge::Store& store)
    -> std::expected<PreparedOnchainRequest, OnchainPreparationFailure>;

/**
 * @brief Owning EOA recovery result for an exact Verify message and policy.
 * @note Not a proof of account type, nonce consumption or service authorization.
 * Caller establishes EOA eligibility, current policy, provider trust and replay
 * state. No dispatch, signing, credentials or privilege grant.
 */
class VerifiedRequest final {
public:
    /** @brief Validate all resources and verify ERC-55 and ERC-191 on original bytes. */
    [[nodiscard]] static auto verify(
        std::string_view input,
        const RequestPolicy& policy,
        const crypto::Signature& signature,
        const crypto::KeccakProvider& keccak,
        const crypto::RecoveryProvider& recovery)
        -> std::expected<VerifiedRequest, SignatureFailure>;

    VerifiedRequest(const VerifiedRequest&) = default;
    auto operator=(const VerifiedRequest&) -> VerifiedRequest& = delete;

    /** @brief Return an independent owning copy of the exact message. */
    [[nodiscard]] auto message() const -> siwe::Message;

    /** @brief Return the validated compact signature. */
    [[nodiscard]] auto signature() const noexcept -> crypto::Signature;

    /** @brief Return the ERC-191 digest of the full original message. */
    [[nodiscard]] auto digest() const noexcept -> core::Hash256;

    /** @brief Return the independently matched provider. */
    [[nodiscard]] auto provider() const noexcept -> Provider;

    /** @brief Return an owning copy of the matched action. */
    [[nodiscard]] auto action() const -> std::string;

private:
    VerifiedRequest(
        siwe::Message message,
        crypto::Signature signature,
        core::Hash256 digest,
        Provider provider,
        std::string action);

    siwe::Message m_message;
    crypto::Signature m_signature;
    core::Hash256 m_digest;
    Provider m_provider;
    std::string m_action;
};

/** @brief Preserve current-policy and atomic challenge consumption failures. */
using ConsumptionFailure = std::variant<RequestFailure, siwe::challenge::Error>;

/**
 * @brief Revalidate an exact Verify message and consume its issued challenge once.
 * @note The existing application-owned Store matches the full signed bytes,
 * independently authenticated scope and authoritative time in a durable transaction.
 * Use a common nonce namespace per relying party across SIWE and Verify.
 * Caller establishes EOA eligibility and trust in the store and providers.
 * No retry, token consumption, network dispatch or session/privilege issuance.
 * Success means only that the store reports a confirmed commit.
 */
[[nodiscard]] auto consumeRequest(
    const VerifiedRequest& verified,
    const RequestPolicy& current,
    const siwe::challenge::Scope& scope,
    siwe::challenge::Store& store) -> std::expected<void, ConsumptionFailure>;

/** @brief Independently selected expected wallet and action. */
struct Policy final {
    core::Address wallet;
    std::string_view action;
};

/** @brief Untrusted successful service report, not authorization or proof of uniqueness. */
struct TokenReport final {
    core::Address wallet;
    std::string action;
    std::string token;
};

/** @brief Documented negative service reports, never equivalent to a successful token. */
enum class Rejection {
    VerificationNotFound,
    TraitsNotSatisfied,
    Unauthorized
};

using Report = std::variant<TokenReport, Rejection>;

/** @brief Local projection and correlation failures. */
enum class Error {
    SizeLimit,
    InvalidPolicy,
    UnsupportedStatus,
    InvalidSchema,
    WalletMismatch,
    ActionMismatch
};

using Failure = std::variant<Error, encoding::json::Error>;

/**
 * @brief Decode a bounded Base Verify token response against independent expectations.
 * @note Caller owns authenticated backend transport, SIWE resource/trait policy,
 * signature verification and atomic replay/claim consumption. This function does
 * not issue a request, verify a token's authenticity or grant any privileges.
 * No credentials, logging, retry or redirect. Borrow input and policy only during
 * decoding; successful reports own text. Allocation exceptions may propagate.
 */
[[nodiscard]] auto decodeResponse(std::uint16_t status, std::string_view body, const Policy& policy)
    -> std::expected<Report, Failure>;

/** @brief Borrowed service token claim; values are valid only during the store call. */
struct TokenClaim final {
    core::Hash256 application;
    core::Address wallet;
    std::string_view action;
    std::string_view token;
};

/** @brief Result of one application-owned durable token consumption attempt. */
enum class TokenOutcome {
    Consumed,
    AlreadyConsumed,
    Rejected,
    Unavailable,
    Indeterminate
};

/**
 * @brief Application-owned atomic token store.
 * @note Enforce uniqueness of (stable service application ID, exact token)
 * across wallets, providers, actions, sessions and restarts. Wallet and action
 * are audit/policy data, not uniqueness partitions. Match independently
 * authenticated application/claim policy and mark consumption in one durable
 * transaction. Report Consumed only after a confirmed commit. Never log tokens,
 * retain borrowed views, or automatically retry uncertain commits.
 * Implementations must be concurrency-safe; Unavailable means known non-commit.
 * Indeterminate means commit status is unknown. No external reward is implied.
 */
class TokenStore {
public:
    virtual ~TokenStore() = default;

    [[nodiscard]] virtual auto compareAndConsume(const TokenClaim& claim) noexcept
        -> TokenOutcome = 0;
};

/** @brief Local and store-side token consumption failures. */
enum class TokenError {
    InvalidApplication,
    AlreadyConsumed,
    Rejected,
    Unavailable,
    Indeterminate
};

using TokenFailure = std::variant<Failure, Rejection, TokenError>;

/**
 * @brief Passive credential-free backend payload after confirmed challenge consumption.
 * @note This is not a dispatch permit or proof of service authorization. Caller
 * owns authenticated transport, request/response association, EOA eligibility,
 * and dispatch timing. No retries, automatic dispatch or token consumption.
 * Body contains sensitive signed text; do not log it.
 */
class PreparedRequest final {
public:
    /** @brief Build the exact JSON body before one atomic consume attempt.
     * @note Standard 65-byte EOA hex signature, final byte 27 or 28.
     * No credentials are accepted or retained. Allocation may throw before
     * consumption; only confirmed store success returns the prepared payload.
     */
    [[nodiscard]] static auto prepare(
        const VerifiedRequest& verified,
        const RequestPolicy& current,
        const siwe::challenge::Scope& scope,
        siwe::challenge::Store& store) -> std::expected<PreparedRequest, ConsumptionFailure>;

    PreparedRequest(PreparedRequest&&) noexcept = default;
    auto operator=(PreparedRequest&&) -> PreparedRequest& = delete;
    PreparedRequest(const PreparedRequest&) = delete;
    auto operator=(const PreparedRequest&) -> PreparedRequest& = delete;

    /** @brief Borrow exact JSON; valid until this object is moved or destroyed. */
    [[nodiscard]] auto body() const noexcept -> std::string_view;

    /** @brief Correlate a caller-associated response with the original wallet/action.
     * @note The service does not echo a nonce, provider or digest. This does not
     * authenticate the response or independently prove request/response association.
     */
    [[nodiscard]] auto correlate(std::uint16_t status, std::string_view response) const
        -> std::expected<Report, Failure>;

    /**
     * @brief Correlate a trusted backend response and attempt one token consume.
     * @note Caller must authenticate response provenance and its association
     * with this request, establish current eligibility, and select the stable
     * nonzero ID for the actual service application (not wallet/session/action).
     * No store call on local mismatch, malformed response or service rejection.
     * Success records a confirmed consume only, not reward or session issuance.
     */
    [[nodiscard]] auto consumeToken(
        std::uint16_t status,
        std::string_view response,
        const core::Hash256& application,
        TokenStore& store) const -> std::expected<void, TokenFailure>;

private:
    PreparedRequest(std::string body, core::Address wallet, std::string action) noexcept;

    std::string m_body;
    core::Address m_wallet;
    std::string m_action;
};

/** @brief Keep request/store and independent account evidence failures distinct. */
using CheckedPreparationFailure = std::variant<ConsumptionFailure, siwe::account::Failure>;

/** @brief Owning payload and check-time account snapshot; not dispatch authorization. */
struct CheckedPreparedRequest final {
    PreparedRequest request;
    siwe::account::Result account;
};

/**
 * @brief Revalidate exact Verify resources and current account evidence, then
 * prepare the payload and consume the challenge once.
 * @note No store call on policy/evidence rejection; no payload on uncertain
 * consumption. Caller authenticates signature providers, clock, heads,
 * observation, scope and durable store, and keeps borrowed inputs immutable.
 * Empty code at check time is not proof of EOA status at commit or dispatch.
 * No I/O except the explicit store invocation, credentials, session issuance,
 * automatic retries or service requests.
 */
[[nodiscard]] auto prepareCheckedRequest(
    const VerifiedRequest& verified,
    const RequestPolicy& current,
    const siwe::account::Observation& observation,
    const base::finality::Heads& heads,
    std::chrono::seconds maximumAge,
    const siwe::challenge::Scope& scope,
    siwe::challenge::Store& store)
    -> std::expected<CheckedPreparedRequest, CheckedPreparationFailure>;

}
