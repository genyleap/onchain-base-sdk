module;

#include <cstddef>
#include <cstdint>
#include <expected>
#include <optional>
#include <string>
#include <string_view>
#include <variant>

export module onchain.rpc.codec;

export namespace onchain::rpc::codec {

/** @brief Initial SDK message limit, not a JSON-RPC protocol limit. */
inline constexpr std::size_t maximumMessageSize{1024 * 1024};

/** @brief Initial nesting limit for JSON objects and arrays. */
inline constexpr std::size_t maximumDepth{32};

/** @brief Maximum JSON value count including containers and the root. */
inline constexpr std::size_t maximumNodes{4096};

/** @brief Caller-assigned correlation ID encoded as a decimal JSON string. */
struct RequestId final {
    std::uint64_t value{};

    [[nodiscard]] bool operator==(const RequestId&) const noexcept = default;
};

/** @brief Local validation, resource, or protocol failure; not a remote RPC error. */
enum class Error {
    SizeLimit,
    DepthLimit,
    NodeLimit,
    DuplicateKey,
    InvalidJson,
    InvalidMethod,
    InvalidParams,
    InvalidEnvelope,
    CorrelationMismatch,
    InvalidRemoteError
};

/** @brief Owning JSON result, with exact numeric token spelling preserved. */
struct Success final {
    std::string json{};
};

/** @brief Remote JSON-RPC error; optional data is owning JSON, including literal null. */
struct RemoteError final {
    std::int64_t code{};
    std::string message{};
    std::optional<std::string> data{};
};

/** @brief Either a correlated success or a correlated remote error. */
using Reply = std::variant<Success, RemoteError>;

/**
 * @brief Encode a single correlated request, not a batch or notification.
 * @note Method profile: 1-128 ASCII letters, digits, underscore or dot; no rpc. prefix.
 * Params must be a complete JSON object or array, defaulting to an empty array.
 * Borrowed inputs are used only during this call; returned bytes are owned.
 * Resource/validation failures are typed; allocation failure may throw.
 */
[[nodiscard]] auto encodeRequest(
    RequestId id,
    std::string_view method,
    std::string_view params = "[]") -> std::expected<std::string, Error>;

/**
 * @brief Validate one complete response and correlate its string ID exactly.
 * @note Reject duplicate keys at any depth, malformed UTF-8, result/error ambiguity,
 * wrong version or ID, and non-integer/out-of-range remote error codes.
 * Result and error data JSON may be whitespace/escape normalized, but numeric
 * tokens are preserved exactly. No transport, chain or remote truth guarantee.
 * Borrow input only for the call; allocation failure may throw.
 */
[[nodiscard]] auto decodeResponse(RequestId expectedId, std::string_view payload)
    -> std::expected<Reply, Error>;

}
