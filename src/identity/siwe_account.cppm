module;

#include <chrono>
#include <expected>
#include <optional>
#include <string_view>
#include <variant>

export module onchain.identity.siwe.account;

import onchain.core;
import onchain.base.finality;
import onchain.identity.siwe;
import onchain.identity.siwe.verification;
import onchain.identity.siwe.challenge;

export namespace onchain::identity::siwe::account {

/** @brief Independently attested account code result at a specific block.
 * @note code is the borrowed successful eth_getCode DATA value, not JSON.
 * Absence represents unavailable evidence. The caller authenticates the
 * chain, account, block, time and result correlation. No proof is implied.
 */
struct Observation final {
    core::Address account;
    base::finality::BlockPosition block;
    std::chrono::sys_seconds blockTime{};
    std::optional<std::string_view> code{};
};

/** @brief Passive snapshot of an accepted empty-code observation. */
struct Result final {
    core::Address account;
    base::finality::BlockPosition block;
    std::chrono::sys_seconds blockTime;
    std::chrono::sys_seconds checkedAt;
    base::finality::Status finality;
};

enum class Error {
    InvalidAgeLimit,
    AccountMismatch,
    ChainMismatch,
    NotCurrentHead,
    InvalidBlockTime,
    StaleObservation,
    MissingCode,
    NonemptyOrInvalidCode
};

using Failure = std::variant<siwe::Error, base::finality::Error, Error>;

/**
 * @brief Inspect current empty-code evidence against a passive message projection.
 * @note This does not validate the message text, signature, or independently
 * authenticate the clock, heads or observation. The caller supplies a previously
 * validated projection and authoritative time. No store invocation or permission
 * grant. Reject an invalid message time window and unsafe/stale account evidence.
 */
[[nodiscard]] auto inspectCurrentObservation(
    const siwe::Message& message,
    std::chrono::sys_seconds now,
    const Observation& observation,
    const base::finality::Heads& heads,
    std::chrono::seconds maximumAge) -> std::expected<Result, Failure>;

/** @brief Revalidate SIWE and require an empty-code observation at the
 * independently attested current unsafe head.
 * @note All inputs are borrowed synchronously. Maximum age is positive and
 * at most 24 hours. Block time must be within the message validity window
 * and not later than the current policy clock. Only exact "0x" is accepted.
 * Caller attests coherent current heads and correlated account evidence.
 * This is not proof of EOA type, present/future account state, or session
 * eligibility. No RPC, store call, nonce consumption or session issuance.
 * Allocation failure from SIWE revalidation may propagate.
 */
[[nodiscard]] auto check(
    const verification::VerifiedMessage& verified,
    const siwe::Policy& current,
    const Observation& observation,
    const base::finality::Heads& heads,
    std::chrono::seconds maximumAge) -> std::expected<Result, Failure>;

/** @brief Revalidate the extended policy before checking account evidence.
 * @note Same independent clock, observation and provider trust as check.
 */
[[nodiscard]] auto checkExtended(
    const verification::VerifiedMessage& verified,
    const siwe::ExtendedPolicy& current,
    const Observation& observation,
    const base::finality::Heads& heads,
    std::chrono::seconds maximumAge) -> std::expected<Result, Failure>;

/** @brief Distinguish account evidence rejection from challenge consumption failure. */
using CheckedConsumptionFailure = std::variant<Failure, challenge::Failure>;

/**
 * @brief Check the current account observation before one atomic challenge consume.
 * @note Uses the existing check and consume contracts; no store invocation when
 * the account evidence or policy fails. A confirmed consume returns the owning
 * snapshot at current.now, not evidence that the account remains unchanged at
 * commit time. Caller authenticates evidence, scope, clock and store, and keeps
 * all borrowed inputs immutable through the synchronous call. May allocate
 * before consumption and block inside the store. No retry, RPC or session issuance.
 */
[[nodiscard]] auto checkAndConsume(
    const verification::VerifiedMessage& verified,
    const siwe::Policy& current,
    const Observation& observation,
    const base::finality::Heads& heads,
    std::chrono::seconds maximumAge,
    const challenge::Scope& scope,
    challenge::Store& store) -> std::expected<Result, CheckedConsumptionFailure>;

/** @brief Check extended SIWE policy and account evidence, then consume once.
 * @note Same synchronous store, immutable inputs and check-time snapshot contract.
 */
[[nodiscard]] auto checkAndConsumeExtended(
    const verification::VerifiedMessage& verified,
    const siwe::ExtendedPolicy& current,
    const Observation& observation,
    const base::finality::Heads& heads,
    std::chrono::seconds maximumAge,
    const challenge::Scope& scope,
    challenge::Store& store) -> std::expected<Result, CheckedConsumptionFailure>;

/** @brief Independently allocated application record ID and explicit expiration.
 * @note The ID is a record identifier, never a bearer credential. It must be
 * nonzero and distinct from the authenticated pre-login challenge session ID.
 * The expiration must be after check time and no later than signed expiration.
 */
struct SessionIntent final {
    core::Hash256 id;
    std::chrono::sys_seconds expiresAt;
};

/** @brief Passive owning record of one confirmed atomic commit.
 * @note Evidence is historical and does not authorize subsequent requests.
 */
struct EstablishedSession final {
    core::Hash256 relyingParty;
    SessionIntent intent;
    Result account;
};

/** @brief Synchronous borrowed commit request; no reference may be retained. */
struct SessionCommitRequest final {
    const challenge::Request& challengeRequest;
    const EstablishedSession& record;
};

/**
 * @brief Application-owned atomic challenge consumption and session record store.
 * @note In ONE durable transaction, enforce the complete challenge::Store
 * contract and uniqueness of (relying party, new session ID), check the
 * authoritative clock before both expirations, and create exactly the supplied
 * session record while consuming the challenge. A session ID collision is
 * MissingOrMismatch. Consumed means both effects committed; never report it
 * for either effect alone. All other outcomes follow challenge::Store.
 * The application owns session authentication, revocation and policy; this
 * interface does not mint credentials, authorize requests or extend validity.
 */
class SessionStore {
public:
    virtual ~SessionStore() = default;

    [[nodiscard]] virtual auto compareAndEstablish(const SessionCommitRequest& request) noexcept
        -> challenge::Outcome = 0;
};

enum class SessionError {
    InvalidSessionId,
    InvalidExpiration
};

using SessionFailure = std::variant<SessionError, Failure, challenge::Failure>;

/**
 * @brief Revalidate SIWE and account evidence, then atomically consume and
 * establish an application session record through the explicit store.
 * @note No store call on invalid inputs. No retry, separate persistence
 * operation, credential issuance or RPC. Success is a confirmed commit
 * receipt only. Caller authenticates the independent scope, clock, evidence,
 * store and fresh session ID and maintains immutable borrowed inputs.
 */
[[nodiscard]] auto establishSession(
    const verification::VerifiedMessage& verified,
    const siwe::Policy& current,
    const Observation& observation,
    const base::finality::Heads& heads,
    std::chrono::seconds maximumAge,
    const challenge::Scope& scope,
    const SessionIntent& intent,
    SessionStore& store) -> std::expected<EstablishedSession, SessionFailure>;

/** @brief Same atomic commit with exact extended SIWE policy revalidation. */
[[nodiscard]] auto establishSessionExtended(
    const verification::VerifiedMessage& verified,
    const siwe::ExtendedPolicy& current,
    const Observation& observation,
    const base::finality::Heads& heads,
    std::chrono::seconds maximumAge,
    const challenge::Scope& scope,
    const SessionIntent& intent,
    SessionStore& store) -> std::expected<EstablishedSession, SessionFailure>;

}
