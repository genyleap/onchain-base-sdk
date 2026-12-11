module;

#include <chrono>
#include <cstdint>
#include <expected>
#include <limits>
#include <new>
#include <optional>
#include <stop_token>
#include <string>
#include <string_view>
#include <utility>

module onchain.rpc.client;

namespace onchain::rpc::client {

namespace {

[[nodiscard]] std::optional<transport::Error> controlFailure(
    const transport::Options& options) noexcept
{
    if (options.cancellation.stop_requested()) {
        return transport::Error::Cancelled;
    }
    if (transport::Clock::now() >= options.deadline) {
        return transport::Error::DeadlineExceeded;
    }
    if (options.replyLimit == 0 || options.replyLimit > transport::maximumPayloadSize) {
        return transport::Error::InvalidLimit;
    }
    return std::nullopt;
}

[[nodiscard]] auto replyFailure(transport::Error error) -> std::unexpected<Failure>
{
    return std::unexpected{Failure{.cause = error, .delivery = transport::Delivery::ReplyReceived}};
}

[[nodiscard]] auto complete(
    codec::RequestId id,
    const transport::Options& options,
    transport::Result wire) noexcept -> Result
{
    if (!wire) {
        const auto failure = wire.error();
        return std::unexpected{Failure{.cause = failure.code, .delivery = failure.delivery}};
    }
    if (const auto error = controlFailure(options)) {
        return replyFailure(*error);
    }
    if (wire->size() > options.replyLimit) {
        return replyFailure(transport::Error::SizeLimit);
    }
    if (wire->empty()) {
        return replyFailure(transport::Error::InvalidReply);
    }
    try {
        auto reply = codec::decodeResponse(id, *wire);
        if (const auto error = controlFailure(options)) {
            return replyFailure(*error);
        }
        if (!reply) {
            return std::unexpected{
                Failure{.cause = reply.error(), .delivery = transport::Delivery::ReplyReceived}};
        }
        return std::move(*reply);
    } catch (const std::bad_alloc&) {
        return std::unexpected{Failure{
            .cause = LocalError::ResourceExhausted,
            .delivery = transport::Delivery::ReplyReceived}};
    } catch (...) {
        // The accepted callback boundary cannot throw; preserve failure and delivery,
        // rather than converting an unexpected exception into success.
        return std::unexpected{Failure{
            .cause = LocalError::UnexpectedFailure,
            .delivery = transport::Delivery::ReplyReceived}};
    }
}

}

Client::Client(transport::Transport& transport, codec::RequestId firstId) noexcept
    : m_transport(transport), m_nextId(firstId)
{
}

auto Client::submit(
    std::string_view method,
    std::string_view params,
    transport::Options options,
    Completion completion) -> std::expected<codec::RequestId, Failure>
{
    if (!completion) {
        return std::unexpected{Failure{
            .cause = LocalError::InvalidCompletion, .delivery = transport::Delivery::NotSent}};
    }
    if (const auto error = controlFailure(options)) {
        return std::unexpected{Failure{.cause = *error, .delivery = transport::Delivery::NotSent}};
    }
    if (m_nextId.value == 0) {
        return std::unexpected{
            Failure{.cause = LocalError::IdExhausted, .delivery = transport::Delivery::NotSent}};
    }

    const auto id = m_nextId;
    m_nextId.value = id.value == std::numeric_limits<std::uint64_t>::max() ? 0 : id.value + 1;
    const auto encoded = codec::encodeRequest(id, method, params);
    if (!encoded) {
        return std::unexpected{
            Failure{.cause = encoded.error(), .delivery = transport::Delivery::NotSent}};
    }
    auto request = transport::Request::create(*encoded, options, transport::Clock::now());
    if (!request) {
        return std::unexpected{
            Failure{.cause = request.error(), .delivery = transport::Delivery::NotSent}};
    }
    const auto accepted = m_transport.submit(
        std::move(*request),
        [id, options, completion = std::move(completion)](
            transport::Result result) mutable noexcept {
            completion(complete(id, options, std::move(result)));
        });
    if (!accepted) {
        return std::unexpected{
            Failure{.cause = accepted.error(), .delivery = transport::Delivery::NotSent}};
    }
    return id;
}

}
