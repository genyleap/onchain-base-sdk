#include <array>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <optional>
#include <span>
#include <stop_token>
#include <string>
#include <string_view>
#include <utility>
#include <variant>

import onchain.core;
import onchain.base.earn;
import onchain.base.stocks;
import onchain.base.read_http;
import onchain.transport;
import onchain.transport.http;

namespace {

namespace earn = onchain::base::earn;

namespace stocks = onchain::base::stocks;

namespace bridge = onchain::base::read_http;

namespace transport = onchain::transport;

namespace http = transport::http;

constexpr auto now = transport::Clock::time_point{} + std::chrono::seconds{1};

constexpr std::array jsonHeaders{
    http::FieldView{"Content-Type", "Application/JSON; charset=Utf-8"}};

/** @brief Local scripted adapter; no actual networking. */
class Adapter final : public http::Transport {
public:
    std::optional<http::Request> pending;
    http::Completion callback;
    unsigned submissions{};
    bool reject{};
    bool inlineReply{};

    auto submit(http::Request request, http::Completion completion)
        -> std::expected<void, transport::Error> override
    {
        ++submissions;
        if (reject) {
            return std::unexpected{transport::Error::Unavailable};
        }
        if (inlineReply) {
            completion(http::acceptReply(request, 200, jsonHeaders, R"({"tokens":[]})", now));
            return {};
        }
        pending.emplace(std::move(request));
        callback = std::move(completion);
        return {};
    }

    void finish(http::Result reply)
    {
        auto completion = std::move(callback);
        pending.reset();
        completion(std::move(reply));
    }
};

auto options() -> transport::Options
{
    return {now + std::chrono::seconds{30}, {}, transport::defaultReplyLimit};
}

int sequences()
{
    using Session = bridge::StocksSequenceSession;
    using Phase = bridge::SequencePhase;
    using Error = bridge::SequenceError;
    constexpr auto origin = stocks::ReadRequest::origin;
    constexpr std::string_view first{
        R"({"tokens":[{"contract_address":"0x00000000000000000000000000000000000000ab","symbol":"FIX","name":"Fixture Token"}],"next_page_token":"opaque+cursor"})"};
    constexpr std::string_view second{
        R"({"tokens":[{"contract_address":"0x00000000000000000000000000000000000000ac","symbol":"ALT","name":"Other Token"}]})"};
    constexpr std::string_view repeated{R"({"tokens":[],"next_page_token":"opaque+cursor"})"};
    constexpr std::string_view emptyCursor{R"({"tokens":[],"next_page_token":""})"};
    const auto pending = [](const bridge::SequenceResult& result) {
        return result && !*result;
    };
    const auto fails = [](const bridge::SequenceResult& result, Error expected) {
        const auto* error = result ? nullptr : std::get_if<Error>(&result.error());
        return error && *error == expected;
    };
    for (int mode{}; mode < 8; ++mode) {
        Adapter adapter;
        std::stop_source stop;
        auto opts = options();
        opts.cancellation = stop.get_token();
        auto session = Session::catalog(adapter, origin, 10, true, mode == 1 ? 1 : 2, opts);
        if (!session || adapter.submissions != 0 || (*session)->phase() != Phase::Ready ||
            !pending((*session)->advance(now)) || !pending((*session)->advance(now)) ||
            !adapter.pending ||
            adapter.pending->target() !=
                "/v1/tokenized-stocks?page_size=10&include_zero_supply=true" ||
            adapter.pending->options().deadline != opts.deadline ||
            adapter.pending->options().replyLimit != stocks::maximumCatalogSize) {
            return 51;
        }
        adapter.finish(http::acceptReply(*adapter.pending, 200, jsonHeaders, first, now));
        auto result = (*session)->advance(now);
        if (mode != 1) {
            if (!pending(result) || (*session)->phase() != Phase::Ready ||
                adapter.submissions != 1 || !pending((*session)->advance(now)) ||
                !adapter.pending ||
                adapter.pending->target() !=
                    "/v1/tokenized-stocks?page_size=10&include_zero_supply=true&page_token=opaque%2Bcursor" ||
                adapter.pending->options().deadline != opts.deadline) {
                return 52;
            }
            const auto body = mode == 2   ? first
                              : mode == 3 ? repeated
                              : mode == 4 ? emptyCursor
                                          : second;
            auto duplicate = std::string{first};
            duplicate.replace(duplicate.find("opaque+cursor"), 13, "different");
            adapter.finish(http::acceptReply(
                *adapter.pending,
                mode == 5 ? 503 : 200,
                jsonHeaders,
                mode == 2 ? std::string_view{duplicate} : body,
                now));
            if (mode == 6) {
                stop.request_stop();
            }
            result = (*session)->advance(mode == 7 ? opts.deadline : now);
        }
        if (mode == 0 || mode == 1 || mode == 4) {
            const auto* sequence =
                result && *result ? std::get_if<stocks::CatalogSequence>(&**result) : nullptr;
            if (!sequence || sequence->pageCount != (mode == 1 ? 1u : 2u) ||
                sequence->tokens.size() != (mode == 0 ? 2u : 1u) ||
                sequence->nextPageToken != (mode == 1 ? std::optional<std::string>{"opaque+cursor"}
                                            : mode == 4 ? std::optional<std::string>{""}
                                                        : std::nullopt) ||
                (*session)->phase() != Phase::Complete) {
                return 53;
            }
        } else {
            if (result || (*session)->phase() != Phase::Failed ||
                (mode == 2 && !fails(result, Error::DuplicateRecord)) ||
                (mode == 3 && !fails(result, Error::RepeatedCursor))) {
                return 54;
            }
            if (mode >= 5) {
                const auto* error = std::get_if<bridge::StocksFailure>(&result.error());
                if (!error) {
                    return 55;
                }
                if (mode == 5) {
                    const auto* service =
                        std::get_if<bridge::ServiceFailure<stocks::Failure>>(error);
                    if (!service || service->status != 503) {
                        return 56;
                    }
                } else {
                    const auto* failure = std::get_if<transport::Failure>(error);
                    if (!failure ||
                        failure->code != (mode == 6 ? transport::Error::Cancelled
                                                    : transport::Error::DeadlineExceeded)) {
                        return 57;
                    }
                }
            }
        }
        if (!fails((*session)->advance(now), Error::InvalidState) ||
            adapter.submissions != (mode == 1 ? 1u : 2u) || adapter.pending) {
            return 58;
        }
    }
    constexpr std::string_view action{
        R"({"corporate_actions":[{"id":"11111111-2222-4333-8444-555555555555","uri":"https://api.coinbase.com/v1/tokenized-stocks/corporate-actions/11111111-2222-4333-8444-555555555555","contract_address":"0x00000000000000000000000000000000000000ab","symbol":"FIX","description":"Fixture split","status":"CORPORATE_ACTION_STATUS_ANNOUNCED","announced_at":"2024-02-29T12:00:00Z"}],"next_page_token":"next"})"};
    for (bool duplicate : {false, true}) {
        Adapter adapter;
        std::string ticker{"fix"};
        const stocks::MetadataPolicy policy{
            {onchain::core::UInt256::fromDecimal("8453").value(),
             onchain::core::Address::fromHex("0x00000000000000000000000000000000000000ab").value()},
            ticker};
        auto session = Session::actions(adapter, origin, 1, policy, 2, options());
        ticker.clear();
        if (!session || !pending((*session)->advance(now)) || !adapter.pending ||
            adapter.pending->target() !=
                "/v1/tokenized-stocks/corporate-actions?page_size=1&ticker=fix") {
            return 59;
        }
        adapter.finish(http::acceptReply(*adapter.pending, 200, jsonHeaders, action, now));
        if (!pending((*session)->advance(now)) || !pending((*session)->advance(now)) ||
            !adapter.pending ||
            adapter.pending->target() !=
                "/v1/tokenized-stocks/corporate-actions?page_size=1&ticker=fix&page_token=next") {
            return 60;
        }
        std::string next{action};
        next.replace(next.find(R"("next")"), 6, R"("")");
        if (!duplicate) {
            for (auto offset = next.find("11111111"); offset != std::string::npos;
                 offset = next.find("11111111", offset + 8)) {
                next.replace(offset, 8, "22222222");
            }
        }
        adapter.finish(http::acceptReply(*adapter.pending, 200, jsonHeaders, next, now));
        const auto result = (*session)->advance(now);
        const auto* sequence =
            result && *result ? std::get_if<stocks::CorporateActionSequence>(&**result) : nullptr;
        if (duplicate ? !fails(result, Error::DuplicateRecord)
                      : (!sequence || sequence->actions.size() != 2 || sequence->pageCount != 2 ||
                         sequence->nextPageToken != "")) {
            return 61;
        }
    }
    Adapter adapter;
    if (Session::catalog(adapter, origin, 1, false, 0, options()) ||
        Session::catalog(adapter, origin, 1, false, 9, options()) ||
        Session::catalog(adapter, "https://other.invalid", 1, false, 1, options()) ||
        Session::catalog(adapter, origin, 0, false, 1, options()) || adapter.submissions != 0) {
        return 62;
    }
    auto abandoned = Session::catalog(adapter, origin, 1, false, 1, options());
    if (!abandoned || !pending((*abandoned)->advance(now)) || !adapter.pending) {
        return 63;
    }
    abandoned->reset();
    adapter.finish(http::acceptReply(*adapter.pending, 200, jsonHeaders, first, now));
    adapter.inlineReply = true;
    auto immediate = Session::catalog(adapter, origin, 1, false, 1, options());
    if (!immediate || !pending((*immediate)->advance(now))) {
        return 64;
    }
    const auto result = (*immediate)->advance(now);
    return result && *result && (*immediate)->phase() == Phase::Complete &&
                   adapter.submissions == 2 && !adapter.pending
               ? 0
               : 65;
}

int ownership()
{
    Adapter adapter;
    unsigned count{};
    bool valid{};
    auto cursor = std::string{"opaque+cursor"};
    const auto initial = stocks::ReadRequest::catalog(10, true).value();
    auto plan = initial.nextPage(cursor).value();
    const auto accepted = bridge::submit(
        adapter,
        stocks::ReadRequest::origin,
        std::move(plan),
        options(),
        now,
        [&](bridge::StocksResult result) noexcept {
            ++count;
            valid = result && std::holds_alternative<stocks::Catalog>(*result);
        });
    cursor.clear();
    if (!accepted || count != 0 || !adapter.pending ||
        adapter.pending->method() != http::Method::Get ||
        adapter.pending->target() !=
            "/v1/tokenized-stocks?page_size=10&include_zero_supply=true&page_token=opaque%2Bcursor" ||
        !adapter.pending->body().empty() || adapter.pending->fields().size() != 1 ||
        adapter.pending->fields().front().name != "Accept" ||
        adapter.pending->fields().front().value != "application/json" ||
        adapter.pending->options().replyLimit != stocks::maximumCatalogSize) {
        return 1;
    }
    adapter.finish(http::acceptReply(*adapter.pending, 200, jsonHeaders, R"({"tokens":[]})", now));
    if (!valid || count != 1 || adapter.pending || adapter.callback) {
        return 2;
    }
    const auto earnAccepted = bridge::submit(
        adapter,
        earn::ReadRequest::origin,
        earn::ReadRequest::catalog(),
        options(),
        now,
        [&](bridge::EarnResult result) noexcept {
            ++count;
            valid = result && std::holds_alternative<earn::Catalog>(*result);
        });
    if (!earnAccepted || !adapter.pending ||
        adapter.pending->target() != "/earn/v1/lend/vaults?network=base") {
        return 3;
    }
    adapter.finish(http::acceptReply(*adapter.pending, 200, jsonHeaders, R"({"vaults":[]})", now));
    if (!valid || count != 2) {
        return 4;
    }
    adapter.inlineReply = true;
    const auto inlineAccepted = bridge::submit(
        adapter,
        stocks::ReadRequest::origin,
        initial,
        options(),
        now,
        [&](bridge::StocksResult result) noexcept {
            ++count;
            valid = result.has_value();
        });
    return inlineAccepted && valid && count == 3 ? 0 : 5;
}

int failures()
{
    Adapter adapter;
    unsigned count{};
    const auto plan = earn::ReadRequest::catalog();
    const auto callback = [&](bridge::EarnResult) noexcept {
        ++count;
    };
    const auto wrong =
        bridge::submit(adapter, stocks::ReadRequest::origin, plan, options(), now, callback);
    const auto empty = bridge::submit(adapter, earn::ReadRequest::origin, plan, options(), now, {});
    auto expired = options();
    expired.deadline = now;
    const auto late =
        bridge::submit(adapter, earn::ReadRequest::origin, plan, expired, now, callback);
    auto stopped = options();
    std::stop_source source;
    source.request_stop();
    stopped.cancellation = source.get_token();
    const auto cancel =
        bridge::submit(adapter, earn::ReadRequest::origin, plan, stopped, now, callback);
    auto invalid = options();
    invalid.replyLimit = 0;
    const auto limit =
        bridge::submit(adapter, earn::ReadRequest::origin, plan, invalid, now, callback);
    if (wrong || wrong.error() != bridge::StartFailure{bridge::Error::OriginMismatch} || empty ||
        empty.error() != bridge::StartFailure{transport::Error::InvalidCompletion} || late ||
        late.error() != bridge::StartFailure{transport::Error::DeadlineExceeded} || cancel ||
        cancel.error() != bridge::StartFailure{transport::Error::Cancelled} || limit ||
        limit.error() != bridge::StartFailure{transport::Error::InvalidLimit} ||
        adapter.submissions != 0 || count != 0) {
        return 6;
    }
    adapter.reject = true;
    const auto unavailable =
        bridge::submit(adapter, earn::ReadRequest::origin, plan, options(), now, callback);
    if (unavailable || unavailable.error() != bridge::StartFailure{transport::Error::Unavailable} ||
        count != 0) {
        return 7;
    }
    adapter.reject = false;
    bool valid{};
    const auto transportAccepted = bridge::submit(
        adapter,
        earn::ReadRequest::origin,
        plan,
        options(),
        now,
        [&](bridge::EarnResult result) noexcept {
            ++count;
            const auto* failure =
                result ? nullptr : std::get_if<transport::Failure>(&result.error());
            valid = failure && failure->code == transport::Error::TlsFailure &&
                    failure->delivery == transport::Delivery::NotSent;
        });
    if (!transportAccepted) {
        return 8;
    }
    adapter.finish(std::unexpected{
        transport::Failure{transport::Error::TlsFailure, transport::Delivery::NotSent}});
    if (!valid || count != 1) {
        return 9;
    }
    const auto serviceAccepted = bridge::submit(
        adapter,
        earn::ReadRequest::origin,
        plan,
        options(),
        now,
        [&](bridge::EarnResult result) noexcept {
            ++count;
            const auto* failure =
                result ? nullptr
                       : std::get_if<bridge::ServiceFailure<earn::Failure>>(&result.error());
            valid = failure && failure->status == 503 &&
                    failure->failure == earn::Failure{earn::Error::UnsupportedStatus};
        });
    if (!serviceAccepted) {
        return 10;
    }
    adapter.finish(http::acceptReply(*adapter.pending, 503, {}, "", now));
    return valid && count == 2 ? 0 : 11;
}

int media()
{
    Adapter adapter;
    const auto plan = stocks::ReadRequest::catalog(1, false).value();
    const auto check = [&](std::span<const http::FieldView> fields, bool expected) {
        bool called{}, valid{};
        const auto accepted = bridge::submit(
            adapter,
            stocks::ReadRequest::origin,
            plan,
            options(),
            now,
            [&](bridge::StocksResult result) noexcept {
                called = true;
                valid = expected
                            ? result.has_value()
                            : !result && std::holds_alternative<bridge::Error>(result.error()) &&
                                  std::get<bridge::Error>(result.error()) ==
                                      bridge::Error::InvalidContentType;
            });
        if (!accepted) {
            return false;
        }
        adapter.finish(http::acceptReply(*adapter.pending, 200, fields, R"({"tokens":[]})", now));
        return called && valid;
    };
    constexpr std::array quoted{
        http::FieldView{"CONTENT-TYPE", " application/json ; charset = \"UTF-8\" "}};
    constexpr std::array html{http::FieldView{"Content-Type", "text/html"}};
    constexpr std::array duplicate{jsonHeaders.front(), jsonHeaders.front()};
    constexpr std::array invalid{
        http::FieldView{"Content-Type", "application/json; charset=latin1"}};
    constexpr std::array extra{
        http::FieldView{"Content-Type", "application/json; charset=utf-8; q=1"}};
    return check(jsonHeaders, true) && check(quoted, true) && check({}, false) &&
                   check(html, false) && check(duplicate, false) && check(invalid, false) &&
                   check(extra, false)
               ? 0
               : 12;
}

int assets()
{
    namespace core = onchain::core;
    const stocks::TokenPolicy token{
        core::UInt256::fromDecimal("8453").value(),
        core::Address::fromHex("0x00000000000000000000000000000000000000ab").value()};
    auto ticker = std::string{"FIX"};
    const auto icon =
        stocks::AssetReadRequest::create(stocks::AssetKind::Icon, {token, ticker}).value();
    const auto pdf =
        stocks::AssetReadRequest::create(stocks::AssetKind::Prospectus, {token, ticker}).value();
    ticker.clear();
    Adapter adapter;
    unsigned calls{};
    std::optional<bridge::AssetResult> result;
    const auto receive = [&](bridge::AssetResult value) noexcept {
        ++calls;
        result.emplace(std::move(value));
    };
    const auto wrong =
        bridge::submit(adapter, earn::ReadRequest::origin, icon, options(), now, receive);
    const auto empty = bridge::submit(adapter, icon.origin, icon, options(), now, {});
    if (wrong || wrong.error() != bridge::StartFailure{bridge::Error::OriginMismatch} || empty ||
        empty.error() != bridge::StartFailure{transport::Error::InvalidCompletion} ||
        adapter.submissions != 0 || calls != 0) {
        return 15;
    }
    const auto started = bridge::submit(adapter, icon.origin, icon, options(), now, receive);
    if (!started || !adapter.pending || calls != 0 ||
        adapter.pending->method() != http::Method::Get ||
        adapter.pending->target() != "/v1/tokenized-stocks/images/FIX" ||
        !adapter.pending->body().empty() || adapter.pending->fields().size() != 1 ||
        adapter.pending->fields().front().name != "Accept" ||
        adapter.pending->fields().front().value != "*/*" ||
        adapter.pending->options().replyLimit != bridge::maximumAssetReplySize) {
        return 16;
    }
    {
        std::string url{"https://example.invalid/fixture.png"};
        const std::array headers{
            http::FieldView{"lOcAtIoN", url}, http::FieldView{"Content-Type", "text/html"}};
        adapter.finish(http::acceptReply(*adapter.pending, 302, headers, "ignored", now));
    }
    const auto* reference =
        result && *result ? std::get_if<stocks::AssetRedirect>(&**result) : nullptr;
    if (calls != 1 || adapter.submissions != 1 || adapter.pending || !reference ||
        reference->ticker != "FIX" ||
        reference->location != "https://example.invalid/fixture.png") {
        return 17;
    }
    const auto check = [&](const stocks::AssetReadRequest& plan,
                           std::uint16_t status,
                           std::span<const http::FieldView> headers,
                           std::optional<stocks::AssetError> expected) {
        const auto prior = calls;
        if (!bridge::submit(adapter, plan.origin, plan, options(), now, receive)) {
            return false;
        }
        adapter.finish(http::acceptReply(*adapter.pending, status, headers, "", now));
        if (calls != prior + 1 || !result) {
            return false;
        }
        if (!expected) {
            return result->has_value();
        }
        const auto* error =
            *result ? nullptr
                    : std::get_if<bridge::ServiceFailure<stocks::AssetError>>(&result->error());
        return error && error->status == status && error->failure == *expected;
    };
    constexpr std::array location{http::FieldView{
        "Location",
        "https://www.adgm.com/globalassets/market-disclosure/content/prospectus/fixture.pdf"}};
    constexpr std::array duplicate{
        location.front(), http::FieldView{"location", location.front().value}};
    if (!check(pdf, 302, location, {}) ||
        !check(pdf, 302, duplicate, stocks::AssetError::InvalidLocation) ||
        !check(pdf, 302, {}, stocks::AssetError::InvalidLocation) ||
        !check(pdf, 404, location, stocks::AssetError::UnexpectedLocation) ||
        !check(pdf, 200, {}, stocks::AssetError::UnsupportedStatus) || !check(icon, 503, {}, {}) ||
        !std::holds_alternative<stocks::AssetUnavailable>(**result)) {
        return 18;
    }
    auto limited = options();
    limited.replyLimit = 4;
    if (!bridge::submit(adapter, pdf.origin, pdf, limited, now, receive) ||
        adapter.pending->options().replyLimit != 4) {
        return 19;
    }
    adapter.finish(http::acceptReply(*adapter.pending, 302, location, "12345", now));
    const auto* failure =
        result && !*result ? std::get_if<transport::Failure>(&result->error()) : nullptr;
    return failure && failure->code == transport::Error::SizeLimit &&
                   calls == adapter.submissions && !adapter.pending
               ? 0
               : 20;
}

int catalog()
{
    const earn::CatalogReadRequest plan{};
    Adapter adapter;
    unsigned calls{};
    std::optional<bridge::CatalogResult> result;
    const auto receive = [&](bridge::CatalogResult value) noexcept {
        ++calls;
        result.emplace(std::move(value));
    };
    const auto wrong =
        bridge::submit(adapter, stocks::ReadRequest::origin, plan, options(), now, receive);
    if (wrong || wrong.error() != bridge::StartFailure{bridge::Error::OriginMismatch} ||
        calls != 0 || adapter.submissions != 0) {
        return 21;
    }
    if (!bridge::submit(adapter, plan.origin, plan, options(), now, receive) || !adapter.pending ||
        adapter.pending->target() != "/earn/v1/lend/vaults?network=base" ||
        adapter.pending->method() != http::Method::Get || !adapter.pending->body().empty() ||
        adapter.pending->options().replyLimit != earn::maximumCatalogSize || calls != 0) {
        return 22;
    }
    constexpr std::string_view body{
        R"({"vaults":[{"vaultId":"11111111-2222-4333-8444-555555555555","network":"base","name":"Fixture","provider":"upshift","withdrawalMode":"queued","vaultAddress":"0x0000000000000000000000000000000000000022","asset":{"address":"0x0000000000000000000000000000000000000011","symbol":"ASSET","decimals":6},"share":{"address":"0x0000000000000000000000000000000000000022","symbol":"SHARE","decimals":18},"metrics":{"tvlUsd":"9007199254740993.123456"},"incentives":{"available":false,"stale":true,"campaigns":[]}}],"nextPageToken":"opaque"})"};
    adapter.finish(http::acceptReply(*adapter.pending, 200, jsonHeaders, body, now));
    if (!result || !*result || calls != 1 || (*result)->vaults.size() != 1 ||
        (*result)->nextPageToken != "opaque") {
        return 23;
    }
    const auto& entry = (*result)->vaults.front();
    if (!entry.metrics || entry.metrics->tvlUsd != "9007199254740993.123456" || !entry.incentives ||
        entry.incentives->available || !entry.incentives->stale) {
        return 24;
    }
    if (!bridge::submit(adapter, plan.origin, plan, options(), now, receive)) {
        return 25;
    }
    adapter.finish(http::acceptReply(*adapter.pending, 503, {}, "", now));
    const auto* service = result && !*result
                              ? std::get_if<bridge::ServiceFailure<earn::Failure>>(&result->error())
                              : nullptr;
    if (!service || service->status != 503 ||
        service->failure != earn::Failure{earn::Error::UnsupportedStatus}) {
        return 26;
    }
    if (!bridge::submit(adapter, plan.origin, plan, options(), now, receive)) {
        return 27;
    }
    adapter.finish(http::acceptReply(*adapter.pending, 200, {}, body, now));
    const auto* error = result && !*result ? std::get_if<bridge::Error>(&result->error()) : nullptr;
    return calls == 3 && error && *error == bridge::Error::InvalidContentType ? 0 : 28;
}

int detailedErrors()
{
    Adapter adapter;
    const auto plan = earn::ReadRequest::catalog();
    std::optional<bridge::DetailedEarnResult> result;
    unsigned calls{};
    const auto receive = [&](bridge::DetailedEarnResult value) noexcept {
        ++calls;
        result.emplace(std::move(value));
    };
    const auto wrong =
        bridge::submitDetailed(adapter, stocks::ReadRequest::origin, plan, options(), now, receive);
    if (wrong || wrong.error() != bridge::StartFailure{bridge::Error::OriginMismatch} ||
        adapter.submissions != 0 || calls != 0) {
        return 29;
    }
    const auto exchange =
        [&](std::uint16_t status, std::span<const http::FieldView> fields, std::string_view body) {
            const auto prior = calls;
            result.reset();
            if (!bridge::submitDetailed(adapter, plan.origin, plan, options(), now, receive) ||
                !adapter.pending || calls != prior) {
                return false;
            }
            adapter.finish(http::acceptReply(*adapter.pending, status, fields, body, now));
            return result.has_value() && calls == prior + 1 && !adapter.pending;
        };
    constexpr std::string_view envelope{
        R"({"errorType":"fixture","errorMessage":"Unavailable \u00e9","correlationId":"local-1"})"};
    if (!exchange(429, jsonHeaders, envelope) || *result) {
        return 30;
    }
    const auto* rejection = std::get_if<earn::ServiceError>(&result->error());
    if (!rejection || rejection->status != earn::ServiceErrorStatus::RateLimited ||
        rejection->type != "fixture" || rejection->message != "Unavailable \xc3\xa9" ||
        rejection->correlationId != "local-1") {
        return 31;
    }
    if (!exchange(503, jsonHeaders, "{}") || *result) {
        return 32;
    }
    const auto* malformed = std::get_if<bridge::ServiceFailure<earn::Failure>>(&result->error());
    if (!malformed || malformed->status != 503 ||
        malformed->failure != earn::Failure{earn::Error::InvalidSchema}) {
        return 33;
    }
    constexpr std::array duplicateHeaders{jsonHeaders.front(), jsonHeaders.front()};
    if (!exchange(503, duplicateHeaders, envelope) || *result) {
        return 34;
    }
    const auto* media = std::get_if<bridge::ServiceFailure<bridge::Error>>(&result->error());
    if (!media || media->status != 503 || media->failure != bridge::Error::InvalidContentType) {
        return 35;
    }
    if (!exchange(302, jsonHeaders, envelope) || *result) {
        return 36;
    }
    const auto* unsupported = std::get_if<bridge::ServiceFailure<earn::Failure>>(&result->error());
    if (!unsupported || unsupported->status != 302 ||
        unsupported->failure != earn::Failure{earn::Error::UnsupportedStatus}) {
        return 37;
    }
    if (!exchange(200, jsonHeaders, R"({"vaults":[]})") || !*result ||
        !std::holds_alternative<earn::Catalog>(**result)) {
        return 38;
    }
    if (!bridge::submitDetailed(adapter, plan.origin, plan, options(), now, receive)) {
        return 39;
    }
    adapter.finish(std::unexpected{
        transport::Failure{transport::Error::TlsFailure, transport::Delivery::NotSent}});
    if (!result || *result || !std::holds_alternative<transport::Failure>(result->error())) {
        return 40;
    }
    std::optional<bridge::DetailedCatalogResult> catalogResult;
    const earn::CatalogReadRequest catalogPlan{};
    if (!bridge::submitDetailed(
            adapter,
            catalogPlan.origin,
            catalogPlan,
            options(),
            now,
            [&](bridge::DetailedCatalogResult value) noexcept {
                ++calls;
                catalogResult.emplace(std::move(value));
            })) {
        return 41;
    }
    adapter.finish(http::acceptReply(*adapter.pending, 403, jsonHeaders, envelope, now));
    const auto* catalogError = catalogResult && !*catalogResult
                                   ? std::get_if<earn::ServiceError>(&catalogResult->error())
                                   : nullptr;
    return catalogError && catalogError->status == earn::ServiceErrorStatus::Forbidden &&
                   calls == 7 && adapter.submissions == calls
               ? 0
               : 42;
}

int positions()
{
    namespace core = onchain::core;
    const auto address = [](std::string_view hex) {
        return core::Address::fromHex(hex).value();
    };
    const auto wallet = address("0x0000000000000000000000000000000000000033");
    std::string id{"11111111-2222-4333-8444-555555555555"};
    const auto share = address("0x0000000000000000000000000000000000000022");
    const earn::VaultPolicy policy{
        id,
        earn::Provider::Upshift,
        share,
        address("0x0000000000000000000000000000000000000011"),
        share,
        6,
        18};
    const auto plan = earn::PositionReadRequest::position(wallet, policy);
    const auto page = earn::PositionReadRequest::positions(wallet, std::span{&policy, 1});
    id.clear();
    if (!plan || !page) {
        return 43;
    }
    constexpr std::string_view body{
        R"({"vaultId":"11111111-2222-4333-8444-555555555555","address":"0x0000000000000000000000000000000000000033","network":"base","asset":{"address":"0x0000000000000000000000000000000000000011","symbol":"ASSET","decimals":6},"share":{"address":"0x0000000000000000000000000000000000000022","symbol":"SHARE","decimals":18},"shares":"5","assets":"12","assetsAfterFee":"11"})"};
    Adapter adapter;
    unsigned calls{};
    std::optional<bridge::PositionResult> result;
    const auto receive = [&](bridge::PositionResult value) noexcept {
        ++calls;
        result.emplace(std::move(value));
    };
    if (bridge::submit(adapter, stocks::ReadRequest::origin, *plan, options(), now, receive) ||
        adapter.submissions != 0 || calls != 0) {
        return 44;
    }
    if (!bridge::submit(adapter, plan->origin, *plan, options(), now, receive) ||
        !adapter.pending ||
        adapter.pending->target() !=
            "/earn/v1/lend/vaults/11111111-2222-4333-8444-555555555555/positions/0x0000000000000000000000000000000000000033" ||
        !adapter.pending->body().empty() || calls != 0) {
        return 45;
    }
    adapter.finish(http::acceptReply(*adapter.pending, 200, jsonHeaders, body, now));
    const auto* single =
        result && *result ? std::get_if<earn::PositionObservation>(&**result) : nullptr;
    if (!single || !single->grossNetDifference || single->grossNetDifference->toDecimal() != "1" ||
        calls != 1) {
        return 46;
    }
    std::optional<bridge::DetailedPositionResult> detailed;
    const auto receiveDetailed = [&](bridge::DetailedPositionResult value) noexcept {
        ++calls;
        detailed.emplace(std::move(value));
    };
    if (!bridge::submitDetailed(adapter, page->origin, *page, options(), now, receiveDetailed) ||
        !adapter.pending ||
        adapter.pending->target() !=
            "/earn/v1/lend/positions?address=0x0000000000000000000000000000000000000033") {
        return 47;
    }
    adapter.finish(http::acceptReply(
        *adapter.pending, 200, jsonHeaders, R"({"positions":[],"nextPageToken":"next"})", now));
    const auto* list =
        detailed && *detailed ? std::get_if<earn::PositionsObservation>(&**detailed) : nullptr;
    if (!list || !list->positions.empty() || list->missingVaultIds.size() != 1 ||
        list->missingVaultIds.front() != "11111111-2222-4333-8444-555555555555" ||
        list->nextPageToken != "next" || calls != 2) {
        return 48;
    }
    if (!bridge::submitDetailed(adapter, page->origin, *page, options(), now, receiveDetailed)) {
        return 49;
    }
    adapter.finish(http::acceptReply(
        *adapter.pending,
        403,
        jsonHeaders,
        R"({"errorType":"fixture","errorMessage":"Denied","correlationId":"position-test"})",
        now));
    const auto* error =
        detailed && !*detailed ? std::get_if<earn::ServiceError>(&detailed->error()) : nullptr;
    return error && error->status == earn::ServiceErrorStatus::Forbidden &&
                   error->correlationId == "position-test" && calls == 3 &&
                   adapter.submissions == 3 && !adapter.pending
               ? 0
               : 50;
}

}

int main(int argc, char** argv)
{
    if (argc != 2) {
        return 13;
    }
    const std::string_view scenario{argv[1]};
    if (scenario == "sequences") {
        return sequences();
    }
    if (scenario == "positions") {
        return positions();
    }
    if (scenario == "detailed-errors") {
        return detailedErrors();
    }
    if (scenario == "ownership") {
        return ownership();
    }
    if (scenario == "failures") {
        return failures();
    }
    if (scenario == "catalog") {
        return catalog();
    }
    if (scenario == "assets") {
        return assets();
    }
    if (scenario == "media") {
        return media();
    }
    return 14;
}
