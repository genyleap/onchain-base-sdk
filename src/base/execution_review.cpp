module;

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <optional>
#include <span>
#include <utility>
#include <variant>
#include <vector>

module onchain.base.execution_review;

import onchain.core;
import onchain.base.fees;
import onchain.evm.contract;
import onchain.evm.transaction;

namespace onchain::base::execution_review {
namespace {

constexpr core::Address zeroAddress{core::Address::Bytes{}};
constexpr core::Hash256 zeroHash{core::Hash256::Bytes{}};
constexpr std::uint64_t maximumAgeSeconds{120};

auto number(std::uint64_t value) noexcept -> core::UInt256
{
    core::UInt256::Bytes bytes{};
    for (auto it = bytes.rbegin(); it != bytes.rend(); ++it) {
        *it = static_cast<std::uint8_t>(value & 0xffu);
        value >>= 8u;
    }
    return core::UInt256{bytes};
}

auto atMost(const core::UInt256& value, const core::UInt256& limit) noexcept -> bool
{
    return limit.checkedSubtract(value).has_value();
}

auto sameObservation(const Observation& a, const Observation& b) noexcept -> bool
{
    return a.chainId == b.chainId && a.blockHash == b.blockHash &&
        a.blockNumber == b.blockNumber && a.blockUnixSeconds == b.blockUnixSeconds &&
        a.sender == b.sender && a.accountNonce == b.accountNonce &&
        a.preimage == b.preimage && a.outcome == b.outcome &&
        a.estimatedGas == b.estimatedGas && a.estimatedPricePerGas == b.estimatedPricePerGas &&
        a.estimatedL1FeeWei == b.estimatedL1FeeWei &&
        a.estimatedOperatorFeeWei == b.estimatedOperatorFeeWei &&
        a.senderBalanceWei == b.senderBalanceWei && a.effects == b.effects;
}

auto check(const Terms& terms, const Observation& observed, std::uint64_t now)
    -> std::expected<Economics, Failure>
{
    const auto& target = terms.call.target;
    if ((target.chainId != number(8453) && target.chainId != number(84532)) ||
        target.address == zeroAddress || terms.sender == zeroAddress ||
        target.address == terms.sender || observed.chainId != target.chainId ||
        observed.sender != terms.sender || observed.blockHash == zeroHash ||
        observed.accountNonce != terms.nonce) {
        return std::unexpected{Failure{Error::InvalidIdentity}};
    }
    if (now < observed.blockUnixSeconds || now - observed.blockUnixSeconds > maximumAgeSeconds ||
        terms.expiresSeconds <= now ||
        terms.expiresSeconds - observed.blockUnixSeconds > maximumAgeSeconds) {
        return std::unexpected{Failure{Error::Expired}};
    }
    if (terms.call.calldata.size() < 4 ||
        terms.call.calldata.size() > evm::transaction::maximumCalldataSize ||
        terms.gasLimit == 0 || terms.maxFeePerGas == core::UInt256{} ||
        terms.assets.empty() || terms.assets.size() > maximumAssetLimits ||
        terms.assets.size() != observed.effects.size() ||
        terms.maximumTotalDebitWei == core::UInt256{}) {
        return std::unexpected{Failure{Error::InvalidTerms}};
    }
    const evm::transaction::Fields fields{target.chainId, terms.nonce,
        terms.maxPriorityFeePerGas, terms.maxFeePerGas, terms.gasLimit,
        target.address, terms.valueWei, terms.call.calldata};
    const auto preimage = evm::transaction::prepare(target.chainId, fields);
    if (!preimage) {
        return std::unexpected{Failure{preimage.error()}};
    }
    if (observed.preimage != *preimage) {
        return std::unexpected{Failure{Error::InvalidObservation}};
    }
    if (observed.outcome != SimulationOutcome::Succeeded ||
        observed.estimatedGas == 0 || observed.estimatedGas > terms.gasLimit ||
        observed.estimatedPricePerGas == core::UInt256{}) {
        return std::unexpected{Failure{Error::SimulationRequired}};
    }
    if (!atMost(observed.estimatedPricePerGas, terms.maxFeePerGas) ||
        !atMost(observed.estimatedL1FeeWei, terms.maximumL1FeeWei) ||
        !atMost(observed.estimatedOperatorFeeWei, terms.maximumOperatorFeeWei)) {
        return std::unexpected{Failure{Error::FeeBudgetExceeded}};
    }
    for (std::size_t i = 0; i < terms.assets.size(); ++i) {
        const auto& limit = terms.assets[i];
        const auto& effect = observed.effects[i];
        if (limit.token == zeroAddress || limit.account == zeroAddress ||
            (limit.maximumDebit != core::UInt256{} && limit.account != terms.sender) ||
            std::ranges::any_of(std::span{terms.assets}.first(i), [&](const auto& prior) {
                return prior.token == limit.token && prior.account == limit.account;
            })) {
            return std::unexpected{Failure{Error::InvalidTerms}};
        }
        if (limit.token != effect.token || limit.account != effect.account) {
            return std::unexpected{Failure{Error::InvalidObservation}};
        }
        if (!atMost(effect.grossDebit, limit.maximumDebit) ||
            !atMost(limit.minimumCredit, effect.grossCredit)) {
            return std::unexpected{Failure{Error::AssetLimitExceeded}};
        }
    }
    const auto estimated = fees::compose({number(observed.estimatedGas),
        observed.estimatedPricePerGas, observed.estimatedL1FeeWei, observed.estimatedOperatorFeeWei});
    if (!estimated) {
        return std::unexpected{Failure{estimated.error()}};
    }
    const auto budgeted = fees::compose({number(terms.gasLimit), terms.maxFeePerGas,
        terms.maximumL1FeeWei, terms.maximumOperatorFeeWei});
    if (!budgeted) {
        return std::unexpected{Failure{budgeted.error()}};
    }
    const auto estimatedDebit = estimated->totalFee.checkedAdd(terms.valueWei);
    const auto budgetedDebit = budgeted->totalFee.checkedAdd(terms.valueWei);
    if (!estimatedDebit || !budgetedDebit) {
        return std::unexpected{Failure{Error::ArithmeticOverflow}};
    }
    if (!atMost(*budgetedDebit, terms.maximumTotalDebitWei) ||
        !atMost(*budgetedDebit, observed.senderBalanceWei)) {
        return std::unexpected{Failure{Error::FeeBudgetExceeded}};
    }
    return Economics{*estimated, *budgeted, *estimatedDebit, *budgetedDebit};
}

}

auto deriveEffects(const Terms& terms, std::span<const TransferLog> logs,
    std::span<const AssetBalanceChange> balances)
    -> std::expected<std::vector<AssetEffect>, EffectError>
{
    if (terms.sender == zeroAddress || terms.assets.empty() ||
        terms.assets.size() > maximumAssetLimits || terms.assets.size() != balances.size()) {
        return std::unexpected{EffectError::InvalidLimits};
    }
    if (logs.size() > maximumTransferLogs) {
        return std::unexpected{EffectError::InvalidLog};
    }
    std::vector<AssetEffect> effects;
    std::vector<core::UInt256> running;
    effects.reserve(terms.assets.size());
    running.reserve(terms.assets.size());
    for (std::size_t i = 0; i < terms.assets.size(); ++i) {
        const auto& limit = terms.assets[i];
        const auto& balance = balances[i];
        if (limit.token == zeroAddress || limit.account == zeroAddress ||
            (limit.account != terms.sender && limit.maximumDebit != core::UInt256{}) ||
            limit.token != balance.token || limit.account != balance.account ||
            std::ranges::any_of(std::span{terms.assets}.first(i), [&](const auto& prior) {
                return prior.token == limit.token && prior.account == limit.account;
            })) {
            return std::unexpected{EffectError::InvalidLimits};
        }
        effects.push_back({limit.token, limit.account, {}, {}});
        running.push_back(balance.before);
    }
    const auto transferTopic = core::Hash256::fromHex(
        "0xddf252ad1be2c89b69c2b068fc378daa952ba7f163c4a11628f55a4df523b3ef").value();
    const auto decodeAddress = [](const core::Hash256& topic) -> std::optional<core::Address> {
        const auto bytes = topic.bytes();
        constexpr std::size_t prefixSize{12};
        if (std::ranges::any_of(std::span{bytes}.first<prefixSize>(),
                [](std::uint8_t byte) { return byte != 0; })) {
            return std::nullopt;
        }
        core::Address::Bytes result{};
        std::ranges::copy(std::span{bytes}.subspan<prefixSize>(), result.begin());
        return core::Address{result};
    };
    const auto apply = [&](const core::Address& token, const core::Address& account,
        const core::UInt256& amount, bool debit) -> std::expected<void, EffectError> {
        if (account == zeroAddress) {
            return {};
        }
        bool protectedAccount = account == terms.sender;
        for (std::size_t i = 0; i < effects.size(); ++i) {
            auto& effect = effects[i];
            if (effect.account != account) {
                continue;
            }
            protectedAccount = true;
            if (effect.token != token) {
                continue;
            }
            auto& total = debit ? effect.grossDebit : effect.grossCredit;
            const auto nextTotal = total.checkedAdd(amount);
            if (!nextTotal) {
                return std::unexpected{EffectError::ArithmeticOverflow};
            }
            const auto nextBalance = debit ? running[i].checkedSubtract(amount)
                : running[i].checkedAdd(amount);
            if (!nextBalance) {
                return std::unexpected{debit ? EffectError::BalanceMismatch
                    : EffectError::ArithmeticOverflow};
            }
            total = *nextTotal;
            running[i] = *nextBalance;
            return {};
        }
        if (protectedAccount) {
            return std::unexpected{EffectError::UnreviewedAsset};
        }
        return {};
    };
    std::optional<std::uint64_t> previous;
    for (const auto& log : logs) {
        if (log.token == zeroAddress || (previous && log.index <= *previous) ||
            log.topics.size() != 3 || log.topics.front() != transferTopic ||
            log.data.size() != core::UInt256::Bytes{}.size()) {
            return std::unexpected{EffectError::InvalidLog};
        }
        previous = log.index;
        const auto from = decodeAddress(log.topics[1]);
        const auto to = decodeAddress(log.topics[2]);
        if (!from || !to || (*from == zeroAddress && *to == zeroAddress)) {
            return std::unexpected{EffectError::InvalidLog};
        }
        core::UInt256::Bytes bytes{};
        std::ranges::copy(log.data, bytes.begin());
        const core::UInt256 amount{bytes};
        const auto debit = apply(log.token, *from, amount, true);
        if (!debit) {
            return std::unexpected{debit.error()};
        }
        const auto credit = apply(log.token, *to, amount, false);
        if (!credit) {
            return std::unexpected{credit.error()};
        }
    }
    for (std::size_t i = 0; i < effects.size(); ++i) {
        if (running[i] != balances[i].after) {
            return std::unexpected{EffectError::BalanceMismatch};
        }
        if (!atMost(effects[i].grossDebit, terms.assets[i].maximumDebit) ||
            !atMost(terms.assets[i].minimumCredit, effects[i].grossCredit)) {
            return std::unexpected{EffectError::LimitExceeded};
        }
    }
    return effects;
}

Review::Review(Terms terms, Observation observed, Economics economics,
    std::uint64_t reviewedAt) noexcept
    : m_terms{std::move(terms)}, m_observed{std::move(observed)},
      m_economics{economics}, m_reviewedAt{reviewedAt}
{
}

auto Review::capture(const Terms& terms, const Observation& observed, std::uint64_t now)
    -> std::expected<Review, Failure>
{
    // Bound variable-sized inputs before making owning copies.
    if (terms.assets.size() > maximumAssetLimits ||
        observed.effects.size() > maximumAssetLimits ||
        terms.call.calldata.size() > evm::transaction::maximumCalldataSize ||
        observed.preimage.size() > evm::transaction::maximumCalldataSize + 512) {
        return std::unexpected{Failure{Error::InvalidTerms}};
    }
    auto intent = terms;
    auto evidence = observed;
    const auto result = check(intent, evidence, now);
    if (!result) {
        return std::unexpected{result.error()};
    }
    return Review{std::move(intent), std::move(evidence), *result, now};
}

auto Review::terms() const -> Terms { return m_terms; }
auto Review::observation() const -> Observation { return m_observed; }
auto Review::economics() const noexcept -> Economics { return m_economics; }

auto Review::approve(const Observation& current, std::uint64_t now, Decision decision) const
    -> std::expected<Approved, Failure>
{
    if (decision != Decision::Approve) {
        return std::unexpected{Failure{Error::NotApproved}};
    }
    if (now < m_reviewedAt || !sameObservation(m_observed, current)) {
        return std::unexpected{Failure{Error::ObservationChanged}};
    }
    const auto result = check(m_terms, current, now);
    if (!result) {
        return std::unexpected{result.error()};
    }
    return Approved{m_observed.preimage, m_terms.sender, *result};
}

namespace {

auto sameObligationIdentity(const Obligation& a, const Obligation& b) noexcept -> bool
{
    if (const auto* allowance = std::get_if<AllowanceTransition>(&a)) {
        const auto* other = std::get_if<AllowanceTransition>(&b);
        return other && allowance->token == other->token &&
            allowance->owner == other->owner && allowance->spender == other->spender;
    }
    if (const auto* nft = std::get_if<NftTransition>(&a)) {
        const auto* other = std::get_if<NftTransition>(&b);
        return other && nft->collection == other->collection && nft->tokenId == other->tokenId;
    }
    if (const auto* lending = std::get_if<LendingTransition>(&a)) {
        const auto* other = std::get_if<LendingTransition>(&b);
        return other && lending->pool == other->pool && lending->owner == other->owner;
    }
    if (const auto* position = std::get_if<PositionLiquidityTransition>(&a)) {
        const auto* other = std::get_if<PositionLiquidityTransition>(&b);
        return other && position->collection == other->collection &&
            position->tokenId == other->tokenId;
    }
    if (const auto* permit = std::get_if<PermitAllowanceTransition>(&a)) {
        const auto* other = std::get_if<PermitAllowanceTransition>(&b);
        return other && permit->permit2 == other->permit2 && permit->owner == other->owner &&
            permit->token == other->token && permit->spender == other->spender;
    }
    if (const auto* bitmap = std::get_if<PermitNonceBitmapTransition>(&a)) {
        const auto* other = std::get_if<PermitNonceBitmapTransition>(&b);
        return other && bitmap->permit2 == other->permit2 && bitmap->owner == other->owner &&
            bitmap->word == other->word;
    }
    const auto* operation = std::get_if<OperatorTransition>(&a);
    const auto* other = std::get_if<OperatorTransition>(&b);
    return operation && other && operation->collection == other->collection &&
        operation->owner == other->owner && operation->operatorAddress == other->operatorAddress;
}

auto validNftState(const std::optional<NftState>& state) noexcept -> bool
{
    return !state || (state->owner != zeroAddress &&
        (!state->approved || (*state->approved != zeroAddress && *state->approved != state->owner)));
}

auto validLendingState(const LendingRiskState& state) noexcept -> bool
{
    core::UInt256::Bytes maximum{};
    maximum.fill(0xff);
    return (state.debtBase == core::UInt256{}) ==
        (state.healthFactorWad == core::UInt256{maximum});
}

auto fitsLiquidity(const std::optional<core::UInt256>& value) noexcept -> bool
{
    if (!value) {
        return true;
    }
    const auto bytes = value->bytes();
    return std::ranges::all_of(std::span{bytes}.first<16>(),
        [](std::uint8_t byte) { return byte == 0; });
}

constexpr std::uint64_t maximumPermit48{(std::uint64_t{1} << 48u) - 1};
constexpr std::uint64_t maximumPermitDurationSeconds{86'400};
constexpr std::uint64_t maximumPermitNonceAdvance{65'535};

auto validPermitState(const PermitAllowanceState& state) noexcept -> bool
{
    const auto bytes = state.amount.bytes();
    return state.expirationSeconds <= maximumPermit48 && state.nonce <= maximumPermit48 &&
        std::ranges::all_of(std::span{bytes}.first<12>(),
            [](std::uint8_t byte) { return byte == 0; });
}

auto checkPermitAllowance(const PermitAllowanceTransition& permit, const core::Address& sender,
    std::uint64_t blockSeconds) -> std::expected<void, ObligationError>
{
    if (permit.permit2 == zeroAddress || permit.owner != sender ||
        permit.permit2 == sender || permit.token == zeroAddress ||
        permit.token == permit.permit2 || permit.spender == zeroAddress ||
        permit.spender == permit.permit2 || !validPermitState(permit.before) ||
        !validPermitState(permit.after)) {
        return std::unexpected{ObligationError::InvalidIntent};
    }
    if (permit.after.nonce < permit.before.nonce ||
        permit.after.nonce - permit.before.nonce > maximumPermitNonceAdvance) {
        return std::unexpected{ObligationError::NonceRegression};
    }
    const auto bytes = permit.after.amount.bytes();
    if (std::ranges::all_of(std::span{bytes}.last<20>(),
            [](std::uint8_t byte) { return byte == 0xffu; })) {
        return std::unexpected{ObligationError::ForbiddenAuthority};
    }
    if (permit.after.amount != core::UInt256{} &&
        (permit.after.expirationSeconds <= blockSeconds ||
            permit.after.expirationSeconds - blockSeconds > maximumPermitDurationSeconds)) {
        return std::unexpected{ObligationError::ForbiddenAuthority};
    }
    return {};
}

auto checkPermitBitmap(const PermitNonceBitmapTransition& bitmap, const core::Address& sender)
    -> std::expected<void, ObligationError>
{
    if (bitmap.permit2 == zeroAddress || bitmap.permit2 == sender || bitmap.owner != sender ||
        bitmap.word.bytes().front() != 0) {
        return std::unexpected{ObligationError::InvalidIntent};
    }
    const auto before = bitmap.before.bytes();
    const auto after = bitmap.after.bytes();
    for (std::size_t i = 0; i < before.size(); ++i) {
        if ((before[i] & after[i]) != before[i]) {
            return std::unexpected{ObligationError::NonceRegression};
        }
    }
    return {};
}

auto checkObligation(const Obligation& obligation, const core::Address& sender,
    std::uint64_t blockSeconds)
    -> std::expected<void, ObligationError>
{
    if (const auto* allowance = std::get_if<AllowanceTransition>(&obligation)) {
        if (allowance->token == zeroAddress || allowance->owner != sender ||
            allowance->spender == zeroAddress || allowance->spender == sender) {
            return std::unexpected{ObligationError::InvalidIntent};
        }
        core::UInt256::Bytes maximum{};
        maximum.fill(0xff);
        if (allowance->after == core::UInt256{maximum}) {
            return std::unexpected{ObligationError::ForbiddenAuthority};
        }
        return {};
    }
    if (const auto* nft = std::get_if<NftTransition>(&obligation)) {
        if (nft->collection == zeroAddress || (!nft->before && !nft->after) ||
            !validNftState(nft->before) || !validNftState(nft->after) ||
            ((!nft->before || nft->before->owner != sender) &&
                (!nft->after || nft->after->owner != sender))) {
            return std::unexpected{ObligationError::InvalidIntent};
        }
        if (nft->after && nft->after->approved &&
            (!nft->before || nft->before->owner != nft->after->owner)) {
            return std::unexpected{ObligationError::ForbiddenAuthority};
        }
        return {};
    }
    if (const auto* lending = std::get_if<LendingTransition>(&obligation)) {
        constexpr std::uint64_t oneWad{1'000'000'000'000'000'000ULL};
        if (lending->pool == zeroAddress || lending->owner != sender ||
            lending->priceOracle == zeroAddress || lending->baseCurrencyUnit == core::UInt256{} ||
            !atMost(number(oneWad), lending->minimumHealthFactorWad) ||
            !validLendingState(lending->before) || !validLendingState(lending->after)) {
            return std::unexpected{ObligationError::InvalidIntent};
        }
        if (!atMost(lending->after.debtBase, lending->maximumDebtBase) ||
            !atMost(lending->minimumCollateralBase, lending->after.collateralBase) ||
            !atMost(lending->minimumHealthFactorWad, lending->after.healthFactorWad)) {
            return std::unexpected{ObligationError::RiskLimitExceeded};
        }
        return {};
    }
    if (const auto* position = std::get_if<PositionLiquidityTransition>(&obligation)) {
        if (position->collection == zeroAddress || (!position->before && !position->after) ||
            !fitsLiquidity(position->before) || !fitsLiquidity(position->after)) {
            return std::unexpected{ObligationError::InvalidIntent};
        }
        return {};
    }
    if (const auto* permit = std::get_if<PermitAllowanceTransition>(&obligation)) {
        return checkPermitAllowance(*permit, sender, blockSeconds);
    }
    if (const auto* bitmap = std::get_if<PermitNonceBitmapTransition>(&obligation)) {
        return checkPermitBitmap(*bitmap, sender);
    }
    const auto* operation = std::get_if<OperatorTransition>(&obligation);
    if (!operation || operation->collection == zeroAddress || operation->owner != sender ||
        operation->operatorAddress == zeroAddress || operation->operatorAddress == sender) {
        return std::unexpected{ObligationError::InvalidIntent};
    }
    if (operation->after) {
        return std::unexpected{ObligationError::ForbiddenAuthority};
    }
    return {};
}

auto checkPositionOwner(const PositionLiquidityTransition& position,
    std::span<const Obligation> intent, const core::Address& sender) -> bool
{
    for (const auto& entry : intent) {
        const auto* nft = std::get_if<NftTransition>(&entry);
        if (!nft || nft->collection != position.collection || nft->tokenId != position.tokenId) {
            continue;
        }
        return nft->before.has_value() == position.before.has_value() &&
            nft->after.has_value() == position.after.has_value() &&
            (!nft->before || nft->before->owner == sender) &&
            (!nft->after || (nft->after->owner == sender && !nft->after->approved));
    }
    return false;
}

auto checkObligations(const Observation& observed, std::span<const Obligation> intent,
    const ObligationEvidence& evidence) -> std::expected<void, ObligationError>
{
    if (intent.empty() || intent.size() > maximumObligations) {
        return std::unexpected{ObligationError::InvalidIntent};
    }
    if (evidence.chainId != observed.chainId || evidence.blockHash != observed.blockHash ||
        evidence.blockNumber != observed.blockNumber || evidence.sender != observed.sender ||
        !std::ranges::equal(evidence.preimage, observed.preimage) ||
        !std::ranges::equal(evidence.transitions, intent)) {
        return std::unexpected{ObligationError::EvidenceMismatch};
    }
    for (std::size_t i = 0; i < intent.size(); ++i) {
        if (std::ranges::any_of(intent.first(i), [&](const auto& prior) {
                return sameObligationIdentity(prior, intent[i]);
            })) {
            return std::unexpected{ObligationError::DuplicateIdentity};
        }
        const auto checked = checkObligation(intent[i], observed.sender, observed.blockUnixSeconds);
        if (!checked) {
            return std::unexpected{checked.error()};
        }
        if (const auto* position = std::get_if<PositionLiquidityTransition>(&intent[i]);
            position && !checkPositionOwner(*position, intent, observed.sender)) {
            return std::unexpected{ObligationError::PositionMismatch};
        }
    }
    return {};
}

}

ObligationReview::ObligationReview(const Review& economic, std::vector<Obligation> obligations)
    : m_economic{economic}, m_obligations{std::move(obligations)}
{
}

auto ObligationReview::capture(const Terms& terms, const Observation& observed,
    std::span<const Obligation> intent, const ObligationEvidence& evidence, std::uint64_t now)
    -> std::expected<ObligationReview, ObligationFailure>
{
    const auto checked = checkObligations(observed, intent, evidence);
    if (!checked) {
        return std::unexpected{ObligationFailure{checked.error()}};
    }
    const auto economic = Review::capture(terms, observed, now);
    if (!economic) {
        return std::unexpected{ObligationFailure{economic.error()}};
    }
    return ObligationReview{*economic, {intent.begin(), intent.end()}};
}

auto ObligationReview::terms() const -> Terms { return m_economic.terms(); }

auto ObligationReview::observation() const -> Observation { return m_economic.observation(); }

auto ObligationReview::economics() const noexcept -> Economics { return m_economic.economics(); }

auto ObligationReview::obligations() const -> std::vector<Obligation> { return m_obligations; }

auto ObligationReview::approve(const Observation& current, const ObligationEvidence& evidence,
    std::uint64_t now, Decision decision) const -> std::expected<Approved, ObligationFailure>
{
    const auto checked = checkObligations(current, m_obligations, evidence);
    if (!checked) {
        return std::unexpected{ObligationFailure{checked.error()}};
    }
    auto result = m_economic.approve(current, now, decision);
    if (!result) {
        return std::unexpected{ObligationFailure{result.error()}};
    }
    return std::move(*result);
}

}
