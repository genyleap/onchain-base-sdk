#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <variant>
#include <vector>
#include <span>

import onchain.core;
import onchain.base.stocks;
import onchain.encoding.json;
import onchain.base.finality;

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

namespace core = onchain::core;

auto tokenPolicy() -> stocks::TokenPolicy
{
    return {
        core::UInt256::fromDecimal("8453").value(),
        core::Address::fromHex("0x00000000000000000000000000000000000000ab").value()};
}

constexpr std::string_view chainRow{
    R"({"chain_id":"8453","chain":"base","policy_registry_address":"0x0000000000000000000000000000000000000001","token_supply_manager_address":"0x0000000000000000000000000000000000000002","token_factory_address":"0x0000000000000000000000000000000000000003"})"};

constexpr std::string_view feedRow{
    R"({"contract_address":"0x00000000000000000000000000000000000000AB","nav_feed_address":"0x0000000000000000000000000000000000000004"})"};

auto changed(std::string_view input, std::string_view before, std::string_view after) -> std::string
{
    std::string result{input};
    result.replace(result.find(before), before.size(), after);
    return result;
}

auto list(std::string_view key, std::string_view rows) -> std::string
{
    return R"({")" + std::string{key} + R"(":[)" + std::string{rows} + "]}";
}

int protocol()
{
    const auto policy = tokenPolicy();
    auto input = list("chains", changed(chainRow, "8453", "84532") + "," + std::string{chainRow});
    const auto result = stocks::decodeProtocolContracts(200, input, policy.chainId);
    input.clear();
    if (!result || result->chainId != policy.chainId || result->chain != "base" ||
        result->policyRegistry.toHex() != "0x0000000000000000000000000000000000000001" ||
        result->tokenSupplyManager.toHex() != "0x0000000000000000000000000000000000000002" ||
        result->tokenFactory.toHex() != "0x0000000000000000000000000000000000000003") {
        return 13;
    }
    const auto bad = [&](std::string_view data, stocks::Error error) {
        const auto decoded = stocks::decodeProtocolContracts(200, data, policy.chainId);
        return !decoded && decoded.error() == stocks::Failure{error};
    };
    for (const auto id : {"0", "08453", "-8453", "8.453e3"}) {
        if (!bad(list("chains", changed(chainRow, "8453", id)), stocks::Error::InvalidSchema)) {
            return 14;
        }
    }
    const auto zero = stocks::decodeProtocolContracts(200, "{}", core::UInt256{});
    const auto status = stocks::decodeProtocolContracts(503, "{}", policy.chainId);
    return bad("{}", stocks::Error::ChainNotFound) &&
                   bad(list("chains", ""), stocks::Error::ChainNotFound) &&
                   bad(list("chains", changed(chainRow, "8453", "84532")),
                       stocks::Error::ChainNotFound) &&
                   bad(list("chains", std::string{chainRow} + "," + std::string{chainRow}),
                       stocks::Error::DuplicateChain) &&
                   bad(list(
                           "chains",
                           changed(
                               chainRow,
                               "0000000000000000000000000000000000000001",
                               "0000000000000000000000000000000000000000")),
                       stocks::Error::InvalidSchema) &&
                   bad(R"({"chains":null})", stocks::Error::InvalidSchema) &&
                   bad(R"({"code":14})", stocks::Error::InvalidSchema) && !zero &&
                   zero.error() == stocks::Failure{stocks::Error::InvalidPolicy} && !status &&
                   status.error() == stocks::Failure{stocks::Error::UnsupportedStatus}
               ? 0
               : 15;
}

int navFeed()
{
    const auto expected = tokenPolicy();
    const auto result = stocks::decodeNavFeed(
        200,
        list("nav_feeds", changed(feedRow, "00AB", "00CD") + "," + std::string{feedRow}),
        expected);
    const auto absent =
        stocks::decodeNavFeed(200, list("nav_feeds", changed(feedRow, "00AB", "00CD")), expected);
    const auto empty = stocks::decodeNavFeed(200, "{}", expected);
    if (!result || result->token.contract != expected.contract ||
        result->token.chainId != expected.chainId || !result->feed ||
        result->feed->toHex() != "0x0000000000000000000000000000000000000004" || !absent ||
        absent->feed || !empty || empty->feed) {
        return 16;
    }
    const auto bad = [&](std::string_view data, stocks::Error error) {
        const auto decoded = stocks::decodeNavFeed(200, data, expected);
        return !decoded && decoded.error() == stocks::Failure{error};
    };
    auto invalid = expected;
    invalid.chainId = core::UInt256::fromDecimal("84532").value();
    const auto wrong = stocks::decodeNavFeed(200, list("nav_feeds", feedRow), invalid);
    invalid = expected;
    invalid.contract = core::Address{core::Address::Bytes{}};
    const auto zero = stocks::decodeNavFeed(200, list("nav_feeds", feedRow), invalid);
    const auto duplicateKey =
        stocks::decodeNavFeed(200, R"({"nav_feeds":[],"nav_feeds":[]})", expected);
    return bad(list("nav_feeds", std::string{feedRow} + "," + changed(feedRow, "00AB", "00ab")),
               stocks::Error::DuplicateContract) &&
                   bad(list(
                           "nav_feeds",
                           changed(
                               feedRow,
                               "0000000000000000000000000000000000000004",
                               "0000000000000000000000000000000000000000")),
                       stocks::Error::InvalidSchema) &&
                   bad(R"({"nav_feeds":[null]})", stocks::Error::InvalidSchema) && !duplicateKey &&
                   duplicateKey.error() ==
                       stocks::Failure{onchain::encoding::json::Error::DuplicateKey} &&
                   !wrong && wrong.error() == stocks::Failure{stocks::Error::InvalidPolicy} &&
                   !zero && zero.error() == stocks::Failure{stocks::Error::InvalidPolicy}
               ? 0
               : 17;
}

int supplyRead()
{
    using stocks::SupplyReadError;
    const stocks::SupplyReadPolicy policy{tokenPolicy(), 6};
    core::Hash256::Bytes hash{};
    hash.back() = 1;
    const onchain::base::finality::BlockPosition block{
        policy.token.chainId, 123, core::Hash256{hash}};
    const auto plan = stocks::prepareSupplyRead(policy, block);
    if (!plan || (*plan)[0].method != stocks::SupplyReadMethod::Decimals ||
        (*plan)[1].method != stocks::SupplyReadMethod::TotalSupply ||
        (*plan)[0].call.calldata != std::vector<std::uint8_t>{0x31, 0x3c, 0xe5, 0x67} ||
        (*plan)[1].call.calldata != std::vector<std::uint8_t>{0x18, 0x16, 0x0d, 0xdd}) {
        return 85;
    }
    core::UInt256::Bytes precision{};
    precision.back() = 6;
    const auto amount = core::UInt256::fromDecimal("9007199254740993123456").value().bytes();
    const std::array replies{
        stocks::SupplyReadReply{(*plan)[0], precision},
        stocks::SupplyReadReply{(*plan)[1], amount}};
    const auto equal =
        stocks::compareSupplyRead(200, "9007199254740993.123456", policy, block, replies);
    const auto different =
        stocks::compareSupplyRead(200, "9007199254740993.123455", policy, block, replies);
    const auto fractional = stocks::compareSupplyRead(200, "0.0000001", policy, block, replies);
    if (!equal || !equal->equal || equal->chain.block != block ||
        equal->chain.token.contract != policy.token.contract ||
        equal->chain.totalSupply != core::UInt256{amount} ||
        equal->reportedAtomic != core::UInt256{amount} || !different || different->equal ||
        fractional ||
        fractional.error() !=
            stocks::SupplyReadFailure{stocks::SupplyConversionError::FractionalAtomicUnit}) {
        return 86;
    }
    const auto rejects = [&](const auto& records, SupplyReadError error) {
        const auto result = stocks::confirmSupplyRead(policy, block, records);
        return !result && result.error() == stocks::SupplyReadFailure{error};
    };
    const std::array reversed{replies[1], replies[0]};
    if (!rejects(reversed, SupplyReadError::ObservationMismatch) ||
        !rejects(std::span{replies}.first(1), SupplyReadError::ObservationMismatch)) {
        return 87;
    }
    auto other = (*plan)[1];
    other.block.number += 1;
    const std::array wrongBlock{replies[0], stocks::SupplyReadReply{other, amount}};
    if (!rejects(wrongBlock, SupplyReadError::ObservationMismatch)) {
        return 88;
    }
    other = (*plan)[1];
    other.call.calldata.back() ^= 1;
    const std::array wrongCall{replies[0], stocks::SupplyReadReply{other, amount}};
    if (!rejects(wrongCall, SupplyReadError::ObservationMismatch)) {
        return 89;
    }
    precision.back() = 18;
    if (!rejects(replies, SupplyReadError::DecimalsMismatch)) {
        return 90;
    }
    precision.back() = 6;
    precision.front() = 1;
    if (stocks::confirmSupplyRead(policy, block, replies)) {
        return 91;
    }
    precision.front() = 0;
    const std::array shortWord{
        replies[0], stocks::SupplyReadReply{(*plan)[1], std::span{amount}.first(31)}};
    if (stocks::confirmSupplyRead(policy, block, shortWord)) {
        return 92;
    }
    auto invalid = block;
    invalid.hash = core::Hash256{core::Hash256::Bytes{}};
    const auto rejected = stocks::prepareSupplyRead(policy, invalid);
    return !rejected && rejected.error() == stocks::SupplyReadFailure{SupplyReadError::InvalidBlock}
               ? 0
               : 93;
}

int atomicSupply()
{
    struct Case final {
        std::string_view number;
        std::uint8_t decimals;
        std::string_view atomic;
    };

    constexpr std::array cases{
        Case{"9007199254740993.123456", 6, "9007199254740993123456"},
        Case{"1.234e-5", 8, "1234"},
        Case{"1E+6", 6, "1000000000000"},
        Case{"1000e-3", 0, "1"},
        Case{"0.000", 255, "0"},
        Case{"0e99999999999999999", 0, "0"},
        Case{"1e-255", 255, "1"},
        Case{
            "115792089237316195423570985008687907853269984665640564039457584007913129639935",
            0,
            "115792089237316195423570985008687907853269984665640564039457584007913129639935"}};
    const auto token = tokenPolicy();
    for (const auto& item : cases) {
        const auto result =
            stocks::toAtomicSupply({token, std::string{item.number}}, item.decimals);
        if (!result || result->toDecimal() != item.atomic) {
            return 81;
        }
    }
    using stocks::SupplyConversionError;
    const auto rejected =
        [&](std::string_view number, std::uint8_t decimals, SupplyConversionError error) {
            const auto result = stocks::toAtomicSupply({token, std::string{number}}, decimals);
            return !result && result.error() == error;
        };
    for (const auto number : {"-0", "+1", "01", "1.", ".1", "1e", "1e+", "1e--2", "1 2", ""}) {
        if (!rejected(number, 6, SupplyConversionError::InvalidNumber)) {
            return 82;
        }
    }
    if (!rejected("1.0000001", 6, SupplyConversionError::FractionalAtomicUnit) ||
        !rejected("1e-999999999", 255, SupplyConversionError::FractionalAtomicUnit) ||
        !rejected("1e999999999", 0, SupplyConversionError::Overflow) ||
        !rejected("1", 255, SupplyConversionError::Overflow) ||
        !rejected(
            "115792089237316195423570985008687907853269984665640564039457584007913129639936",
            0,
            SupplyConversionError::Overflow) ||
        !rejected(std::string(513, '0'), 0, SupplyConversionError::SizeLimit)) {
        return 83;
    }
    auto invalid = token;
    invalid.chainId = core::UInt256{};
    const auto bad = stocks::toAtomicSupply({invalid, "1"}, 6);
    return !bad && bad.error() == SupplyConversionError::InvalidPolicy ? 0 : 84;
}

int supply()
{
    const auto expected = tokenPolicy();
    for (const auto value : {"0", "9007199254740993.123456", "1.234e-5", "1E+6"}) {
        auto input = std::string{value};
        const auto decoded = stocks::decodeTotalSupply(200, input, expected);
        input.clear();
        if (!decoded || decoded->token.contract != expected.contract ||
            decoded->token.chainId != expected.chainId || decoded->normalized != value) {
            return 18;
        }
    }
    for (const auto value :
         {"-1", "-0", "null", "true", "[]", R"("123")", R"({"total_supply":123})"}) {
        const auto decoded = stocks::decodeTotalSupply(200, value, expected);
        if (decoded || decoded.error() != stocks::Failure{stocks::Error::InvalidSchema}) {
            return 19;
        }
    }
    auto invalid = expected;
    invalid.chainId = core::UInt256{};
    const auto policy = stocks::decodeTotalSupply(200, "0", invalid);
    const auto missing = stocks::decodeTotalSupply(404, "0", expected);
    const auto large =
        stocks::decodeTotalSupply(200, std::string(stocks::maximumCatalogSize + 1, ' '), expected);
    return !policy && policy.error() == stocks::Failure{stocks::Error::InvalidPolicy} && !missing &&
                   missing.error() == stocks::Failure{stocks::Error::UnsupportedStatus} && !large &&
                   large.error() == stocks::Failure{stocks::Error::SizeLimit}
               ? 0
               : 20;
}

int metadata()
{
    constexpr std::string_view input{
        R"({"contract_address":"0x00000000000000000000000000000000000000AB","symbol":"BRK.Bc","name":"Fixture Equity","description":"Fixture description","image":"https://api.coinbase.com/v1/tokenized-stocks/images/BRK.BC.png","prospectus_url":"https://api.coinbase.com/v1/tokenized-stocks/prospectus/BRK.Bc.pdf","adgm_isin":"AE0000000002"})"};
    const stocks::MetadataPolicy expected{tokenPolicy(), "brk.bc"};
    auto owned = std::string{input};
    const auto result = stocks::decodeMetadata(200, owned, expected);
    owned.clear();
    if (!result || result->token.contract != expected.token.contract ||
        result->symbol != "BRK.Bc" || result->name != "Fixture Equity" || !result->description ||
        *result->description != "Fixture description" || !result->image || !result->prospectusUrl ||
        !result->adgmIsin || *result->adgmIsin != "AE0000000002") {
        return 21;
    }
    const auto minimal = stocks::decodeMetadata(
        200,
        R"({"contract_address":"0x00000000000000000000000000000000000000ab","symbol":"BRK.BC","name":"Fixture"})",
        expected);
    if (!minimal || minimal->image || minimal->prospectusUrl || minimal->description ||
        minimal->adgmIsin) {
        return 22;
    }
    const auto bad = [&](std::string_view data, stocks::Error error) {
        const auto decoded = stocks::decodeMetadata(200, data, expected);
        return !decoded && decoded.error() == stocks::Failure{error};
    };
    const auto description = stocks::decodeMetadata(
        200,
        changed(input, "Fixture description", R"(First paragraph\nSecond \u2019 paragraph)"),
        expected);
    if (!description ||
        description->description != "First paragraph\nSecond \xe2\x80\x99 paragraph" ||
        !bad(
            changed(input, "Fixture description", R"(Invalid\u0000text)"),
            stocks::Error::InvalidSchema) ||
        !bad(
            changed(input, "Fixture description", R"(Invalid\u007ftext)"),
            stocks::Error::InvalidSchema) ||
        !bad(
            changed(input, "Fixture description", std::string(4097, 'x')),
            stocks::Error::InvalidSchema)) {
        return 46;
    }
    auto invalid = expected;
    invalid.ticker = "../BRK.BC";
    const auto badPolicy = stocks::decodeMetadata(200, input, invalid);
    return bad(changed(input, "00AB", "00AC"), stocks::Error::TokenMismatch) &&
                   bad(changed(input, R"("symbol":"BRK.Bc")", R"("symbol":"OTHERc")"),
                       stocks::Error::TokenMismatch) &&
                   bad(changed(input, "images/BRK.BC.png", "images/OTHER.png"),
                       stocks::Error::InvalidSchema) &&
                   bad(changed(input, "api.coinbase.com", "api.coinbase.com.invalid"),
                       stocks::Error::InvalidSchema) &&
                   bad(changed(input, "BRK.Bc.pdf", "BRK.Bc.pdf?extra=1"),
                       stocks::Error::InvalidSchema) &&
                   bad(changed(input, "AE0000000002", "invalid"), stocks::Error::InvalidSchema) &&
                   !badPolicy && badPolicy.error() == stocks::Failure{stocks::Error::InvalidPolicy}
               ? 0
               : 23;
}

int prospectuses()
{
    constexpr std::string_view entry{
        R"({"ticker":"BRK.BC","isin":"US0000000001","documents":[{"type":"primary","approval_date":"2024-02-29","url":"https://www.adgm.com/globalassets/market-disclosure/content/prospectus/fixture-primary.pdf"},{"type":"supplementary","approval_date":"2024-03-01","url":"https://www.adgm.com/globalassets/market-disclosure/content/prospectus/fixture-supplement.pdf"}]})"};
    auto data = list("prospectuses", entry);
    const auto result = stocks::decodeProspectuses(200, data);
    data.clear();
    if (!result || result->entries.size() != 1 || result->entries.front().ticker != "BRK.BC" ||
        !result->entries.front().isin || *result->entries.front().isin != "US0000000001" ||
        result->entries.front().documents.size() != 2 ||
        result->entries.front().documents.front().type != stocks::DocumentType::Primary ||
        result->entries.front().documents.front().approvalDate != "2024-02-29" ||
        result->entries.front().documents.back().type != stocks::DocumentType::Supplementary) {
        return 24;
    }
    const auto empty = stocks::decodeProspectuses(200, "{}");
    const auto explicitEmpty = stocks::decodeProspectuses(200, list("prospectuses", ""));
    const auto absentIsin = stocks::decodeProspectuses(
        200, list("prospectuses", changed(entry, R"(,"isin":"US0000000001")", "")));
    if (!empty || !empty->entries.empty() || !explicitEmpty || !explicitEmpty->entries.empty() ||
        !absentIsin || absentIsin->entries.front().isin) {
        return 25;
    }
    const auto bad = [&](std::string_view data, stocks::Error error) {
        const auto decoded = stocks::decodeProspectuses(200, data);
        return !decoded && decoded.error() == stocks::Failure{error};
    };
    for (
        const auto url :
        {"https://www.adgm.com.invalid/globalassets/market-disclosure/content/prospectus/fixture-primary.pdf",
         "http://www.adgm.com/globalassets/market-disclosure/content/prospectus/fixture-primary.pdf",
         "https://www.adgm.com/globalassets/market-disclosure/content/prospectus/../fixture-primary.pdf",
         "https://www.adgm.com/globalassets/market-disclosure/content/prospectus/%2e%2e/fixture-primary.pdf",
         "https://www.adgm.com/globalassets/market-disclosure/content/prospectus/fixture-primary.pdf?download=1"}) {
        if (!bad(
                list(
                    "prospectuses",
                    changed(
                        entry,
                        "https://www.adgm.com/globalassets/market-disclosure/content/prospectus/fixture-primary.pdf",
                        url)),
                stocks::Error::InvalidSchema)) {
            return 26;
        }
    }
    const auto identical = stocks::decodeProspectuses(
        200,
        list(
            "prospectuses",
            R"({"ticker":"FIX","documents":[{"type":"primary","approval_date":"2024-02-29","url":"https://www.adgm.com/globalassets/market-disclosure/content/prospectus/fixture.pdf"},{"type":"primary","approval_date":"2024-02-29","url":"https://www.adgm.com/globalassets/market-disclosure/content/prospectus/fixture.pdf"}]})"));
    if (!identical || identical->entries.size() != 1 ||
        identical->entries.front().documents.size() != 1) {
        return 49;
    }
    std::string many;
    for (unsigned i{}; i < 513; ++i) {
        if (i != 0) {
            many += ',';
        }
        many +=
            R"({"ticker":"FIX)" + std::to_string(i) +
            R"(","documents":[{"type":"primary","approval_date":"2024-02-29","url":"https://www.adgm.com/globalassets/market-disclosure/content/prospectus/fixture.pdf"}]})";
        if (i == 511) {
            const auto large = stocks::decodeProspectuses(200, list("prospectuses", many));
            if (!large || large->entries.size() != 512) {
                return 47;
            }
        }
    }
    if (!bad(list("prospectuses", many), stocks::Error::SizeLimit)) {
        return 48;
    }
    return bad(list("prospectuses", changed(entry, "2024-02-29", "2025-02-29")),
               stocks::Error::InvalidSchema) &&
                   bad(list(
                           "prospectuses",
                           changed(entry, R"("type":"primary")", R"("type":"other")")),
                       stocks::Error::InvalidSchema) &&
                   bad(list("prospectuses", changed(entry, "BRK.BC", "brk.bc")),
                       stocks::Error::InvalidSchema) &&
                   bad(list("prospectuses", std::string{entry} + "," + std::string{entry}),
                       stocks::Error::DuplicateTicker) &&
                   bad(list(
                           "prospectuses",
                           changed(entry, "fixture-supplement.pdf", "fixture-primary.pdf")),
                       stocks::Error::DuplicateDocument) &&
                   bad(R"({"prospectuses":[{"ticker":"BRK.BC","documents":[]}]})",
                       stocks::Error::InvalidSchema)
               ? 0
               : 27;
}

constexpr std::string_view actionId{"11111111-2222-4333-8444-555555555555"};

constexpr std::string_view actionRow{
    R"({"id":"11111111-2222-4333-8444-555555555555","uri":"https://api.coinbase.com/v1/tokenized-stocks/corporate-actions/11111111-2222-4333-8444-555555555555","contract_address":"0x00000000000000000000000000000000000000ab","symbol":"FIX","description":"Fixture split","status":"CORPORATE_ACTION_STATUS_ANNOUNCED","announced_at":"2024-02-29T12:00:00Z"})"};

constexpr std::string_view history{
    R"("announcements":[{"announcement_id":"123:pre","description":"Fixture first","tx_hash":"0x0000000000000000000000000000000000000000000000000000000000000001","block_number":"42","block_time":"2024-02-29T12:00:00.000Z"},{"announcement_id":"123-1","description":"Fixture second","tx_hash":"0x0000000000000000000000000000000000000000000000000000000000000002","block_number":"43","block_time":"2024-02-29T12:00:00.1Z"}])"};

auto appendFields(std::string_view object, std::string_view fields) -> std::string
{
    auto result = std::string{object};
    result.pop_back();
    result += ',';
    result += fields;
    result += '}';
    return result;
}

int actions()
{
    const stocks::MetadataPolicy policy{tokenPolicy(), "fix"};
    auto input =
        appendFields(list("corporate_actions", actionRow), R"("next_page_token":"opaque+cursor")");
    const auto result = stocks::decodeCorporateActions(200, input, policy);
    input.clear();
    if (!result || result->actions.size() != 1 || !result->nextPageToken ||
        *result->nextPageToken != "opaque+cursor" || result->actions.front().id != actionId ||
        result->actions.front().status != stocks::ActionStatus::Announced ||
        result->actions.front().appliedAt) {
        return 30;
    }
    const auto empty = stocks::decodeCorporateActions(200, "{}", policy);
    const auto bad = [&](std::string_view data, stocks::Error error) {
        const auto decoded = stocks::decodeCorporateActions(200, data, policy);
        return !decoded && decoded.error() == stocks::Failure{error};
    };
    const auto applied = appendFields(
        changed(actionRow, "_ANNOUNCED", "_APPLIED"), R"("applied_at":"2024-02-29T12:00:00.000Z")");
    const auto ready =
        stocks::decodeCorporateActions(200, list("corporate_actions", applied), policy);
    return empty && empty->actions.empty() && ready &&
                   ready->actions.front().status == stocks::ActionStatus::Applied &&
                   bad(list(
                           "corporate_actions",
                           std::string{actionRow} + "," + std::string{actionRow}),
                       stocks::Error::DuplicateAction) &&
                   bad(list("corporate_actions", changed(actionRow, "00ab", "00ac")),
                       stocks::Error::TokenMismatch) &&
                   bad(list(
                           "corporate_actions",
                           changed(
                               actionRow, "https://api.coinbase.com", "https://example.invalid")),
                       stocks::Error::InvalidSchema) &&
                   bad(list("corporate_actions", changed(actionRow, "_ANNOUNCED", "_UNSPECIFIED")),
                       stocks::Error::InvalidSchema) &&
                   bad(list(
                           "corporate_actions",
                           appendFields(actionRow, R"("applied_at":"2024-02-29T12:00:00Z")")),
                       stocks::Error::InconsistentAction) &&
                   bad(list("corporate_actions", changed(applied, "12:00:00.000Z", "11:59:59.9Z")),
                       stocks::Error::InconsistentAction)
               ? 0
               : 31;
}

int actionDetails()
{
    const stocks::ActionPolicy policy{{tokenPolicy(), "fix"}, actionId};
    const auto announced = appendFields(actionRow, history);
    const auto initial = stocks::decodeCorporateAction(200, announced, policy);
    if (!initial || initial->announcements.size() != 2 ||
        initial->announcements.front().id != "123:pre" ||
        initial->announcements.back().id != "123-1" ||
        initial->announcements.back().blockNumber != 43 || initial->multiplierBefore ||
        initial->multiplierAfter || initial->executionTransaction) {
        return 32;
    }
    const auto applied = appendFields(
        changed(announced, "_ANNOUNCED", "_APPLIED"),
        R"("applied_at":"2024-02-29T13:00:00Z","multiplier_before":1.000000000000000001,"multiplier_after":2.000000000000000002,"announcement_tx_hash":"0x0000000000000000000000000000000000000000000000000000000000000001","execution_tx_hash":"0x0000000000000000000000000000000000000000000000000000000000000002","execution_block_number":"43")");
    auto input = applied;
    const auto result = stocks::decodeCorporateAction(200, input, policy);
    input.clear();
    if (!result || !result->multiplierBefore ||
        *result->multiplierBefore != "1.000000000000000001" || !result->multiplierAfter ||
        *result->multiplierAfter != "2.000000000000000002" || !result->executionBlockNumber ||
        *result->executionBlockNumber != 43 || !result->executionTransaction ||
        !result->announcementTransaction) {
        return 33;
    }
    const auto bad = [&](std::string_view data, stocks::Error error) {
        const auto decoded = stocks::decodeCorporateAction(200, data, policy);
        return !decoded && decoded.error() == stocks::Failure{error};
    };
    auto wrong = policy;
    wrong.id = "22222222-2222-4333-8444-555555555555";
    const auto mismatch = stocks::decodeCorporateAction(200, applied, wrong);
    return !mismatch && mismatch.error() == stocks::Failure{stocks::Error::ActionMismatch} &&
                   bad(actionRow, stocks::Error::InvalidSchema) &&
                   bad(appendFields(announced, R"("multiplier_before":1)"),
                       stocks::Error::InconsistentAction) &&
                   bad(changed(applied, "1.000000000000000001", "-1"),
                       stocks::Error::InvalidSchema) &&
                   bad(changed(announced, "12:00:00.1Z", "11:59:59Z"),
                       stocks::Error::InconsistentAction) &&
                   bad(changed(announced, R"("block_number":"43")", R"("block_number":"41")"),
                       stocks::Error::InconsistentAction) &&
                   bad(changed(
                           announced,
                           R"("block_number":"43")",
                           R"("block_number":"18446744073709551616")"),
                       stocks::Error::InvalidSchema) &&
                   bad(changed(announced, "12:00:00.000Z", "12:00:00.001Z"),
                       stocks::Error::InconsistentAction) &&
                   bad(changed(applied, R"("execution_block_number":"43")", R"("ignored":"43")"),
                       stocks::Error::InconsistentAction) &&
                   bad(changed(
                           applied,
                           R"("announcement_tx_hash":"0x0000000000000000000000000000000000000000000000000000000000000001")",
                           R"("announcement_tx_hash":"0x0000000000000000000000000000000000000000000000000000000000000002")"),
                       stocks::Error::InconsistentAction)
               ? 0
               : 34;
}

int requestPlan()
{
    using stocks::ReadRequest;
    const auto catalog = ReadRequest::catalog(20, false);
    if (!catalog ||
        catalog->target() != "/v1/tokenized-stocks?page_size=20&include_zero_supply=false" ||
        ReadRequest::origin != "https://api.coinbase.com") {
        return 35;
    }
    const auto next = catalog->nextPage("A+/=&%?#");
    if (!next ||
        next->target() !=
            "/v1/tokenized-stocks?page_size=20&include_zero_supply=false&page_token=A%2B%2F%3D%26%25%3F%23") {
        return 36;
    }
    const auto again = next->nextPage("B");
    const auto decoded = next->correlate(200, R"({"tokens":[]})");
    const auto rejected = next->correlate(503, "{}");
    const auto oversized = catalog->nextPage(std::string(1024, '+'));
    if (!again ||
        again->target() !=
            "/v1/tokenized-stocks?page_size=20&include_zero_supply=false&page_token=B" ||
        !decoded || !std::holds_alternative<stocks::Catalog>(*decoded) || rejected ||
        rejected.error() != stocks::Failure{stocks::Error::UnsupportedStatus} || oversized ||
        oversized.error() != stocks::Failure{stocks::Error::SizeLimit} || catalog->nextPage("") ||
        catalog->nextPage("bad\n") || ReadRequest::catalog(0, false) ||
        ReadRequest::catalog(101, true)) {
        return 37;
    }
    const auto token = tokenPolicy();
    auto ticker = std::string{"FIX"};
    const stocks::MetadataPolicy metadataPolicy{token, ticker};
    const auto metadata = ReadRequest::metadata(metadataPolicy);
    const auto actions = ReadRequest::actions(10, metadataPolicy);
    auto id = std::string{actionId};
    const auto action = ReadRequest::action({metadataPolicy, id});
    ticker.clear();
    id.clear();
    const auto protocol = ReadRequest::protocol(token.chainId);
    const auto nav = ReadRequest::navFeed(token);
    const auto supply = ReadRequest::supply(token);
    const auto docs = ReadRequest::prospectuses();
    if (!protocol || protocol->target() != "/v1/tokenized-stocks/chains" || !nav ||
        nav->target() != "/v1/tokenized-stocks/nav-feeds" || !supply ||
        supply->target() !=
            "/v1/tokenized-stocks/total-supply/0x00000000000000000000000000000000000000ab" ||
        !metadata || metadata->target() != "/v1/tokenized-stocks/metadata/FIX" ||
        docs.target() != "/v1/tokenized-stocks/prospectuses" || !actions ||
        actions->target() != "/v1/tokenized-stocks/corporate-actions?page_size=10&ticker=FIX" ||
        !action ||
        action->target() !=
            "/v1/tokenized-stocks/corporate-actions/11111111-2222-4333-8444-555555555555" ||
        supply->nextPage("next")) {
        return 38;
    }
    const auto chain = protocol->correlate(200, list("chains", chainRow));
    const auto feed = nav->correlate(200, list("nav_feeds", feedRow));
    const auto total = supply->correlate(200, "9007199254740993.123");
    const auto meta = metadata->correlate(
        200,
        R"({"contract_address":"0x00000000000000000000000000000000000000ab","symbol":"fix","name":"Fixture"})");
    const auto documents = docs.correlate(200, "{}");
    const auto nextActions = actions->nextPage("A+B");
    const auto details = action->correlate(200, appendFields(actionRow, history));
    const auto wrong =
        action->correlate(200, appendFields(changed(actionRow, "00ab", "00ac"), history));
    const auto all = ReadRequest::actions(10);
    if (!chain || !std::holds_alternative<stocks::ProtocolContracts>(*chain) || !feed ||
        !std::holds_alternative<stocks::NavFeed>(*feed) || !total ||
        !std::holds_alternative<stocks::TotalSupply>(*total) ||
        std::get<stocks::TotalSupply>(*total).normalized != "9007199254740993.123" || !meta ||
        !std::holds_alternative<stocks::Metadata>(*meta) || !documents ||
        !std::holds_alternative<stocks::Prospectuses>(*documents) || !nextActions ||
        nextActions->target() !=
            "/v1/tokenized-stocks/corporate-actions?page_size=10&ticker=FIX&page_token=A%2BB" ||
        !details || !std::holds_alternative<stocks::CorporateActionDetails>(*details) || wrong ||
        wrong.error() != stocks::Failure{stocks::Error::TokenMismatch} || !all ||
        all->target() != "/v1/tokenized-stocks/corporate-actions?page_size=10") {
        return 39;
    }
    const auto page = nextActions->correlate(200, list("corporate_actions", actionRow));
    const auto mismatch =
        nextActions->correlate(200, list("corporate_actions", changed(actionRow, "00ab", "00ac")));
    return page && std::holds_alternative<stocks::CorporateActions>(*page) && !mismatch &&
                   mismatch.error() == stocks::Failure{stocks::Error::TokenMismatch} &&
                   !ReadRequest::metadata({token, "../FIX"}) &&
                   !ReadRequest::action({{token, "FIX"}, "../invalid"})
               ? 0
               : 40;
}

int assetReferences()
{
    using stocks::AssetError;
    using stocks::AssetKind;
    using stocks::AssetReadRequest;
    using stocks::AssetUnavailable;
    const auto token = tokenPolicy();
    std::string ticker{"BRK.Bc"};
    const auto icon = AssetReadRequest::create(AssetKind::Icon, {token, ticker});
    const auto prospectus = AssetReadRequest::create(AssetKind::Prospectus, {token, ticker});
    ticker.clear();
    if (!icon || !prospectus || icon->target() != "/v1/tokenized-stocks/images/BRK.Bc" ||
        prospectus->target() != "/v1/tokenized-stocks/prospectus/BRK.Bc") {
        return 41;
    }
    std::string location{"https://example.invalid/fixture.png"};
    const std::array<std::string_view, 1> iconLocation{location};
    const auto image = icon->correlate(302, iconLocation);
    location.clear();
    constexpr std::array<std::string_view, 1> pdfLocation{
        "https://www.adgm.com/globalassets/market-disclosure/content/prospectus/fixture.pdf"};
    const auto pdf = prospectus->correlate(302, pdfLocation);
    if (!image || !pdf || !std::holds_alternative<stocks::AssetRedirect>(*image) ||
        !std::holds_alternative<stocks::AssetRedirect>(*pdf)) {
        return 42;
    }
    const auto& reference = std::get<stocks::AssetRedirect>(*image);
    const auto& document = std::get<stocks::AssetRedirect>(*pdf);
    if (reference.token.contract != token.contract || reference.ticker != "BRK.Bc" ||
        reference.kind != AssetKind::Icon ||
        reference.location != "https://example.invalid/fixture.png" ||
        document.kind != AssetKind::Prospectus || document.location != pdfLocation.front()) {
        return 43;
    }
    const auto missing = icon->correlate(404, {});
    const auto unavailable = icon->correlate(503, {});
    const auto invalidTicker = prospectus->correlate(400, {});
    if (!missing || std::get_if<AssetUnavailable>(&*missing) == nullptr ||
        std::get<AssetUnavailable>(*missing) != AssetUnavailable::NotFound || !unavailable ||
        std::get_if<AssetUnavailable>(&*unavailable) == nullptr ||
        std::get<AssetUnavailable>(*unavailable) != AssetUnavailable::TemporarilyUnavailable ||
        !invalidTicker || std::get_if<AssetUnavailable>(&*invalidTicker) == nullptr ||
        std::get<AssetUnavailable>(*invalidTicker) != AssetUnavailable::InvalidTicker) {
        return 44;
    }
    const auto fails = [](const auto& result, AssetError error) {
        return !result && result.error() == error;
    };
    constexpr std::array<std::string_view, 2> duplicate{pdfLocation.front(), pdfLocation.front()};
    constexpr std::array<std::string_view, 1> relative{"/fixture.png"};
    constexpr std::array<std::string_view, 1> nonHttps{"http://example.invalid/fixture.png"};
    constexpr std::array<std::string_view, 1> malformed{"https://example.invalid/bad path.png"};
    constexpr std::array<std::string_view, 1> control{"https://example.invalid/fixture\r\n.png"};
    constexpr std::array<std::string_view, 1> foreign{"https://example.invalid/fixture.pdf"};
    const std::string longLocation = "https://example.invalid/" + std::string(2048, 'x');
    const std::array<std::string_view, 1> oversized{longLocation};
    return fails(icon->correlate(302, {}), AssetError::InvalidLocation) &&
                   fails(prospectus->correlate(302, duplicate), AssetError::InvalidLocation) &&
                   fails(icon->correlate(302, relative), AssetError::InvalidLocation) &&
                   fails(icon->correlate(302, nonHttps), AssetError::InvalidLocation) &&
                   fails(icon->correlate(302, malformed), AssetError::InvalidLocation) &&
                   fails(icon->correlate(302, control), AssetError::InvalidLocation) &&
                   fails(icon->correlate(302, oversized), AssetError::InvalidLocation) &&
                   fails(prospectus->correlate(302, foreign), AssetError::InvalidLocation) &&
                   fails(prospectus->correlate(404, pdfLocation), AssetError::UnexpectedLocation) &&
                   fails(icon->correlate(301, {}), AssetError::UnsupportedStatus) &&
                   fails(icon->correlate(400, {}), AssetError::UnsupportedStatus) &&
                   fails(prospectus->correlate(503, {}), AssetError::UnsupportedStatus) &&
                   fails(
                       AssetReadRequest::create(AssetKind::Icon, {token, "../BRK.Bc"}),
                       AssetError::InvalidPolicy) &&
                   fails(
                       AssetReadRequest::create(static_cast<AssetKind>(99), {token, "FIX"}),
                       AssetError::InvalidPolicy)
               ? 0
               : 45;
}

int catalogSequence()
{
    using stocks::CatalogPageInput;
    using stocks::CatalogSequenceError;
    using stocks::CatalogSequenceFailure;
    auto first = body(row);
    first.pop_back();
    first += R"(,"next_page_token":"opaque+cursor"})";
    auto second = body(change("00ab", "00ac"));
    const auto terminal = stocks::decodeCatalogSequence(std::array{
        CatalogPageInput{200, first, ""}, CatalogPageInput{200, second, "opaque+cursor"}});
    if (!terminal || terminal->pageCount != 2 || terminal->tokens.size() != 2 ||
        terminal->nextPageToken || terminal->tokens[0].contract == terminal->tokens[1].contract ||
        terminal->tokens[1].contract.toHex() != "0x00000000000000000000000000000000000000ac") {
        return 70;
    }
    const auto partial =
        stocks::decodeCatalogSequence(std::array{CatalogPageInput{200, first, ""}});
    if (!partial || partial->nextPageToken != "opaque+cursor") {
        return 71;
    }
    const auto bad = [](const auto& pages, CatalogSequenceError error) {
        const auto result = stocks::decodeCatalogSequence(pages);
        return !result && result.error() == CatalogSequenceFailure{error};
    };
    if (!bad(std::array<CatalogPageInput, 0>{}, CatalogSequenceError::PageLimit) ||
        !bad(
            std::array<CatalogPageInput, stocks::maximumCatalogPages + 1>{},
            CatalogSequenceError::PageLimit) ||
        !bad(
            std::array{CatalogPageInput{200, first, "wrong"}},
            CatalogSequenceError::CursorMismatch) ||
        !bad(
            std::array{CatalogPageInput{200, first, ""}, CatalogPageInput{200, second, "wrong"}},
            CatalogSequenceError::CursorMismatch) ||
        !bad(
            std::array{CatalogPageInput{200, second, ""}, CatalogPageInput{200, first, ""}},
            CatalogSequenceError::CursorMismatch) ||
        !bad(
            std::array{
                CatalogPageInput{200, first, ""},
                CatalogPageInput{200, body(row), "opaque+cursor"}},
            CatalogSequenceError::DuplicateContract)) {
        return 72;
    }
    constexpr std::string_view repeat{R"({"tokens":[],"next_page_token":"opaque+cursor"})"};
    if (!bad(
            std::array{
                CatalogPageInput{200, first, ""}, CatalogPageInput{200, repeat, "opaque+cursor"}},
            CatalogSequenceError::RepeatedCursor)) {
        return 73;
    }
    constexpr std::string_view next{R"({"tokens":[],"next_page_token":"b"})"};
    if (!bad(
            std::array{
                CatalogPageInput{200, first, ""},
                CatalogPageInput{200, next, "opaque+cursor"},
                CatalogPageInput{200, repeat, "b"}},
            CatalogSequenceError::RepeatedCursor)) {
        return 74;
    }
    constexpr std::string_view empty{R"({"tokens":[],"next_page_token":""})"};
    const auto complete = stocks::decodeCatalogSequence(std::array{
        CatalogPageInput{200, first, ""}, CatalogPageInput{200, empty, "opaque+cursor"}});
    const auto remote = stocks::decodeCatalogSequence(
        std::array{CatalogPageInput{200, first, ""}, CatalogPageInput{503, "{}", "opaque+cursor"}});
    const auto malformed = stocks::decodeCatalogSequence(std::array{
        CatalogPageInput{200, first, ""}, CatalogPageInput{200, "null", "opaque+cursor"}});
    if (!complete || !complete->nextPageToken || !complete->nextPageToken->empty() || remote ||
        remote.error() !=
            CatalogSequenceFailure{stocks::Failure{stocks::Error::UnsupportedStatus}} ||
        malformed ||
        malformed.error() !=
            CatalogSequenceFailure{stocks::Failure{stocks::Error::InvalidSchema}}) {
        return 75;
    }
    first.clear();
    second.clear();
    return terminal->tokens.front().symbol == "FIX" &&
                   terminal->tokens.back().totalSupply == "9007199254740993.123456" &&
                   partial->nextPageToken == "opaque+cursor"
               ? 0
               : 76;
}

int actionSequence()
{
    using stocks::CorporateActionPageInput;
    using stocks::CorporateActionSequenceError;
    using stocks::CorporateActionSequenceFailure;
    const stocks::MetadataPolicy policy{tokenPolicy(), "fix"};
    auto first =
        appendFields(list("corporate_actions", actionRow), R"("next_page_token":"cursor-a")");
    auto distinct = std::string{actionRow};
    const auto secondId = "22222222-2222-4333-8444-555555555555";
    for (auto position = distinct.find(actionId); position != std::string::npos;
         position = distinct.find(actionId, position + actionId.size())) {
        distinct.replace(position, actionId.size(), secondId);
    }
    auto second = list("corporate_actions", distinct);
    const auto sequence = stocks::decodeCorporateActionSequence(
        std::array{
            CorporateActionPageInput{200, first, ""},
            CorporateActionPageInput{200, second, "cursor-a"}},
        policy);
    if (!sequence || sequence->pageCount != 2 || sequence->actions.size() != 2 ||
        sequence->nextPageToken || sequence->actions.front().id != actionId ||
        sequence->actions.back().id != secondId ||
        sequence->actions.front().contract != sequence->actions.back().contract) {
        return 77;
    }
    const auto bad = [&](const auto& pages, CorporateActionSequenceError error) {
        const auto result = stocks::decodeCorporateActionSequence(pages, policy);
        return !result && result.error() == CorporateActionSequenceFailure{error};
    };
    if (!bad(std::array<CorporateActionPageInput, 0>{}, CorporateActionSequenceError::PageLimit) ||
        !bad(
            std::array<CorporateActionPageInput, stocks::maximumCorporateActionPages + 1>{},
            CorporateActionSequenceError::PageLimit) ||
        !bad(
            std::array{CorporateActionPageInput{200, first, "wrong"}},
            CorporateActionSequenceError::CursorMismatch) ||
        !bad(
            std::array{
                CorporateActionPageInput{200, first, ""},
                CorporateActionPageInput{200, second, "wrong"}},
            CorporateActionSequenceError::CursorMismatch) ||
        !bad(
            std::array{
                CorporateActionPageInput{200, second, ""},
                CorporateActionPageInput{200, first, ""}},
            CorporateActionSequenceError::CursorMismatch) ||
        !bad(
            std::array{
                CorporateActionPageInput{200, first, ""},
                CorporateActionPageInput{200, list("corporate_actions", actionRow), "cursor-a"}},
            CorporateActionSequenceError::DuplicateAction)) {
        return 78;
    }
    constexpr std::string_view cycle{R"({"corporate_actions":[],"next_page_token":"cursor-a"})"};
    constexpr std::string_view next{R"({"corporate_actions":[],"next_page_token":"cursor-b"})"};
    if (!bad(
            std::array{
                CorporateActionPageInput{200, first, ""},
                CorporateActionPageInput{200, cycle, "cursor-a"}},
            CorporateActionSequenceError::RepeatedCursor) ||
        !bad(
            std::array{
                CorporateActionPageInput{200, first, ""},
                CorporateActionPageInput{200, next, "cursor-a"},
                CorporateActionPageInput{200, cycle, "cursor-b"}},
            CorporateActionSequenceError::RepeatedCursor)) {
        return 79;
    }
    const auto wrongToken = list("corporate_actions", changed(distinct, "00ab", "00ac"));
    const auto mismatch = stocks::decodeCorporateActionSequence(
        std::array{
            CorporateActionPageInput{200, first, ""},
            CorporateActionPageInput{200, wrongToken, "cursor-a"}},
        policy);
    const auto unrestricted = stocks::decodeCorporateActionSequence(std::array{
        CorporateActionPageInput{200, first, ""},
        CorporateActionPageInput{200, wrongToken, "cursor-a"}});
    const auto remote = stocks::decodeCorporateActionSequence(
        std::array{
            CorporateActionPageInput{200, first, ""},
            CorporateActionPageInput{503, "{}", "cursor-a"}},
        policy);
    constexpr std::string_view empty{R"({"corporate_actions":[],"next_page_token":""})"};
    const auto complete = stocks::decodeCorporateActionSequence(
        std::array{
            CorporateActionPageInput{200, first, ""},
            CorporateActionPageInput{200, empty, "cursor-a"}},
        policy);
    const auto partial = stocks::decodeCorporateActionSequence(
        std::array{CorporateActionPageInput{200, first, ""}}, policy);
    first.clear();
    second.clear();
    distinct.clear();
    return !mismatch &&
                   mismatch.error() == CorporateActionSequenceFailure{stocks::Failure{
                                           stocks::Error::TokenMismatch}} &&
                   unrestricted && unrestricted->actions.size() == 2 && !remote &&
                   remote.error() == CorporateActionSequenceFailure{stocks::Failure{
                                         stocks::Error::UnsupportedStatus}} &&
                   complete && complete->nextPageToken && complete->nextPageToken->empty() &&
                   partial && partial->nextPageToken == "cursor-a" &&
                   sequence->actions.back().id == secondId
               ? 0
               : 80;
}

int run(std::string_view scenario)
{
    if (scenario == "action-sequence") {
        return actionSequence();
    }
    if (scenario == "catalog-sequence") {
        return catalogSequence();
    }
    if (scenario == "asset-references") {
        return assetReferences();
    }
    if (scenario == "request-plan") {
        return requestPlan();
    }
    if (scenario == "actions") {
        return actions();
    }
    if (scenario == "action-details") {
        return actionDetails();
    }
    if (scenario == "metadata") {
        return metadata();
    }
    if (scenario == "prospectuses") {
        return prospectuses();
    }
    if (scenario == "protocol") {
        return protocol();
    }
    if (scenario == "nav-feed") {
        return navFeed();
    }
    if (scenario == "supply-read") {
        return supplyRead();
    }
    if (scenario == "atomic-supply") {
        return atomicSupply();
    }
    if (scenario == "supply") {
        return supply();
    }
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
