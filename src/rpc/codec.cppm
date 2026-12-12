module;

#include <cstddef>
#include <cstdint>
#include <deque>
#include <expected>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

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
    InvalidNotification,
    InvalidResult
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
 * @brief Extract required string-valued members of one result object in requested order.
 * @note Reuses strict bounded parsing, including duplicate rejection at every depth.
 * Maximum 16 distinct requested keys; no coercion or implicit missing values.
 * Unknown members are validated and ignored. Returned strings are owned.
 */
[[nodiscard]] auto projectStrings(const Success& result, std::span<const std::string_view> keys)
    -> std::expected<std::vector<std::string>, Error>;

/**
 * @brief Extract optional string-valued members of one result object in requested order.
 * @note Missing members produce nullopt; present null or non-string values fail.
 * Same bounded, duplicate-aware parsing and distinct-key limit as projectStrings.
 * Inputs are borrowed during the call; returned strings are owned.
 */
[[nodiscard]] auto projectOptionalStrings(
    const Success& result, std::span<const std::string_view> keys)
    -> std::expected<std::vector<std::optional<std::string>>, Error>;

/** @brief Exact JSON scalar kinds supported by typed projections. */
enum class ProjectionKind {
    String,
    Boolean
};

/** @brief Required member name and exact kind; key borrowed during projection only. */
struct ProjectionField final {
    std::string_view key{};
    ProjectionKind kind{ProjectionKind::String};
};

/** @brief Owning projected scalar, with JSON booleans distinct from strings. */
using ProjectedValue = std::variant<std::string, bool>;

/** @brief Required fields in caller-specified order. */
using ProjectedRow = std::vector<ProjectedValue>;

/**
 * @brief Extract required string and boolean members of one complete result object.
 * @note At most 16 distinct keys. No type coercion; unknown members are validated
 * and ignored. Returned values are owned; allocation failure may propagate.
 */
[[nodiscard]] auto projectFields(const Success& result, std::span<const ProjectionField> fields)
    -> std::expected<ProjectedRow, Error>;

/**
 * @brief Extract required fields from every object in a complete result array.
 * @note Same parser budgets as projectFields. Preserve row order; empty arrays
 * are valid. Validate the schema even when no rows exist. Any malformed row
 * rejects the entire result; no partial output or implicit missing values.
 */
[[nodiscard]] auto projectRows(const Success& result, std::span<const ProjectionField> fields)
    -> std::expected<std::vector<ProjectedRow>, Error>;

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

/** @brief Maximum registered subscription IDs per logical connection. */
inline constexpr std::size_t maximumSubscriptions{64};

/** @brief Local routing-state failure, distinct from JSON decoding errors. */
enum class RoutingError {
    Closed,
    Busy,
    Exhausted,
    InvalidSubscription,
    DuplicateSubscription,
    SubscriptionLimit,
    UnknownSubscription,
    UnexpectedResponse,
    ResourceFailure
};

using RoutingFailure = std::variant<Error, RoutingError>;

/** @brief Owning wire request reserved against the single pending ID. */
struct PendingRequest final {
    RequestId id{};
    std::string wire{};
};

/**
 * @brief Bounded single-flight routing state for one logical message connection.
 * @note No I/O, callbacks or queue. Serialize calls; deliver returned events
 * before reading another message. Explicitly register IDs only after a
 * successful subscribe response has been checked by the caller. Invalidate
 * on transport failure or abandonment, and abort the associated session on
 * route failure. Never reuse this router for a new connection.
 */
class SessionRouter final {
public:
    /** @brief First request ID; zero means exhausted. */
    explicit SessionRouter(std::uint64_t first = 1) noexcept;
    SessionRouter(const SessionRouter&) = delete;
    SessionRouter& operator=(const SessionRouter&) = delete;

    /** @brief Encode and reserve one request; no implicit send or retry. */
    [[nodiscard]] auto begin(std::string_view method, std::string_view params = "[]")
        -> std::expected<PendingRequest, RoutingFailure>;

    /** @brief Register a decoded opaque ID; no remote operation. */
    [[nodiscard]] auto registerSubscription(std::string_view id)
        -> std::expected<void, RoutingError>;

    /** @brief Remove a local ID after confirmed unsubscription. */
    [[nodiscard]] auto removeSubscription(std::string_view id) -> std::expected<void, RoutingError>;

    /** @brief Match a response or registered notification, fail closed otherwise. */
    [[nodiscard]] auto route(std::string_view payload) -> std::expected<Inbound, RoutingFailure>;

    /** @brief Permanently discard connection-local routing state. */
    void invalidate() noexcept;

    [[nodiscard]] bool active() const noexcept;
    [[nodiscard]] std::optional<RequestId> pending() const noexcept;
    [[nodiscard]] std::size_t subscriptionCount() const noexcept;

private:
    std::uint64_t m_next{};
    std::optional<RequestId> m_pending{};
    std::vector<std::string> m_subscriptions{};
    bool m_active{true};
};

/** @brief Initial SDK queue budgets; bytes count decoded subscription IDs and result JSON. */
inline constexpr std::size_t maximumQueuedNotifications{64};
inline constexpr std::size_t maximumQueuedNotificationBytes{maximumMessageSize};

enum class QueueError {
    Closed,
    InvalidNotification,
    CountLimit,
    ByteLimit,
    ResourceFailure
};

/**
 * @brief Connection-local, owning FIFO for already routed notifications.
 * @note Accept only successful SessionRouter notification results. This is not a
 * second JSON parser, deduplicator, checkpoint, or concurrency primitive.
 * Copy bounded logical bytes; allocator overhead is not part of the byte budget.
 * Serialize access. Failed admission permanently closes ingress and records the
 * cause; preserve all earlier items in order. Caller must abort the associated
 * stream and reconcile the gap before resuming with a new queue. No silent drop,
 * eviction, overwrite, automatic replay or reset.
 */
class NotificationQueue final {
public:
    NotificationQueue() = default;
    NotificationQueue(const NotificationQueue&) = delete;
    auto operator=(const NotificationQueue&) -> NotificationQueue& = delete;

    /** @brief Copy one routed notification, without retaining borrowed input. */
    [[nodiscard]] auto push(const SubscriptionNotification& notification)
        -> std::expected<void, QueueError>;

    /** @brief Remove the oldest owning item, including after closure or failure. */
    [[nodiscard]] auto pop() noexcept -> std::optional<SubscriptionNotification>;

    /** @brief Close ingress without losing queued items or an earlier failure. */
    void close() noexcept;

    [[nodiscard]] bool active() const noexcept;
    [[nodiscard]] auto failure() const noexcept -> std::optional<QueueError>;
    [[nodiscard]] auto size() const noexcept -> std::size_t;
    [[nodiscard]] auto queuedBytes() const noexcept -> std::size_t;

private:
    std::deque<SubscriptionNotification> m_queue{};
    std::size_t m_bytes{};
    std::optional<QueueError> m_failure{};
    bool m_active{true};
};

/** @brief Lifecycle of one subscription on one dedicated connection. */
enum class SubscriptionPhase {
    Ready,
    SubscribePending,
    Active,
    UnsubscribePending,
    Closed,
    Failed
};

enum class SubscriptionError {
    InvalidState,
    InvalidReply,
    UnsubscribeRejected,
    ResourceFailure
};

using SubscriptionFailure =
    std::variant<SubscriptionError, RoutingFailure, QueueError, RemoteError>;

/**
 * @brief Correlate subscribe/unsubscribe replies and bound interleaved notifications.
 * @note Dedicated connection, exactly one subscription, serialized calls. Caller
 * establishes the endpoint and chain, sends each returned request once, supplies
 * complete inbound messages, and calls abandon on cancellation, transport failure,
 * or uncertain send. Failed state requires connection abort and replay reconciliation.
 * No I/O, implicit retry, reconnect, or finality guarantee.
 * Queued notifications remain drainable after closure or failure; after failure
 * they are not evidence of a complete stream.
 */
class SubscriptionSession final {
public:
    SubscriptionSession() = default;
    SubscriptionSession(const SubscriptionSession&) = delete;
    auto operator=(const SubscriptionSession&) -> SubscriptionSession& = delete;

    /** @brief Reserve eth_subscribe with caller-specified JSON array parameters. */
    [[nodiscard]] auto subscribe(std::string_view params)
        -> std::expected<PendingRequest, SubscriptionFailure>;

    /** @brief Reserve eth_unsubscribe for the exact registered opaque ID. */
    [[nodiscard]] auto unsubscribe() -> std::expected<PendingRequest, SubscriptionFailure>;

    /** @brief Consume a correlated reply or queue a registered notification. */
    [[nodiscard]] auto receive(std::string_view payload)
        -> std::expected<void, SubscriptionFailure>;

    /** @brief Drain the oldest notification, including after terminal state. */
    [[nodiscard]] auto pop() noexcept -> std::optional<SubscriptionNotification>;

    /** @brief Invalidate a connection with uncertain continuity; no network operation. */
    void abandon() noexcept;

    [[nodiscard]] SubscriptionPhase phase() const noexcept;
    [[nodiscard]] std::size_t queued() const noexcept;

private:
    SessionRouter m_router{};
    NotificationQueue m_queue{};
    std::string m_subscription{};
    SubscriptionPhase m_phase{SubscriptionPhase::Ready};
};

}
