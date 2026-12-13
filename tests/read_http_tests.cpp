#include <array>
#include <chrono>
#include <cstddef>
#include <expected>
#include <optional>
#include <span>
#include <stop_token>
#include <string>
#include <string_view>
#include <utility>
#include <variant>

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

}

int main(int argc, char** argv)
{
    if (argc != 2) {
        return 13;
    }
    const std::string_view scenario{argv[1]};
    if (scenario == "ownership") {
        return ownership();
    }
    if (scenario == "failures") {
        return failures();
    }
    if (scenario == "media") {
        return media();
    }
    return 14;
}
