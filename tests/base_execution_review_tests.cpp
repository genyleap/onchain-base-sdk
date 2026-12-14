#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <optional>
#include <span>
#include <string_view>
#include <variant>
#include <vector>

import onchain.core;
import onchain.base.execution_review;
import onchain.base.fees;
import onchain.evm.contract;
import onchain.evm.contract.defi;
import onchain.evm.transaction;

namespace {

namespace core = onchain::core;
namespace review = onchain::base::execution_review;
namespace contract = onchain::evm::contract;
namespace defi = contract::defi;
namespace transaction = onchain::evm::transaction;

auto number(std::string_view text) -> core::UInt256
{
    return core::UInt256::fromDecimal(text).value();
}

auto address(std::uint8_t marker) -> core::Address
{
    core::Address::Bytes bytes{};
    bytes.fill(marker);
    return core::Address{bytes};
}

auto prepare(const review::Terms& terms) -> std::expected<transaction::Preimage, transaction::Error>
{
    const auto& target = terms.call.target;
    return transaction::prepare(target.chainId,
        {target.chainId, terms.nonce, terms.maxPriorityFeePerGas, terms.maxFeePerGas,
            terms.gasLimit, target.address, terms.valueWei, terms.call.calldata});
}

auto transferAddress(const core::Address& account) -> core::Hash256
{
    core::Hash256::Bytes word{};
    const auto bytes = account.bytes();
    std::ranges::copy(bytes, word.begin() + 12);
    return core::Hash256{word};
}

auto checkEffects(const review::Terms& terms, const review::Observation& observed) -> int
{
    const auto topic = core::Hash256::fromHex(
        "0xddf252ad1be2c89b69c2b068fc378daa952ba7f163c4a11628f55a4df523b3ef").value();
    const auto owner = terms.sender;
    const auto token0 = terms.assets[0].token;
    const auto token1 = terms.assets[1].token;
    const auto pool = address(9);
    const std::array outgoing{topic, transferAddress(owner), transferAddress(pool)};
    const std::array incoming{topic, transferAddress(pool), transferAddress(owner)};
    const auto debit = number("100").bytes();
    const auto credit = number("95").bytes();
    const std::array logs{review::TransferLog{1, token0, outgoing, debit},
        review::TransferLog{2, token1, incoming, credit}};
    const std::array balances{review::AssetBalanceChange{token0, owner, number("100"), {}},
        review::AssetBalanceChange{token1, owner, number("10"), number("105")}};
    const auto effects = review::deriveEffects(terms, logs, balances);
    if (!effects || *effects != observed.effects) {
        return 22;
    }
    auto correlated = observed;
    correlated.effects = *effects;
    if (!review::Review::capture(terms, correlated, 1000)) {
        return 23;
    }
    auto changed = logs;
    changed[1].index = 1;
    if (review::deriveEffects(terms, changed, balances) !=
        std::unexpected{review::EffectError::InvalidLog}) {
        return 24;
    }
    changed = logs;
    changed[1].token = address(7);
    if (review::deriveEffects(terms, changed, balances) !=
        std::unexpected{review::EffectError::UnreviewedAsset}) {
        return 25;
    }
    changed = logs;
    changed[1].data = std::span{credit}.first(31);
    if (review::deriveEffects(terms, changed, balances) !=
        std::unexpected{review::EffectError::InvalidLog}) {
        return 26;
    }
    auto badTopics = incoming;
    auto padded = badTopics[2].bytes();
    padded.front() = 1;
    badTopics[2] = core::Hash256{padded};
    changed = logs;
    changed[1].topics = badTopics;
    if (review::deriveEffects(terms, changed, balances) !=
        std::unexpected{review::EffectError::InvalidLog}) {
        return 27;
    }
    auto badBalance = balances;
    badBalance[1].after = number("104");
    if (review::deriveEffects(terms, logs, badBalance) !=
        std::unexpected{review::EffectError::BalanceMismatch}) {
        return 28;
    }
    badBalance = balances;
    badBalance[0].before = number("99");
    if (review::deriveEffects(terms, logs, badBalance) !=
        std::unexpected{review::EffectError::BalanceMismatch} ||
        review::deriveEffects(terms, std::span{logs}.first(1), balances) !=
        std::unexpected{review::EffectError::BalanceMismatch}) {
        return 29;
    }
    // Self-transfer has zero net change but consumes both gross budgets.
    const std::array self{topic, transferAddress(owner), transferAddress(owner)};
    const auto one = number("1").bytes();
    const std::array extra{logs[0], logs[1], review::TransferLog{3, token1, self, one}};
    if (review::deriveEffects(terms, extra, balances) !=
        std::unexpected{review::EffectError::LimitExceeded}) {
        return 30;
    }
    const std::array mint{topic, transferAddress(address(0)), transferAddress(owner)};
    const std::array burn{topic, transferAddress(owner), transferAddress(address(0))};
    const std::array mintBurn{review::TransferLog{1, token0, mint, debit},
        review::TransferLog{2, token0, burn, debit}, logs[1]};
    auto ordered = mintBurn;
    ordered[2].index = 3;
    auto minted = balances;
    minted[0].before = {};
    const auto mintEffects = review::deriveEffects(terms, ordered, minted);
    if (!mintEffects || (*mintEffects)[0].grossDebit != number("100") ||
        (*mintEffects)[0].grossCredit != number("100")) {
        return 31;
    }
    core::UInt256::Bytes max{};
    max.fill(0xff);
    const std::array overflow{review::TransferLog{1, token0, mint, max},
        review::TransferLog{2, token0, burn, max},
        review::TransferLog{3, token0, mint, one}};
    if (review::deriveEffects(terms, overflow, minted) !=
        std::unexpected{review::EffectError::ArithmeticOverflow}) {
        return 32;
    }
    auto invalid = terms;
    invalid.assets[1] = invalid.assets[0];
    badBalance = balances;
    badBalance[1] = badBalance[0];
    if (review::deriveEffects(invalid, logs, badBalance) !=
        std::unexpected{review::EffectError::InvalidLimits}) {
        return 33;
    }
    return 0;
}

auto checkObligations(const review::Terms& terms, const review::Observation& observed) -> int
{
    using review::AllowanceTransition;
    using review::NftTransition;
    using review::NftState;
    using review::Obligation;
    using review::ObligationError;
    using review::OperatorTransition;
    const auto owner = terms.sender;
    const auto spender = address(9);
    const auto collection = address(6);
    const std::vector<Obligation> intent{
        AllowanceTransition{address(1), owner, spender, number("100"), number("10")},
        NftTransition{collection, number("7"), NftState{owner, spender}, NftState{owner, {}}},
        OperatorTransition{collection, owner, spender, true, false},
        NftTransition{collection, number("0"), {}, NftState{owner, {}}},
        NftTransition{collection, number("8"), NftState{owner, {}}, {}},
        NftTransition{collection, number("9"), NftState{owner, spender}, NftState{address(8), {}}}};
    const review::ObligationEvidence evidence{observed.chainId, observed.blockHash,
        observed.blockNumber, owner, observed.preimage, intent};
    const auto captured = review::ObligationReview::capture(terms, observed, intent, evidence, 1000);
    if (!captured || captured->obligations() != intent ||
        captured->economics().budgetedDebitWei != number("1000500")) {
        return 34;
    }
    const auto approved = captured->approve(observed, evidence, 1001, review::Decision::Approve);
    if (!approved || approved->preimage != observed.preimage || approved->requiredSender != owner ||
        captured->approve(observed, evidence, 1001, review::Decision::Reject) ||
        captured->approve(observed, evidence, 1100, review::Decision::Approve) ||
        captured->approve(observed, evidence, 999, review::Decision::Approve)) {
        return 35;
    }
    auto copy = captured->obligations();
    copy.clear();
    if (captured->obligations() != intent) {
        return 36;
    }
    auto changed = evidence;
    ++changed.blockNumber;
    if (captured->approve(observed, changed, 1001, review::Decision::Approve) ||
        review::ObligationReview::capture(terms, observed, intent, changed, 1000)) {
        return 37;
    }
    changed = evidence;
    changed.sender = address(8);
    if (captured->approve(observed, changed, 1001, review::Decision::Approve)) {
        return 38;
    }
    changed = evidence;
    auto wire = observed.preimage;
    wire.back() ^= 1;
    changed.preimage = wire;
    if (captured->approve(observed, changed, 1001, review::Decision::Approve)) {
        return 39;
    }
    changed = evidence;
    auto actual = intent;
    std::get<AllowanceTransition>(actual.front()).after = number("11");
    changed.transitions = actual;
    if (captured->approve(observed, changed, 1001, review::Decision::Approve) ||
        review::ObligationReview::capture(terms, observed, intent, changed, 1000)) {
        return 40;
    }
    const auto rejected = [&](std::span<const Obligation> invalid, ObligationError reason) {
        auto matching = evidence;
        matching.transitions = invalid;
        const auto result = review::ObligationReview::capture(terms, observed, invalid, matching, 1000);
        return !result && result.error() == review::ObligationFailure{reason};
    };
    actual = intent;
    core::UInt256::Bytes maxBytes{};
    maxBytes.fill(0xff);
    std::get<AllowanceTransition>(actual.front()).after = core::UInt256{maxBytes};
    if (!rejected(actual, ObligationError::ForbiddenAuthority)) {
        return 41;
    }
    actual = intent;
    std::get<OperatorTransition>(actual[2]).after = true;
    if (!rejected(actual, ObligationError::ForbiddenAuthority)) {
        return 42;
    }
    actual = intent;
    std::get<NftTransition>(actual.back()).after->approved = spender;
    if (!rejected(actual, ObligationError::ForbiddenAuthority)) {
        return 43;
    }
    actual = intent;
    std::get<NftTransition>(actual[1]).before->owner = address(8);
    std::get<NftTransition>(actual[1]).after->owner = address(8);
    if (!rejected(actual, ObligationError::InvalidIntent)) {
        return 44;
    }
    actual = intent;
    std::get<NftTransition>(actual[3]).after->owner = address(0);
    if (!rejected(actual, ObligationError::InvalidIntent)) {
        return 45;
    }
    actual = intent;
    actual.push_back(AllowanceTransition{address(1), owner, spender, {}, {}});
    if (!rejected(actual, ObligationError::DuplicateIdentity) ||
        !rejected({}, ObligationError::InvalidIntent)) {
        return 46;
    }
    actual.clear();
    for (std::size_t i = 1; i <= review::maximumObligations; ++i) {
        actual.emplace_back(AllowanceTransition{address(1), owner,
            address(static_cast<std::uint8_t>(i + 40)), {}, number("1")});
    }
    auto boundary = evidence;
    boundary.transitions = actual;
    if (!review::ObligationReview::capture(terms, observed, actual, boundary, 1000)) {
        return 47;
    }
    actual.push_back(intent.front());
    if (!rejected(actual, ObligationError::InvalidIntent)) {
        return 48;
    }
    auto economicChange = observed;
    economicChange.estimatedGas = 1;
    return captured->approve(economicChange, evidence, 1001, review::Decision::Approve) ? 49 : 0;
}

auto checkProtocolObligations(const review::Terms& seed, const review::Observation& observation) -> int
{
    using review::LendingRiskState;
    using review::LendingTransition;
    using review::NftState;
    using review::NftTransition;
    using review::Obligation;
    using review::ObligationError;
    using review::PositionLiquidityTransition;
    const auto owner = seed.sender;
    const auto pool = seed.call.target;
    const auto token = seed.assets.front().token;
    const auto borrow = defi::aave_v3::borrowVariable(pool, token, number("100"), owner);
    if (!borrow) {
        return 50;
    }
    auto terms = seed;
    terms.call = *borrow;
    terms.assets = {{token, owner, {}, number("100")}};
    auto observed = observation;
    observed.preimage = prepare(terms).value();
    observed.effects = {{token, owner, {}, number("100")}};
    const LendingTransition lending{pool.address, owner, address(7), number("100000000"),
        {number("1000"), number("100"), number("8000000000000000000")},
        {number("1000"), number("200"), number("4000000000000000000")},
        number("200"), number("1000"), number("1500000000000000000")};
    std::vector<Obligation> intent{lending};
    const review::ObligationEvidence evidence{observed.chainId, observed.blockHash,
        observed.blockNumber, owner, observed.preimage, intent};
    const auto captured = review::ObligationReview::capture(terms, observed, intent, evidence, 1000);
    if (!captured || !captured->approve(observed, evidence, 1001, review::Decision::Approve)) {
        return 51;
    }
    const auto rejected = [&](const std::vector<Obligation>& invalid, ObligationError reason) {
        auto matching = evidence;
        matching.transitions = invalid;
        const auto result = review::ObligationReview::capture(terms, observed, invalid, matching, 1000);
        return !result && result.error() == review::ObligationFailure{reason};
    };
    auto changed = lending;
    changed.after.debtBase = number("201");
    if (!rejected({changed}, ObligationError::RiskLimitExceeded)) {
        return 52;
    }
    changed = lending;
    changed.after.collateralBase = number("999");
    if (!rejected({changed}, ObligationError::RiskLimitExceeded)) {
        return 53;
    }
    changed = lending;
    changed.after.healthFactorWad = number("1499999999999999999");
    if (!rejected({changed}, ObligationError::RiskLimitExceeded)) {
        return 54;
    }
    changed = lending;
    changed.minimumHealthFactorWad = number("999999999999999999");
    if (!rejected({changed}, ObligationError::InvalidIntent)) {
        return 55;
    }
    changed = lending;
    changed.baseCurrencyUnit = {};
    if (!rejected({changed}, ObligationError::InvalidIntent)) {
        return 56;
    }
    changed = lending;
    changed.after.debtBase = {};
    if (!rejected({changed}, ObligationError::InvalidIntent)) {
        return 57;
    }
    core::UInt256::Bytes maximum{};
    maximum.fill(0xff);
    changed.after.healthFactorWad = core::UInt256{maximum};
    const std::array repaid{Obligation{changed}};
    const auto repay = defi::aave_v3::repayVariable(pool, token, number("100"), owner);
    if (!repay) {
        return 58;
    }
    auto repayTerms = terms;
    repayTerms.call = *repay;
    repayTerms.assets = {{token, owner, number("100"), {}}};
    auto repayObserved = observed;
    repayObserved.preimage = prepare(repayTerms).value();
    repayObserved.effects = {{token, owner, number("100"), {}}};
    const review::ObligationEvidence repayEvidence{repayObserved.chainId,
        repayObserved.blockHash, repayObserved.blockNumber, owner, repayObserved.preimage, repaid};
    const auto repayment = review::ObligationReview::capture(
        repayTerms, repayObserved, repaid, repayEvidence, 1000);
    if (!repayment ||
        !repayment->approve(repayObserved, repayEvidence, 1001, review::Decision::Approve)) {
        return 59;
    }
    changed = lending;
    changed.priceOracle = address(8);
    if (!rejected({lending, changed}, ObligationError::DuplicateIdentity)) {
        return 60;
    }
    auto altered = evidence;
    const std::array oracleChanged{Obligation{changed}};
    altered.transitions = oracleChanged;
    if (captured->approve(observed, altered, 1001, review::Decision::Approve)) {
        return 61;
    }
    namespace v4 = defi::uniswap_v4;
    const v4::PoolKey key{address(1), address(2), 3000, 60, address(0)};
    const auto id = number("7");
    const auto increase = v4::increaseLiquidity(pool, key, id, number("10"),
        number("100"), number("200"), {1000, 1100});
    if (!increase) {
        return 62;
    }
    auto liquidityTerms = seed;
    liquidityTerms.call = *increase;
    liquidityTerms.assets = {{key.currency0, owner, number("100"), {}},
        {key.currency1, owner, number("200"), {}}};
    auto liquidityObserved = observation;
    liquidityObserved.preimage = prepare(liquidityTerms).value();
    liquidityObserved.effects = {{key.currency0, owner, number("90"), {}},
        {key.currency1, owner, number("190"), {}}};
    const NftTransition nft{pool.address, id, NftState{owner, {}}, NftState{owner, {}}};
    const PositionLiquidityTransition position{pool.address, id, number("50"), number("60")};
    const std::vector<Obligation> positionIntent{position, nft};
    const review::ObligationEvidence positionEvidence{liquidityObserved.chainId,
        liquidityObserved.blockHash, liquidityObserved.blockNumber, owner,
        liquidityObserved.preimage, positionIntent};
    const auto reviewed = review::ObligationReview::capture(
        liquidityTerms, liquidityObserved, positionIntent, positionEvidence, 1000);
    if (!reviewed ||
        !reviewed->approve(liquidityObserved, positionEvidence, 1001, review::Decision::Approve)) {
        return 63;
    }
    const auto positionRejected = [&](const std::vector<Obligation>& invalid, ObligationError reason) {
        auto matching = positionEvidence;
        matching.transitions = invalid;
        const auto result = review::ObligationReview::capture(
            liquidityTerms, liquidityObserved, invalid, matching, 1000);
        return !result && result.error() == review::ObligationFailure{reason};
    };
    if (!positionRejected({position}, ObligationError::PositionMismatch)) {
        return 64;
    }
    auto transferred = nft;
    transferred.after->owner = address(8);
    if (!positionRejected({position, transferred}, ObligationError::PositionMismatch)) {
        return 65;
    }
    auto approvedNft = nft;
    approvedNft.after->approved = address(8);
    if (!positionRejected({position, approvedNft}, ObligationError::PositionMismatch)) {
        return 66;
    }
    auto invalidLiquidity = position;
    invalidLiquidity.before.reset();
    if (!positionRejected({invalidLiquidity, nft}, ObligationError::PositionMismatch)) {
        return 67;
    }
    invalidLiquidity = position;
    core::UInt256::Bytes tooWide{};
    tooWide[15] = 1;
    invalidLiquidity.after = core::UInt256{tooWide};
    if (!positionRejected({invalidLiquidity, nft}, ObligationError::InvalidIntent)) {
        return 68;
    }
    if (!positionRejected({position, nft, position}, ObligationError::DuplicateIdentity)) {
        return 69;
    }
    invalidLiquidity = position;
    invalidLiquidity.after = number("61");
    const std::array changedPosition{Obligation{invalidLiquidity}, Obligation{nft}};
    auto positionChanged = positionEvidence;
    positionChanged.transitions = changedPosition;
    return reviewed->approve(liquidityObserved, positionChanged, 1001,
        review::Decision::Approve) ? 70 : 0;
}

auto checkPermitObligations(const review::Terms& seed, const review::Observation& observation) -> int
{
    namespace v4 = defi::uniswap_v4;
    using review::Obligation;
    using review::ObligationError;
    using review::PermitAllowanceTransition;
    using review::PermitNonceBitmapTransition;
    const auto owner = seed.sender;
    const auto permit2 = seed.call.target;
    const contract::Target spender{permit2.chainId, address(8)};
    const auto token = seed.assets.front().token;
    const auto revoke = v4::revokeAllowance(permit2, spender, token);
    if (!revoke) {
        return 71;
    }
    auto terms = seed;
    terms.call = *revoke;
    terms.assets = {{token, owner, {}, {}}};
    auto observed = observation;
    observed.preimage = prepare(terms).value();
    observed.effects = {{token, owner, {}, {}}};
    const PermitAllowanceTransition allowance{permit2.address, owner, token, spender.address,
        {number("100"), 1200, 7}, {{}, 1000, 7}};
    const std::array intent{Obligation{allowance}};
    const review::ObligationEvidence evidence{observed.chainId, observed.blockHash,
        observed.blockNumber, owner, observed.preimage, intent};
    const auto captured = review::ObligationReview::capture(terms, observed, intent, evidence, 1000);
    if (!captured || !captured->approve(observed, evidence, 1001, review::Decision::Approve)) {
        return 72;
    }
    const auto rejected = [&](const std::vector<Obligation>& invalid, ObligationError reason) {
        auto matching = evidence;
        matching.transitions = invalid;
        const auto result = review::ObligationReview::capture(terms, observed, invalid, matching, 1000);
        return !result && result.error() == review::ObligationFailure{reason};
    };
    auto changed = allowance;
    changed.after.nonce = 6;
    if (!rejected({changed}, ObligationError::NonceRegression)) {
        return 73;
    }
    changed.after.nonce = 65543;
    if (!rejected({changed}, ObligationError::NonceRegression)) {
        return 74;
    }
    changed = allowance;
    changed.after.nonce = std::uint64_t{1} << 48u;
    if (!rejected({changed}, ObligationError::InvalidIntent)) {
        return 75;
    }
    changed = allowance;
    changed.before.expirationSeconds = std::uint64_t{1} << 48u;
    if (!rejected({changed}, ObligationError::InvalidIntent)) {
        return 76;
    }
    core::UInt256::Bytes amount{};
    amount[11] = 1;
    changed = allowance;
    changed.after.amount = core::UInt256{amount};
    if (!rejected({changed}, ObligationError::InvalidIntent)) {
        return 77;
    }
    amount.fill(0);
    std::ranges::fill(std::span{amount}.last<20>(), 0xff);
    changed.after.amount = core::UInt256{amount};
    if (!rejected({changed}, ObligationError::ForbiddenAuthority)) {
        return 78;
    }
    changed = allowance;
    changed.after.amount = number("1");
    changed.after.expirationSeconds = 87401;
    if (!rejected({changed}, ObligationError::ForbiddenAuthority)) {
        return 79;
    }
    changed.after.expirationSeconds = 1000;
    if (!rejected({changed}, ObligationError::ForbiddenAuthority)) {
        return 80;
    }
    changed = allowance;
    changed.owner = address(6);
    if (!rejected({changed}, ObligationError::InvalidIntent) ||
        !rejected({allowance, allowance}, ObligationError::DuplicateIdentity)) {
        return 81;
    }
    const auto invalidate = v4::invalidatePermitNonce(permit2, spender, token, 7, 65542);
    if (!invalidate) {
        return 82;
    }
    auto nonceTerms = terms;
    nonceTerms.call = *invalidate;
    auto nonceObserved = observed;
    nonceObserved.preimage = prepare(nonceTerms).value();
    changed = allowance;
    changed.after = changed.before;
    changed.after.nonce = 65542;
    const std::array nonceIntent{Obligation{changed}};
    const review::ObligationEvidence nonceEvidence{nonceObserved.chainId,
        nonceObserved.blockHash, nonceObserved.blockNumber, owner, nonceObserved.preimage, nonceIntent};
    const auto nonceReview = review::ObligationReview::capture(
        nonceTerms, nonceObserved, nonceIntent, nonceEvidence, 1000);
    if (!nonceReview || !nonceReview->approve(nonceObserved, nonceEvidence, 1001,
        review::Decision::Approve)) {
        return 83;
    }
    const auto nonce = number("511");
    const auto split = v4::splitTransferNonce(nonce);
    const auto invalidateBit = v4::invalidateTransferNonce(permit2, nonce);
    if (!invalidateBit) {
        return 84;
    }
    auto bitmapTerms = terms;
    bitmapTerms.call = *invalidateBit;
    auto bitmapObserved = observed;
    bitmapObserved.preimage = prepare(bitmapTerms).value();
    const PermitNonceBitmapTransition bitmap{permit2.address, owner, split.word, number("1"),
        split.mask.checkedAdd(number("1")).value()};
    const std::array bitmapIntent{Obligation{bitmap}};
    const review::ObligationEvidence bitmapEvidence{bitmapObserved.chainId,
        bitmapObserved.blockHash, bitmapObserved.blockNumber, owner,
        bitmapObserved.preimage, bitmapIntent};
    const auto bitmapReview = review::ObligationReview::capture(
        bitmapTerms, bitmapObserved, bitmapIntent, bitmapEvidence, 1000);
    if (!bitmapReview || !bitmapReview->approve(bitmapObserved, bitmapEvidence, 1001,
        review::Decision::Approve)) {
        return 85;
    }
    auto invalidBitmap = bitmap;
    invalidBitmap.after = split.mask;
    if (!rejected({invalidBitmap}, ObligationError::NonceRegression)) {
        return 86;
    }
    invalidBitmap = bitmap;
    core::UInt256::Bytes word{};
    word.front() = 1;
    invalidBitmap.word = core::UInt256{word};
    if (!rejected({invalidBitmap}, ObligationError::InvalidIntent) ||
        !rejected({bitmap, bitmap}, ObligationError::DuplicateIdentity)) {
        return 87;
    }
    invalidBitmap = bitmap;
    invalidBitmap.after = invalidBitmap.before;
    const std::array altered{Obligation{invalidBitmap}};
    auto changedEvidence = bitmapEvidence;
    changedEvidence.transitions = altered;
    return bitmapReview->approve(bitmapObserved, changedEvidence, 1001,
        review::Decision::Approve) ? 88 : 0;
}

auto run() -> int
{
    const contract::Target router{number("8453"), address(9)};
    const auto owner = address(4);
    const std::array path{address(1), address(2)};
    const auto swap = defi::uniswap_v2::swapExactTokensForTokens(router,
        number("100"), number("90"), path, owner, {1000, 1100});
    if (!swap) {
        return 1;
    }
    const review::Terms terms{*swap, owner, {}, 7, 100000, number("2"),
        number("10"), number("300"), number("200"), number("1000500"), 1100,
        {{path[0], owner, number("100"), {}}, {path[1], owner, {}, number("90")}}};
    const auto preimage = prepare(terms);
    if (!preimage) {
        return 2;
    }
    const auto block = core::Hash256::fromHex(
        "0x1111111111111111111111111111111111111111111111111111111111111111").value();
    const review::Observation observed{router.chainId, block, 99, 1000, owner, 7,
        *preimage, review::SimulationOutcome::Succeeded, 80000, number("8"),
        number("250"), number("100"), number("1000500"),
        {{path[0], owner, number("100"), {}}, {path[1], owner, {}, number("95")}}};
    if (const auto result = checkEffects(terms, observed); result != 0) {
        return result;
    }
    if (const auto result = checkObligations(terms, observed); result != 0) {
        return result;
    }
    if (const auto result = checkProtocolObligations(terms, observed); result != 0) {
        return result;
    }
    if (const auto result = checkPermitObligations(terms, observed); result != 0) {
        return result;
    }
    const auto captured = review::Review::capture(terms, observed, 1000);
    if (!captured) {
        return 3;
    }
    const auto economics = captured->economics();
    if (economics.estimatedFees.l2ExecutionFee != number("640000") ||
        economics.estimatedFees.totalFee != number("640350") ||
        economics.budgetedFees.totalFee != number("1000500") ||
        economics.estimatedDebitWei != number("640350") ||
        economics.budgetedDebitWei != number("1000500")) {
        return 4;
    }
    const auto approved = captured->approve(observed, 1001, review::Decision::Approve);
    if (!approved || approved->requiredSender != owner || approved->preimage != *preimage ||
        captured->approve(observed, 1001, review::Decision::Reject) ||
        captured->approve(observed, 999, review::Decision::Approve) ||
        captured->approve(observed, 1100, review::Decision::Approve)) {
        return 5;
    }
    auto copy = captured->terms();
    copy.call.calldata.clear();
    copy.assets.clear();
    if (captured->terms().call.calldata != swap->calldata || captured->terms().assets.size() != 2) {
        return 6;
    }
    auto changed = observed;
    changed.effects[0].grossDebit = number("101");
    if (review::Review::capture(terms, changed, 1000) ||
        captured->approve(changed, 1001, review::Decision::Approve)) {
        return 7;
    }
    changed = observed;
    changed.effects[1].grossCredit = number("89");
    if (review::Review::capture(terms, changed, 1000)) {
        return 8;
    }
    changed = observed;
    changed.outcome = review::SimulationOutcome::Reverted;
    if (review::Review::capture(terms, changed, 1000)) {
        return 9;
    }
    changed = observed;
    changed.estimatedL1FeeWei = number("301");
    if (review::Review::capture(terms, changed, 1000)) {
        return 10;
    }
    changed = observed;
    changed.estimatedGas = 100001;
    if (review::Review::capture(terms, changed, 1000)) {
        return 11;
    }
    changed = observed;
    changed.preimage.back() ^= 1;
    if (review::Review::capture(terms, changed, 1000)) {
        return 12;
    }
    changed = observed;
    ++changed.blockNumber;
    if (captured->approve(changed, 1001, review::Decision::Approve)) {
        return 13;
    }
    changed = observed;
    changed.senderBalanceWei = number("1000499");
    if (review::Review::capture(terms, changed, 1000)) {
        return 14;
    }
    auto invalid = terms;
    invalid.maximumTotalDebitWei = number("1000499");
    if (review::Review::capture(invalid, observed, 1000)) {
        return 15;
    }
    invalid = terms;
    invalid.assets[1] = invalid.assets[0];
    changed = observed;
    changed.effects[1] = changed.effects[0];
    if (review::Review::capture(invalid, changed, 1000)) {
        return 16;
    }
    invalid = terms;
    invalid.maxPriorityFeePerGas = number("11");
    if (review::Review::capture(invalid, observed, 1000)) {
        return 17;
    }
    core::UInt256::Bytes maxBytes{};
    maxBytes.fill(0xff);
    invalid = terms;
    invalid.maxFeePerGas = core::UInt256{maxBytes};
    changed = observed;
    changed.preimage = prepare(invalid).value();
    if (review::Review::capture(invalid, changed, 1000)) {
        return 18;
    }
    // Compose a payable plan without dropping its native value.
    namespace v4 = defi::uniswap_v4;
    const v4::PoolKey pool{address(0), address(2), 3000, 60, address(0)};
    const auto native = v4::swapNativeInput(router, pool, defi::uniswap_v3::Direction::ExactInput,
        number("100"), number("90"), number("7"), {1000, 1100},
        v4::NativeRefund::EntireContractBalanceToCaller);
    if (!native) {
        return 19;
    }
    auto payable = terms;
    payable.call = native->call;
    payable.valueWei = native->value;
    payable.maximumTotalDebitWei = number("1000600");
    payable.assets.erase(payable.assets.begin());
    changed = observed;
    changed.preimage = prepare(payable).value();
    changed.senderBalanceWei = number("1000600");
    changed.effects.erase(changed.effects.begin());
    const auto funded = review::Review::capture(payable, changed, 1000);
    if (!funded || funded->economics().estimatedDebitWei != number("640450") ||
        funded->economics().budgetedDebitWei != number("1000600")) {
        return 20;
    }
    payable.valueWei = {};
    return review::Review::capture(payable, changed, 1000) ? 21 : 0;
}

}

auto main() -> int
{
    return run();
}
