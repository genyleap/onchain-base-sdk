#include <algorithm>
#include <array>
#include <limits>
#include <charconv>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <optional>
#include <print>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

import onchain.core;
import onchain.crypto;
import onchain.base.execution_review;
import onchain.base.fees;
import onchain.evm.transaction;
import onchain.evm.contract;
import onchain.evm.contract.defi;

namespace {

namespace core = onchain::core;
namespace contract = onchain::evm::contract;
namespace defi = contract::defi;
namespace v2 = defi::uniswap_v2;
namespace v3 = defi::uniswap_v3;
namespace v4 = defi::uniswap_v4;
namespace aave = defi::aave_v3;
namespace review = onchain::base::execution_review;

auto address(std::string_view value) -> core::Address
{
    return core::Address::fromHex(value).value();
}

auto number(std::string_view value) -> core::UInt256
{
    return core::UInt256::fromDecimal(value).value();
}

auto target(std::string_view value, bool isolated = false) -> contract::Target
{
    return {number(isolated ? "84532" : "8453"), address(value)};
}

auto bytes(std::string_view value) -> std::optional<std::vector<std::uint8_t>>
{
    if (!value.starts_with("0x") || value.size() > 8194 || value.size() % 2 != 0) {
        return std::nullopt;
    }
    std::vector<std::uint8_t> result;
    result.reserve((value.size() - 2) / 2);
    for (std::size_t i = 2; i < value.size(); i += 2) {
        unsigned int byte{};
        const auto parsed = std::from_chars(value.data() + i, value.data() + i + 2, byte, 16);
        if (parsed.ec != std::errc{} || parsed.ptr != value.data() + i + 2 || byte > 255) {
            return std::nullopt;
        }
        result.push_back(static_cast<std::uint8_t>(byte));
    }
    return result;
}

int emit(const defi::PreparedCall& call)
{
    if (!call) {
        return 1;
    }
    constexpr std::string_view digits{"0123456789abcdef"};
    std::string wire{"0x"};
    wire.reserve(2 + call->calldata.size() * 2);
    for (const auto byte : call->calldata) {
        wire.push_back(digits[byte >> 4u]);
        wire.push_back(digits[byte & 0x0fu]);
    }
    std::println("{}", wire);
    return 0;
}

int effects(int argc, char** argv)
{
    constexpr int fixed{11};
    constexpr int fields{6};
    if (argc < fixed || (argc - fixed) % fields != 0 || (argc - fixed) / fields > 16) {
        return 2;
    }
    const auto token0 = address(argv[2]);
    const auto token1 = address(argv[3]);
    const auto owner = address(argv[4]);
    const auto input = number(argv[5]);
    const auto minimum = number(argv[6]);
    const auto before0 = number(argv[7]);
    const auto after0 = number(argv[8]);
    const auto before1 = number(argv[9]);
    const auto after1 = number(argv[10]);
    const review::Terms terms{{{number("84532"), owner}, {}}, owner, {}, 0, 0, {}, {}, {}, {}, {}, 0,
        {{token0, owner, input, {}}, {token1, owner, {}, minimum}}};
    const std::array balances{review::AssetBalanceChange{token0, owner, before0, after0},
        review::AssetBalanceChange{token1, owner, before1, after1}};

    struct OwnedLog final {
        std::uint64_t index;
        core::Address token;
        std::array<core::Hash256, 3> topics;
        std::vector<std::uint8_t> data;
    };

    std::vector<OwnedLog> owned;
    owned.reserve(static_cast<std::size_t>((argc - fixed) / fields));
    for (int i = fixed; i < argc; i += fields) {
        std::uint64_t index{};
        const std::string_view text{argv[i]};
        const auto parsed = std::from_chars(text.data(), text.data() + text.size(), index);
        const auto data = bytes(argv[i + 5]);
        if (parsed.ec != std::errc{} || parsed.ptr != text.data() + text.size() || !data) {
            return 2;
        }
        owned.push_back({index, address(argv[i + 1]),
            {core::Hash256::fromHex(argv[i + 2]).value(), core::Hash256::fromHex(argv[i + 3]).value(),
                core::Hash256::fromHex(argv[i + 4]).value()},
            *data});
    }
    std::vector<review::TransferLog> logs;
    logs.reserve(owned.size());
    for (const auto& log : owned) {
        logs.push_back({log.index, log.token, log.topics, log.data});
    }
    const auto result = review::deriveEffects(terms, logs, balances);
    if (!result || result->size() != 2) {
        return 3;
    }
    std::println("{} {} {} {}", (*result)[0].grossDebit.toDecimal(), (*result)[0].grossCredit.toDecimal(),
        (*result)[1].grossDebit.toDecimal(), (*result)[1].grossCredit.toDecimal());
    return 0;
}

// Test-only oracle: verify the exact canonical pool preimage before returning
// the independently computed hash. Not a general cryptographic provider.
class PoolFixtureHash final : public onchain::crypto::KeccakProvider {
public:
    PoolFixtureHash(std::span<const std::uint8_t> key, core::Hash256 digest)
        : m_key{key.begin(), key.end()}, m_digest{digest}
    {
    }

    auto digest(
        std::span<const std::byte> key) const -> std::expected<core::Hash256, onchain::crypto::Error> override
    {
        if (!std::ranges::equal(key, std::as_bytes(std::span{m_key}))) {
            return std::unexpected{onchain::crypto::Error::InvalidInput};
        }
        return m_digest;
    }

private:
    std::vector<std::uint8_t> m_key;
    core::Hash256 m_digest;
};

auto integer64(std::string_view text) -> std::optional<std::uint64_t>
{
    std::uint64_t value{};
    const auto parsed = std::from_chars(text.data(), text.data() + text.size(), value);
    if (parsed.ec != std::errc{} || parsed.ptr != text.data() + text.size()) {
        return std::nullopt;
    }
    return value;
}

// Read-only historical fee inputs; the caller independently correlates the
// receipt and oracle, and explicitly selects the applicable formula.
int feeReview(int argc, char** argv)
{
    if (argc != 9) {
        return 2;
    }
    namespace fees = onchain::base::fees;
    const std::string_view profile{argv[2]};
    if (profile != "jovian" && profile != "isthmus") {
        return 2;
    }
    const auto gas = integer64(argv[3]);
    const auto scalar = integer64(argv[6]);
    const auto constant = integer64(argv[7]);
    const auto price = core::UInt256::fromDecimal(argv[4]);
    const auto l1 = core::UInt256::fromDecimal(argv[5]);
    const auto observedOperator = core::UInt256::fromDecimal(argv[8]);
    if (!gas || !scalar || !constant || !price || !l1 || !observedOperator ||
        *scalar > std::numeric_limits<std::uint32_t>::max()) {
        return 2;
    }
    const auto formula = profile == "jovian" ? fees::OperatorFormula::Jovian : fees::OperatorFormula::Isthmus;
    const auto computed = fees::operatorFee(formula, {*gas, static_cast<std::uint32_t>(*scalar), *constant});
    if (!computed || *computed != *observedOperator) {
        return 3;
    }
    const auto result = fees::compose({number(argv[3]), *price, *l1, *computed});
    if (!result) {
        return 4;
    }
    std::println("{} {} {} {}", result->l2ExecutionFee.toDecimal(), result->l1DataFee.toDecimal(),
        result->operatorFee.toDecimal(), result->totalFee.toDecimal());
    return 0;
}

// Retrospective simulation evidence from a network-disabled reference execution.
int lendingReview(int argc, char** argv)
{
    if (argc != 36) {
        return 2;
    }
    const auto pool = target(argv[2], true);
    const auto owner = address(argv[3]);
    const auto oracle = address(argv[4]);
    const auto block = core::Hash256::fromHex(argv[5]);
    const auto height = integer64(argv[6]);
    const auto stamp = integer64(argv[7]);
    const auto nonce = integer64(argv[8]);
    const auto gasLimit = integer64(argv[9]);
    const auto gasUsed = integer64(argv[12]);
    const auto wire = bytes(argv[16]);
    if (!block || !height || !stamp || !nonce || !gasLimit || !gasUsed || !wire ||
        *stamp > std::numeric_limits<std::uint64_t>::max() - 60) {
        return 2;
    }
    const auto risk = [&](int i) -> review::LendingRiskState {
        return {number(argv[i]), number(argv[i + 1]), number(argv[i + 2])};
    };
    const auto expected = risk(23);
    const auto token0 = address(argv[26]);
    const auto token1 = address(argv[31]);
    const review::Terms terms{{pool, *wire}, owner, {}, *nonce, *gasLimit, number(argv[10]), number(argv[11]),
        {}, {}, number(argv[15]), *stamp + 60,
        {{token0, owner, number(argv[27]), number(argv[28])},
            {token1, owner, number(argv[32]), number(argv[33])}}};
    namespace transaction = onchain::evm::transaction;
    const auto preimage =
        transaction::prepare(pool.chainId, {pool.chainId, *nonce, terms.maxPriorityFeePerGas,
                                               terms.maxFeePerGas, *gasLimit, pool.address, {}, *wire});
    if (!preimage) {
        return 3;
    }
    const review::Observation observed{pool.chainId, *block, *height, *stamp, owner, *nonce, *preimage,
        review::SimulationOutcome::Succeeded, *gasUsed, number(argv[13]), {}, {}, number(argv[14]),
        {{token0, owner, number(argv[29]), number(argv[30])},
            {token1, owner, number(argv[34]), number(argv[35])}}};
    const review::LendingTransition intent{pool.address, owner, oracle, number("100000000"), risk(17),
        expected, expected.debtBase, expected.collateralBase, number("1000000000000000000")};
    auto actual = intent;
    actual.after = risk(20);
    const std::array intentions{review::Obligation{intent}};
    const std::array transitions{review::Obligation{actual}};
    const review::ObligationEvidence evidence{pool.chainId, *block, *height, owner, *preimage, transitions};
    const auto captured = review::ObligationReview::capture(terms, observed, intentions, evidence, *stamp);
    if (!captured) {
        return 4;
    }
    const auto approved = captured->approve(observed, evidence, *stamp, review::Decision::Approve);
    auto changed = evidence;
    changed.blockNumber ^= 1;
    if (!approved || approved->requiredSender != owner || approved->preimage != *preimage ||
        captured->approve(observed, evidence, *stamp, review::Decision::Reject) ||
        captured->approve(observed, changed, *stamp, review::Decision::Approve)) {
        return 5;
    }
    auto mismatched = actual;
    mismatched.after.healthFactorWad = {};
    const std::array wrong{review::Obligation{mismatched}};
    changed = evidence;
    changed.transitions = wrong;
    if (captured->approve(observed, changed, *stamp, review::Decision::Approve)) {
        return 6;
    }
    auto insufficient = terms;
    insufficient.maximumTotalDebitWei = number("1");
    if (review::ObligationReview::capture(insufficient, observed, intentions, evidence, *stamp)) {
        return 7;
    }
    const auto economics = approved->economics;
    std::println(
        "{} {}", economics.estimatedFees.totalFee.toDecimal(), economics.budgetedDebitWei.toDecimal());
    return 0;
}

// Retrospective NFT and liquidity evidence from the isolated reference fixture.
int positionReview(int argc, char** argv)
{
    if (argc != 34) {
        return 2;
    }
    const auto collection = target(argv[2], true);
    const auto owner = address(argv[3]);
    const auto block = core::Hash256::fromHex(argv[4]);
    const auto height = integer64(argv[5]);
    const auto stamp = integer64(argv[6]);
    const auto nonce = integer64(argv[7]);
    const auto gasLimit = integer64(argv[8]);
    const auto gasUsed = integer64(argv[11]);
    const auto wire = bytes(argv[15]);
    if (!block || !height || !stamp || !nonce || !gasLimit || !gasUsed || !wire ||
        *stamp > std::numeric_limits<std::uint64_t>::max() - 60) {
        return 2;
    }
    const auto tokenId = number(argv[16]);
    const auto zero = address("0x0000000000000000000000000000000000000000");
    const auto state = [&](int index) -> std::optional<review::NftState> {
        const auto account = address(argv[index]);
        const auto approved = address(argv[index + 1]);
        if (account == zero) {
            return std::nullopt;
        }
        return review::NftState{account, approved == zero ? std::nullopt : std::optional{approved}};
    };
    const auto before = state(17);
    const auto after = state(19);
    const auto oldLiquidity = before ? std::optional{number(argv[21])} : std::nullopt;
    const auto newLiquidity = number(argv[22]);
    const auto expectedLiquidity = number(argv[23]);
    const auto token0 = address(argv[24]);
    const auto token1 = address(argv[29]);
    const review::Terms terms{{collection, *wire}, owner, {}, *nonce, *gasLimit, number(argv[9]),
        number(argv[10]), {}, {}, number(argv[14]), *stamp + 60,
        {{token0, owner, number(argv[25]), number(argv[26])},
            {token1, owner, number(argv[30]), number(argv[31])}}};
    namespace transaction = onchain::evm::transaction;
    const auto preimage = transaction::prepare(
        collection.chainId, {collection.chainId, *nonce, terms.maxPriorityFeePerGas, terms.maxFeePerGas,
                                *gasLimit, collection.address, {}, *wire});
    if (!preimage) {
        return 3;
    }
    const review::Observation observed{collection.chainId, *block, *height, *stamp, owner, *nonce, *preimage,
        review::SimulationOutcome::Succeeded, *gasUsed, number(argv[12]), {}, {}, number(argv[13]),
        {{token0, owner, number(argv[27]), number(argv[28])},
            {token1, owner, number(argv[32]), number(argv[33])}}};
    const review::NftState expectedOwner{owner, {}};
    const review::NftTransition nft{
        collection.address, tokenId, before ? std::optional{expectedOwner} : std::nullopt, expectedOwner};
    const review::PositionLiquidityTransition position{
        collection.address, tokenId, oldLiquidity, expectedLiquidity};
    const std::array intent{review::Obligation{nft}, review::Obligation{position}};
    const std::array actual{
        review::Obligation{review::NftTransition{collection.address, tokenId, before, after}},
        review::Obligation{
            review::PositionLiquidityTransition{collection.address, tokenId, oldLiquidity, newLiquidity}}};
    const review::ObligationEvidence evidence{collection.chainId, *block, *height, owner, *preimage, actual};
    const auto captured = review::ObligationReview::capture(terms, observed, intent, evidence, *stamp);
    if (!captured) {
        return 4;
    }
    const auto approved = captured->approve(observed, evidence, *stamp, review::Decision::Approve);
    const std::array missingOwner{review::Obligation{position}};
    auto changed = evidence;
    changed.transitions = missingOwner;
    if (!approved || approved->preimage != *preimage || approved->requiredSender != owner ||
        captured->approve(observed, evidence, *stamp, review::Decision::Reject) ||
        review::ObligationReview::capture(terms, observed, missingOwner, changed, *stamp)) {
        return 5;
    }
    auto wrongPosition = position;
    wrongPosition.after = {};
    const std::array wrong{review::Obligation{nft}, review::Obligation{wrongPosition}};
    changed.transitions = wrong;
    if (captured->approve(observed, changed, *stamp, review::Decision::Approve)) {
        return 6;
    }
    std::println("{} {}", approved->economics.estimatedFees.totalFee.toDecimal(),
        approved->economics.budgetedDebitWei.toDecimal());
    return 0;
}

// Retrospective finite authority changes in the isolated fixture.
int authorityReview(int argc, char** argv)
{
    if (argc != 28) {
        return 2;
    }
    const auto destination = target(argv[2], true);
    const auto owner = address(argv[3]);
    const auto token = address(argv[4]);
    const auto spender = address(argv[5]);
    const auto block = core::Hash256::fromHex(argv[6]);
    const auto height = integer64(argv[7]);
    const auto stamp = integer64(argv[8]);
    const auto nonce = integer64(argv[9]);
    const auto gasLimit = integer64(argv[10]);
    const auto gasUsed = integer64(argv[13]);
    const auto wire = bytes(argv[17]);
    if (!block || !height || !stamp || !nonce || !gasLimit || !gasUsed || !wire ||
        *stamp > std::numeric_limits<std::uint64_t>::max() - 60) {
        return 2;
    }
    const std::string_view kind{argv[18]};
    const auto transition = [&](int index) -> std::optional<review::Obligation> {
        if (kind == "operator") {
            const std::string_view before{argv[19]};
            const std::string_view after{argv[index]};
            if ((before != "0" && before != "1") || (after != "0" && after != "1")) {
                return std::nullopt;
            }
            return review::OperatorTransition{
                destination.address, owner, spender, before == "1", after == "1"};
        }
        if (kind == "erc20") {
            return review::AllowanceTransition{token, owner, spender, number(argv[19]), number(argv[index])};
        }
        if (kind == "bitmap") {
            return review::PermitNonceBitmapTransition{
                destination.address, owner, number("1"), number(argv[19]), number(argv[index])};
        }
        if (kind != "permit") {
            return std::nullopt;
        }
        const auto oldExpiration = integer64(argv[20]);
        const auto oldNonce = integer64(argv[21]);
        const auto expiration = integer64(argv[index + 1]);
        const auto sequence = integer64(argv[index + 2]);
        if (!oldExpiration || !oldNonce || !expiration || !sequence) {
            return std::nullopt;
        }
        return review::PermitAllowanceTransition{destination.address, owner, token, spender,
            {number(argv[19]), *oldExpiration, *oldNonce}, {number(argv[index]), *expiration, *sequence}};
    };
    const auto expected = transition(22);
    const auto actual = transition(25);
    if (!expected || !actual) {
        return 2;
    }
    const review::Terms terms{{destination, *wire}, owner, {}, *nonce, *gasLimit, number(argv[11]),
        number(argv[12]), {}, {}, number(argv[16]), *stamp + 60, {{token, owner, {}, {}}}};
    namespace transaction = onchain::evm::transaction;
    const auto preimage = transaction::prepare(
        destination.chainId, {destination.chainId, *nonce, terms.maxPriorityFeePerGas, terms.maxFeePerGas,
                                 *gasLimit, destination.address, {}, *wire});
    if (!preimage) {
        return 3;
    }
    const review::Observation observed{destination.chainId, *block, *height, *stamp, owner, *nonce, *preimage,
        review::SimulationOutcome::Succeeded, *gasUsed, number(argv[14]), {}, {}, number(argv[15]),
        {{token, owner, {}, {}}}};
    const std::array intent{*expected};
    const std::array transitions{*actual};
    const review::ObligationEvidence evidence{
        destination.chainId, *block, *height, owner, *preimage, transitions};
    const auto captured = review::ObligationReview::capture(terms, observed, intent, evidence, *stamp);
    // A blanket NFT grant may exist in a reference fixture, but must never
    // be approved by this restricted economic review.
    if (kind == "operator" && std::string_view{argv[22]} == "1") {
        if (captured ||
            captured.error() != review::ObligationFailure{review::ObligationError::ForbiddenAuthority}) {
            return 7;
        }
        std::println("FORBIDDEN_AUTHORITY");
        return 0;
    }
    if (!captured) {
        return 4;
    }
    const auto approved = captured->approve(observed, evidence, *stamp, review::Decision::Approve);
    auto changed = evidence;
    changed.blockNumber ^= 1;
    if (!approved || approved->preimage != *preimage || approved->requiredSender != owner ||
        captured->approve(observed, evidence, *stamp, review::Decision::Reject) ||
        captured->approve(observed, changed, *stamp, review::Decision::Approve)) {
        return 5;
    }
    changed = evidence;
    const std::array duplicate{*actual, *actual};
    changed.transitions = duplicate;
    if (captured->approve(observed, changed, *stamp, review::Decision::Approve) ||
        review::ObligationReview::capture(terms, observed, duplicate, changed, *stamp)) {
        return 6;
    }
    std::println("{} {}", approved->economics.estimatedFees.totalFee.toDecimal(),
        approved->economics.budgetedDebitWei.toDecimal());
    return 0;
}

int hookReview(int argc, char** argv, std::string_view mode)
{
    if (argc != 18) {
        return 2;
    }
    const auto destination = target(argv[2], true);
    const auto manager = target(argv[3], true);
    const v4::PoolKey pool{address(argv[4]), address(argv[5]), 500, 10, address(argv[7])};
    const auto owner = address(argv[6]);
    const auto id = core::Hash256::fromHex(argv[8]).value();
    const auto code = core::Hash256::fromHex(argv[9]).value();
    const auto block = core::Hash256::fromHex(argv[10]).value();
    const auto height = integer64(argv[11]);
    const auto now = integer64(argv[12]);
    const auto slotWire = bytes(argv[13]);
    const auto key = bytes(argv[14]);
    const auto positionWire = bytes(argv[15]);
    if (!height || !now || *now > std::numeric_limits<std::uint64_t>::max() - 60 || !slotWire || !key ||
        key->size() != 160 || !positionWire) {
        return 2;
    }
    const auto slot = v4::decodeSlot0(*slotWire);
    if (!slot) {
        return 3;
    }
    const PoolFixtureHash provider{*key, id};
    if (mode == "hook-swap") {
        const v4::HookSwapTerms terms{destination, manager, pool, owner, code, true,
            v3::Direction::ExactInput, number("10"), number("1"), number("1"), 500, *now + 60};
        const v4::HookObservation observation{destination, manager, id, code, block, *height, *now, *slot};
        const auto review = v4::HookSwapReview::capture(terms, observation, *now, provider);
        if (!review || review->prepare(observation, *now, v4::HookDecision::Reject)) {
            return 4;
        }
        const auto prepared = review->prepare(observation, *now, v4::HookDecision::Approve);
        return prepared ? emit(*prepared) : 5;
    }
    const bool mint = mode == "hook-mint";
    const bool increase = mode == "hook-increase";
    const bool decrease = mode == "hook-decrease";
    if (!mint && !increase && !decrease && mode != "hook-collect") {
        return 2;
    }
    const auto action = mint       ? v4::HookLiquidityAction::Mint
                        : increase ? v4::HookLiquidityAction::Increase
                        : decrease ? v4::HookLiquidityAction::Decrease
                                   : v4::HookLiquidityAction::Collect;
    const auto tokenId = number(argv[17]);
    std::optional<v4::HookPositionState> state;
    if (!mint) {
        const auto info = v4::decodePositionInfo(*positionWire, provider);
        if (!info) {
            return 6;
        }
        state = v4::HookPositionState{tokenId, owner, *info, number(argv[16])};
    }
    const auto limit = number(mint ? "100" : increase ? "20" : decrease ? "1" : "0");
    const v4::HookLiquidityTerms terms{destination, manager, pool, owner, code, action,
        mint ? std::nullopt : std::optional{tokenId}, -10, 10,
        number(mint                   ? "100000"
               : increase || decrease ? "10000"
                                      : "0"),
        limit, limit, *now + 60};
    const v4::HookLiquidityObservation observed{
        destination, manager, id, code, block, *height, *now, *slot, state};
    const auto review = v4::HookLiquidityReview::capture(terms, observed, *now, provider);
    if (!review || review->prepare(observed, *now, v4::HookDecision::Reject)) {
        return 7;
    }
    const auto prepared = review->prepare(observed, *now, v4::HookDecision::Approve);
    return prepared && prepared->requiredSender == owner ? emit(prepared->call) : 8;
}

int pathReview(int argc, char** argv, std::string_view mode)
{
    // Two original hops, followed by zero to two (currency, slot, key, ID) groups.
    if (argc < 19 || argc > 27 || (argc - 19) % 4 != 0) {
        return 2;
    }
    const auto router = target(argv[2], true);
    const auto manager = target(argv[3], true);
    const auto owner = address(argv[4]);
    const auto zero = address("0x0000000000000000000000000000000000000000");
    const auto currency0 = address(argv[5]);
    const auto currency1 = address(argv[6]);
    const auto currency2 = address(argv[7]);
    const bool exactOutput = mode.ends_with("-out");
    const auto direction = exactOutput ? v3::Direction::ExactOutput : v3::Direction::ExactInput;
    const auto amount = number(exactOutput ? "5" : "10");
    const auto limit = number(exactOutput ? "20" : "1");
    const auto height = integer64(argv[11]);
    const auto now = integer64(argv[12]);
    if (!height || !now || *now > std::numeric_limits<std::uint64_t>::max() - 60) {
        return 2;
    }
    const defi::Deadline deadline{*now, *now + 60};
    const auto hopCount = static_cast<std::size_t>(2 + (argc - 19) / 4);
    const auto native = mode.starts_with("native-path-");
    const auto hook = address(argv[8]);
    std::vector<v4::PoolKey> pools{
        {currency0, currency1, native ? 500u : v4::dynamicFeeFlag, 10, native ? zero : hook},
        {currency1, currency2, 500, 10, zero}};
    pools.reserve(hopCount);
    auto previous = currency2;
    for (int i = 19; i < argc; i += 4) {
        const auto next = address(argv[i]);
        pools.push_back({previous, next, 500, 10, zero});
        previous = next;
    }
    const std::vector prices(hopCount, number("1"));
    if (native) {
        if (currency0 != zero) {
            return 3;
        }
        const auto prepared = v4::swapNativeInputPath(router, pools, direction, amount, limit, prices,
            deadline, v4::NativeRefund::EntireContractBalanceToCaller);
        if (!prepared) {
            return 3;
        }
        std::println("{}", prepared->value.toDecimal());
        return emit(prepared->call);
    }
    const auto code = core::Hash256::fromHex(argv[9]).value();
    const auto block = core::Hash256::fromHex(argv[10]).value();
    const auto emptyHash = core::Hash256{core::Hash256::Bytes{}};

    class RouteHash final : public onchain::crypto::KeccakProvider {
    public:
        explicit RouteHash(std::vector<PoolFixtureHash> fixtures) : m_fixtures{std::move(fixtures)}
        {
        }

        auto digest(std::span<const std::byte> key) const
            -> std::expected<core::Hash256, onchain::crypto::Error> override
        {
            for (const auto& fixture : m_fixtures) {
                if (const auto result = fixture.digest(key); result) {
                    return result;
                }
            }
            return std::unexpected{onchain::crypto::Error::InvalidInput};
        }

    private:
        std::vector<PoolFixtureHash> m_fixtures;
    };

    std::vector<PoolFixtureHash> fixtures;
    std::vector<v4::HookObservation> observed;
    std::vector<v4::HookPathHop> hops;
    fixtures.reserve(hopCount);
    observed.reserve(hopCount);
    hops.reserve(hopCount);
    const auto addHop = [&](std::size_t index, int slotArg, int keyArg, int idArg) -> bool {
        const auto key = bytes(argv[keyArg]);
        const auto wire = bytes(argv[slotArg]);
        const auto id = core::Hash256::fromHex(argv[idArg]);
        if (!key || key->size() != 160 || !wire || !id) {
            return false;
        }
        const auto slot = v4::decodeSlot0(*wire);
        if (!slot) {
            return false;
        }
        const auto hookCode = index == 0 ? code : emptyHash;
        fixtures.emplace_back(*key, *id);
        observed.push_back({router, manager, *id, hookCode, block, *height, *now, *slot});
        hops.push_back({pools[index], hookCode, prices[index], 500});
        return true;
    };
    if (!addHop(0, 13, 15, 16) || !addHop(1, 14, 17, 18)) {
        return 3;
    }
    for (int i = 19; i < argc; i += 4) {
        const auto index = static_cast<std::size_t>(2 + (i - 19) / 4);
        if (!addHop(index, i + 1, i + 2, i + 3)) {
            return 3;
        }
    }
    const RouteHash provider{std::move(fixtures)};
    if (mode.starts_with("dynamic-single-")) {
        if (hopCount != 2) {
            return 2;
        }
        const v4::HookSwapTerms terms{router, manager, pools.front(), owner, code, true, direction, amount,
            limit, prices.front(), 500, deadline.expiresSeconds};
        const auto reviewed = v4::HookSwapReview::capture(terms, observed.front(), *now, provider);
        if (!reviewed || reviewed->prepare(observed.front(), *now, v4::HookDecision::Reject)) {
            return 4;
        }
        const auto prepared = reviewed->prepare(observed.front(), *now, v4::HookDecision::Approve);
        return prepared ? emit(*prepared) : 5;
    }
    if (!mode.starts_with("dynamic-path-")) {
        return 2;
    }
    const v4::HookPathTerms terms{router, manager, owner, currency0, direction, amount, limit,
        deadline.expiresSeconds, std::move(hops)};
    const auto reviewed = v4::HookPathReview::capture(terms, observed, *now, provider);
    if (!reviewed || reviewed->prepare(observed, *now, v4::HookDecision::Reject)) {
        return 6;
    }
    auto changed = observed;
    changed.front().slot.lpFee = 501;
    if (reviewed->prepare(changed, *now, v4::HookDecision::Approve)) {
        return 7;
    }
    changed = observed;
    changed.back().blockNumber ^= 1;
    if (reviewed->prepare(changed, *now, v4::HookDecision::Approve)) {
        return 7;
    }
    const auto prepared = reviewed->prepare(observed, *now, v4::HookDecision::Approve);
    return prepared && prepared->requiredSender == owner ? emit(prepared->call) : 8;
}

int run(int argc, char** argv)
{
    if (argc < 3) {
        return 2;
    }
    const std::string_view mode{argv[1]};
    if (mode.starts_with("dynamic-") || mode.starts_with("native-path-")) {
        return pathReview(argc, argv, mode);
    }
    if (mode.starts_with("hook-")) {
        return hookReview(argc, argv, mode);
    }
    if (mode == "effects") {
        return effects(argc, argv);
    }
    if (mode == "fee-review") {
        return feeReview(argc, argv);
    }
    if (mode == "lending-review") {
        return lendingReview(argc, argv);
    }
    if (mode == "position-review") {
        return positionReview(argc, argv);
    }
    if (mode == "authority-review") {
        return authorityReview(argc, argv);
    }
    const auto weth = address("0x4200000000000000000000000000000000000006");
    const auto usdc = address("0x833589fcd6edb6e08f4c7c32d4f71b54bda02913");
    const auto zero = address("0x0000000000000000000000000000000000000000");
    const std::array path{weth, usdc};
    const std::array<std::uint32_t, 1> fees{500};
    const std::array pool{v4::PoolKey{weth, usdc, 500, 10, zero}};
    const auto amount = number("1000000000000000");
    if (mode == "v2") {
        return emit(v2::getAmountsOut(target(argv[2]), amount, path));
    }
    if (mode == "v3") {
        return emit(v3::quote(target(argv[2]), path, fees, v3::Direction::ExactInput, amount));
    }
    if (mode == "v4") {
        return emit(v4::quotePath(target(argv[2]), pool, weth, v3::Direction::ExactInput, amount));
    }
    if (mode == "slot" && argc == 4) {
        return emit(v4::getSlot0(target(argv[2]), core::Hash256::fromHex(argv[3]).value()));
    }
    if (mode == "aave" && argc == 4) {
        return emit(aave::getUserAccountData(target(argv[2]), address(argv[3])));
    }
    if ((mode == "aave-supply" || mode == "aave-withdraw" || mode == "aave-borrow" || mode == "aave-repay") &&
        argc == 6) {
        const auto pool = target(argv[2], true);
        const auto asset = address(argv[3]);
        const auto owner = address(argv[4]);
        const auto units = number(argv[5]);
        if (mode == "aave-supply") {
            return emit(aave::supply(pool, asset, units, owner));
        }
        if (mode == "aave-withdraw") {
            return emit(aave::withdraw(pool, asset, units, owner));
        }
        if (mode == "aave-borrow") {
            return emit(aave::borrowVariable(pool, asset, units, owner));
        }
        return emit(aave::repayVariable(pool, asset, units, owner));
    }
    if (mode == "domain") {
        return emit(v4::permitDomain(target(argv[2])));
    }
    if (mode == "allowance" && argc == 6) {
        return emit(v4::allowance(target(argv[2]), address(argv[3]), address(argv[4]), address(argv[5])));
    }
    if (mode == "bitmap" && argc == 5) {
        return emit(v4::transferNonceBitmap(target(argv[2]), address(argv[3]), number(argv[4])));
    }
    if (mode == "approve" && argc == 7) {
        std::uint64_t now{};
        const std::string_view stamp{argv[6]};
        const auto parsed = std::from_chars(stamp.data(), stamp.data() + stamp.size(), now);
        if (parsed.ec != std::errc{} || parsed.ptr != stamp.data() + stamp.size() ||
            now >= (std::uint64_t{1} << 48u) - 600) {
            return 2;
        }
        return emit(v4::approve(target(argv[2], true), target(argv[3], true), address(argv[4]),
            number(argv[5]), {now, now + 600}));
    }
    if (mode == "revoke" && argc == 5) {
        return emit(v4::revokeAllowance(target(argv[2], true), target(argv[3], true), address(argv[4])));
    }
    if (mode == "invalidate" && argc == 5) {
        return emit(
            v4::invalidatePermitNonce(target(argv[2], true), target(argv[3], true), address(argv[4]), 0, 7));
    }
    if (mode == "invalidate-bit" && argc == 4) {
        return emit(v4::invalidateTransferNonce(target(argv[2], true), number(argv[3])));
    }
    if ((mode == "v3-mint" || mode == "v3-increase" || mode == "v3-decrease" || mode == "v3-collect" ||
            mode == "v3-swap" || mode == "v2-add" || mode == "v2-swap" || mode == "v2-remove") &&
        argc == 7) {
        const auto localTarget = target(argv[2], true);
        const auto token0 = address(argv[3]);
        const auto token1 = address(argv[4]);
        const auto owner = address(argv[5]);
        const std::array tokens{token0, token1};
        std::uint64_t now{};
        const std::string_view stamp{argv[6]};
        const auto parsed = std::from_chars(stamp.data(), stamp.data() + stamp.size(), now);
        if (parsed.ec != std::errc{} || parsed.ptr != stamp.data() + stamp.size() ||
            now >= (std::uint64_t{1} << 48u) - 600) {
            return 2;
        }
        const defi::Deadline deadline{now, now + 600};
        const auto id = number("1");
        if (mode == "v3-mint") {
            const v3::PositionRange range{token0, token1, 500, -10, 10, 10};
            return emit(v3::mint(localTarget, range, {number("100"), number("1")},
                {number("100"), number("1")}, owner, deadline));
        }
        if (mode == "v3-increase") {
            return emit(v3::increaseLiquidity(
                localTarget, id, {number("10"), number("1")}, {number("10"), number("1")}, deadline));
        }
        if (mode == "v3-decrease") {
            return emit(
                v3::decreaseLiquidity(localTarget, id, number("10000"), number("1"), number("1"), deadline));
        }
        if (mode == "v3-collect") {
            return emit(v3::collect(localTarget, id, owner, number("100"), number("100")));
        }
        if (mode == "v3-swap") {
            return emit(v3::swapRouter02(localTarget, tokens, fees, v3::Direction::ExactInput, number("10"),
                number("1"), owner, deadline));
        }
        if (mode == "v2-add") {
            return emit(v2::addLiquidity(localTarget, token0, token1, {number("10000"), number("9000")},
                {number("10000"), number("9000")}, owner, deadline));
        }
        if (mode == "v2-swap") {
            return emit(v2::swapExactTokensForTokens(
                localTarget, number("100"), number("1"), tokens, owner, deadline));
        }
        return emit(v2::removeLiquidity(
            localTarget, token0, token1, number("1000"), number("1"), number("1"), owner, deadline));
    }
    if (mode == "v3-position" && argc == 4) {
        return emit(v3::positions(target(argv[2], true), number(argv[3])));
    }
    if (mode == "decode-position") {
        const auto wire = bytes(argv[2]);
        if (wire) {
            const auto value = v3::decodePosition(*wire, 10);
            if (value) {
                std::println("{} {} {} {} {} {}", value->token0.toHex(), value->token1.toHex(), value->fee,
                    value->tickLower, value->tickUpper, value->liquidity.toDecimal());
                return 0;
            }
        }
        return 4;
    }
    if ((mode == "native-mint" || mode == "native-increase" || mode == "native-swap-in" ||
            mode == "native-swap-out") &&
        argc == 7) {
        const v4::PoolKey pool{zero, address(argv[4]), 500, 10, zero};
        const auto localTarget = target(argv[2], true);
        const auto owner = address(argv[5]);
        std::uint64_t now{};
        const std::string_view stamp{argv[6]};
        const auto parsed = std::from_chars(stamp.data(), stamp.data() + stamp.size(), now);
        if (parsed.ec != std::errc{} || parsed.ptr != stamp.data() + stamp.size() ||
            now >= (std::uint64_t{1} << 48u) - 600 || address(argv[3]) != zero) {
            return 2;
        }
        const defi::Deadline deadline{now, now + 600};
        constexpr auto refund = v4::NativeRefund::EntireContractBalanceToCaller;
        const auto prepared = [&]() -> std::expected<v4::NativeCall, defi::Failure> {
            if (mode == "native-mint") {
                return v4::mintNative(localTarget, pool, -10, 10, number("100000"), number("100"),
                    number("100"), owner, deadline, refund);
            }
            if (mode == "native-increase") {
                return v4::increaseNativeLiquidity(localTarget, pool, number("1"), number("10000"),
                    number("20"), number("20"), deadline, refund);
            }
            const bool exactOutput = mode == "native-swap-out";
            return v4::swapNativeInput(localTarget, pool,
                exactOutput ? v3::Direction::ExactOutput : v3::Direction::ExactInput,
                number(exactOutput ? "5" : "10"), number(exactOutput ? "20" : "1"), number("1"), deadline,
                refund);
        }();
        if (!prepared) {
            return 1;
        }
        std::println("{}", prepared->value.toDecimal());
        return emit(prepared->call);
    }
    if ((mode == "v4-mint" || mode == "v4-increase" || mode == "v4-decrease" || mode == "v4-collect" ||
            mode == "v4-swap") &&
        argc == 7) {
        const v4::PoolKey localPool{address(argv[3]), address(argv[4]), 500, 10, zero};
        const auto localTarget = target(argv[2], true);
        const auto owner = address(argv[5]);
        std::uint64_t now{};
        const std::string_view stamp{argv[6]};
        const auto parsed = std::from_chars(stamp.data(), stamp.data() + stamp.size(), now);
        if (parsed.ec != std::errc{} || parsed.ptr != stamp.data() + stamp.size() ||
            now >= (std::uint64_t{1} << 48u) - 600) {
            return 2;
        }
        const defi::Deadline deadline{now, now + 600};
        const auto id = number("1");
        if (mode == "v4-mint") {
            return emit(v4::mint(localTarget, localPool, -10, 10, number("100000"), number("100"),
                number("100"), owner, deadline));
        }
        if (mode == "v4-increase") {
            return emit(v4::increaseLiquidity(
                localTarget, localPool, id, number("10000"), number("20"), number("20"), deadline));
        }
        if (mode == "v4-decrease") {
            return emit(v4::decreaseLiquidity(
                localTarget, localPool, id, number("10000"), number("1"), number("1"), owner, deadline));
        }
        if (mode == "v4-collect") {
            return emit(v4::collectFees(localTarget, localPool, id, owner, deadline));
        }
        return emit(v4::swapExactInput(
            localTarget, localPool, true, number("10"), number("1"), number("1"), deadline));
    }
    if (mode == "v4-liquidity" && argc == 4) {
        return emit(v4::getPositionLiquidity(target(argv[2], true), number(argv[3])));
    }
    if (mode == "decode-liquidity") {
        const auto wire = bytes(argv[2]);
        if (wire) {
            const auto value = v4::decodePositionLiquidity(*wire);
            if (value) {
                std::println("{}", value->toDecimal());
                return 0;
            }
        }
        return 4;
    }
    const auto wire = bytes(argv[2]);
    if (!wire) {
        return 3;
    }
    if (mode == "decode-v2") {
        const auto result = v2::decodeAmountsOut(*wire, amount, path.size());
        if (result) {
            std::println("{} {}", result->front().toDecimal(), result->back().toDecimal());
            return 0;
        }
    } else if (mode == "decode-v3") {
        const auto result = v3::decodeQuote(*wire, 1);
        if (result) {
            std::println("{} {} {} {}", result->amount.toDecimal(), result->sqrtPricesX96.front().toDecimal(),
                result->initializedTicksCrossed.front(), result->gasEstimate.toDecimal());
            return 0;
        }
    } else if (mode == "decode-v4") {
        const auto result = v4::decodeQuote(*wire);
        if (result) {
            std::println("{} {}", result->amount.toDecimal(), result->gasEstimate.toDecimal());
            return 0;
        }
    } else if (mode == "decode-slot") {
        const auto result = v4::decodeSlot0(*wire);
        if (result) {
            std::println("{} {} {} {}", result->sqrtPriceX96.toDecimal(), result->tick, result->protocolFee,
                result->lpFee);
            return 0;
        }
    } else if (mode == "decode-aave") {
        const auto result = aave::decodeAccountData(*wire);
        if (result) {
            std::println("{} {} {} {} {} {}", result->totalCollateralBase.toDecimal(),
                result->totalDebtBase.toDecimal(), result->availableBorrowsBase.toDecimal(),
                result->liquidationThresholdBps.toDecimal(), result->loanToValueBps.toDecimal(),
                result->healthFactorWad.toDecimal());
            return 0;
        }
    } else if (mode == "decode-domain") {
        const auto result = v4::decodePermitDomain(*wire);
        if (result) {
            std::println("{}", result->toHex());
            return 0;
        }
    } else if (mode == "decode-allowance") {
        const auto result = v4::decodeAllowance(*wire);
        if (result) {
            std::println("{} {} {}", result->amount.toDecimal(), result->expiration, result->nonce);
            return 0;
        }
    } else if (mode == "decode-bitmap") {
        const auto result = v4::decodeTransferNonceBitmap(*wire);
        if (result) {
            std::println("{}", result->toDecimal());
            return 0;
        }
    }
    return 4;
}

}

int main(int argc, char** argv)
{
    return run(argc, argv);
}
