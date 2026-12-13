module;

#include <algorithm>
#include <array>
#include <chrono>
#include <cstddef>
#include <expected>
#include <memory>
#include <optional>
#include <span>
#include <stop_token>
#include <string>
#include <type_traits>
#include <variant>
#include <string_view>
#include <utility>

module onchain.base.read_http;

import onchain.base.earn;
import onchain.base.stocks;
import onchain.transport;
import onchain.transport.http;

namespace onchain::base::read_http {

namespace {

namespace http = transport::http;

constexpr char lowerAscii(char c) noexcept
{
    return c >= 'A' && c <= 'Z' ? static_cast<char>(c - 'A' + 'a') : c;
}

bool equalAscii(std::string_view a, std::string_view b) noexcept
{
    return std::ranges::equal(a, b, [](char left, char right) {
        return lowerAscii(left) == lowerAscii(right);
    });
}

auto trim(std::string_view text) noexcept -> std::string_view
{
    while (!text.empty() && (text.front() == ' ' || text.front() == '\t')) {
        text.remove_prefix(1);
    }
    while (!text.empty() && (text.back() == ' ' || text.back() == '\t')) {
        text.remove_suffix(1);
    }
    return text;
}

bool jsonType(const http::Response& reply) noexcept
{
    bool seen{};
    for (const auto& field : reply.fields()) {
        if (!equalAscii(field.name, "content-type")) {
            continue;
        }
        if (seen) {
            return false;
        }
        seen = true;
        const auto value = trim(field.value);
        const auto separator = value.find(';');
        if (!equalAscii(trim(value.substr(0, separator)), "application/json")) {
            return false;
        }
        if (separator != std::string_view::npos) {
            const auto parameter = trim(value.substr(separator + 1));
            const auto equals = parameter.find('=');
            if (equals == std::string_view::npos ||
                !equalAscii(trim(parameter.substr(0, equals)), "charset")) {
                return false;
            }
            const auto encoding = trim(parameter.substr(equals + 1));
            if (!equalAscii(encoding, "utf-8") && !equalAscii(encoding, "\"utf-8\"")) {
                return false;
            }
        }
    }
    return seen;
}

template <
    typename Result,
    typename ServiceError,
    bool detailed = false,
    typename Plan,
    typename Completion>
auto submitRead(
    http::Transport& adapter,
    std::string_view origin,
    Plan plan,
    transport::Options options,
    transport::Clock::time_point now,
    Completion completion,
    std::size_t maximum) -> std::expected<void, StartFailure>
{
    if (origin != Plan::origin) {
        return std::unexpected{StartFailure{Error::OriginMismatch}};
    }
    if (!completion) {
        return std::unexpected{StartFailure{transport::Error::InvalidCompletion}};
    }
    if (options.replyLimit > transport::maximumPayloadSize) {
        return std::unexpected{StartFailure{transport::Error::InvalidLimit}};
    }
    options.replyLimit = std::min(options.replyLimit, maximum);
    constexpr std::array fields{http::FieldView{"Accept", "application/json"}};
    auto request =
        http::Request::create(http::Method::Get, plan.target(), fields, {}, options, now);
    if (!request) {
        return std::unexpected{StartFailure{request.error()}};
    }
    auto accepted = adapter.submit(
        std::move(*request),
        [plan = std::move(plan),
         completion = std::move(completion)](http::Result reply) mutable noexcept {
            using Failure = typename Result::error_type;
            if (!reply) {
                completion(std::unexpected{Failure{reply.error()}});
                return;
            }
            if (reply->status() == 200 && !jsonType(*reply)) {
                completion(std::unexpected{Failure{Error::InvalidContentType}});
                return;
            }
            try {
                if constexpr (detailed) {
                    if (reply->status() != 200) {
                        if (!jsonType(*reply)) {
                            completion(std::unexpected{Failure{ServiceFailure<Error>{
                                reply->status(), Error::InvalidContentType}}});
                            return;
                        }
                        auto rejected = earn::decodeServiceError(reply->status(), reply->body());
                        if (!rejected) {
                            completion(std::unexpected{Failure{
                                ServiceFailure<ServiceError>{reply->status(), rejected.error()}}});
                            return;
                        }
                        completion(std::unexpected{Failure{std::move(*rejected)}});
                        return;
                    }
                }
                auto decoded = plan.correlate(reply->status(), reply->body());
                if (!decoded) {
                    completion(std::unexpected{
                        Failure{ServiceFailure<ServiceError>{reply->status(), decoded.error()}}});
                    return;
                }
                completion(Result{std::move(*decoded)});
            } catch (...) {
                if constexpr (detailed) {
                    if (reply->status() != 200) {
                        completion(std::unexpected{Failure{
                            ServiceFailure<Error>{reply->status(), Error::DecodeUnavailable}}});
                        return;
                    }
                }
                completion(std::unexpected{Failure{Error::DecodeUnavailable}});
            }
        });
    if (!accepted) {
        return std::unexpected{StartFailure{accepted.error()}};
    }
    return {};
}

}

auto submit(
    transport::http::Transport& adapter,
    std::string_view configuredOrigin,
    earn::ReadRequest plan,
    transport::Options options,
    transport::Clock::time_point now,
    EarnCompletion completion) -> std::expected<void, StartFailure>
{
    return submitRead<EarnResult, earn::Failure>(
        adapter,
        configuredOrigin,
        std::move(plan),
        options,
        now,
        std::move(completion),
        earn::maximumCatalogSize);
}

auto submit(
    transport::http::Transport& adapter,
    std::string_view configuredOrigin,
    stocks::ReadRequest plan,
    transport::Options options,
    transport::Clock::time_point now,
    StocksCompletion completion) -> std::expected<void, StartFailure>
{
    return submitRead<StocksResult, stocks::Failure>(
        adapter,
        configuredOrigin,
        std::move(plan),
        options,
        now,
        std::move(completion),
        stocks::maximumCatalogSize);
}

StocksSequenceSession::StocksSequenceSession(
    http::Transport& adapter,
    stocks::ReadRequest plan,
    SequenceObservation observation,
    std::size_t pageBudget,
    transport::Options options)
    : m_adapter{adapter}, m_plan(std::move(plan)), m_observation(std::move(observation)),
      m_budget{pageBudget}, m_options(options)
{
    m_cursors.reserve(pageBudget);
}

auto StocksSequenceSession::catalog(
    http::Transport& adapter,
    std::string_view configuredOrigin,
    std::uint16_t pageSize,
    bool includeZeroSupply,
    std::size_t pageBudget,
    transport::Options options)
    -> std::expected<std::unique_ptr<StocksSequenceSession>, SequenceFailure>
{
    if (configuredOrigin != stocks::ReadRequest::origin) {
        return std::unexpected{SequenceFailure{StartFailure{Error::OriginMismatch}}};
    }
    if (pageBudget == 0 || pageBudget > stocks::maximumCatalogPages) {
        return std::unexpected{SequenceFailure{SequenceError::PageLimit}};
    }
    auto plan = stocks::ReadRequest::catalog(pageSize, includeZeroSupply);
    if (!plan) {
        return std::unexpected{SequenceFailure{plan.error()}};
    }
    return std::unique_ptr<StocksSequenceSession>{new StocksSequenceSession{
        adapter, std::move(*plan), stocks::CatalogSequence{{}, {}, 0}, pageBudget, options}};
}

auto StocksSequenceSession::actions(
    http::Transport& adapter,
    std::string_view configuredOrigin,
    std::uint16_t pageSize,
    const std::optional<stocks::MetadataPolicy>& policy,
    std::size_t pageBudget,
    transport::Options options)
    -> std::expected<std::unique_ptr<StocksSequenceSession>, SequenceFailure>
{
    if (configuredOrigin != stocks::ReadRequest::origin) {
        return std::unexpected{SequenceFailure{StartFailure{Error::OriginMismatch}}};
    }
    if (pageBudget == 0 || pageBudget > stocks::maximumCorporateActionPages) {
        return std::unexpected{SequenceFailure{SequenceError::PageLimit}};
    }
    auto plan = stocks::ReadRequest::actions(pageSize, policy);
    if (!plan) {
        return std::unexpected{SequenceFailure{plan.error()}};
    }
    return std::unique_ptr<StocksSequenceSession>{new StocksSequenceSession{
        adapter,
        std::move(*plan),
        stocks::CorporateActionSequence{{}, {}, 0},
        pageBudget,
        options}};
}

auto StocksSequenceSession::advance(transport::Clock::time_point now) -> SequenceResult
{
    if (m_phase == SequencePhase::Complete || m_phase == SequencePhase::Failed) {
        return std::unexpected{SequenceFailure{SequenceError::InvalidState}};
    }
    if (m_phase == SequencePhase::Ready) {
        m_phase = SequencePhase::Failed;
        auto pending = std::make_shared<Pending>();
        static_assert(std::is_nothrow_move_constructible_v<StocksResult>);
        const auto accepted = submit(
            m_adapter,
            stocks::ReadRequest::origin,
            m_plan,
            m_options,
            now,
            [pending](StocksResult result) noexcept {
                pending->result.emplace(std::move(result));
            });
        if (!accepted) {
            return std::unexpected{SequenceFailure{accepted.error()}};
        }
        m_pending = std::move(pending);
        m_phase = SequencePhase::Pending;
        return std::nullopt;
    }
    if (!m_pending->result) {
        return std::nullopt;
    }
    m_phase = SequencePhase::Failed;
    auto page = std::move(*m_pending->result);
    m_pending.reset();
    if (!page) {
        return std::unexpected{SequenceFailure{std::move(page.error())}};
    }
    if (m_options.cancellation.stop_requested() || now >= m_options.deadline) {
        return std::unexpected{SequenceFailure{StocksFailure{transport::Failure{
            m_options.cancellation.stop_requested() ? transport::Error::Cancelled
                                                    : transport::Error::DeadlineExceeded,
            transport::Delivery::ReplyReceived}}}};
    }
    const auto append = [&](auto& sequence,
                            auto& destination,
                            auto& records,
                            auto& decoded,
                            auto identity) -> SequenceResult {
        if (decoded.nextPageToken && !decoded.nextPageToken->empty()) {
            if (std::ranges::find(m_cursors, *decoded.nextPageToken) != m_cursors.end()) {
                return std::unexpected{SequenceFailure{SequenceError::RepeatedCursor}};
            }
            m_cursors.push_back(*decoded.nextPageToken);
        }
        for (auto& row : records) {
            if (std::ranges::any_of(destination, [&](const auto& prior) {
                    return prior.*identity == row.*identity;
                })) {
                return std::unexpected{SequenceFailure{SequenceError::DuplicateRecord}};
            }
            destination.push_back(std::move(row));
        }
        sequence.nextPageToken = std::move(decoded.nextPageToken);
        ++sequence.pageCount;
        if (sequence.pageCount == m_budget || !sequence.nextPageToken ||
            sequence.nextPageToken->empty()) {
            m_phase = SequencePhase::Complete;
            return std::move(m_observation);
        }
        auto next = m_plan.nextPage(*sequence.nextPageToken);
        if (!next) {
            return std::unexpected{SequenceFailure{next.error()}};
        }
        m_plan = std::move(*next);
        m_phase = SequencePhase::Ready;
        return std::nullopt;
    };
    if (auto* catalog = std::get_if<stocks::Catalog>(&*page)) {
        if (auto* sequence = std::get_if<stocks::CatalogSequence>(&m_observation)) {
            return append(
                *sequence, sequence->tokens, catalog->tokens, *catalog, &stocks::Stock::contract);
        }
    } else if (auto* actions = std::get_if<stocks::CorporateActions>(&*page)) {
        if (auto* sequence = std::get_if<stocks::CorporateActionSequence>(&m_observation)) {
            return append(
                *sequence,
                sequence->actions,
                actions->actions,
                *actions,
                &stocks::CorporateAction::id);
        }
    }
    return std::unexpected{SequenceFailure{SequenceError::UnexpectedPage}};
}

auto StocksSequenceSession::phase() const noexcept -> SequencePhase
{
    return m_phase;
}

auto submit(
    transport::http::Transport& adapter,
    std::string_view configuredOrigin,
    stocks::AssetReadRequest plan,
    transport::Options options,
    transport::Clock::time_point now,
    AssetCompletion completion) -> std::expected<void, StartFailure>
{
    if (configuredOrigin != stocks::AssetReadRequest::origin) {
        return std::unexpected{StartFailure{Error::OriginMismatch}};
    }
    if (!completion) {
        return std::unexpected{StartFailure{transport::Error::InvalidCompletion}};
    }
    if (options.replyLimit > transport::maximumPayloadSize) {
        return std::unexpected{StartFailure{transport::Error::InvalidLimit}};
    }
    options.replyLimit = std::min(options.replyLimit, maximumAssetReplySize);
    constexpr std::array fields{http::FieldView{"Accept", "*/*"}};
    auto request =
        http::Request::create(http::Method::Get, plan.target(), fields, {}, options, now);
    if (!request) {
        return std::unexpected{StartFailure{request.error()}};
    }
    auto accepted = adapter.submit(
        std::move(*request),
        [plan = std::move(plan),
         completion = std::move(completion)](http::Result reply) mutable noexcept {
            if (!reply) {
                completion(std::unexpected{AssetFailure{reply.error()}});
                return;
            }
            try {
                std::array<std::string_view, http::maximumHeaderCount> locations{};
                std::size_t count{};
                for (const auto& field : reply->fields()) {
                    if (equalAscii(field.name, "location")) {
                        locations[count++] = field.value;
                    }
                }
                auto decoded = plan.correlate(reply->status(), std::span{locations}.first(count));
                if (!decoded) {
                    completion(std::unexpected{AssetFailure{
                        ServiceFailure<stocks::AssetError>{reply->status(), decoded.error()}}});
                    return;
                }
                completion(AssetResult{std::move(*decoded)});
            } catch (...) {
                completion(std::unexpected{AssetFailure{Error::DecodeUnavailable}});
            }
        });
    if (!accepted) {
        return std::unexpected{StartFailure{accepted.error()}};
    }
    return {};
}

auto submit(
    transport::http::Transport& adapter,
    std::string_view configuredOrigin,
    earn::CatalogReadRequest plan,
    transport::Options options,
    transport::Clock::time_point now,
    CatalogCompletion completion) -> std::expected<void, StartFailure>
{
    return submitRead<CatalogResult, earn::Failure>(
        adapter,
        configuredOrigin,
        plan,
        options,
        now,
        std::move(completion),
        earn::maximumCatalogSize);
}

auto submitDetailed(
    transport::http::Transport& adapter,
    std::string_view configuredOrigin,
    earn::ReadRequest plan,
    transport::Options options,
    transport::Clock::time_point now,
    DetailedEarnCompletion completion) -> std::expected<void, StartFailure>
{
    return submitRead<DetailedEarnResult, earn::Failure, true>(
        adapter,
        configuredOrigin,
        std::move(plan),
        options,
        now,
        std::move(completion),
        earn::maximumCatalogSize);
}

auto submitDetailed(
    transport::http::Transport& adapter,
    std::string_view configuredOrigin,
    earn::CatalogReadRequest plan,
    transport::Options options,
    transport::Clock::time_point now,
    DetailedCatalogCompletion completion) -> std::expected<void, StartFailure>
{
    return submitRead<DetailedCatalogResult, earn::Failure, true>(
        adapter,
        configuredOrigin,
        plan,
        options,
        now,
        std::move(completion),
        earn::maximumCatalogSize);
}

auto submit(
    transport::http::Transport& adapter,
    std::string_view configuredOrigin,
    earn::PositionReadRequest plan,
    transport::Options options,
    transport::Clock::time_point now,
    PositionCompletion completion) -> std::expected<void, StartFailure>
{
    return submitRead<PositionResult, earn::Failure>(
        adapter,
        configuredOrigin,
        std::move(plan),
        options,
        now,
        std::move(completion),
        earn::maximumCatalogSize);
}

auto submitDetailed(
    transport::http::Transport& adapter,
    std::string_view configuredOrigin,
    earn::PositionReadRequest plan,
    transport::Options options,
    transport::Clock::time_point now,
    DetailedPositionCompletion completion) -> std::expected<void, StartFailure>
{
    return submitRead<DetailedPositionResult, earn::Failure, true>(
        adapter,
        configuredOrigin,
        std::move(plan),
        options,
        now,
        std::move(completion),
        earn::maximumCatalogSize);
}

}
