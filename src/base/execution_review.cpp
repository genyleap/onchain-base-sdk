module;

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <span>
#include <utility>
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

}
