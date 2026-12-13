#include <chrono>
#include <cstddef>
#include <expected>
#include <filesystem>
#include <optional>
#include <string>
#include <string_view>
#include <thread>
#include <utility>
#include <variant>

#include "support/https_fixture.hpp"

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
template <typename Result, typename Plan>
auto exchange(
    Plan plan,
    std::string reply,
    const std::filesystem::path& certificate,
    bool wrongIdentity = false,
    std::size_t limit = transport::defaultReplyLimit) -> std::optional<Result>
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
    const auto denied = bound::submit(
        **client,
        plan,
        {.deadline = Clock::now() + std::chrono::seconds{5}, .replyLimit = limit},
        Clock::now(),
        [&](Result) noexcept {
            ++calls;
        });
    if (denied || denied.error() != bridge::StartFailure{bridge::Error::OriginMismatch} ||
        calls != 0 || !(*client)->idle()) {
        return {};
    }

    // Explicitly reject the actual fixture origin first. Only the second,
    // synthetic association is allowed to exercise the local adapter.
    const auto rejected = bridge::submit(
        **client,
        "https://localhost",
        plan,
        {.deadline = Clock::now() + std::chrono::seconds{5}, .replyLimit = limit},
        Clock::now(),
        [&](Result) noexcept {
            ++calls;
        });
    if (rejected || rejected.error() != bridge::StartFailure{bridge::Error::OriginMismatch} ||
        calls != 0 || !(*client)->idle()) {
        return {};
    }
    const auto accepted = bridge::submit(
        **client,
        Plan::origin,
        std::move(plan),
        {.deadline = Clock::now() + std::chrono::seconds{5}, .replyLimit = limit},
        Clock::now(),
        [&](Result value) noexcept {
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
            !request.body().empty() ||
            request[boost::beast::http::field::accept] != "application/json" ||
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

}

int main(int argc, char** argv)
{
    if (argc != 3) {
        return 7;
    }
    const std::string_view name{argv[1]};
    const std::filesystem::path certificate{argv[2]};
    if (name == "valid") {
        return valid(certificate);
    }
    if (name == "failures") {
        return failures(certificate);
    }
    if (name == "binding") {
        return binding(certificate);
    }
    if (name == "trust") {
        return trust(certificate);
    }
    return 8;
}
