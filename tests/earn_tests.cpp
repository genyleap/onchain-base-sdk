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

int run(std::string_view scenario)
{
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
