module;

#include <chrono>
#include <cstddef>
#include <expected>
#include <optional>
#include <span>
#include <string>
#include <string_view>

export module onchain.identity.siwe;

import onchain.core;

export namespace onchain::identity::siwe {

/** @brief SDK-local maximum raw SIWE message size in bytes. */
inline constexpr std::size_t maximumMessageSize{4096};

/** @brief Independent relying-party expectations and trusted wall clock.
 * @note All text is borrowed for the call. Domain is a lowercase DNS name
 * without port; URI is an exact HTTPS URI on that domain with a simple path.
 * Statements are unsupported in this first slice. Caller establishes origin and nonce state.
 */
struct Policy final {
    core::Address account{core::Address::Bytes{}};
    core::UInt256 chainId{};
    std::string_view domain{};
    std::string_view uri{};
    std::string_view nonce{};
    std::chrono::sys_seconds now{};
    std::chrono::seconds maximumLifetime{};
};

/** @brief Owning passive projection, not authenticated identity or session.
 * @note For millisecond wire timestamps, issuedAt is rounded up and expiresAt
 * rounded down to whole seconds. This conservative interval never extends the
 * original validity period. Original signed timestamps remain in text.
 */
struct Message final {
    core::Address account;
    core::UInt256 chainId;
    std::chrono::sys_seconds issuedAt{};
    std::chrono::sys_seconds expiresAt{};
    std::string text;
};

/** @brief Local restricted-profile validation failure. */
enum class Error {
    SizeLimit,
    InvalidPolicy,
    InvalidFormat,
    OriginMismatch,
    AccountMismatch,
    ChainMismatch,
    StatementMismatch,
    UriMismatch,
    NonceMismatch,
    InvalidTime,
    OutsideWindow,
    OptionalFieldMismatch
};

/** @brief Validate a complete restricted ERC-4361 version-1 message.
 * @note Base 8453/84532, HTTPS explicit or implicit, exact independently
 * expected account/domain/URI/nonce, UTC timestamps with seconds or exactly
 * three fractional digits, required expiration and exact bounded lifetime.
 * The whole-second effective interval must be nonempty and contain now.
 * No statement, request ID, resources, not-before, ports, queries, fragments
 * or other extensions in this slice.
 * Original signed bytes are preserved, never normalized. Address syntax
 * is checked by Core; checksum and signature verification remain separate.
 * Does not authenticate, consume a nonce, create a session or perform I/O.
 * Caller authenticates policy and clock. May allocate on success.
 */
[[nodiscard]] auto validate(std::string_view input, const Policy& policy)
    -> std::expected<Message, Error>;

/** @brief Exact independently expected optional fields, in addition to Policy.
 * @note Borrow all fields during each synchronous call. Empty statement and
 * resources mean absent; requestId/notBefore distinguish absence explicitly.
 * Not-before uses the same UTC timestamp grammar and exact wire ordering.
 * Resource URIs use a bounded HTTPS DNS/simple-path profile and exact ordered matching.
 * This is not unrestricted ERC-4361 URI or date-time grammar.
 */
struct ExtendedPolicy final {
    Policy identity;
    std::string_view statement{};
    std::optional<std::string_view> notBefore{};
    std::optional<std::string_view> requestId{};
    std::span<const std::string_view> resources{};
};

/** @brief Validate exact optional fields and preserve the entire original message.
 * @note Require expiration as before. Reject unexpected/missing/reordered fields,
 * malformed expected policy, duplicate resources, and early or expired messages.
 * No resource retrieval, authorization or I/O. Allocation may propagate.
 */
[[nodiscard]] auto validateExtended(std::string_view input, const ExtendedPolicy& policy)
    -> std::expected<Message, Error>;

}
