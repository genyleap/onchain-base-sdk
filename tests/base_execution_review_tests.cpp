#include <algorithm>
#include <array>
#include <cstdint>
#include <expected>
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
