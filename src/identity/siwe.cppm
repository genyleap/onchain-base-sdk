module;

#include <chrono>
#include <cstddef>
#include <expected>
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

/** @brief Owning passive projection, not authenticated identity or session. */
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
    OutsideWindow
};

/** @brief Validate a complete restricted ERC-4361 version-1 message.
 * @note Base 8453/84532, HTTPS explicit or implicit, exact independently
 * expected account/domain/URI/nonce, canonical UTC seconds,
 * required expiration and bounded lifetime. No statement, request ID, resources,
 * not-before, ports, queries, fragments or other extensions in this slice.
 * Original signed bytes are preserved, never normalized. Address syntax
 * is checked by Core; checksum and signature verification remain separate.
 * Does not authenticate, consume a nonce, create a session or perform I/O.
 * Caller authenticates policy and clock. May allocate on success.
 */
[[nodiscard]] auto validate(std::string_view input, const Policy& policy)
    -> std::expected<Message, Error>;

}
