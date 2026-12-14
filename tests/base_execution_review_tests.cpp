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
