module;

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <functional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

export module onchain.transport.http;

import onchain.transport;

export namespace onchain::transport::http {

/** @brief Initial bounded HTTP profile, not general protocol limits. */
inline constexpr std::size_t maximumTargetSize{2048};
inline constexpr std::size_t maximumHeaderCount{128};
inline constexpr std::size_t maximumHeaderBytes{32 * 1024};

enum class Method { Get, Post };

/** @brief Borrowed parsed field, valid only during the receiving call. */
struct FieldView final {
    std::string_view name{};
    std::string_view value{};
};

/** @brief Owning field; preserve name spelling, value bytes and occurrence order. */
struct Field final {
    std::string name{};
    std::string value{};
};

/**
 * @brief Owning request for an explicitly configured origin, not a URL.
 * @note Local GET/POST profile, origin-form target; GET has no body.
 * Caller fields exclude adapter-owned routing/framing fields and duplicates.
 * Borrow all inputs only during create; allocation may throw.
 * A moved-from object is only for destruction or assignment.
 */
class Request final {
public:
    [[nodiscard]] static auto create(Method method, std::string_view target,
                                     std::span<const FieldView> fields, std::string_view body,
                                     Options options, Clock::time_point now)
        -> std::expected<Request, Error>;

    /** @brief Recheck cancellation, deadline and reply limit before dispatch. */
    [[nodiscard]] auto check(Clock::time_point now) const noexcept
        -> std::expected<void, Error>;

    [[nodiscard]] Method method() const noexcept;
    [[nodiscard]] Options options() const noexcept;
    /** @brief Views valid until the owner is moved, assigned or destroyed. */
    [[nodiscard]] std::string_view target() const& noexcept;
    std::string_view target() const&& = delete;
    [[nodiscard]] std::span<const Field> fields() const& noexcept;
    std::span<const Field> fields() const&& = delete;
    [[nodiscard]] std::string_view body() const& noexcept;
    std::string_view body() const&& = delete;

private:
    Request(Method method, std::string target, std::vector<Field> fields,
            std::string body, Options options) noexcept;

    Method m_method;
    std::string m_target;
    std::vector<Field> m_fields;
    std::string m_body;
    Options m_options;
};

/** @brief Complete passive final response; non-2xx status is not a transport failure.
 * @note Preserve duplicate field occurrences; no redirect or payment interpretation.
 * Moved-from objects are only for destruction or assignment.
 */
class Response final {
public:
    [[nodiscard]] std::uint16_t status() const noexcept;
    /** @brief Views valid until the owner is moved, assigned or destroyed. */
    [[nodiscard]] std::span<const Field> fields() const& noexcept;
    std::span<const Field> fields() const&& = delete;
    [[nodiscard]] std::string_view body() const& noexcept;
    std::string_view body() const&& = delete;

private:
    Response(std::uint16_t status, std::vector<Field> fields, std::string body) noexcept;
    friend auto acceptReply(const Request&, std::uint16_t, std::span<const FieldView>,
                            std::string_view, Clock::time_point)
        -> std::expected<Response, Failure>;

    std::uint16_t m_status;
    std::vector<Field> m_fields;
    std::string m_body;
};

using Result = std::expected<Response, Failure>;

/** @brief Copy one complete independently parsed final HTTP response.
 * @note The adapter owns HTTP framing, origin authentication, receive limits
 * and preservation of every initial header occurrence. No trailers or upgrade
 * support in this profile. Reject invalid fields, out-of-range final status,
 * prohibited content and size excess; allow empty bodies. Failure here has
 * ReplyReceived evidence. Allocation may throw; adapter must catch after acceptance.
 */
[[nodiscard]] auto acceptReply(const Request& request, std::uint16_t status,
                               std::span<const FieldView> fields, std::string_view body,
                               Clock::time_point now) -> Result;

using Completion = std::move_only_function<void(Result) noexcept>;

/** @brief Asynchronous HTTP exchange on an explicitly configured origin.
 * @note Separate from body-only message Transport. No implicit redirect,
 * retry, proxy, origin selection or payment. Adapter must bound I/O,
 * own accepted inputs, document serialization and shutdown.
 */
class Transport {
public:
    virtual ~Transport() = default;

    /** @brief Transfer ownership, never block awaiting I/O.
     * @return Success means accepted: exactly one terminal callback, possibly
     * inline. Error means definitely not sent and no callback. Check callback
     * and controls before acceptance; no exception after acceptance. Caller
     * keeps adapter and callback-captured state alive until completion.
     */
    [[nodiscard]] virtual auto submit(Request request, Completion completion)
        -> std::expected<void, Error> = 0;
};

}
