#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <variant>

import onchain.core;
import onchain.base.earn;
import onchain.encoding.json;

namespace {

namespace earn = onchain::base::earn;

constexpr std::string_view row{
    R"({"vaultId":"11111111-2222-4333-8444-555555555555","network":"base","name":"Fixture Vault","provider":"morpho","withdrawalMode":"synchronous","asset":{"address":"0x0000000000000000000000000000000000000011","symbol":"ASSET","decimals":6},"share":{"address":"0x0000000000000000000000000000000000000022","symbol":"SHARE","decimals":18},"vaultAddress":"0x0000000000000000000000000000000000000022","metrics":{"ignored":true}})"};

auto body(std::string_view value) -> std::string
{
    return R"({"vaults":[)" + std::string{value} + R"(],"nextPageToken":""})";
}

auto change(std::string_view from, std::string_view to) -> std::string
{
    std::string result{row};
    result.replace(result.find(from), from.size(), to);
    return result;
}

bool fails(std::string_view value, earn::Error error)
{
    const auto result = earn::decodeCatalog(200, value);
    return !result && result.error() == earn::Failure{error};
}

auto detail(std::string_view value) -> std::string
{
    return R"({"vault":)" + std::string{value} + "}";
}

auto policy() -> earn::VaultPolicy
{
    const auto catalog = earn::decodeCatalog(200, body(row)).value();
    const auto& vault = catalog.vaults.front();
    return {
        "11111111-2222-4333-8444-555555555555",
        vault.provider,
        vault.address,
        vault.asset.address,
        vault.share.address,
        vault.asset.decimals,
        vault.share.decimals};
}

auto append(std::string_view base, std::string_view fields) -> std::string
{
    auto result = std::string{base};
    result.pop_back();
    result += ',';
    result += fields;
    result += '}';
    return result;
}

int details()
{
    const auto expected = policy();
    const auto absent = earn::decodeVault(
        200, detail(change(R"("metrics":{"ignored":true})", R"("ignored":true)")), expected);
    if (!absent || absent->metrics || absent->sharePrice || absent->totalAssets ||
        absent->totalSupply) {
        return 11;
    }
    auto input = detail(append(
        row, R"("sharePrice":"1000060","totalAssets":"0","totalSupply":"1000000000000000000")"));
    const auto decoded = earn::decodeVault(200, input, expected);
    input.clear();
    if (!decoded || !decoded->sharePrice || decoded->sharePrice->toDecimal() != "1000060" ||
        !decoded->totalAssets || decoded->totalAssets->toDecimal() != "0" ||
        !decoded->totalSupply || decoded->totalSupply->toDecimal() != "1000000000000000000" ||
        decoded->vault.name != "Fixture Vault") {
        return 12;
    }
    for (const auto value : {"-1", "01", "1.0", "1e6", ""}) {
        const auto result = earn::decodeVault(
            200, detail(append(row, R"("sharePrice":")" + std::string{value} + R"(")")), expected);
        if (result || result.error() != earn::Failure{earn::Error::InvalidSchema}) {
            return 13;
        }
    }
    auto wrong = expected;
    wrong.id = "00000000-0000-0000-0000-000000000000";
    const auto id = earn::decodeVault(200, detail(row), wrong);
    wrong = expected;
    wrong.shareDecimals = 6;
    const auto decimals = earn::decodeVault(200, detail(row), wrong);
    wrong = expected;
    wrong.asset = expected.share;
    const auto asset = earn::decodeVault(200, detail(row), wrong);
    wrong = expected;
    wrong.provider = earn::Provider::Upshift;
    const auto provider = earn::decodeVault(200, detail(row), wrong);
    const auto missing = earn::decodeVault(404, "{}", expected);
    const auto invalid = earn::decodeVault(200, "{}", expected);
    return !id && id.error() == earn::Failure{earn::Error::VaultMismatch} && !decimals &&
                   decimals.error() == earn::Failure{earn::Error::VaultMismatch} && !asset &&
                   asset.error() == earn::Failure{earn::Error::VaultMismatch} && !provider &&
                   provider.error() == earn::Failure{earn::Error::VaultMismatch} && !missing &&
                   missing.error() == earn::Failure{earn::Error::UnsupportedStatus} && !invalid &&
                   invalid.error() == earn::Failure{earn::Error::InvalidSchema}
               ? 0
               : 14;
}

int metrics()
{
    const auto expected = policy();
    const auto make = [](std::string_view value) {
        return detail(change(
            R"("metrics":{"ignored":true})", std::string{R"("metrics":)"} + std::string{value}));
    };
    const auto valid = earn::decodeVault(
        200,
        make(
            R"({"apy":{"oneHour":{"totalBps":-10,"baseBps":-20,"rewardBps":10},"oneDay":{"totalBps":0,"baseBps":0,"rewardBps":0},"updatedAt":"2024-02-29T23:59:59Z"},"tvlUsd":"123.4500","tvlUnderlying":"123450000","tvlUpdatedAt":"2026-12-04T17:00:00Z"})"),
        expected);
    if (!valid || !valid->metrics || !valid->metrics->apy || !valid->metrics->apy->oneHour ||
        valid->metrics->apy->oneHour->totalBps != -10 || !valid->metrics->apy->oneDay ||
        valid->metrics->apy->oneDay->totalBps != 0 || valid->metrics->apy->sevenDay ||
        valid->metrics->apy->thirtyDay || !valid->metrics->apy->updatedAt ||
        *valid->metrics->apy->updatedAt != "2024-02-29T23:59:59Z" || !valid->metrics->tvlUsd ||
        *valid->metrics->tvlUsd != "123.4500" || !valid->metrics->tvlUnderlying ||
        valid->metrics->tvlUnderlying->toDecimal() != "123450000" ||
        !valid->metrics->tvlUpdatedAt) {
        return 15;
    }
    for (
        const auto value :
        {"null",
         R"({"apy":null})",
         R"({"apy":{"oneHour":{"totalBps":2,"baseBps":1,"rewardBps":0}}})",
         R"({"apy":{"oneHour":{"totalBps":-2147483648,"baseBps":2147483647,"rewardBps":1}}})",
         R"({"apy":{"oneHour":{"totalBps":1.0,"baseBps":1,"rewardBps":0}}})",
         R"({"apy":{"oneHour":{"totalBps":1,"baseBps":1}}})",
         R"({"apy":{"updatedAt":"2025-02-29T00:00:00Z"}})",
         R"({"apy":{"updatedAt":"2024-02-29T24:00:00Z"}})",
         R"({"tvlUpdatedAt":"2024-02-29T00:00:00+00:00"})",
         R"({"tvlUsd":"1e3"})",
         R"({"tvlUsd":"01.2"})",
         R"({"tvlUsd":"1."})",
         R"({"tvlUsd":123})",
         R"({"tvlUnderlying":"1.2"})",
         R"({"tvlUnderlying":"115792089237316195423570985008687907853269984665640564039457584007913129639936"})"}) {
        const auto rejected = earn::decodeVault(200, make(value), expected);
        if (rejected || rejected.error() != earn::Failure{earn::Error::InvalidSchema}) {
            return 16;
        }
    }
    auto queued = change("morpho", "upshift");
    queued.replace(queued.find("synchronous"), 11, "queued");
    auto queuedPolicy = expected;
    queuedPolicy.provider = earn::Provider::Upshift;
    const auto upshift =
        earn::decodeVault(200, detail(append(queued, R"("sharePrice":"0")")), queuedPolicy);
    const auto invalid =
        earn::decodeVault(200, detail(append(queued, R"("totalSupply":"0")")), queuedPolicy);
    return upshift && upshift->sharePrice && upshift->sharePrice->toDecimal() == "0" &&
                   !upshift->totalAssets && !upshift->totalSupply && !invalid &&
                   invalid.error() == earn::Failure{earn::Error::InconsistentVault}
               ? 0
               : 17;
}

int run(std::string_view scenario)
{
    if (scenario == "details") {
        return details();
    }
    if (scenario == "metrics") {
        return metrics();
    }
    if (scenario == "catalog") {
        auto data = body(row);
        const auto result = earn::decodeCatalog(200, data);
        data.clear();
        if (!result || result->vaults.size() != 1 || !result->nextPageToken ||
            !result->nextPageToken->empty()) {
            return 1;
        }
        const auto& vault = result->vaults.front();
        if (vault.id != "11111111-2222-4333-8444-555555555555" || vault.name != "Fixture Vault" ||
            vault.provider != earn::Provider::Morpho ||
            vault.withdrawalMode != earn::WithdrawalMode::Synchronous ||
            vault.asset.decimals != 6 || vault.share.decimals != 18 ||
            vault.asset.symbol != "ASSET" || vault.share.symbol != "SHARE" ||
            vault.address != vault.share.address || vault.asset.address == vault.share.address ||
            vault.depositsPaused || vault.withdrawalsPaused || vault.redemptionLagSeconds) {
            return 2;
        }
        auto queued = change("morpho", "upshift");
        queued.replace(queued.find("synchronous"), 11, "queued");
        queued.pop_back();
        queued +=
            R"(,"depositsPaused":false,"withdrawalsPaused":true,"redemptionLagSeconds":"259200"})";
        const auto other = earn::decodeCatalog(200, body(queued));
        const auto empty = earn::decodeCatalog(200, R"({"vaults":[]})");
        const auto page =
            earn::decodeCatalog(200, R"({"vaults":[],"nextPageToken":"opaque+token"})");
        return other && other->vaults.front().provider == earn::Provider::Upshift &&
                       other->vaults.front().withdrawalMode == earn::WithdrawalMode::Queued &&
                       other->vaults.front().depositsPaused.has_value() &&
                       !*other->vaults.front().depositsPaused &&
                       other->vaults.front().withdrawalsPaused.has_value() &&
                       *other->vaults.front().withdrawalsPaused &&
                       other->vaults.front().redemptionLagSeconds &&
                       other->vaults.front().redemptionLagSeconds->toDecimal() == "259200" &&
                       empty && empty->vaults.empty() && !empty->nextPageToken && page &&
                       page->nextPageToken && *page->nextPageToken == "opaque+token"
                   ? 0
                   : 3;
    }
    if (scenario == "malformed") {
        for (const auto value :
             {"null",
              "{}",
              R"({"vaults":{}})",
              R"({"vaults":[null]})",
              R"({"vaults":[],"nextPageToken":null})"}) {
            if (!fails(value, earn::Error::InvalidSchema)) {
                return 4;
            }
        }
        for (const auto value : {"256", "-1", "6.0", "6e0", "\"6\""}) {
            if (!fails(
                    body(change("\"decimals\":6", std::string{"\"decimals\":"} + value)),
                    earn::Error::InvalidSchema)) {
                return 5;
            }
        }
        const auto duplicate = earn::decodeCatalog(200, R"({"vaults":[],"vaults":[]})");
        return !duplicate &&
                       duplicate.error() ==
                           earn::Failure{onchain::encoding::json::Error::DuplicateKey} &&
                       fails(
                           body(change("11111111-2222-4333-8444-555555555555", "../invalid")),
                           earn::Error::InvalidSchema)
                   ? 0
                   : 6;
    }
    if (scenario == "consistency") {
        auto invalidFlag = std::string{row};
        invalidFlag.pop_back();
        invalidFlag += R"(,"depositsPaused":"false"})";
        return fails(body(change("\"base\"", "\"ethereum\"")), earn::Error::InvalidNetwork) &&
                       fails(body(change("morpho", "unknown")), earn::Error::UnsupportedProvider) &&
                       fails(
                           body(change("synchronous", "queued")), earn::Error::InconsistentVault) &&
                       fails(
                           body(change(
                               "\"vaultAddress\":\"0x0000000000000000000000000000000000000022\"",
                               "\"vaultAddress\":\"0x0000000000000000000000000000000000000033\"")),
                           earn::Error::InconsistentVault) &&
                       fails(
                           body(change(
                               "0x0000000000000000000000000000000000000011",
                               "0x0000000000000000000000000000000000000000")),
                           earn::Error::InvalidSchema) &&
                       fails(body(invalidFlag), earn::Error::InvalidSchema) &&
                       fails(
                           body(std::string{row} + "," + std::string{row}),
                           earn::Error::DuplicateVault)
                   ? 0
                   : 7;
    }
    if (scenario == "limits") {
        const auto unavailable = earn::decodeCatalog(503, body(row));
        return !unavailable &&
                       unavailable.error() == earn::Failure{earn::Error::UnsupportedStatus} &&
                       fails(
                           std::string(earn::maximumCatalogSize + 1, ' '),
                           earn::Error::SizeLimit) &&
                       fails(
                           R"({"vaults":[],"nextPageToken":")" + std::string(1025, 'x') + R"("})",
                           earn::Error::InvalidSchema)
                   ? 0
                   : 8;
    }
    return 9;
}

}

int main(int argc, char** argv)
{
    return argc == 2 ? run(argv[1]) : 10;
}
