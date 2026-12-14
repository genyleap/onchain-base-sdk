#include <algorithm>
#include <array>
#include <chrono>
#include <cstdio>
#include <expected>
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
import onchain.transport.http;
import onchain.transport.https;

namespace {

namespace earn = onchain::base::earn;

namespace stocks = onchain::base::stocks;

namespace bridge = onchain::base::read_http;

namespace bound = onchain::base::read_https;

namespace transport = onchain::transport;

namespace http = transport::http;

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

/** @brief Fixed public examples from the official Base Earn GET documentation.
 * @note No caller-supplied wallet, secret, balance logging or transaction path.
 */
int earnPositionRead(std::string_view service)
{
    namespace core = onchain::core;
    const auto wallet =
        core::Address::fromHex("0x742d35Cc6634C0532925a3b844Bc454e4438f44e").value();
    const auto morphoShare =
        core::Address::fromHex("0x0c7bca9e3dd98396ffff130e5e03097e3701e815").value();
    const std::array vaults{
        earn::VaultPolicy{
            "01a23de5-1ff9-7bbd-af0d-f534e0ea628b",
            earn::Provider::Morpho,
            morphoShare,
            core::Address::fromHex("0x833589fcd6edb6e08f4c7c32d4f71b54bda02913").value(),
            morphoShare,
            6,
            18},
        earn::VaultPolicy{
            "8d068ba8-072e-421c-b553-6cf989cefeec",
            earn::Provider::Upshift,
            core::Address::fromHex("0x2c4198361f5af870ec2be0fffe243610cde7f84b").value(),
            core::Address::fromHex("0xcb585250f852c6c6bf90434ab21a00f02833a4af").value(),
            core::Address::fromHex("0xf7cf01e5d58b3f1ba228920978c47b5b79b67bf4").value(),
            6,
            6}};
    if (service == "earn-positions") {
        auto plan = earn::PositionReadRequest::positions(wallet, vaults);
        if (!plan) {
            return 30;
        }
        return read<bridge::PositionResult>(
            "api.base.org", std::move(*plan), [](const earn::PositionReadResult& reply) {
                if (!std::holds_alternative<earn::PositionsObservation>(reply)) {
                    return 31;
                }
                std::println("Public documented positions schema and policy correlation observed");
                return 0;
            });
    }
    if (service == "earn-earnings") {
        auto plan =
            earn::ReadRequest::earnings({wallet, vaults.front(), earn::Period::SevenDays, {}, {}});
        if (!plan) {
            return 32;
        }
        return read<bridge::EarnResult>(
            "api.base.org", std::move(*plan), [](const earn::ReadResult& reply) {
                if (!std::holds_alternative<earn::Earnings>(reply)) {
                    return 33;
                }
                std::println("Public documented earnings schema and policy correlation observed");
                return 0;
            });
    }
    if (service == "earn-redemption") {
        auto plan = earn::ReadRequest::redemption({wallet, vaults.back(), "2026-10-05"});
        if (!plan) {
            return 36;
        }
        return read<bridge::EarnResult>(
            "api.base.org", std::move(*plan), [](const earn::ReadResult& reply) {
                if (!std::holds_alternative<earn::Redemption>(reply)) {
                    return 37;
                }
                std::println("Public documented redemption schema and date correlation observed");
                return 0;
            });
    }
    const auto& vault = service == "earn-position-morpho" ? vaults.front() : vaults.back();
    auto plan = earn::PositionReadRequest::position(wallet, vault);
    if (!plan) {
        return 34;
    }
    return read<bridge::PositionResult>(
        "api.base.org", std::move(*plan), [](const earn::PositionReadResult& reply) {
            if (!std::holds_alternative<earn::PositionObservation>(reply)) {
                return 35;
            }
            std::println("Public documented position schema and policy correlation observed");
            return 0;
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

/** @brief Two-page public fixture uses raw owning replies to exercise sequence decoders. */
auto readPage(const stocks::ReadRequest& plan) -> std::optional<http::Response>
{
    auto client = transport::HttpsHttpTransport::createResolved({.hostname = "api.coinbase.com"});
    if (!client || !(*client)->matchesOrigin("api.coinbase.com", 443)) {
        std::println(stderr, "Page adapter unavailable");
        return {};
    }
    const auto deadline = Clock::now() + std::chrono::seconds{15};
    constexpr std::array fields{http::FieldView{"Accept", "application/json"}};
    auto request = http::Request::create(
        http::Method::Get,
        plan.target(),
        fields,
        {},
        {.deadline = deadline, .replyLimit = stocks::maximumCatalogSize},
        Clock::now());
    if (!request) {
        std::println(stderr, "Page request rejected");
        return {};
    }

    struct Observation final {
        std::optional<http::Result> reply;
        unsigned calls{};
    };

    auto observed = std::make_shared<Observation>();
    const auto accepted =
        (*client)->submit(std::move(*request), [observed](http::Result value) noexcept {
            ++observed->calls;
            observed->reply.emplace(std::move(value));
        });
    if (!accepted) {
        std::println(stderr, "Page submission rejected");
        return {};
    }
    const auto drain = deadline + std::chrono::seconds{2};
    while (Clock::now() < drain && (!observed->reply || !(*client)->idle())) {
        (*client)->poll();
        std::this_thread::sleep_for(std::chrono::milliseconds{1});
    }
    if (!observed->reply || observed->calls != 1 || !(*client)->idle()) {
        (*client)->cancel();
        std::println(stderr, "Incomplete page exchange");
        return {};
    }
    if (!*observed->reply) {
        std::println(
            stderr, "Page transport code={}", static_cast<int>(observed->reply->error().code));
        return {};
    }
    auto& reply = **observed->reply;
    if (reply.status() != 200) {
        std::println(stderr, "Page HTTP status={}", reply.status());
        return {};
    }
    // Deliberately narrow fixture media profile; not a new production HTTP parser.
    const auto equalAscii = [](std::string_view a, std::string_view b) {
        const auto lower = [](char c) {
            return c >= 'A' && c <= 'Z' ? static_cast<char>(c - 'A' + 'a') : c;
        };
        return std::ranges::equal(a, b, [&](char x, char y) {
            return lower(x) == lower(y);
        });
    };
    unsigned media{};
    for (const auto& field : reply.fields()) {
        if (equalAscii(field.name, "content-type")) {
            ++media;
            if (!equalAscii(field.value, "application/json") &&
                !equalAscii(field.value, "application/json; charset=utf-8")) {
                std::println(stderr, "Unexpected page media type");
                return {};
            }
        }
    }
    if (media != 1) {
        std::println(stderr, "Missing or repeated page media type");
        return {};
    }
    return std::move(reply);
}

template <typename Input, typename DecodePage, typename DecodeSequence>
int sequenceRead(
    std::expected<stocks::ReadRequest, stocks::Failure> plan,
    DecodePage decodePage,
    DecodeSequence decodeSequence)
{
    if (!plan) {
        return 25;
    }
    const auto first = readPage(*plan);
    if (!first) {
        return 26;
    }
    const auto page = decodePage(first->status(), first->body());
    if (!page || !page->nextPageToken || page->nextPageToken->empty()) {
        std::println(stderr, "First page invalid or no continuation available");
        return 27;
    }
    const auto countRecords = [](const auto& value) {
        if constexpr (std::is_same_v<Input, stocks::CorporateActionPageInput>) {
            return value.actions.size();
        } else {
            return value.tokens.size();
        }
    };
    if (countRecords(*page) != 1) {
        std::println(stderr, "Expected one record on the first page");
        return 27;
    }
    const auto next = plan->nextPage(*page->nextPageToken);
    if (!next) {
        return 28;
    }
    const auto second = readPage(*next);
    if (!second) {
        return 29;
    }
    const std::array inputs{
        Input{first->status(), first->body(), ""},
        Input{second->status(), second->body(), *page->nextPageToken}};
    const auto combined = decodeSequence(inputs);
    if (!combined || combined->pageCount != 2) {
        std::println(stderr, "Two-page sequence rejected");
        return 30;
    }
    const auto count = countRecords(*combined);
    if (count != 2) {
        std::println(stderr, "Expected one record per page; observed total={}", count);
        return 31;
    }
    std::println(
        "Two-page sequence validated; records={} continuation={}",
        count,
        combined->nextPageToken && !combined->nextPageToken->empty());
    return 0;
}

int stocksSequence(bool actions)
{
    if (actions) {
        return sequenceRead<stocks::CorporateActionPageInput>(
            stocks::ReadRequest::actions(1),
            [](auto status, auto body) {
                return stocks::decodeCorporateActions(status, body);
            },
            [](auto pages) {
                return stocks::decodeCorporateActionSequence(pages);
            });
    }
    return sequenceRead<stocks::CatalogPageInput>(
        stocks::ReadRequest::catalog(1, true),
        stocks::decodeCatalog,
        stocks::decodeCatalogSequence);
}

/** @brief Exercise the installed origin-bound session with a two-page acquisition budget. */
int stocksSession(bool actions)
{
    auto client = transport::HttpsHttpTransport::createResolved({.hostname = "api.coinbase.com"});
    if (!client) {
        std::println(stderr, "Session adapter unavailable");
        return 32;
    }
    const auto deadline = Clock::now() + std::chrono::seconds{30};
    const transport::Options options{.deadline = deadline};
    auto session = actions ? bound::actionSequence(**client, 1, std::nullopt, 2, options)
                           : bound::catalogSequence(**client, 1, true, 2, options);
    if (!session) {
        std::println(stderr, "Session construction rejected category={}", session.error().index());
        return 33;
    }
    while (Clock::now() < deadline) {
        (*client)->poll();
        if ((*session)->phase() == bridge::SequencePhase::Ready && !(*client)->idle()) {
            std::this_thread::sleep_for(std::chrono::milliseconds{1});
            continue;
        }
        auto result = (*session)->advance(Clock::now());
        if (!result) {
            std::println(stderr, "Session acquisition failed category={}", result.error().index());
            return 34;
        }
        if (*result) {
            const auto* catalog = std::get_if<stocks::CatalogSequence>(&**result);
            const auto* history = std::get_if<stocks::CorporateActionSequence>(&**result);
            const bool isExpected =
                actions ? history && history->pageCount == 2 && history->actions.size() == 2 &&
                              history->actions[0].id != history->actions[1].id
                        : catalog && catalog->pageCount == 2 && catalog->tokens.size() == 2 &&
                              catalog->tokens[0].contract != catalog->tokens[1].contract;
            if (!isExpected || (*session)->phase() != bridge::SequencePhase::Complete) {
                std::println(stderr, "Unexpected session result");
                return 35;
            }
            while (!(*client)->idle() && Clock::now() < deadline) {
                (*client)->poll();
                std::this_thread::sleep_for(std::chrono::milliseconds{1});
            }
            if (!(*client)->idle()) {
                (*client)->cancel();
                return 36;
            }
            const auto terminal = (*session)->advance(Clock::now());
            if (terminal || !std::holds_alternative<bridge::SequenceError>(terminal.error()) ||
                std::get<bridge::SequenceError>(terminal.error()) !=
                    bridge::SequenceError::InvalidState) {
                std::println(stderr, "Completed session accepted another advance");
                return 37;
            }
            std::println("Origin-bound Stocks session: two distinct records, two pages");
            return 0;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds{1});
    }
    (*client)->cancel();
    std::println(stderr, "Session deadline expired");
    return 38;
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
    if (service == "stocks-sequence" || service == "stocks-action-sequence") {
        return stocksSequence(service == "stocks-action-sequence");
    }
    if (service == "stocks-session" || service == "stocks-action-session") {
        return stocksSession(service == "stocks-action-session");
    }
    if (service == "stocks-action-detail") {
        return stocksActionDetail();
    }
    if (service == "earn-detail") {
        return earnDetail();
    }
    if (service == "earn-positions" || service == "earn-position-morpho" ||
        service == "earn-position-upshift" || service == "earn-earnings" ||
        service == "earn-redemption") {
        return earnPositionRead(service);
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
