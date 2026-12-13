#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <optional>
#include <string>
#include <string_view>
#include <variant>

import onchain.core;
import onchain.base.earn;
import onchain.base.stocks;
import onchain.identity.verify;

namespace {

namespace core = onchain::core;

namespace earn = onchain::base::earn;

namespace stocks = onchain::base::stocks;

namespace verify = onchain::identity::verify;

void require(bool condition)
{
    if (!condition) {
        std::abort();
    }
}

void checkEarn(std::string_view input)
{
    const auto enriched = earn::decodeCatalogObservation(200, input);
    if (enriched) {
        const auto plain = earn::decodeCatalog(200, input);
        require(plain && plain->vaults.size() == enriched->vaults.size());
        require(enriched->vaults.size() <= 128 && enriched->nextPageToken == plain->nextPageToken);
        for (std::size_t i{}; i < plain->vaults.size(); ++i) {
            const auto& first = plain->vaults[i];
            const auto& second = enriched->vaults[i].vault;
            require(
                first.id == second.id && first.address == second.address &&
                first.provider == second.provider && first.asset.address == second.asset.address &&
                first.share.address == second.share.address);
        }
    }
    require(!earn::decodeCatalogObservation(503, input));
}

void checkStocks(std::string_view input)
{
    if (const auto page = stocks::decodeCatalog(200, input)) {
        require(page->tokens.size() <= stocks::maximumCatalogRecords);
        for (std::size_t i{}; i < page->tokens.size(); ++i) {
            for (std::size_t j{}; j < i; ++j) {
                require(page->tokens[i].contract != page->tokens[j].contract);
            }
        }
    }
    if (const auto cache = stocks::decodeProspectuses(200, input)) {
        require(cache->entries.size() <= 512);
        for (const auto& entry : cache->entries) {
            require(!entry.documents.empty() && entry.documents.size() <= 32);
            for (std::size_t i{}; i < entry.documents.size(); ++i) {
                for (std::size_t j{}; j < i; ++j) {
                    require(entry.documents[i].url != entry.documents[j].url);
                }
            }
        }
    }
    require(!stocks::decodeCatalog(503, input));
}

void checkVerify(std::string_view input)
{
    const auto wallet =
        core::Address::fromHex("0x0000000000000000000000000000000000000033").value();
    const verify::Policy policy{wallet, "fixture_action"};
    if (const auto report = verify::decodeResponse(200, input, policy)) {
        const auto* token = std::get_if<verify::TokenReport>(&*report);
        require(
            token && token->wallet == wallet && token->action == policy.action &&
            !token->token.empty());
        require(!verify::decodeResponse(200, input, {wallet, "other_action"}));
    }
    constexpr verify::OnchainInspectionPolicy context{84532, 1723497000, 600};
    if (const auto report = verify::inspectOnchainResponse(200, input, context)) {
        require(report->remainingSeconds > 0 && report->remainingSeconds <= 600);
        require(report->expiration == context.nowUnixSeconds + report->remainingSeconds);
        require(!verify::inspectOnchainResponse(200, input, {8453, context.nowUnixSeconds, 600}));
        require(!verify::inspectOnchainResponse(200, input, {84532, report->expiration, 600}));
    }
    require(!verify::inspectOnchainResponse(503, input, context));
}

}

extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size)
{
    if (size > 4096) {
        return 0;
    }
    const auto input = size == 0 ? std::string_view{}
                                 : std::string_view{reinterpret_cast<const char*>(data), size};
    checkEarn(input);
    checkStocks(input);
    checkVerify(input);
    return 0;
}
