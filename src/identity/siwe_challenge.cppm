module;

#include <chrono>
#include <expected>
#include <string_view>
#include <variant>

export module onchain.identity.siwe.challenge;

import onchain.core;
import onchain.identity.siwe;
import onchain.identity.siwe.verification;

export namespace onchain::identity::siwe::challenge {

/** @brief Independently authenticated relying-party and challenge-session IDs.
 * @note Both IDs must be nonzero. Neither is derived from untrusted SIWE text.
 */
struct Scope final {
    core::Hash256 relyingParty;
    core::Hash256 session;
    auto operator==(const Scope&) const -> bool = default;
};

/** @brief Borrowed, synchronous compare-and-consume request.
 * @note Match every identity and exact signed byte against the issued record.
 * The store must not retain views or references beyond the call.
 */
struct Request final {
    Scope scope;
    core::Address account;
    core::UInt256 chainId;
    std::string_view domain;
    std::string_view uri;
    std::string_view nonce;
    std::string_view message;
    core::Hash256 digest;
    std::chrono::sys_seconds issuedAt;
    std::chrono::sys_seconds expiresAt;
    std::chrono::sys_seconds checkedAt;
};

enum class Outcome {
    Consumed,
    AlreadyConsumed,
    MissingOrMismatch,
    Expired,
    Unavailable,
    Indeterminate
};

/** @brief Application-owned atomic challenge store.
 * @note Within one durable transaction, match the independently issued record
 * and authenticated scope, check the authoritative clock (not before checkedAt
 * or issuedAt, strictly before expiresAt), and mark the challenge consumed.
 * Enforce nonce uniqueness per relying party across sessions and restarts.
 * Exactly one contender may report Consumed, only after a confirmed commit.
 * Implementations must support concurrent calls, map exceptions to Unavailable
 * only for known non-commit, otherwise Indeterminate, and never auto-retry an
 * uncertain commit. The SDK does not provide persistence or session issuance.
 */
class Store {
public:
    virtual ~Store() = default;
    [[nodiscard]] virtual auto compareAndConsume(const Request& request) noexcept -> Outcome = 0;
};

enum class Error {
    InvalidScope,
    AlreadyConsumed,
    MissingOrMismatch,
    Expired,
    Unavailable,
    Indeterminate
};

using Failure = std::variant<siwe::Error, Error>;

/** @brief Revalidate a historical verified message and request one atomic consume.
 * @note Caller authenticates scope, policy, clock, account eligibility and store.
 * Inputs are borrowed synchronously; backing data must remain immutable during
 * the call. May allocate before calling the store and block inside the store.
 * Success records confirmed consumption only, not an authenticated session.
 * No implicit retry or store call on local validation failure.
 */
[[nodiscard]] auto consume(
    const verification::VerifiedMessage& verified,
    const siwe::Policy& current,
    const Scope& scope,
    Store& store) -> std::expected<void, Failure>;

/** @brief Consume only after revalidating every extended field under current policy.
 * @note Same store, exact signed bytes, scope, clock and no-retry contract as consume.
 */
[[nodiscard]] auto consumeExtended(
    const verification::VerifiedMessage& verified,
    const siwe::ExtendedPolicy& current,
    const Scope& scope,
    Store& store) -> std::expected<void, Failure>;

}
