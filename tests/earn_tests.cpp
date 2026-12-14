#include <algorithm>
#include <array>
#include <cstdint>
#include <span>
#include <optional>
#include <string>
#include <string_view>
#include <variant>

import onchain.core;
import onchain.base.earn;
import onchain.encoding.json;
import onchain.encoding.abi;
import onchain.evm.contract;
import onchain.base.finality;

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

int queueRead()
{
    namespace core = onchain::core;
    namespace abi = onchain::encoding::abi;
    namespace finality = onchain::base::finality;
    using E = earn::VaultReadError;
    using C = earn::ValueComparison;
    auto selected = policy();
    selected.provider = earn::Provider::Upshift;
    selected.vault = core::Address::fromHex("0x0000000000000000000000000000000000000033").value();
    const auto chain = core::UInt256::fromDecimal("8453").value();
    core::Hash256::Bytes hash{};
    hash.back() = 1;
    const finality::BlockPosition block{chain, 42, core::Hash256{hash}};
    const auto plan = earn::prepareQueueRead(selected, block);
    if (!plan) {
        return 101;
    }
    constexpr std::array<std::array<std::uint8_t, 4>, 7> selectors{
        {{0x38, 0xd5, 0x2e, 0x0f},
         {0xf5, 0xae, 0x49, 0x7a},
         {0x31, 0x3c, 0xe5, 0x67},
         {0x31, 0x3c, 0xe5, 0x67},
         {0x60, 0xda, 0x3e, 0x83},
         {0xe9, 0xf2, 0x83, 0x8e},
         {0x24, 0xe8, 0x6d, 0x67}}};
    constexpr std::array methods{
        earn::QueueReadMethod::Asset,
        earn::QueueReadMethod::Share,
        earn::QueueReadMethod::AssetDecimals,
        earn::QueueReadMethod::ShareDecimals,
        earn::QueueReadMethod::DepositsPaused,
        earn::QueueReadMethod::WithdrawalsPaused,
        earn::QueueReadMethod::LagDuration};
    for (std::size_t i{}; i < plan->size(); ++i) {
        const auto& item = (*plan)[i];
        if (item.method != methods[i] || item.block != block || item.call.target.chainId != chain ||
            item.call.target.address != (i == 2   ? selected.asset
                                         : i == 3 ? selected.share
                                                  : selected.vault) ||
            !std::ranges::equal(item.call.calldata, selectors[i])) {
            return 102;
        }
    }
    const auto number = [](std::string_view value) {
        return core::UInt256::fromDecimal(value).value();
    };
    const auto encode = [](const abi::Value& value) {
        return abi::encode(std::span{&value, 1}).value();
    };
    const std::array data{
        encode(selected.asset),
        encode(selected.share),
        encode(number("6")),
        encode(number("18")),
        encode(false),
        encode(true),
        encode(number("259200"))};
    const std::array replies{
        earn::QueueReadReply{(*plan)[0], data[0]},
        earn::QueueReadReply{(*plan)[1], data[1]},
        earn::QueueReadReply{(*plan)[2], data[2]},
        earn::QueueReadReply{(*plan)[3], data[3]},
        earn::QueueReadReply{(*plan)[4], data[4]},
        earn::QueueReadReply{(*plan)[5], data[5]},
        earn::QueueReadReply{(*plan)[6], data[6]}};
    const auto observed = earn::confirmQueueRead(selected, block, replies);
    if (!observed || observed->block != block || observed->vault != selected.vault ||
        observed->asset != selected.asset || observed->share != selected.share ||
        observed->assetDecimals != 6 || observed->shareDecimals != 18 || observed->depositsPaused ||
        !observed->withdrawalsPaused || observed->lagSeconds != number("259200")) {
        return 103;
    }
    auto queued = change("morpho", "upshift");
    queued.replace(queued.find("synchronous"), 11, "queued");
    const auto oldVault = std::string{"\"vaultAddress\":\""} + selected.share.toHex() + "\"";
    const auto newVault = std::string{"\"vaultAddress\":\""} + selected.vault.toHex() + "\"";
    const auto location = queued.find(oldVault);
    if (location == std::string::npos) {
        return 104;
    }
    queued.replace(location, oldVault.size(), newVault);
    const auto equal = earn::compareQueueRead(
        200,
        detail(append(
            queued,
            R"("depositsPaused":false,"withdrawalsPaused":true,"redemptionLagSeconds":"259200")")),
        selected,
        block,
        replies);
    const auto mixed = earn::compareQueueRead(
        200,
        detail(append(queued, R"("depositsPaused":true,"redemptionLagSeconds":"0")")),
        selected,
        block,
        replies);
    if (!equal || equal->depositsPaused != C::Equal || equal->withdrawalsPaused != C::Equal ||
        equal->lagSeconds != C::Equal || !mixed || mixed->depositsPaused != C::Different ||
        mixed->withdrawalsPaused != C::Unavailable || mixed->lagSeconds != C::Different) {
        return 105;
    }
    const auto rejects = [](const auto& value, earn::VaultReadFailure error) {
        return !value && value.error() == error;
    };
    auto wrong = selected;
    wrong.share = selected.vault;
    if (!rejects(earn::prepareQueueRead(wrong, block), E::InvalidPolicy) ||
        !rejects(earn::prepareQueueRead(policy(), block), E::InvalidPolicy) ||
        !rejects(
            earn::prepareQueueRead(selected, {number("84532"), 42, block.hash}), E::InvalidBlock) ||
        !rejects(
            earn::confirmQueueRead(selected, block, std::span{replies}.first(6)),
            E::ObservationMismatch)) {
        return 106;
    }
    auto changed = (*plan)[6];
    changed.block.number += 1;
    const auto replace = [&](std::size_t index, const earn::QueueReadReply& replacement) {
        return std::array{
            index == 0 ? replacement : replies[0],
            index == 1 ? replacement : replies[1],
            index == 2 ? replacement : replies[2],
            index == 3 ? replacement : replies[3],
            index == 4 ? replacement : replies[4],
            index == 5 ? replacement : replies[5],
            index == 6 ? replacement : replies[6]};
    };
    const auto changedBlock = replace(6, {changed, data[6]});
    const auto wrongShare = replace(1, {(*plan)[1], data[0]});
    const auto wrongDecimals = replace(2, {(*plan)[2], data[3]});
    const auto nonBool = replace(4, {(*plan)[4], data[2]});
    const auto shortLag = replace(6, {(*plan)[6], std::span{data[6]}.first(31)});
    if (!rejects(earn::confirmQueueRead(selected, block, changedBlock), E::ObservationMismatch) ||
        !rejects(earn::confirmQueueRead(selected, block, wrongShare), E::ShareMismatch) ||
        !rejects(earn::confirmQueueRead(selected, block, wrongDecimals), E::DecimalsMismatch) ||
        earn::confirmQueueRead(selected, block, nonBool) ||
        earn::confirmQueueRead(selected, block, shortLag)) {
        return 107;
    }
    return 0;
}

int vaultRead()
{
    namespace core = onchain::core;
    namespace abi = onchain::encoding::abi;
    namespace finality = onchain::base::finality;
    const auto expected = policy();
    const auto chain = core::UInt256::fromQuantity("0x2105").value();
    core::Hash256::Bytes hashBytes{};
    hashBytes.back() = 1;
    const finality::BlockPosition block{chain, 42, core::Hash256{hashBytes}};
    auto plan = earn::prepareVaultRead(expected, block);
    if (!plan) {
        return 60;
    }
    constexpr std::array<std::array<std::uint8_t, 4>, 6> selectors{
        {{0x38, 0xd5, 0x2e, 0x0f},
         {0x31, 0x3c, 0xe5, 0x67},
         {0x31, 0x3c, 0xe5, 0x67},
         {0x01, 0xe1, 0xd1, 0x14},
         {0x18, 0x16, 0x0d, 0xdd},
         {0x07, 0xa2, 0xd1, 0x3a}}};
    for (std::size_t i{}; i < plan->size(); ++i) {
        const auto& read = (*plan)[i];
        if (read.block != block || read.call.target.chainId != chain ||
            read.call.target.address != (i == 1 ? expected.asset : expected.vault) ||
            read.call.calldata.size() != (i == 5 ? 36 : 4) ||
            !std::ranges::equal(std::span{read.call.calldata}.first(4), selectors[i])) {
            return 61;
        }
    }
    const auto number = [](std::string_view value) {
        return core::UInt256::fromDecimal(value).value();
    };
    const auto encode = [](const abi::Value& value) {
        return abi::encode(std::span{&value, 1}).value();
    };
    if (!std::ranges::equal(
            std::span{(*plan)[5].call.calldata}.subspan(4),
            number("1000000000000000000").bytes())) {
        return 62;
    }
    std::array data{
        encode(expected.asset),
        encode(number("6")),
        encode(number("18")),
        encode(number("1000061")),
        encode(number("1000000000000000000")),
        encode(number("1000060"))};
    std::array replies{
        earn::VaultReadReply{(*plan)[0], data[0]},
        earn::VaultReadReply{(*plan)[1], data[1]},
        earn::VaultReadReply{(*plan)[2], data[2]},
        earn::VaultReadReply{(*plan)[3], data[3]},
        earn::VaultReadReply{(*plan)[4], data[4]},
        earn::VaultReadReply{(*plan)[5], data[5]}};
    const auto result = earn::confirmVaultRead(expected, block, replies);
    if (!result || result->block != block || result->asset != expected.asset ||
        result->vault != expected.vault || result->assetDecimals != 6 ||
        result->shareDecimals != 18 || result->totalAssets != number("1000061") ||
        result->totalSupply != number("1000000000000000000") ||
        result->assetsPerWholeShare != number("1000060")) {
        return 63;
    }
    const auto full = detail(append(
        row,
        R"("sharePrice":"1000060","totalAssets":"1000061","totalSupply":"1000000000000000000")"));
    const auto equal = earn::compareVaultRead(200, full, expected, block, replies);
    const auto mixed = earn::compareVaultRead(
        200,
        detail(append(row, R"("sharePrice":"1000061","totalSupply":"0")")),
        expected,
        block,
        replies);
    using C = earn::ValueComparison;
    if (!equal || equal->totalAssets != C::Equal || equal->totalSupply != C::Equal ||
        equal->sharePrice != C::Equal || !mixed || mixed->totalAssets != C::Unavailable ||
        mixed->totalSupply != C::Different || mixed->sharePrice != C::Different ||
        earn::compareVaultRead(404, "{}", expected, block, replies)) {
        return 64;
    }
    const auto rejects = [](const auto& value, earn::VaultReadFailure error) {
        return !value && value.error() == error;
    };
    using E = earn::VaultReadError;
    auto wrong = expected;
    wrong.shareDecimals = 78;
    if (!rejects(earn::prepareVaultRead(wrong, block), E::InvalidPolicy)) {
        return 65;
    }
    wrong = expected;
    wrong.provider = earn::Provider::Upshift;
    if (!rejects(earn::prepareVaultRead(wrong, block), E::InvalidPolicy) ||
        !rejects(
            earn::prepareVaultRead(expected, {chain, 42, core::Hash256{core::Hash256::Bytes{}}}),
            E::InvalidBlock) ||
        !rejects(
            earn::prepareVaultRead(expected, {number("84532"), 42, block.hash}), E::InvalidBlock) ||
        !rejects(
            earn::confirmVaultRead(expected, block, std::span{replies}.first(5)),
            E::ObservationMismatch)) {
        return 66;
    }
    const auto replace = [&](std::size_t index, const earn::VaultReadReply& reply) {
        return std::array{
            index == 0 ? reply : replies[0],
            index == 1 ? reply : replies[1],
            index == 2 ? reply : replies[2],
            index == 3 ? reply : replies[3],
            index == 4 ? reply : replies[4],
            index == 5 ? reply : replies[5]};
    };
    auto altered = *plan;
    altered[5].call.calldata.back() ^= 1;
    if (!rejects(
            earn::confirmVaultRead(expected, block, replace(5, {altered[5], data[5]})),
            E::ObservationMismatch)) {
        return 67;
    }
    altered = *plan;
    altered[3].block.number += 1;
    if (!rejects(
            earn::confirmVaultRead(expected, block, replace(3, {altered[3], data[3]})),
            E::ObservationMismatch)) {
        return 68;
    }
    const auto wrongAsset = encode(expected.vault);
    const auto wrongDecimals = encode(number("7"));
    if (!rejects(
            earn::confirmVaultRead(expected, block, replace(0, {(*plan)[0], wrongAsset})),
            E::AssetMismatch)) {
        return 69;
    }
    if (!rejects(
            earn::confirmVaultRead(expected, block, replace(1, {(*plan)[1], wrongDecimals})),
            E::DecimalsMismatch)) {
        return 70;
    }
    return earn::confirmVaultRead(
               expected, block, replace(4, {(*plan)[4], std::span{data[4]}.first(31)}))
               ? 71
               : 0;
}

int metricsAge()
{
    using State = earn::MetricAgeState;
    using Error = earn::MetricAgeError;
    constexpr earn::MetricAgePolicy clock{1709251200, 1, 0};
    const auto matches =
        [](const earn::MetricAge& age, State state, std::optional<std::uint64_t> seconds = {}) {
            return age.state == state && age.ageSeconds == seconds;
        };
    const auto absent = earn::assessMetricsAge({}, clock);
    if (!absent || !matches(absent->apy, State::Unavailable) ||
        !matches(absent->tvlUsd, State::Unavailable) ||
        !matches(absent->tvlUnderlying, State::Unavailable)) {
        return 110;
    }
    const auto decoded = earn::decodeVault(
        200,
        detail(change(
            R"("metrics":{"ignored":true})",
            R"("metrics":{"apy":{"oneHour":{"totalBps":0,"baseBps":0,"rewardBps":0},"updatedAt":"2024-02-29T23:59:59Z"},"tvlUsd":"0","tvlUpdatedAt":"2024-02-29T23:59:59Z"})")),
        policy());
    if (!decoded) {
        return 111;
    }
    const auto actual = earn::assessMetricsAge(decoded->metrics, clock);
    if (!actual || !matches(actual->apy, State::WithinAgeLimit, 1) ||
        !matches(actual->tvlUsd, State::Stale, 1) ||
        !matches(actual->tvlUnderlying, State::Unavailable)) {
        return 112;
    }
    auto metrics = decoded->metrics;
    metrics->apy->updatedAt.reset();
    metrics->tvlUpdatedAt = "2024-03-01T00:00:01Z";
    metrics->tvlUnderlying = onchain::core::UInt256{};
    const auto future = earn::assessMetricsAge(metrics, clock);
    if (!future || !matches(future->apy, State::MissingTimestamp) ||
        !matches(future->tvlUsd, State::FutureTimestamp) ||
        !matches(future->tvlUnderlying, State::FutureTimestamp)) {
        return 113;
    }
    metrics->apy->oneHour.reset();
    metrics->apy->updatedAt = "2024-03-01T00:00:00Z";
    metrics->tvlUpdatedAt = *metrics->apy->updatedAt;
    const auto same = earn::assessMetricsAge(metrics, clock);
    if (!same || !matches(same->apy, State::Unavailable) ||
        !matches(same->tvlUsd, State::WithinAgeLimit, 0) ||
        !matches(same->tvlUnderlying, State::WithinAgeLimit, 0)) {
        return 114;
    }
    metrics->apy->updatedAt = "2025-02-29T00:00:00Z";
    const auto invalid = earn::assessMetricsAge(metrics, clock);
    if (invalid || invalid.error() != Error::InvalidTimestamp) {
        return 115;
    }
    metrics->apy.reset();
    metrics->tvlUpdatedAt = "0001-01-01T00:00:00Z";
    const auto ancient = earn::assessMetricsAge(metrics, {0, 0, 0});
    if (!ancient || !matches(ancient->tvlUsd, State::Stale, 62135596800ULL)) {
        return 116;
    }
    metrics->tvlUpdatedAt = "9999-12-31T23:59:59Z";
    const auto last = earn::assessMetricsAge(metrics, {253402300799ULL, 0, 0});
    const auto outOfRange = earn::assessMetricsAge(metrics, {253402300800ULL, 0, 0});
    if (!last || !matches(last->tvlUsd, State::WithinAgeLimit, 0) || outOfRange ||
        outOfRange.error() != Error::InvalidReferenceTime) {
        return 117;
    }
    metrics->tvlUpdatedAt.reset();
    const auto missing = earn::assessMetricsAge(metrics, clock);
    return missing && matches(missing->tvlUsd, State::MissingTimestamp) &&
                   matches(missing->tvlUnderlying, State::MissingTimestamp)
               ? 0
               : 118;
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

constexpr std::string_view positionRow{
    R"({"vaultId":"11111111-2222-4333-8444-555555555555","address":"0x0000000000000000000000000000000000000033","network":"base","asset":{"address":"0x0000000000000000000000000000000000000011","symbol":"ASSET","decimals":6},"share":{"address":"0x0000000000000000000000000000000000000022","symbol":"SHARE","decimals":18},"shares":"0","assets":"0"})"};

constexpr std::string_view earningsRow{
    R"({"vaultId":"11111111-2222-4333-8444-555555555555","address":"0x0000000000000000000000000000000000000033","network":"base","period":"7d","earningsAvailable":false,"claimableRewards":[],"periodReturn":{"available":false,"start":"2026-11-27T19:00:00Z","end":"2026-12-04T19:00:00Z"},"currentValue":{"token":{"address":"0x0000000000000000000000000000000000000011","symbol":"ASSET","decimals":6},"amount":"0"}})"};

constexpr std::string_view amount{
    R"({"token":{"address":"0x0000000000000000000000000000000000000011","symbol":"ASSET","decimals":6},"amount":"-12","amountUsd":"-0.000012"})"};

auto replace(std::string_view input, std::string_view before, std::string_view after) -> std::string
{
    std::string result{input};
    result.replace(result.find(before), before.size(), after);
    return result;
}

auto wallet() -> onchain::core::Address
{
    return onchain::core::Address::fromHex("0x0000000000000000000000000000000000000033").value();
}

int positions()
{
    const auto expected = policy();
    const auto owner = wallet();
    const auto zero = earn::decodePosition(200, positionRow, owner, expected);
    if (!zero || zero->shares.toDecimal() != "0" || zero->assets.toDecimal() != "0" ||
        zero->assetsAfterFee || zero->rewardsAvailable || zero->claimableRewards) {
        return 20;
    }
    const auto complete = earn::decodePosition(
        200, append(positionRow, R"("rewardsAvailable":true)"), owner, expected);
    if (!complete || !complete->rewardsAvailable || !*complete->rewardsAvailable ||
        !complete->claimableRewards || !complete->claimableRewards->empty()) {
        return 21;
    }
    const auto unavailable = earn::decodePosition(
        200,
        append(positionRow, R"("rewardsAvailable":false,"claimableRewards":[])"),
        owner,
        expected);
    if (!unavailable || !unavailable->rewardsAvailable || *unavailable->rewardsAvailable ||
        unavailable->claimableRewards) {
        return 22;
    }
    auto queued = expected;
    queued.provider = earn::Provider::Upshift;
    const auto positive = replace(positionRow, R"("assets":"0")", R"("assets":"12")");
    const auto net =
        earn::decodePosition(200, append(positive, R"("assetsAfterFee":"11")"), owner, queued);
    if (!net || !net->assetsAfterFee || net->assetsAfterFee->toDecimal() != "11") {
        return 23;
    }
    const auto invalidNet =
        earn::decodePosition(200, append(positive, R"("assetsAfterFee":"13")"), owner, queued);
    const auto morphoNet =
        earn::decodePosition(200, append(positive, R"("assetsAfterFee":"11")"), owner, expected);
    const auto wrong = earn::decodePosition(200, positionRow, expected.asset, expected);
    const auto invalidToken = earn::decodePosition(
        200, replace(positionRow, R"("decimals":18)", R"("decimals":6)"), owner, expected);
    const auto malformed = earn::decodePosition(
        200, replace(positionRow, R"("shares":"0")", R"("shares":"-1")"), owner, expected);
    if (invalidNet || invalidNet.error() != earn::Failure{earn::Error::InconsistentVault} ||
        morphoNet || morphoNet.error() != earn::Failure{earn::Error::InconsistentVault} || wrong ||
        wrong.error() != earn::Failure{earn::Error::WalletMismatch} || invalidToken ||
        invalidToken.error() != earn::Failure{earn::Error::VaultMismatch} || malformed ||
        malformed.error() != earn::Failure{earn::Error::InvalidSchema}) {
        return 24;
    }
    const std::array allowed{expected};
    const auto page = earn::decodePositions(
        200,
        R"({"positions":[)" + std::string{positionRow} + R"(],"nextPageToken":"next"})",
        owner,
        allowed);
    const auto absent = earn::decodePositions(200, R"({"positions":[]})", owner, allowed);
    const auto duplicate = earn::decodePositions(
        200,
        R"({"positions":[)" + std::string{positionRow} + "," + std::string{positionRow} + "]}",
        owner,
        allowed);
    const auto unknown = earn::decodePositions(
        200, R"({"positions":[)" + std::string{positionRow} + "]}", owner, {});
    const std::array repeated{expected, expected};
    const auto invalidPolicy = earn::decodePositions(200, R"({"positions":[]})", owner, repeated);
    return page && page->positions.size() == 1 && page->nextPageToken &&
                   *page->nextPageToken == "next" && absent && absent->positions.empty() &&
                   !duplicate && duplicate.error() == earn::Failure{earn::Error::DuplicateVault} &&
                   !unknown && unknown.error() == earn::Failure{earn::Error::VaultMismatch} &&
                   !invalidPolicy &&
                   invalidPolicy.error() == earn::Failure{earn::Error::InvalidPolicy}
               ? 0
               : 25;
}

int positionObservation()
{
    const auto owner = wallet();
    auto queued = policy();
    queued.provider = earn::Provider::Upshift;
    const auto gross = replace(positionRow, R"("assets":"0")", R"("assets":"12")");
    auto input = append(gross, R"("assetsAfterFee":"11")");
    const auto net = earn::decodePositionObservation(200, input, owner, queued);
    const auto absent = earn::decodePositionObservation(200, positionRow, owner, queued);
    const auto zero = earn::decodePositionObservation(
        200, append(positionRow, R"("assetsAfterFee":"0")"), owner, queued);
    const auto excessive = earn::decodePositionObservation(
        200, append(gross, R"("assetsAfterFee":"13")"), owner, queued);
    if (!net || !net->grossNetDifference || net->grossNetDifference->toDecimal() != "1" ||
        !absent || absent->grossNetDifference || !zero || !zero->grossNetDifference ||
        zero->grossNetDifference->toDecimal() != "0" || excessive ||
        excessive.error() != earn::Failure{earn::Error::InconsistentVault}) {
        return 90;
    }
    constexpr std::string_view maximum{
        "115792089237316195423570985008687907853269984665640564039457584007913129639935"};
    const auto extreme = earn::decodePositionObservation(
        200,
        append(
            replace(positionRow, R"("assets":"0")", R"("assets":")" + std::string{maximum} + '"'),
            R"("assetsAfterFee":"0")"),
        owner,
        queued);
    if (!extreme || !extreme->grossNetDifference ||
        extreme->grossNetDifference->toDecimal() != maximum) {
        return 91;
    }
    auto second = policy();
    std::string secondId{"22222222-2222-4333-8444-555555555555"};
    second.id = secondId;
    const std::array allowed{second, queued};
    auto pageBody = R"({"positions":[)" + input + R"(],"nextPageToken":"next"})";
    const auto partial = earn::decodePositionsObservation(200, pageBody, owner, allowed);
    const auto empty = earn::decodePositionsObservation(200, R"({"positions":[]})", owner, allowed);
    const auto both = earn::decodePositionsObservation(
        200,
        R"({"positions":[)" + input + "," + replace(positionRow, queued.id, secondId) + "]}",
        owner,
        allowed);
    const auto duplicate = earn::decodePositionsObservation(
        200, R"({"positions":[)" + input + "," + input + "]}", owner, allowed);
    const auto remote = earn::decodePositionsObservation(503, "{}", owner, allowed);
    const auto invalid = earn::decodePositionsObservation(
        200, R"({"positions":[]})", owner, std::array{queued, queued});
    if (!partial || partial->positions.size() != 1 || partial->missingVaultIds.size() != 1 ||
        partial->missingVaultIds.front() != secondId || partial->nextPageToken != "next" ||
        !empty || empty->missingVaultIds.size() != 2 ||
        empty->missingVaultIds.front() != secondId || empty->missingVaultIds.back() != queued.id ||
        !both || !both->missingVaultIds.empty() || both->positions.size() != 2 ||
        both->positions.back().grossNetDifference || duplicate ||
        duplicate.error() != earn::Failure{earn::Error::DuplicateVault} || remote ||
        remote.error() != earn::Failure{earn::Error::UnsupportedStatus} || invalid ||
        invalid.error() != earn::Failure{earn::Error::InvalidPolicy}) {
        return 92;
    }
    input.clear();
    pageBody.clear();
    secondId.clear();
    return partial->missingVaultIds.front() == "22222222-2222-4333-8444-555555555555" &&
                   partial->positions.front().position.vaultId == queued.id &&
                   partial->positions.front().grossNetDifference == net->grossNetDifference &&
                   net->position.assetsAfterFee->toDecimal() == "11"
               ? 0
               : 93;
}

int earnings()
{
    const earn::EarningsPolicy expected{wallet(), policy(), earn::Period::SevenDays, {}, {}};
    const auto absent = earn::decodeEarnings(200, earningsRow, expected);
    if (!absent || absent->earningsAvailable || absent->returnToDate || !absent->periodReturn ||
        absent->periodReturn->available || absent->periodReturn->amount || !absent->currentValue ||
        absent->currentValue->magnitude.toDecimal() != "0" || !absent->claimableRewards ||
        !absent->claimableRewards->empty()) {
        return 26;
    }
    auto positive =
        replace(earningsRow, R"("earningsAvailable":false)", R"("earningsAvailable":true)");
    positive = replace(
        positive, R"("available":false)", R"("available":true,"amount":)" + std::string{amount});
    positive = append(
        positive,
        R"("returnToDate":)" + std::string{amount} + R"(,"fetchedAt":"2026-12-04T19:00:00Z")");
    const auto signedReturn = earn::decodeEarnings(200, positive, expected);
    if (!signedReturn || !signedReturn->returnToDate || !signedReturn->returnToDate->negative ||
        signedReturn->returnToDate->magnitude.toDecimal() != "12" ||
        !signedReturn->returnToDate->usd || *signedReturn->returnToDate->usd != "-0.000012" ||
        !signedReturn->periodReturn || !signedReturn->periodReturn->amount ||
        !signedReturn->periodReturn->amount->negative || !signedReturn->fetchedAt) {
        return 27;
    }
    for (const auto invalid :
         {"-0",
          "-01",
          "-1.0",
          "-1e3",
          "+12",
          "-115792089237316195423570985008687907853269984665640564039457584007913129639936"}) {
        const auto result = earn::decodeEarnings(200, replace(positive, "-12", invalid), expected);
        if (result || result.error() != earn::Failure{earn::Error::InvalidSchema}) {
            return 28;
        }
    }
    const auto wrong = earn::decodeEarnings(200, replace(earningsRow, "7d", "30d"), expected);
    const auto invalidDate =
        earn::decodeEarnings(200, replace(earningsRow, "2026-11-27", "2026-02-29"), expected);
    const auto contradiction = earn::decodeEarnings(
        200, append(earningsRow, R"("returnToDate":)" + std::string{amount}), expected);
    auto custom = expected;
    custom.period = earn::Period::Custom;
    custom.start = "2026-11-27T19:00:00Z";
    custom.end = "2026-12-04T19:00:00Z";
    const auto customBody = replace(earningsRow, "7d", "custom");
    const auto accepted = earn::decodeEarnings(200, customBody, custom);
    custom.start = "2026-11-28T19:00:00Z";
    const auto mismatch = earn::decodeEarnings(200, customBody, custom);
    custom.start.reset();
    const auto missing = earn::decodeEarnings(200, customBody, custom);
    return !wrong && wrong.error() == earn::Failure{earn::Error::PeriodMismatch} && !invalidDate &&
                   invalidDate.error() == earn::Failure{earn::Error::InvalidSchema} &&
                   !contradiction &&
                   contradiction.error() == earn::Failure{earn::Error::InvalidSchema} && accepted &&
                   !mismatch && mismatch.error() == earn::Failure{earn::Error::PeriodMismatch} &&
                   !missing && missing.error() == earn::Failure{earn::Error::InvalidPolicy}
               ? 0
               : 29;
}

int claimDateProjection()
{
    auto queued = policy();
    queued.provider = earn::Provider::Upshift;
    const auto seconds = [](std::string_view value) {
        return onchain::core::UInt256::fromDecimal(value).value();
    };

    struct Case final {
        std::uint64_t mined;
        std::string_view lag;
        std::string_view expected;
        std::optional<std::string_view> estimate;
        earn::ValueComparison comparison;
    };

    constexpr std::array cases{
        Case{0, "0", "1970-01-01", {}, earn::ValueComparison::Unavailable},
        Case{1709164799, "1", "2024-02-29", "2024-02-28", earn::ValueComparison::Different},
        Case{1708992000, "259200", "2024-03-01", "2024-03-01", earn::ValueComparison::Equal},
        Case{1735689599, "1", "2025-01-01", {}, earn::ValueComparison::Unavailable},
        Case{253402300798, "1", "9999-12-31", "9999-12-31", earn::ValueComparison::Equal}};
    for (const auto& item : cases) {
        const auto result =
            earn::projectQueuedClaimDate(queued, item.mined, seconds(item.lag), item.estimate);
        if (!result || result->candidateDate != item.expected ||
            result->estimate != item.comparison) {
            return 61;
        }
    }
    const auto rejected = [&](std::uint64_t mined,
                              std::string_view lag,
                              std::optional<std::string_view> estimate,
                              earn::ClaimDateError error) {
        const auto result = earn::projectQueuedClaimDate(queued, mined, seconds(lag), estimate);
        return !result && result.error() == error;
    };
    if (!rejected(253402300800, "0", {}, earn::ClaimDateError::TimeOutOfRange) ||
        !rejected(253402300799, "1", {}, earn::ClaimDateError::TimeOutOfRange) ||
        !rejected(0, "253402300800", {}, earn::ClaimDateError::TimeOutOfRange) ||
        !rejected(
            0,
            "115792089237316195423570985008687907853269984665640564039457584007913129639935",
            {},
            earn::ClaimDateError::TimeOutOfRange) ||
        !rejected(0, "0", "2025-02-29", earn::ClaimDateError::InvalidEstimate) ||
        !rejected(0, "0", "", earn::ClaimDateError::InvalidEstimate)) {
        return 62;
    }
    const auto morpho = earn::projectQueuedClaimDate(policy(), 0, seconds("0"));
    queued.id = "invalid";
    const auto invalid = earn::projectQueuedClaimDate(queued, 0, seconds("0"));
    return !morpho && morpho.error() == earn::ClaimDateError::InvalidPolicy && !invalid &&
                   invalid.error() == earn::ClaimDateError::InvalidPolicy
               ? 0
               : 63;
}

int redemption()
{
    constexpr std::string_view raw{
        R"({"vaultId":"11111111-2222-4333-8444-555555555555","address":"0x0000000000000000000000000000000000000033","network":"base","claimDate":"2024-02-29","shares":"100","assets":"120","assetsAfterFee":"117","claimable":false,"problem":"Fixture pending"})"};
    auto queued = policy();
    queued.provider = earn::Provider::Upshift;
    const earn::RedemptionPolicy expected{wallet(), queued, "2024-02-29"};
    auto data = std::string{raw};
    const auto result = earn::decodeRedemption(200, data, expected);
    data.clear();
    if (!result || result->wallet != expected.wallet || result->vaultId != queued.id ||
        result->claimDate != expected.claimDate || result->claimable || !result->problem ||
        *result->problem != "Fixture pending" || result->shares.toDecimal() != "100" ||
        result->assets.toDecimal() != "120" || !result->assetsAfterFee ||
        result->assetsAfterFee->toDecimal() != "117" || !result->grossNetDifference ||
        result->grossNetDifference->toDecimal() != "3") {
        return 30;
    }
    const auto ready = earn::decodeRedemption(
        200,
        replace(
            raw,
            R"("assetsAfterFee":"117","claimable":false,"problem":"Fixture pending")",
            R"("claimable":true)"),
        expected);
    const auto zero = earn::decodeRedemption(
        200, replace(raw, R"("assetsAfterFee":"117")", R"("assetsAfterFee":"120")"), expected);
    if (!ready || !ready->claimable || ready->problem || ready->assetsAfterFee ||
        ready->grossNetDifference || !zero || !zero->grossNetDifference ||
        zero->grossNetDifference->toDecimal() != "0") {
        return 31;
    }
    const auto bad = [&](std::string_view input, earn::Error error) {
        const auto decoded = earn::decodeRedemption(200, input, expected);
        return !decoded && decoded.error() == earn::Failure{error};
    };
    if (!bad(replace(raw, "2024-02-29", "2024-03-01"), earn::Error::ClaimDateMismatch) ||
        !bad(replace(raw, "2024-02-29", "2025-02-29"), earn::Error::InvalidSchema) ||
        !bad(replace(raw, "117", "121"), earn::Error::InconsistentVault) ||
        !bad(replace(raw, R"("shares":"100")", R"("shares":"-1")"), earn::Error::InvalidSchema) ||
        !bad(
            replace(raw, R"("claimable":false)", R"("claimable":true)"),
            earn::Error::InvalidSchema) ||
        !bad(replace(raw, R"(,"problem":"Fixture pending")", ""), earn::Error::InvalidSchema) ||
        !bad(
            replace(
                raw,
                "0x0000000000000000000000000000000000000033",
                "0x0000000000000000000000000000000000000044"),
            earn::Error::WalletMismatch)) {
        return 32;
    }
    auto invalid = expected;
    invalid.vault.provider = earn::Provider::Morpho;
    const auto wrongProvider = earn::decodeRedemption(200, raw, invalid);
    invalid = expected;
    invalid.claimDate = "2024-02-30";
    const auto wrongDate = earn::decodeRedemption(200, raw, invalid);
    const auto status = earn::decodeRedemption(404, "{}", expected);
    return !wrongProvider && wrongProvider.error() == earn::Failure{earn::Error::InvalidPolicy} &&
                   !wrongDate && wrongDate.error() == earn::Failure{earn::Error::InvalidPolicy} &&
                   !status && status.error() == earn::Failure{earn::Error::UnsupportedStatus}
               ? 0
               : 33;
}

int incentives()
{
    auto queued = change("morpho", "upshift");
    queued.replace(queued.find("synchronous"), 11, "queued");
    auto expected = policy();
    expected.provider = earn::Provider::Upshift;
    const auto missing = earn::decodeVaultObservation(200, detail(queued), expected);
    const auto fresh = earn::decodeVaultObservation(
        200,
        detail(append(queued, R"("incentives":{"available":true,"stale":false,"campaigns":[]})")),
        expected);
    const auto stale = earn::decodeVaultObservation(
        200,
        detail(append(
            queued,
            R"("incentives":{"available":false,"stale":true,"campaigns":[{"unprojected":true}]})")),
        expected);
    if (!missing || missing->incentives || !fresh || !fresh->incentives ||
        !fresh->incentives->available || fresh->incentives->stale ||
        fresh->incentives->reportedCampaignCount != 0 || !stale || !stale->incentives ||
        stale->incentives->available || !stale->incentives->stale ||
        stale->incentives->reportedCampaignCount != 1) {
        return 34;
    }
    for (const auto input :
         {R"("incentives":null)",
          R"("incentives":{"available":true,"campaigns":[]})",
          R"("incentives":{"available":"true","stale":false,"campaigns":[]})",
          R"("incentives":{"available":true,"stale":false,"campaigns":{}})"}) {
        const auto rejected =
            earn::decodeVaultObservation(200, detail(append(queued, input)), expected);
        if (rejected || rejected.error() != earn::Failure{earn::Error::InvalidSchema}) {
            return 35;
        }
    }
    const auto wrong = earn::decodeVaultObservation(
        200,
        detail(append(row, R"("incentives":{"available":true,"stale":false,"campaigns":[]})")),
        policy());
    return !wrong && wrong.error() == earn::Failure{earn::Error::InconsistentVault} ? 0 : 36;
}

int requestPlan()
{
    using earn::ReadRequest;
    const auto owner = wallet();
    auto expected = policy();
    auto id = std::string{expected.id};
    expected.id = id;
    const auto catalog = ReadRequest::catalog();
    const auto vault = ReadRequest::vault(expected);
    const std::array allowed{expected};
    const auto positions = ReadRequest::positions(owner, allowed);
    const auto position = ReadRequest::position(owner, expected);
    auto start = std::string{"2026-11-27T19:00:00Z"};
    auto end = std::string{"2026-12-04T19:00:00Z"};
    const auto earnings =
        ReadRequest::earnings({owner, expected, earn::Period::Custom, start, end});
    auto queued = expected;
    queued.provider = earn::Provider::Upshift;
    auto date = std::string{"2024-02-29"};
    const auto redemption = ReadRequest::redemption({owner, queued, date});
    const auto base = std::string{"/earn/v1/lend/vaults/"} + id;
    const auto address = owner.toHex();
    id.clear();
    start.clear();
    end.clear();
    date.clear();
    if (ReadRequest::origin != "https://api.base.org" ||
        catalog.target() != "/earn/v1/lend/vaults?network=base" || !vault ||
        vault->target() != base || !positions ||
        positions->target() != "/earn/v1/lend/positions?address=" + address || !position ||
        position->target() != base + "/positions/" + address || !earnings ||
        earnings->target() !=
            base + "/earnings/" + address +
                "?period=custom&start=2026-11-27T19%3A00%3A00Z&end=2026-12-04T19%3A00%3A00Z" ||
        !redemption ||
        redemption->target() !=
            "/earn/v1/lend/redemptions?address=" + address +
                "&vaultId=11111111-2222-4333-8444-555555555555&claimDate=2024-02-29") {
        return 37;
    }
    const auto c = catalog.correlate(200, body(row));
    const auto v = vault->correlate(200, detail(row));
    const auto ps =
        positions->correlate(200, R"({"positions":[)" + std::string{positionRow} + "]}");
    const auto p = position->correlate(200, positionRow);
    const auto e = earnings->correlate(200, replace(earningsRow, "7d", "custom"));
    constexpr std::string_view raw{
        R"({"vaultId":"11111111-2222-4333-8444-555555555555","address":"0x0000000000000000000000000000000000000033","network":"base","claimDate":"2024-02-29","shares":"100","assets":"120","assetsAfterFee":"117","claimable":false,"problem":"Fixture pending"})"};
    const auto r = redemption->correlate(200, raw);
    if (!c || !std::holds_alternative<earn::Catalog>(*c) || !v ||
        !std::holds_alternative<earn::VaultObservation>(*v) || !ps ||
        !std::holds_alternative<earn::Positions>(*ps) || !p ||
        !std::holds_alternative<earn::Position>(*p) || !e ||
        !std::holds_alternative<earn::Earnings>(*e) || !r ||
        !std::holds_alternative<earn::Redemption>(*r)) {
        return 38;
    }
    const auto wrongWallet = position->correlate(
        200, replace(positionRow, address, "0x0000000000000000000000000000000000000044"));
    const auto wrongPeriod = earnings->correlate(200, earningsRow);
    const auto wrongDate = redemption->correlate(200, replace(raw, "2024-02-29", "2024-03-01"));
    const auto unavailable = vault->correlate(503, "{}");
    auto invalid = policy();
    invalid.id = "../invalid";
    const auto original = policy();
    const std::array duplicate{original, original};
    return !wrongWallet && wrongWallet.error() == earn::Failure{earn::Error::WalletMismatch} &&
                   !wrongPeriod &&
                   wrongPeriod.error() == earn::Failure{earn::Error::PeriodMismatch} &&
                   !wrongDate &&
                   wrongDate.error() == earn::Failure{earn::Error::ClaimDateMismatch} &&
                   !unavailable &&
                   unavailable.error() == earn::Failure{earn::Error::UnsupportedStatus} &&
                   !ReadRequest::vault(invalid) && !ReadRequest::positions(owner, duplicate) &&
                   !ReadRequest::earnings({owner, original, earn::Period::Custom, {}, {}}) &&
                   !ReadRequest::earnings(
                       {owner, original, earn::Period::Lifetime, "2026-11-27T19:00:00Z", {}}) &&
                   !ReadRequest::redemption({owner, original, "2024-02-29"})
               ? 0
               : 39;
}

int catalogObservation()
{
    constexpr std::string_view metrics{
        R"("metrics":{"apy":{"oneHour":{"totalBps":0,"baseBps":-5,"rewardBps":5},"thirtyDay":{"totalBps":131,"baseBps":128,"rewardBps":3},"updatedAt":"2024-02-29T17:00:00Z"},"tvlUsd":"9007199254740993.123456","tvlUnderlying":"1079321877970","tvlUpdatedAt":"2024-02-29T17:00:00Z"})"};
    auto queued = replace(row, "morpho", "upshift");
    queued = replace(queued, "synchronous", "queued");
    queued = replace(
        queued, "11111111-2222-4333-8444-555555555555", "22222222-2222-4333-8444-555555555555");
    queued = replace(queued, R"("metrics":{"ignored":true})", metrics);
    queued = append(
        queued,
        R"("incentives":{"available":false,"stale":true,"campaigns":[{"unprojected":true}]})");
    const auto morpho = replace(row, R"("metrics":{"ignored":true})", R"("ignored":true)");
    auto input = body(morpho + "," + queued);
    const auto result = earn::decodeCatalogObservation(200, input);
    input.clear();
    if (!result || result->vaults.size() != 2 || !result->nextPageToken ||
        !result->nextPageToken->empty() || result->vaults.front().metrics ||
        result->vaults.front().incentives) {
        return 40;
    }
    const auto& entry = result->vaults.back();
    if (entry.vault.id != "22222222-2222-4333-8444-555555555555" ||
        entry.vault.provider != earn::Provider::Upshift || !entry.metrics || !entry.metrics->apy ||
        !entry.metrics->apy->oneHour || entry.metrics->apy->oneHour->totalBps != 0 ||
        entry.metrics->apy->oneHour->baseBps != -5 || entry.metrics->apy->oneHour->rewardBps != 5 ||
        entry.metrics->apy->oneDay || entry.metrics->apy->sevenDay ||
        !entry.metrics->apy->thirtyDay || entry.metrics->apy->thirtyDay->totalBps != 131 ||
        !entry.metrics->tvlUsd || *entry.metrics->tvlUsd != "9007199254740993.123456" ||
        !entry.metrics->tvlUnderlying ||
        entry.metrics->tvlUnderlying->toDecimal() != "1079321877970" ||
        !entry.metrics->tvlUpdatedAt || *entry.metrics->tvlUpdatedAt != "2024-02-29T17:00:00Z" ||
        !entry.incentives || entry.incentives->available || !entry.incentives->stale ||
        entry.incentives->reportedCampaignCount != 1) {
        return 41;
    }
    const auto empty = earn::decodeCatalogObservation(200, R"({"vaults":[]})");
    if (!empty || !empty->vaults.empty() || empty->nextPageToken) {
        return 42;
    }
    const auto bad = [](std::string_view input, earn::Error error) {
        const auto decoded = earn::decodeCatalogObservation(200, input);
        return !decoded && decoded.error() == earn::Failure{error};
    };
    const auto inconsistent = replace(queued, R"("totalBps":131)", R"("totalBps":130)");
    const auto old = earn::decodeCatalog(200, body(inconsistent));
    const auto unavailable = earn::decodeCatalogObservation(503, body(queued));
    std::string campaigns{"["};
    for (unsigned i{}; i < 129; ++i) {
        if (i) {
            campaigns += ',';
        }
        campaigns += "{}";
    }
    campaigns += ']';
    return old && bad(body(inconsistent), earn::Error::InvalidSchema) &&
                   bad(body(replace(queued, "2024-02-29T17:00:00Z", "2025-02-29T17:00:00Z")),
                       earn::Error::InvalidSchema) &&
                   bad(body(replace(queued, "9007199254740993.123456", "1e3")),
                       earn::Error::InvalidSchema) &&
                   bad(body(replace(queued, R"("stale":true)", R"("stale":"true")")),
                       earn::Error::InvalidSchema) &&
                   bad(body(replace(queued, R"([{"unprojected":true}])", campaigns)),
                       earn::Error::SizeLimit) &&
                   bad(body(append(
                           morpho,
                           R"("incentives":{"available":true,"stale":false,"campaigns":[]})")),
                       earn::Error::InconsistentVault) &&
                   bad(body(queued + "," + queued), earn::Error::DuplicateVault) && !unavailable &&
                   unavailable.error() == earn::Failure{earn::Error::UnsupportedStatus}
               ? 0
               : 43;
}

int unsignedBatch()
{
    const auto vault = policy();
    const auto owner = wallet();
    const std::array calls{
        earn::ExpectedCall{vault.asset, "0x1234abcd"},
        earn::ExpectedCall{vault.vault, "0xdeadbeef0012"}};
    earn::BatchPolicy expected{owner, vault, earn::LendAction::Deposit, calls, false};
    constexpr std::string_view body{
        R"({"version":"2.0.0","from":"0x0000000000000000000000000000000000000033","chainId":"0x2105","calls":[{"to":"0x0000000000000000000000000000000000000011","value":"0","data":"0x1234ABCD"},{"to":"0x0000000000000000000000000000000000000022","value":"0","data":"0xdeadbeef0012"}]})"};
    const auto result = earn::inspectUnsignedBatch(200, body, expected);
    if (!result || result->callCount != 2 || result->atomicRequired || result->estimatedClaimDate) {
        return 44;
    }
    const auto bad = [&](std::string_view input, earn::Error error) {
        const auto value = earn::inspectUnsignedBatch(200, input, expected);
        return !value && value.error() == earn::Failure{error};
    };
    if (!bad(replace(body, "0x2105", "0x1"), earn::Error::InvalidNetwork) ||
        !bad(replace(body, "0000000033", "0000000044"), earn::Error::WalletMismatch) ||
        !bad(replace(body, "deadbeef0012", "deadbeef0013"), earn::Error::CallMismatch) ||
        !bad(replace(body, "0000000022", "0000000044"), earn::Error::CallMismatch) ||
        !bad(replace(body, R"("value":"0")", R"("value":"1")"), earn::Error::CallMismatch) ||
        !bad(replace(body, "0x1234ABCD", "0x1234..."), earn::Error::InvalidSchema) ||
        !bad(
            append(body, R"("capabilities":{"unknown":{}})"), earn::Error::UnsupportedCapability) ||
        !bad(append(body, R"("atomicRequired":true)"), earn::Error::CallMismatch) ||
        !bad(append(body, R"("estimatedClaimDate":"2024-02-29")"), earn::Error::InvalidSchema) ||
        !bad(append(body, R"("extra":true)"), earn::Error::InvalidSchema)) {
        return 45;
    }
    const auto unavailable = earn::inspectUnsignedBatch(503, "{}", expected);
    const auto reversed = std::array{calls[1], calls[0]};
    expected.calls = reversed;
    const auto outOfOrder = earn::inspectUnsignedBatch(200, body, expected);
    expected.calls = calls;
    expected.atomicRequired = true;
    const auto atomic = earn::inspectUnsignedBatch(
        200, append(body, R"("atomicRequired":true,"capabilities":{})"), expected);
    if (unavailable || unavailable.error() != earn::Failure{earn::Error::UnsupportedStatus} ||
        outOfOrder || outOfOrder.error() != earn::Failure{earn::Error::CallMismatch} || !atomic ||
        atomic->atomicRequired != true) {
        return 46;
    }
    expected.atomicRequired = false;
    expected.action = earn::LendAction::RequestWithdraw;
    const auto wrongProvider = earn::inspectUnsignedBatch(200, body, expected);
    expected.vault.provider = earn::Provider::Upshift;
    auto input = append(body, R"("estimatedClaimDate":"2024-02-29")");
    const auto queue = earn::inspectUnsignedBatch(200, input, expected);
    input.clear();
    const auto invalidDate = earn::inspectUnsignedBatch(
        200, append(body, R"("estimatedClaimDate":"2025-02-29")"), expected);
    const auto missingDate = earn::inspectUnsignedBatch(200, body, expected);
    expected.action = earn::LendAction::Claim;
    const auto claim = earn::inspectUnsignedBatch(200, body, expected);
    expected.action = earn::LendAction::Withdraw;
    const auto wrongWithdraw = earn::inspectUnsignedBatch(200, body, expected);
    expected.vault = vault;
    const auto withdraw = earn::inspectUnsignedBatch(200, body, expected);
    return !wrongProvider && wrongProvider.error() == earn::Failure{earn::Error::InvalidPolicy} &&
                   queue && queue->estimatedClaimDate == "2024-02-29" && !invalidDate &&
                   invalidDate.error() == earn::Failure{earn::Error::InvalidSchema} &&
                   !missingDate &&
                   missingDate.error() == earn::Failure{earn::Error::InvalidSchema} && claim &&
                   !wrongWithdraw &&
                   wrongWithdraw.error() == earn::Failure{earn::Error::InvalidPolicy} && withdraw
               ? 0
               : 47;
}

int serviceErrors()
{
    using earn::ServiceErrorStatus;
    constexpr std::array statuses{
        ServiceErrorStatus::InvalidRequest,
        ServiceErrorStatus::Forbidden,
        ServiceErrorStatus::NotFound,
        ServiceErrorStatus::MethodNotAllowed,
        ServiceErrorStatus::PreconditionFailed,
        ServiceErrorStatus::RateLimited,
        ServiceErrorStatus::InternalError,
        ServiceErrorStatus::Unavailable};
    constexpr std::string_view envelope{
        R"({"errorType":"fixture","errorMessage":"Unavailable","correlationId":"local-1"})"};
    for (const auto status : statuses) {
        auto input = std::string{envelope};
        const auto result = earn::decodeServiceError(static_cast<std::uint16_t>(status), input);
        input.clear();
        if (!result || result->status != status || result->type != "fixture" ||
            result->message != "Unavailable" || result->correlationId != "local-1") {
            return 48;
        }
    }
    for (const auto status : std::array<std::uint16_t, 4>{200, 401, 502, 65535}) {
        const auto result = earn::decodeServiceError(status, envelope);
        if (result || result.error() != earn::Failure{earn::Error::UnsupportedStatus}) {
            return 49;
        }
    }
    for (const auto invalid :
         {"null",
          "{}",
          R"({"errorType":"fixture","errorMessage":"bad"})",
          R"({"errorType":1,"errorMessage":"bad","correlationId":"id"})",
          R"({"errorType":"fixture","errorMessage":"","correlationId":"id"})",
          R"({"errorType":"fixture","errorMessage":"bad\nline","correlationId":"id"})"}) {
        const auto result = earn::decodeServiceError(400, invalid);
        if (result || result.error() != earn::Failure{earn::Error::InvalidSchema}) {
            return 50;
        }
    }
    const auto unicode = earn::decodeServiceError(
        400,
        R"({"errorType":"fixture","errorMessage":"\u00e9 \u4e2d \ud83d\ude00","correlationId":"id"})");
    if (!unicode || unicode->message != "\xc3\xa9 \xe4\xb8\xad \xf0\x9f\x98\x80") {
        return 52;
    }
    for (const auto invalid :
         {R"({"errorType":"fixture","errorMessage":"bad\u0000","correlationId":"id"})",
          R"({"errorType":"fixture","errorMessage":"bad\u007f","correlationId":"id"})",
          R"({"errorType":"fixture","errorMessage":"bad\u0085","correlationId":"id"})",
          R"({"errorType":"fixture","errorMessage":"bad\u2028","correlationId":"id"})",
          R"({"errorType":"fixture","errorMessage":"bad\u2029","correlationId":"id"})",
          R"({"errorType":"\u00e9","errorMessage":"bad","correlationId":"id"})",
          R"({"errorType":"fixture","errorMessage":"bad","correlationId":"\u00e9"})"}) {
        const auto result = earn::decodeServiceError(400, invalid);
        if (result || result.error() != earn::Failure{earn::Error::InvalidSchema}) {
            return 53;
        }
    }
    std::string maximumMessage;
    for (std::size_t i{}; i < 1024; ++i) {
        maximumMessage += "\xc3\xa9";
    }
    const auto bounded = [&](std::string_view message) {
        return earn::decodeServiceError(
            400,
            R"({"errorType":"fixture","errorMessage":")" + std::string{message} +
                R"(","correlationId":"id"})");
    };
    const auto maximum = bounded(maximumMessage);
    const auto excess = bounded(maximumMessage + "x");
    const auto malformedUtf8 = bounded("\xc0\xaf");
    if (!maximum || maximum->message != maximumMessage || excess ||
        excess.error() != earn::Failure{earn::Error::InvalidSchema} || malformedUtf8 ||
        malformedUtf8.error() != earn::Failure{onchain::encoding::json::Error::InvalidJson}) {
        return 54;
    }
    const auto duplicate = earn::decodeServiceError(
        400,
        R"({"errorType":"fixture","errorType":"other","errorMessage":"bad","correlationId":"id"})");
    const auto oversized = earn::decodeServiceError(400, std::string(16 * 1024 + 1, ' '));
    const auto tooLong = earn::decodeServiceError(
        400,
        R"({"errorType":"fixture","errorMessage":")" + std::string(2049, 'x') +
            R"(","correlationId":"id"})");
    const auto legacy = earn::decodeCatalog(400, envelope);
    return !duplicate &&
                   duplicate.error() ==
                       earn::Failure{onchain::encoding::json::Error::DuplicateKey} &&
                   !oversized && oversized.error() == earn::Failure{earn::Error::SizeLimit} &&
                   !tooLong && tooLong.error() == earn::Failure{earn::Error::InvalidSchema} &&
                   !legacy && legacy.error() == earn::Failure{earn::Error::UnsupportedStatus}
               ? 0
               : 51;
}

int run(std::string_view scenario)
{
    if (scenario == "queue-read") {
        return queueRead();
    }
    if (scenario == "vault-read") {
        return vaultRead();
    }
    if (scenario == "position-observation") {
        return positionObservation();
    }
    if (scenario == "service-errors") {
        return serviceErrors();
    }
    if (scenario == "unsigned-batch") {
        return unsignedBatch();
    }
    if (scenario == "catalog-observation") {
        return catalogObservation();
    }
    if (scenario == "request-plan") {
        return requestPlan();
    }
    if (scenario == "claim-date-projection") {
        return claimDateProjection();
    }
    if (scenario == "redemption") {
        return redemption();
    }
    if (scenario == "incentives") {
        return incentives();
    }
    if (scenario == "positions") {
        return positions();
    }
    if (scenario == "earnings") {
        return earnings();
    }
    if (scenario == "details") {
        return details();
    }
    if (scenario == "metrics-age") {
        return metricsAge();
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
