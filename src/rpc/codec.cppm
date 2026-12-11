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
    InvalidRemoteError,
    InvalidResponseId,
    InvalidNotification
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

/** @brief SDK byte limit for decoded opaque subscription identifiers. */
inline constexpr std::size_t maximumSubscriptionIdSize{256};

/** @brief A structurally valid response with an ID not yet correlated by the caller. */
struct Response final {
    RequestId id{};
    Reply reply{};
};

/** @brief An owning eth_subscription notification, not a correlated response. */
struct SubscriptionNotification final {
    std::string subscription{};
    Success result{};
};

/** @brief Distinct response and notification alternatives for a message session. */
using Inbound = std::variant<Response, SubscriptionNotification>;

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

/**
 * @brief Classify one complete response or eth_subscription notification.
 * @note Parse once with the same structural budgets and duplicate-key checks.
 * Responses require a canonical decimal uint64 string ID (including zero).
 * Notifications require no top-level id/result/error, exact method and object
 * params containing subscription and result. Subscription IDs are opaque,
 * nonempty visible ASCII strings of at most maximumSubscriptionIdSize bytes.
 * Response method/params and notification params.error are rejected.
 * Unknown nonconflicting fields are validated and ignored. No dispatch or
 * correlation is performed; callers must match IDs against their own state.
 * Returned data is owned; allocation failure may throw.
 */
[[nodiscard]] auto decodeInbound(std::string_view payload) -> std::expected<Inbound, Error>;

}
