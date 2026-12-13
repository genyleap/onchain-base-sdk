module;

#include <cstdint>
#include <expected>
#include <variant>

export module onchain.payment.x402.authorization;

import onchain.core;
import onchain.payment.x402;

export namespace onchain::payment::x402::authorization {

/** @brief Caller-supplied unsigned EIP-3009 fields; times are Unix seconds.
 * @note Nonce generation, uniqueness and chain state are caller responsibilities.
 */
struct Fields final {
    core::Address payer{core::Address::Bytes{}};
    core::Hash256 nonce{core::Hash256::Bytes{}};
    std::uint64_t validAfter{};
    std::uint64_t validBefore{};
};

/** @brief Independent local constraints, borrowed only during capture.
 * @note nowUnixSeconds is caller-observed time, not authenticated block time.
 */
struct Policy final {
    x402::Policy requirement{};
    core::Address expectedPayer{core::Address::Bytes{}};
    std::uint64_t nowUnixSeconds{};
    std::uint32_t maximumBackdateSeconds{};
};

/** @brief Local preparation failure, distinct from requirement validation. */
enum class Error {
    InvalidPolicy,
    PayerMismatch,
    InvalidNonce,
    InvalidWindow,
    BackdateExceedsLimit,
    TimeoutExceedsLimit
};

/** @brief Preserve the original typed requirement or preparation error. */
using Failure = std::variant<x402::Error, Error>;

/** @brief Immutable owning capture of unsigned authorization data.
 * @note This is not approval, EIP-712 digest, nonce freshness evidence or
 * signing authority. Revalidate time, policy and chain evidence before use.
 * Copies preserve the original values. No assignment or mutable view.
 */
class PreparedAuthorization final {
public:
    /** @brief Revalidate the passive requirement and explicit payer/time/nonce.
     * @note Strict validAfter < now < validBefore. Remaining lifetime cannot
     * exceed the requirement timeout; backdating is independently bounded.
     * Zero nonce is rejected by local profile. Allocation may throw.
     */
    [[nodiscard]] static auto capture(const Requirement& requirement,
                                      const Fields& fields, const Policy& policy)
        -> std::expected<PreparedAuthorization, Failure>;

    PreparedAuthorization(const PreparedAuthorization&) = default;
    auto operator=(const PreparedAuthorization&) -> PreparedAuthorization& = delete;

    /** @brief Return an independent copy of the captured requirement. */
    [[nodiscard]] auto requirement() const -> Requirement;

    /** @brief Return the exact unsigned authorization fields by value. */
    [[nodiscard]] Fields fields() const noexcept;

private:
    PreparedAuthorization(Requirement requirement, Fields fields) noexcept;

    Requirement m_requirement;
    Fields m_fields;
};

}
