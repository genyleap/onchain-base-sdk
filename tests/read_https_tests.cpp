#include <chrono>
#include <cstddef>
#include <expected>
#include <filesystem>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <thread>
#include <utility>
#include <variant>

#include "support/https_fixture.hpp"

import onchain.core;
import onchain.base.earn;
import onchain.base.stocks;
import onchain.base.read_http;
import onchain.base.read_https;
import onchain.transport;
import onchain.transport.https;

namespace {

namespace earn = onchain::base::earn;

namespace stocks = onchain::base::stocks;

namespace bridge = onchain::base::read_http;

namespace bound = onchain::base::read_https;

namespace transport = onchain::transport;

using onchain::test::https::Fixture;

using transport::Clock;

/** @brief A local TLS test only; the service origin label is simulated. */
template <typename Result, bool detailed = false, typename Plan>
auto exchange(
    Plan plan,
    std::string reply,
    const std::filesystem::path& certificate,
    bool wrongIdentity = false,
    std::size_t limit = transport::defaultReplyLimit,
    std::string_view accept = "application/json") -> std::optional<Result>
{
    std::optional<Result> result;
    unsigned calls{};
    Fixture server{std::move(reply), certificate};
    if (!server.good) {
        return {};
    }
    auto client = transport::HttpsHttpTransport::create(
        {.address = "127.0.0.1",
         .hostname = wrongIdentity ? "wrong.invalid" : "localhost",
         .port = server.port(),
         .caFile = server.publicCertificate.string()});
    if (!client) {
        return {};
    }
    const auto target = std::string{plan.target()};

    const auto submitBound = [&](auto completion) {
        const transport::Options opts{
            .deadline = Clock::now() + std::chrono::seconds{5}, .replyLimit = limit};
        if constexpr (detailed) {
            return bound::submitDetailed(**client, plan, opts, Clock::now(), std::move(completion));
        } else {
            return bound::submit(**client, plan, opts, Clock::now(), std::move(completion));
        }
    };
    const auto submitAbstract = [&](std::string_view origin, Plan request, auto completion) {
        const transport::Options opts{
            .deadline = Clock::now() + std::chrono::seconds{5}, .replyLimit = limit};
        if constexpr (detailed) {
            return bridge::submitDetailed(
                **client, origin, std::move(request), opts, Clock::now(), std::move(completion));
        } else {
            return bridge::submit(
                **client, origin, std::move(request), opts, Clock::now(), std::move(completion));
        }
    };
    const auto denied = submitBound([&](Result) noexcept {
        ++calls;
    });
    if (denied || denied.error() != bridge::StartFailure{bridge::Error::OriginMismatch} ||
        calls != 0 || !(*client)->idle()) {
        return {};
    }

    // Explicitly reject the actual fixture origin first. Only the second,
    // synthetic association is allowed to exercise the local adapter.
    const auto rejected = submitAbstract("https://localhost", plan, [&](Result) noexcept {
        ++calls;
    });
    if (rejected || rejected.error() != bridge::StartFailure{bridge::Error::OriginMismatch} ||
        calls != 0 || !(*client)->idle()) {
        return {};
    }
    const auto accepted = submitAbstract(Plan::origin, std::move(plan), [&](Result value) noexcept {
        ++calls;
        result.emplace(std::move(value));
    });
    if (!accepted || calls != 0) {
        return {};
    }
    const auto end = Clock::now() + std::chrono::seconds{4};
    while (Clock::now() < end && calls == 0) {
        (*client)->poll();
        server.poll();
        std::this_thread::sleep_for(std::chrono::milliseconds{1});
    }
    (*client)->poll();
    server.poll();
    if (calls != 1 || !(*client)->idle() || !result) {
        return {};
    }
    if (wrongIdentity) {
        if (server.read) {
            return {};
        }
    } else {
        if (!server.read) {
            return {};
        }
        const auto& request = server.request.get();
        if (request.method() != boost::beast::http::verb::get || request.target() != target ||
            !request.body().empty() || request[boost::beast::http::field::accept] != accept ||
            request.base().count("Authorization") != 0 ||
            request.base().count("Payment-Signature") != 0) {
            return {};
        }
    }
    return result;
}

auto response(std::string_view status, std::string_view headers, std::string_view body)
    -> std::string
{
    return "HTTP/1.1 " + std::string{status} + "\r\n" + std::string{headers} +
           "Content-Length: " + std::to_string(body.size()) + "\r\n\r\n" + std::string{body};
}

constexpr std::string_view jsonHeader{"Content-Type: application/json; charset=UTF-8\r\n"};

int valid(const std::filesystem::path& certificate)
{
    const auto vaults = exchange<bridge::EarnResult>(
        earn::ReadRequest::catalog(),
        response("200 OK", jsonHeader, R"({"vaults":[],"nextPageToken":"opaque"})"),
        certificate);
    const auto plan = stocks::ReadRequest::catalog(20, false).value().nextPage("a+b").value();
    const auto tokens = exchange<bridge::StocksResult>(
        plan,
        response("200 OK", jsonHeader, R"({"tokens":[],"next_page_token":"next"})"),
        certificate);
    if (!vaults || !*vaults || !std::holds_alternative<earn::Catalog>(**vaults) || !tokens ||
        !*tokens || !std::holds_alternative<stocks::Catalog>(**tokens)) {
        return 1;
    }
    const auto& catalog = std::get<earn::Catalog>(**vaults);
    const auto& listed = std::get<stocks::Catalog>(**tokens);
    return catalog.vaults.empty() && catalog.nextPageToken && *catalog.nextPageToken == "opaque" &&
                   listed.tokens.empty() && listed.nextPageToken && *listed.nextPageToken == "next"
               ? 0
               : 2;
}

int failures(const std::filesystem::path& certificate)
{
    const auto plan = earn::ReadRequest::catalog();
    const auto redirect = exchange<bridge::EarnResult>(
        plan, response("302 Found", "Location: /other\r\n", ""), certificate);
    const auto* service =
        redirect && !*redirect
            ? std::get_if<bridge::ServiceFailure<earn::Failure>>(&redirect->error())
            : nullptr;
    if (!service || service->status != 302 ||
        service->failure != earn::Failure{earn::Error::UnsupportedStatus}) {
        return 3;
    }
    const auto duplicate = exchange<bridge::EarnResult>(
        plan,
        response(
            "200 OK",
            "Content-Type: application/json\r\ncontent-type: application/json\r\n",
            R"({"vaults":[]})"),
        certificate);
    const auto* media =
        duplicate && !*duplicate ? std::get_if<bridge::Error>(&duplicate->error()) : nullptr;
    if (!media || *media != bridge::Error::InvalidContentType) {
        return 4;
    }
    const auto limit = exchange<bridge::EarnResult>(
        plan, response("200 OK", jsonHeader, R"({"vaults":[]})"), certificate, false, 4);
    const auto* error =
        limit && !*limit ? std::get_if<transport::Failure>(&limit->error()) : nullptr;
    return error && error->code == transport::Error::SizeLimit ? 0 : 5;
}

int trust(const std::filesystem::path& certificate)
{
    const auto result = exchange<bridge::EarnResult>(
        earn::ReadRequest::catalog(),
        response("200 OK", jsonHeader, R"({"vaults":[]})"),
        certificate,
        true);
    const auto* error =
        result && !*result ? std::get_if<transport::Failure>(&result->error()) : nullptr;
    return error && *error ==
                        transport::Failure{
                            transport::Error::TlsFailure, transport::Delivery::NotSent}
               ? 0
               : 6;
}

int binding(const std::filesystem::path& certificate)
{
    // Create only configured adapters. Cancel accepted exchanges before any poll,
    // so neither public service nor local socket is contacted.
    Fixture server{"", certificate};
    if (!server.good) {
        return 9;
    }
    auto make = [&](std::string hostname, std::uint16_t port) {
        return transport::HttpsHttpTransport::create(
            {.address = "127.0.0.1",
             .hostname = std::move(hostname),
             .port = port,
             .caFile = server.publicCertificate.string()});
    };
    auto earnClient = make("API.BASE.ORG", 443);
    auto stocksClient = make("api.coinbase.com", 443);
    auto wrongPort = make("api.base.org", 444);
    auto wrongHost = make("api.base.org.invalid", 443);
    if (!earnClient || !stocksClient || !wrongPort || !wrongHost ||
        !(*earnClient)->matchesOrigin("api.base.org", 443) ||
        (*earnClient)->matchesOrigin("api.base.org", 444) ||
        (*earnClient)->matchesOrigin("api.base.org.", 443)) {
        return 10;
    }
    auto options = [] {
        return transport::Options{.deadline = Clock::now() + std::chrono::seconds{5}};
    };
    const auto earnPlan = earn::ReadRequest::catalog();
    const auto stocksPlan = stocks::ReadRequest::catalog(1, false).value();
    unsigned calls{};
    const auto rejected = [&](auto& client) {
        const auto result = bound::submit(
            *client, earnPlan, options(), Clock::now(), [&](bridge::EarnResult) noexcept {
                ++calls;
            });
        return !result && result.error() == bridge::StartFailure{bridge::Error::OriginMismatch} &&
               client->idle();
    };
    if (!rejected(*stocksClient) || !rejected(*wrongPort) || !rejected(*wrongHost) || calls != 0) {
        return 11;
    }
    bool earnCancelled{}, stocksCancelled{};
    const auto acceptedEarn = bound::submit(
        **earnClient, earnPlan, options(), Clock::now(), [&](bridge::EarnResult result) noexcept {
            ++calls;
            const auto* error = result ? nullptr : std::get_if<transport::Failure>(&result.error());
            earnCancelled =
                error && *error == transport::Failure{
                                       transport::Error::Cancelled, transport::Delivery::NotSent};
        });
    const auto acceptedStocks = bound::submit(
        **stocksClient,
        stocksPlan,
        options(),
        Clock::now(),
        [&](bridge::StocksResult result) noexcept {
            ++calls;
            const auto* error = result ? nullptr : std::get_if<transport::Failure>(&result.error());
            stocksCancelled =
                error && *error == transport::Failure{
                                       transport::Error::Cancelled, transport::Delivery::NotSent};
        });
    if (!acceptedEarn || !acceptedStocks || calls != 0) {
        // Still cancel before polling or destruction.
        (*earnClient)->cancel();
        (*stocksClient)->cancel();
        (*earnClient)->poll();
        (*stocksClient)->poll();
        return 12;
    }
    (*earnClient)->cancel();
    (*stocksClient)->cancel();
    (*earnClient)->poll();
    (*stocksClient)->poll();
    return calls == 2 && earnCancelled && stocksCancelled && (*earnClient)->idle() &&
                   (*stocksClient)->idle() && !server.read
               ? 0
               : 13;
}

int assets(const std::filesystem::path& certificate)
{
    namespace core = onchain::core;
    const stocks::TokenPolicy token{
        core::UInt256::fromDecimal("8453").value(),
        core::Address::fromHex("0x00000000000000000000000000000000000000ab").value()};
    const auto icon =
        stocks::AssetReadRequest::create(stocks::AssetKind::Icon, {token, "FIX"}).value();
    const auto pdf =
        stocks::AssetReadRequest::create(stocks::AssetKind::Prospectus, {token, "FIX"}).value();
    const auto result = exchange<bridge::AssetResult>(
        icon,
        response("302 Found", "lOcAtIoN: https://example.invalid/fixture.png\r\n", "ignored"),
        certificate,
        false,
        transport::defaultReplyLimit,
        "*/*");
    const auto* reference =
        result && *result ? std::get_if<stocks::AssetRedirect>(&**result) : nullptr;
    if (!reference || reference->location != "https://example.invalid/fixture.png") {
        return 15;
    }
    const auto duplicate = exchange<bridge::AssetResult>(
        pdf,
        response(
            "302 Found",
            "Location: https://www.adgm.com/globalassets/market-disclosure/content/prospectus/fixture.pdf\r\n"
            "location: https://www.adgm.com/globalassets/market-disclosure/content/prospectus/fixture.pdf\r\n",
            ""),
        certificate,
        false,
        transport::defaultReplyLimit,
        "*/*");
    const auto* error =
        duplicate && !*duplicate
            ? std::get_if<bridge::ServiceFailure<stocks::AssetError>>(&duplicate->error())
            : nullptr;
    if (!error || error->status != 302 || error->failure != stocks::AssetError::InvalidLocation) {
        return 16;
    }
    const auto missing = exchange<bridge::AssetResult>(
        pdf,
        response("404 Not Found", "", ""),
        certificate,
        false,
        transport::defaultReplyLimit,
        "*/*");
    if (!missing || !*missing || !std::holds_alternative<stocks::AssetUnavailable>(**missing) ||
        std::get<stocks::AssetUnavailable>(**missing) != stocks::AssetUnavailable::NotFound) {
        return 17;
    }
    Fixture server{"", certificate};
    if (!server.good) {
        return 18;
    }
    auto client = transport::HttpsHttpTransport::create(
        {.address = "127.0.0.1",
         .hostname = "api.coinbase.com",
         .port = 443,
         .caFile = server.publicCertificate.string()});
    if (!client) {
        return 19;
    }
    unsigned calls{};
    bool cancelled{};
    const auto accepted = bound::submit(
        **client,
        pdf,
        {.deadline = Clock::now() + std::chrono::seconds{5}},
        Clock::now(),
        [&](bridge::AssetResult value) noexcept {
            ++calls;
            const auto* failure = value ? nullptr : std::get_if<transport::Failure>(&value.error());
            cancelled = failure &&
                        *failure == transport::Failure{
                                        transport::Error::Cancelled, transport::Delivery::NotSent};
        });
    const auto before = calls;
    (*client)->cancel();
    (*client)->poll();
    return accepted && before == 0 && calls == 1 && cancelled && (*client)->idle() && !server.read
               ? 0
               : 20;
}

int catalog(const std::filesystem::path& certificate)
{
    const earn::CatalogReadRequest plan{};
    const auto result = exchange<bridge::CatalogResult>(
        plan,
        response("200 OK", jsonHeader, R"({"vaults":[],"nextPageToken":"opaque"})"),
        certificate);
    if (!result || !*result || !(**result).vaults.empty() || (**result).nextPageToken != "opaque") {
        return 21;
    }
    const auto invalid = exchange<bridge::CatalogResult>(
        plan, response("200 OK", jsonHeader, R"({"vaults":null})"), certificate);
    const auto* service =
        invalid && !*invalid ? std::get_if<bridge::ServiceFailure<earn::Failure>>(&invalid->error())
                             : nullptr;
    return service && service->status == 200 &&
                   service->failure == earn::Failure{earn::Error::InvalidSchema}
               ? 0
               : 22;
}

int detailedErrors(const std::filesystem::path& certificate)
{
    constexpr std::string_view envelope{
        R"({"errorType":"fixture","errorMessage":"Unavailable","correlationId":"tls-fixture"})"};
    const auto result = exchange<bridge::DetailedEarnResult, true>(
        earn::ReadRequest::catalog(),
        response("429 Too Many Requests", jsonHeader, envelope),
        certificate);
    const auto* rejection =
        result && !*result ? std::get_if<earn::ServiceError>(&result->error()) : nullptr;
    if (!rejection || rejection->status != earn::ServiceErrorStatus::RateLimited ||
        rejection->correlationId != "tls-fixture") {
        return 23;
    }
    const auto catalog = exchange<bridge::DetailedCatalogResult, true>(
        earn::CatalogReadRequest{},
        response("503 Service Unavailable", jsonHeader, "{}"),
        certificate);
    const auto* malformed =
        catalog && !*catalog ? std::get_if<bridge::ServiceFailure<earn::Failure>>(&catalog->error())
                             : nullptr;
    if (!malformed || malformed->status != 503 ||
        malformed->failure != earn::Failure{earn::Error::InvalidSchema}) {
        return 24;
    }
    const auto success = exchange<bridge::DetailedCatalogResult, true>(
        earn::CatalogReadRequest{},
        response("200 OK", jsonHeader, R"({"vaults":[]})"),
        certificate);
    return success && *success && (**success).vaults.empty() ? 0 : 25;
}

int positions(const std::filesystem::path& certificate)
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
    const auto single =
        exchange<bridge::PositionResult>(*plan, response("200 OK", jsonHeader, body), certificate);
    const auto* position =
        single && *single ? std::get_if<earn::PositionObservation>(&**single) : nullptr;
    if (!position || !position->grossNetDifference ||
        position->grossNetDifference->toDecimal() != "1") {
        return 44;
    }
    const auto list = exchange<bridge::DetailedPositionResult, true>(
        *page, response("200 OK", jsonHeader, R"({"positions":[]})"), certificate);
    const auto* observation =
        list && *list ? std::get_if<earn::PositionsObservation>(&**list) : nullptr;
    if (!observation || observation->missingVaultIds.size() != 1 ||
        observation->missingVaultIds.front() != "11111111-2222-4333-8444-555555555555" ||
        observation->nextPageToken) {
        return 45;
    }
    const auto denied = exchange<bridge::DetailedPositionResult, true>(
        *page,
        response(
            "403 Forbidden",
            jsonHeader,
            R"({"errorType":"fixture","errorMessage":"Denied","correlationId":"tls-position"})"),
        certificate);
    const auto* error =
        denied && !*denied ? std::get_if<earn::ServiceError>(&denied->error()) : nullptr;
    return error && error->status == earn::ServiceErrorStatus::Forbidden &&
                   error->correlationId == "tls-position"
               ? 0
               : 46;
}

}

int main(int argc, char** argv)
{
    if (argc != 3) {
        return 7;
    }
    const std::string_view name{argv[1]};
    const std::filesystem::path certificate{argv[2]};
    if (name == "sequences") {
        const auto opts = transport::Options{.deadline = Clock::now() + std::chrono::seconds{5}};
        auto wrong = transport::HttpsHttpTransport::create(
            {.address = "127.0.0.1", .hostname = "localhost"});
        auto correct = transport::HttpsHttpTransport::create(
            {.address = "127.0.0.1", .hostname = "api.coinbase.com"});
        if (!wrong || !correct || bound::catalogSequence(**wrong, 1, false, 2, opts) ||
            bound::actionSequence(**wrong, 1, {}, 2, opts)) {
            return 47;
        }
        const auto catalog = bound::catalogSequence(**correct, 1, false, 2, opts);
        const auto actions = bound::actionSequence(**correct, 1, {}, 2, opts);
        return catalog && actions && (*catalog)->phase() == bridge::SequencePhase::Ready &&
                       (*actions)->phase() == bridge::SequencePhase::Ready && (*correct)->idle() &&
                       (*wrong)->idle()
                   ? 0
                   : 48;
    }
    if (name == "positions") {
        return positions(certificate);
    }
    if (name == "detailed-errors") {
        return detailedErrors(certificate);
    }
    if (name == "valid") {
        return valid(certificate);
    }
    if (name == "failures") {
        return failures(certificate);
    }
    if (name == "binding") {
        return binding(certificate);
    }
    if (name == "catalog") {
        return catalog(certificate);
    }
    if (name == "assets") {
        return assets(certificate);
    }
    if (name == "trust") {
        return trust(certificate);
    }
    return 8;
}
