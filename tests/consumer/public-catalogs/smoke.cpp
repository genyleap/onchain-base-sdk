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
            } else if constexpr (std::is_enum_v<std::remove_cvref_t<decltype(error.failure)>>) {
                std::println(
                    stderr,
                    "service status={} code={}",
                    error.status,
                    static_cast<int>(error.failure));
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

template <typename Value>
int stocksRead(std::expected<stocks::ReadRequest, stocks::Failure> plan)
{
    if (!plan) {
        return 9;
    }
    return read<bridge::StocksResult>(
        "api.coinbase.com", std::move(*plan), [](const stocks::ReadResult& reply) {
            const auto* result = std::get_if<Value>(&reply);
            if (!result) {
                return 10;
            }
            std::println("Stocks reference observation received");
            return 0;
        });
}

int earnDetail()
{
    return read<bridge::CatalogResult>(
        "api.base.org", earn::CatalogReadRequest{}, [](const earn::CatalogObservation& catalog) {
            if (catalog.vaults.empty()) {
                return 11;
            }
            const auto& vault = catalog.vaults.front().vault;
            // Same-service discovery is a correlation seed, not deployment evidence.
            const earn::VaultPolicy policy{
                vault.id,
                vault.provider,
                vault.address,
                vault.asset.address,
                vault.share.address,
                vault.asset.decimals,
                vault.share.decimals};
            const auto plan = earn::ReadRequest::vault(policy);
            if (!plan) {
                return 12;
            }
            return read<bridge::EarnResult>(
                "api.base.org", *plan, [](const earn::ReadResult& reply) {
                    if (!std::holds_alternative<earn::VaultObservation>(reply)) {
                        return 13;
                    }
                    std::println("Earn catalog/detail correlation observed");
                    return 0;
                });
        });
}

int stocksDetail(std::string_view service)
{
    const auto discovery = stocks::ReadRequest::catalog(1, true);
    if (!discovery) {
        return 14;
    }
    return read<bridge::StocksResult>(
        "api.coinbase.com", *discovery, [service](const stocks::ReadResult& reply) {
            const auto* catalog = std::get_if<stocks::Catalog>(&reply);
            if (!catalog || catalog->tokens.empty()) {
                return 15;
            }
            const auto& token = catalog->tokens.front();
            const stocks::TokenPolicy policy{
                onchain::core::UInt256::fromDecimal("8453").value(), token.contract};
            const stocks::MetadataPolicy metadata{policy, token.symbol};
            if (service == "stocks-nav") {
                return stocksRead<stocks::NavFeed>(stocks::ReadRequest::navFeed(policy));
            }
            if (service == "stocks-supply") {
                return stocksRead<stocks::TotalSupply>(stocks::ReadRequest::supply(policy));
            }
            if (service == "stocks-metadata") {
                return stocksRead<stocks::Metadata>(stocks::ReadRequest::metadata(metadata));
            }
            const auto kind =
                service == "stocks-icon" ? stocks::AssetKind::Icon : stocks::AssetKind::Prospectus;
            const auto plan = stocks::AssetReadRequest::create(kind, metadata);
            if (!plan) {
                return 16;
            }
            return read<bridge::AssetResult>(
                "api.coinbase.com", *plan, [](const stocks::AssetObservation& result) {
                    if (std::holds_alternative<stocks::AssetRedirect>(result)) {
                        std::println("Asset reference reported (not followed)");
                    } else {
                        std::println(
                            "Asset unavailable outcome={}",
                            static_cast<int>(std::get<stocks::AssetUnavailable>(result)));
                    }
                    return 0;
                });
        });
}

int stocksPage()
{
    const auto plan = stocks::ReadRequest::catalog(1, true);
    if (!plan) {
        return 17;
    }
    return read<bridge::StocksResult>(
        "api.coinbase.com", *plan, [&plan](const stocks::ReadResult& reply) {
            const auto* first = std::get_if<stocks::Catalog>(&reply);
            if (!first || first->tokens.size() != 1 || !first->nextPageToken ||
                first->nextPageToken->empty()) {
                return 18;
            }
            const auto next = plan->nextPage(*first->nextPageToken);
            if (!next) {
                return 19;
            }
            return read<bridge::StocksResult>(
                "api.coinbase.com", *next, [first](const stocks::ReadResult& result) {
                    const auto* second = std::get_if<stocks::Catalog>(&result);
                    if (!second || second->tokens.size() != 1 ||
                        second->tokens.front().contract == first->tokens.front().contract ||
                        second->nextPageToken == first->nextPageToken) {
                        return 20;
                    }
                    std::println("Stocks two distinct pages observed; no further traversal");
                    return 0;
                });
        });
}

int stocksActionDetail()
{
    const auto plan = stocks::ReadRequest::actions(1);
    if (!plan) {
        return 21;
    }
    return read<bridge::StocksResult>(
        "api.coinbase.com", *plan, [](const stocks::ReadResult& reply) {
            const auto* page = std::get_if<stocks::CorporateActions>(&reply);
            if (!page || page->actions.size() != 1) {
                std::println(stderr, "No single action available for detail correlation");
                return 22;
            }
            const auto& action = page->actions.front();
            const stocks::TokenPolicy token{
                onchain::core::UInt256::fromDecimal("8453").value(), action.contract};
            const auto detail = stocks::ReadRequest::action({{token, action.symbol}, action.id});
            if (!detail) {
                return 23;
            }
            return read<bridge::StocksResult>(
                "api.coinbase.com", *detail, [](const stocks::ReadResult& result) {
                    const auto* observation = std::get_if<stocks::CorporateActionDetails>(&result);
                    if (!observation || observation->announcements.empty()) {
                        return 24;
                    }
                    std::println(
                        "Corporate action identity and history correlated; announcements={}",
                        observation->announcements.size());
                    return 0;
                });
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
    if (service == "stocks-page") {
        return stocksPage();
    }
    if (service == "stocks-action-detail") {
        return stocksActionDetail();
    }
    if (service == "earn-detail") {
        return earnDetail();
    }
    if (service == "stocks-protocol") {
        return stocksRead<stocks::ProtocolContracts>(
            stocks::ReadRequest::protocol(onchain::core::UInt256::fromDecimal("8453").value()));
    }
    if (service == "stocks-prospectuses") {
        return stocksRead<stocks::Prospectuses>(stocks::ReadRequest::prospectuses());
    }
    if (service == "stocks-actions") {
        return stocksRead<stocks::CorporateActions>(stocks::ReadRequest::actions(1));
    }
    if (service == "stocks-nav" || service == "stocks-supply" || service == "stocks-metadata" ||
        service == "stocks-icon" || service == "stocks-prospectus") {
        return stocksDetail(service);
    }
    return 8;
}
