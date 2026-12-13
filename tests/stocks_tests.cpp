#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <variant>

import onchain.core;
import onchain.base.stocks;
import onchain.encoding.json;

namespace {

namespace stocks = onchain::base::stocks;

constexpr std::string_view row{
    R"({"contract_address":"0x00000000000000000000000000000000000000ab","symbol":"FIX","name":"Fixture Token","decimals":6,"isin":"US0000000001","adgm_isin":"AE0000000002","total_supply":9007199254740993.123456,"multiplier":1.000000000000000001,"nav_price":1.234e-5,"nav_price_updated_at":"2024-02-29T12:34:56.123456789Z","first_mint_date":"2024-02-29T00:00:00Z","paused_features":[0,99],"icon_url":"ignored"})"};

auto body(std::string_view records) -> std::string
{
    return R"({"tokens":[)" + std::string{records} + "]}";
}

auto change(std::string_view from, std::string_view to) -> std::string
{
    std::string result{row};
    result.replace(result.find(from), from.size(), to);
    return result;
}

bool fails(std::string_view data, stocks::Error error)
{
    const auto result = stocks::decodeCatalog(200, data);
    return !result && result.error() == stocks::Failure{error};
}

int run(std::string_view scenario)
{
    if (scenario == "catalog") {
        auto input = body(row);
        input.pop_back();
        input += R"(,"next_page_token":"opaque+/="})";
        const auto result = stocks::decodeCatalog(200, input);
        input.clear();
        if (!result || result->tokens.size() != 1 || !result->nextPageToken ||
            *result->nextPageToken != "opaque+/=") {
            return 1;
        }
        const auto& token = result->tokens.front();
        if (token.symbol != "FIX" || token.name != "Fixture Token" ||
            token.contract.toHex() != "0x00000000000000000000000000000000000000ab" ||
            !token.decimals || *token.decimals != 6 || !token.isin ||
            *token.isin != "US0000000001" || !token.adgmIsin || *token.adgmIsin != "AE0000000002" ||
            !token.navUpdatedAt || *token.navUpdatedAt != "2024-02-29T12:34:56.123456789Z" ||
            !token.firstMintDate || !token.pausedFeatures || token.pausedFeatures->size() != 2 ||
            token.pausedFeatures->at(1) != 99) {
            return 2;
        }
        const auto omitted = stocks::decodeCatalog(
            200,
            R"({"tokens":[{"contract_address":"0x0000000000000000000000000000000000000001","symbol":"FIX","name":"Fixture Token"}]})");
        const auto empty = stocks::decodeCatalog(200, "{}");
        const auto emptyArray = stocks::decodeCatalog(200, R"({"tokens":[]})");
        const auto sameSymbol = stocks::decodeCatalog(
            200,
            body(
                std::string{row} + "," +
                change(
                    "00000000000000000000000000000000000000ab",
                    "00000000000000000000000000000000000000ac")));
        return omitted && !omitted->tokens.front().decimals &&
                       !omitted->tokens.front().totalSupply && !omitted->tokens.front().navPrice &&
                       !omitted->tokens.front().pausedFeatures && !omitted->nextPageToken &&
                       empty && empty->tokens.empty() && emptyArray && emptyArray->tokens.empty() &&
                       sameSymbol && sameSymbol->tokens.size() == 2
                   ? 0
                   : 3;
    }
    if (scenario == "numeric") {
        const auto result = stocks::decodeCatalog(200, body(row));
        if (!result || !result->tokens.front().totalSupply ||
            *result->tokens.front().totalSupply != "9007199254740993.123456" ||
            !result->tokens.front().multiplier ||
            *result->tokens.front().multiplier != "1.000000000000000001" ||
            !result->tokens.front().navPrice || *result->tokens.front().navPrice != "1.234e-5") {
            return 4;
        }
        const auto zero = stocks::decodeCatalog(200, body(change("9007199254740993.123456", "0")));
        for (const auto bad : {"-1", "-0", "\"1.2\"", "null", "true"}) {
            if (!fails(body(change("1.234e-5", bad)), stocks::Error::InvalidSchema)) {
                return 5;
            }
        }
        return zero && zero->tokens.front().totalSupply && *zero->tokens.front().totalSupply == "0"
                   ? 0
                   : 6;
    }
    if (scenario == "malformed") {
        for (const auto bad :
             {"null",
              "[]",
              R"({"code":14})",
              R"({"tokens":null})",
              R"({"tokens":[null]})",
              R"({"tokens":[],"next_page_token":123})"}) {
            if (!fails(bad, stocks::Error::InvalidSchema)) {
                return 7;
            }
        }
        for (const auto bad : {"256", "-1", "6.0", "6e0", "\"6\""}) {
            if (!fails(
                    body(change("\"decimals\":6", std::string{"\"decimals\":"} + bad)),
                    stocks::Error::InvalidSchema)) {
                return 8;
            }
        }
        const auto duplicate = stocks::decodeCatalog(200, R"({"tokens":[],"tokens":[]})");
        return fails(
                   body(change(
                       "00000000000000000000000000000000000000ab",
                       "0000000000000000000000000000000000000000")),
                   stocks::Error::InvalidSchema) &&
                       fails(
                           body(change("US0000000001", "us0000000001")),
                           stocks::Error::InvalidSchema) &&
                       fails(
                           body(change("2024-02-29", "2025-02-29")),
                           stocks::Error::InvalidSchema) &&
                       fails(
                           body(change("12:34:56.123456789Z", "12:34:56.1234567890Z")),
                           stocks::Error::InvalidSchema) &&
                       fails(body(change("[0,99]", "[0,0]")), stocks::Error::InvalidSchema) &&
                       fails(
                           body(change("[0,99]", "[4294967296]")), stocks::Error::InvalidSchema) &&
                       fails(
                           body(std::string{row} + "," + change("00ab", "00AB")),
                           stocks::Error::DuplicateContract) &&
                       !duplicate &&
                       duplicate.error() ==
                           stocks::Failure{onchain::encoding::json::Error::DuplicateKey}
                   ? 0
                   : 9;
    }
    if (scenario == "limits") {
        std::string records{row};
        for (std::size_t i{1}; i <= stocks::maximumCatalogRecords; ++i) {
            records += ',';
            records += row;
        }
        const auto status = stocks::decodeCatalog(503, "{}");
        return !status && status.error() == stocks::Failure{stocks::Error::UnsupportedStatus} &&
                       fails(
                           std::string(stocks::maximumCatalogSize + 1, ' '),
                           stocks::Error::SizeLimit) &&
                       fails(body(records), stocks::Error::SizeLimit) &&
                       fails(
                           R"({"tokens":[],"next_page_token":")" + std::string(1025, 'x') + R"("})",
                           stocks::Error::InvalidSchema)
                   ? 0
                   : 10;
    }
    return 11;
}

}

int main(int argc, char** argv)
{
    return argc == 2 ? run(argv[1]) : 12;
}
