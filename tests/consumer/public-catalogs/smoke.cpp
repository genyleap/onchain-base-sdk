#include <chrono>
#include <cstdio>
#include <memory>
#include <optional>
#include <print>
#include <string>
#include <string_view>
#include <thread>
#include <type_traits>
#include <utility>
#include <variant>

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

using transport::Clock;

/** @brief Report error categories only; never print request or response bodies. */
template <typename Failure>
void describe(const Failure& failure)
{
    std::visit(
        [](const auto& error) {
            using T = std::remove_cvref_t<decltype(error)>;
            if constexpr (std::is_same_v<T, transport::Failure>) {
                std::println(
                    stderr,
                    "transport code={} delivery={}",
                    static_cast<int>(error.code),
                    static_cast<int>(error.delivery));
            } else if constexpr (std::is_same_v<T, bridge::Error>) {
                std::println(stderr, "local error={}", static_cast<int>(error));
            } else {
                std::visit(
                    [&](auto cause) {
                        std::println(
                            stderr,
                            "service status={} category={} code={}",
                            error.status,
                            error.failure.index(),
                            static_cast<int>(cause));
                    },
                    error.failure);
            }
        },
        failure);
}

/** @brief Exactly one credential-free public GET through the installed bound adapter. */
template <typename Result, typename Plan, typename Inspect>
int read(std::string_view hostname, Plan plan, Inspect inspect)
{
    auto client =
        transport::HttpsHttpTransport::createResolved({.hostname = std::string{hostname}});
    if (!client) {
        std::println(stderr, "factory error={}", static_cast<int>(client.error()));
        return 1;
    }

    struct Observation final {
        std::optional<Result> result;
        unsigned calls{};
    };

    auto observation = std::make_shared<Observation>();
    const auto deadline = Clock::now() + std::chrono::seconds{15};
    const auto accepted = bound::submit(
        **client,
        std::move(plan),
        {.deadline = deadline},
        Clock::now(),
        [observation](Result value) noexcept {
            ++observation->calls;
            observation->result.emplace(std::move(value));
        });
    if (!accepted) {
        std::println(stderr, "submission rejected category={}", accepted.error().index());
        return 2;
    }
    const auto drain = deadline + std::chrono::seconds{2};
    while (Clock::now() < drain && (!observation->result || !(*client)->idle())) {
        (*client)->poll();
        std::this_thread::sleep_for(std::chrono::milliseconds{1});
    }
    if (!observation->result || !(*client)->idle() || observation->calls != 1) {
        (*client)->cancel();
        std::println(stderr, "incomplete exchange");
        return 3;
    }
    if (!*observation->result) {
        describe(observation->result->error());
        return 4;
    }
    return inspect(**observation->result);
}

int earnCatalog()
{
    return read<bridge::CatalogResult>(
        "api.base.org", earn::CatalogReadRequest{}, [](const earn::CatalogObservation& catalog) {
            std::println(
                "Earn catalog: records={} continuation={}",
                catalog.vaults.size(),
                catalog.nextPageToken && !catalog.nextPageToken->empty());
            return 0;
        });
}

int stocksCatalog()
{
    const auto plan = stocks::ReadRequest::catalog(1, true);
    if (!plan) {
        return 5;
    }
    return read<bridge::StocksResult>(
        "api.coinbase.com", *plan, [](const stocks::ReadResult& result) {
            const auto* catalog = std::get_if<stocks::Catalog>(&result);
            if (!catalog) {
                return 6;
            }
            std::println(
                "Stocks catalog: records={} continuation={}",
                catalog->tokens.size(),
                catalog->nextPageToken && !catalog->nextPageToken->empty());
            return 0;
        });
}

}

int main(int argc, char** argv)
{
    if (argc != 2) {
        return 7;
    }
    const std::string_view service{argv[1]};
    if (service == "earn") {
        return earnCatalog();
    }
    if (service == "stocks") {
        return stocksCatalog();
    }
    return 8;
}
