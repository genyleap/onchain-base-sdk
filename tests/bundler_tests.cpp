#include <algorithm>
#include <array>
#include <cstddef>
#include <span>
#include <cstdint>
#include <expected>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <vector>
#include <variant>
#include <utility>

import onchain.core;
import onchain.crypto;
import onchain.rpc.codec;
import onchain.evm.account.bundler;
import onchain.evm.account.operation;

namespace {

namespace core = onchain::core;
namespace bundler = onchain::evm::account::bundler;
namespace codec = onchain::rpc::codec;
namespace operation = onchain::evm::account::operation;

auto hash(std::uint8_t marker) -> core::Hash256
{
    core::Hash256::Bytes bytes{};
    bytes.fill(marker);
    return core::Hash256{bytes};
}

auto address(std::uint8_t marker) -> core::Address
{
    core::Address::Bytes bytes{};
    bytes.fill(marker);
    return core::Address{bytes};
}

auto quantity(std::string_view text) -> core::UInt256
{
    return core::UInt256::fromQuantity(text).value();
}

auto appendAbiWord(std::vector<std::uint8_t>& output, std::uint64_t value) -> void
{
    std::array<std::uint8_t, 32> word{};
    for (std::size_t index{}; index < sizeof(value); ++index) {
        word[31 - index] = static_cast<std::uint8_t>(value);
        value >>= 8U;
    }
    output.insert(output.end(), word.begin(), word.end());
}

auto appendAbiWord(std::vector<std::uint8_t>& output, const core::UInt256& value) -> void
{
    const auto bytes = value.bytes();
    output.insert(output.end(), bytes.begin(), bytes.end());
}

auto hexData(std::span<const std::uint8_t> bytes) -> std::string
{
    constexpr char digits[]{"0123456789abcdef"};
    std::string result{"0x"};
    result.reserve(2 + 2 * bytes.size());
    for (const auto byte : bytes) {
        result.push_back(digits[byte >> 4U]);
        result.push_back(digits[byte & 0x0fU]);
    }
    return result;
}

auto dynamicBytesResult(std::span<const std::uint8_t> data) -> std::string
{
    std::vector<std::uint8_t> encoded;
    appendAbiWord(encoded, std::uint64_t{32});
    appendAbiWord(encoded, static_cast<std::uint64_t>(data.size()));
    encoded.insert(encoded.end(), data.begin(), data.end());
    const auto padding = (32 - (data.size() % 32)) % 32;
    encoded.insert(encoded.end(), padding, 0);
    return "\"" + hexData(encoded) + "\"";
}

auto executionResultJson(
    const core::UInt256& accountValidation,
    const core::UInt256& paymasterValidation) -> std::string
{
    std::vector<std::uint8_t> encoded;
    appendAbiWord(encoded, std::uint64_t{32});
    appendAbiWord(encoded, std::uint64_t{0x123});
    appendAbiWord(encoded, std::uint64_t{0x456});
    appendAbiWord(encoded, accountValidation);
    appendAbiWord(encoded, paymasterValidation);
    appendAbiWord(encoded, std::uint64_t{0});
    appendAbiWord(encoded, std::uint64_t{192});
    appendAbiWord(encoded, std::uint64_t{0});
    return "\"" + hexData(encoded) + "\"";
}

auto identity() -> bundler::ReceiptIdentity
{
    return {quantity("0x2105"), hash(1), address(2), address(3), quantity("0x7"), address(4)};
}

auto receipt(const bundler::ReceiptIdentity& expected, bool success = true,
    std::string_view status = "0x1", std::string_view cost = "0x100") -> std::string
{
    std::string sponsor;
    if (expected.paymaster) {
        sponsor = R"(,"paymaster":")" + expected.paymaster->toHex() + "\"";
    }
    return R"({"userOpHash":")" + expected.userOpHash.toHex() +
        R"(","entryPoint":")" + expected.entryPoint.toHex() +
        R"(","sender":")" + expected.sender.toHex() +
        R"(","nonce":")" + expected.nonce.toQuantity() + "\"" + sponsor +
        R"(,"actualGasCost":")" + std::string{cost} +
        R"(","actualGasUsed":"0x80","success":)" + (success ? "true" : "false") +
        R"(,"logs":[],"receipt":{"transactionHash":")" + hash(5).toHex() +
        R"(","blockHash":")" + hash(6).toHex() +
        R"(","blockNumber":"0x20","status":")" + std::string{status} + R"(","logs":[]}})";
}

template<class T, class E>
auto fails(const std::expected<T, bundler::Failure>& result, E error) -> bool
{
    return !result && result.error() == bundler::Failure{error};
}

auto discovery() -> int
{
    const auto request = bundler::supportedEntryPointsRequest();
    const auto wire = codec::encodeRequest({1}, request.method, request.params);
    if (!wire || request.method != "eth_supportedEntryPoints" || request.params != "[]") {
        return 1;
    }
    const auto first = address(2).toHex();
    const auto second = address(3).toHex();
    const auto result = bundler::decodeSupportedEntryPoints({"[\"" + first + "\",\"" + second + "\"]"});
    const auto empty = bundler::decodeSupportedEntryPoints({"[]"});
    if (!result || result->size() != 2 || result->front() != address(2) ||
        result->back() != address(3) || !empty || !empty->empty()) {
        return 2;
    }
    const auto duplicate = bundler::decodeSupportedEntryPoints({"[\"" + first + "\",\"" + first + "\"]"});
    if (!fails(duplicate, bundler::Error::DuplicateEntryPoint) ||
        !fails(bundler::decodeSupportedEntryPoints({"[null]"}), bundler::Error::InvalidResult) ||
        !fails(bundler::decodeSupportedEntryPoints({"[\"" + address(0).toHex() + "\"]"}),
            bundler::Error::InvalidIdentity)) {
        return 3;
    }
    std::string tooMany{"["};
    for (std::uint8_t index = 1; index <= 33; ++index) {
        if (index != 1) {
            tooMany += ',';
        }
        tooMany += "\"" + address(index).toHex() + "\"";
    }
    tooMany += ']';
    if (!fails(bundler::decodeSupportedEntryPoints({tooMany}), bundler::Error::EntryPointLimit)) {
        return 4;
    }
    return 0;
}

auto receiptValues() -> int
{
    auto expected = identity();
    const auto request = bundler::receiptRequest(expected.userOpHash);
    if (!request || request->method != "eth_getUserOperationReceipt" ||
        request->params != "[\"" + expected.userOpHash.toHex() + "\"]" ||
        !codec::encodeRequest({2}, request->method, request->params) ||
        bundler::receiptRequest(hash(0))) {
        return 5;
    }
    const auto observed = bundler::decodeReceipt(expected, {receipt(expected)});
    const auto reverted = bundler::decodeReceipt(expected, {receipt(expected, false)});
    const auto absent = bundler::decodeReceipt(expected, {" null "});
    if (!observed || !*observed || !reverted || !*reverted || !absent || *absent ||
        !(**observed).succeeded || (**reverted).succeeded ||
        (**observed).identity.userOpHash != expected.userOpHash ||
        (**observed).identity.paymaster != expected.paymaster ||
        (**observed).actualGasCost != quantity("0x100") ||
        (**observed).actualGasUsed != quantity("0x80") ||
        (**observed).transactionHash != hash(5) ||
        (**observed).blockHash != hash(6) ||
        (**observed).blockNumber != quantity("0x20")) {
        return 6;
    }
    expected.paymaster.reset();
    const auto selfPaid = receipt(expected);
    for (const auto suffix : {std::string_view{}, std::string_view{R"("paymaster":null,)"},
             std::string_view{R"("paymaster":"0x",)"}}) {
        auto body = selfPaid;
        body.insert(1, suffix);
        const auto value = bundler::decodeReceipt(expected, {body});
        if (!value || !*value || (**value).identity.paymaster) {
            return 7;
        }
    }
    auto zero = selfPaid;
    zero.insert(1, R"("paymaster":")" + address(0).toHex() + R"(",)");
    const auto value = bundler::decodeReceipt(expected, {zero});
    if (!value || !*value || (**value).identity.paymaster) {
        return 8;
    }
    return 0;
}

auto rejection() -> int
{
    const auto expected = identity();
    const auto body = receipt(expected);
    auto wrong = expected;
    wrong.userOpHash = hash(9);
    if (!fails(bundler::decodeReceipt(wrong, {body}), bundler::Error::IdentityMismatch)) {
        return 9;
    }
    wrong = expected;
    wrong.sender = address(9);
    if (!fails(bundler::decodeReceipt(wrong, {body}), bundler::Error::IdentityMismatch)) {
        return 10;
    }
    wrong = expected;
    wrong.entryPoint = address(9);
    if (!fails(bundler::decodeReceipt(wrong, {body}), bundler::Error::IdentityMismatch)) {
        return 11;
    }
    wrong = expected;
    wrong.nonce = quantity("0x8");
    if (!fails(bundler::decodeReceipt(wrong, {body}), bundler::Error::IdentityMismatch)) {
        return 12;
    }
    wrong = expected;
    wrong.paymaster.reset();
    if (!fails(bundler::decodeReceipt(wrong, {body}), bundler::Error::IdentityMismatch)) {
        return 13;
    }
    wrong = expected;
    wrong.chainId = {};
    if (!fails(bundler::decodeReceipt(wrong, {"null"}), bundler::Error::InvalidIdentity) ||
        !fails(bundler::decodeReceipt(expected, {receipt(expected, true, "0x0")}),
            bundler::Error::InvalidBundleStatus) ||
        !fails(bundler::decodeReceipt(expected, {receipt(expected, true, "0x1", "0x01")}),
            bundler::Error::InvalidQuantity)) {
        return 14;
    }
    auto duplicate = body;
    duplicate.insert(1, R"("success":true,)");
    auto wrongSuccess = body;
    const auto pos = wrongSuccess.find(R"("success":true)");
    wrongSuccess.replace(pos, std::string_view{R"("success":true)"}.size(), R"("success":"true")");
    if (bundler::decodeReceipt(expected, {duplicate}) ||
        !fails(bundler::decodeReceipt(expected, {wrongSuccess}), bundler::Error::InvalidResult) ||
        !fails(bundler::decodeReceipt(expected, {"[]"}), bundler::Error::InvalidResult)) {
        return 15;
    }
    return 0;
}

auto sample() -> operation::PackedOperation
{
    static constexpr std::array<std::uint8_t, 3> call{0x12, 0x00, 0xab};
    return {address(3), quantity("0x7"), {}, call, quantity("0x100"),
        quantity("0x200"), quantity("0x300"), quantity("0x1"), quantity("0x2"), {}};
}

auto estimation() -> int
{
    const bundler::Domain domain{quantity("0x2105"), address(2), bundler::Version::V08};
    const auto op = sample();
    constexpr std::array<std::uint8_t, 2> signature{0x00, 0xff};
    const auto request = bundler::estimateRequest(domain, op, signature);
    if (!request || request->sponsored || request->request.method != "eth_estimateUserOperationGas" ||
        !codec::encodeRequest({1}, request->request.method, request->request.params)) {
        return 18;
    }
    const auto expected = R"([{"sender":")" + address(3).toHex() +
        R"(","nonce":"0x7","callData":"0x1200ab","callGasLimit":"0x200","verificationGasLimit":"0x100","preVerificationGas":"0x300","maxFeePerGas":"0x2","maxPriorityFeePerGas":"0x1","signature":"0x00ff"},")" +
        address(2).toHex() + R"("])";
    if (request->request.params != expected) {
        return 19;
    }
    const auto result = bundler::decodeEstimate(*request, {
        R"({"preVerificationGas":"0x1","verificationGasLimit":"0x2","callGasLimit":"0x3"})"});
    if (!result || result->preVerificationGas != quantity("0x1") ||
        result->verificationGasLimit != quantity("0x2") || result->callGasLimit != quantity("0x3") ||
        result->paymasterVerificationGasLimit || result->reportedPaymasterPostOpGasLimit) {
        return 20;
    }
    const auto sponsoredBody = R"({"preVerificationGas":"0x1","verificationGasLimit":"0x2","callGasLimit":"0x3","paymasterVerificationGasLimit":"0x4","paymasterPostOpGasLimit":"0x5"})";
    if (!fails(bundler::decodeEstimate(*request, {sponsoredBody}), bundler::Error::InvalidSponsorData) ||
        !fails(bundler::decodeEstimate(*request, {
            R"({"preVerificationGas":"0x01","verificationGasLimit":"0x2","callGasLimit":"0x3"})"}),
            bundler::Error::InvalidQuantity) ||
        bundler::decodeEstimate(*request, {
            R"({"preVerificationGas":"0x1","verificationGasLimit":"0x100000000000000000000000000000000","callGasLimit":"0x3"})"})) {
        return 21;
    }
    constexpr std::array<std::uint8_t, 2> data{0x09, 0x08};
    const auto factory = operation::packFactory(address(5), data);
    const auto paymaster = operation::packPaymaster(address(4), quantity("0x4"), quantity("0x5"), data);
    if (!factory || !paymaster) {
        return 22;
    }
    auto sponsored = op;
    sponsored.initCode = *factory;
    sponsored.paymasterAndData = *paymaster;
    const auto plan = bundler::estimateRequest(domain, sponsored, signature);
    if (!plan || !plan->sponsored ||
        plan->request.params.find(R"("factoryData":"0x0908")") == std::string::npos ||
        plan->request.params.find(R"("paymasterVerificationGasLimit":"0x4")") == std::string::npos ||
        plan->request.params.find(R"("paymasterPostOpGasLimit":"0x5")") == std::string::npos ||
        plan->request.params.find(R"("paymasterData":"0x0908")") == std::string::npos) {
        return 23;
    }
    const auto estimate = bundler::decodeEstimate(*plan, {sponsoredBody});
    if (!estimate || estimate->paymasterVerificationGasLimit != quantity("0x4") ||
        estimate->reportedPaymasterPostOpGasLimit != quantity("0x5") ||
        bundler::decodeEstimate(*plan, {
            R"({"preVerificationGas":"0x1","verificationGasLimit":"0x2","callGasLimit":"0x3"})"})) {
        return 24;
    }
    const auto delegated = operation::packDelegatedInitCode(data);
    if (!delegated) {
        return 25;
    }
    sponsored.initCode = *delegated;
    const auto delegatedPlan = bundler::estimateRequest(domain, sponsored, {});
    auto old = domain;
    old.version = bundler::Version::V07;
    if (!delegatedPlan ||
        delegatedPlan->request.params.find(R"("factory":"0x7702")") == std::string::npos ||
        bundler::estimateRequest(old, sponsored, {})) {
        return 26;
    }
    const std::vector<std::uint8_t> oversized(64 * 1024 + 1);
    if (bundler::estimateRequest(domain, op, oversized)) {
        return 27;
    }
    return 0;
}

auto sponsorship() -> int
{
    const bundler::Domain domain{quantity("0x2105"), address(2), bundler::Version::V07};
    const auto op = sample();
    const auto stub = bundler::sponsorRequest(domain, op, bundler::SponsorStage::Stub,
        address(4), R"({"policyId":"example"})");
    if (!stub || stub->method != "pm_getPaymasterStubData" ||
        stub->params.find("\"signature\"") != std::string::npos ||
        stub->params.find(R"("0x2105",{"policyId":"example"}])") == std::string::npos ||
        !codec::encodeRequest({1}, stub->method, stub->params) ||
        bundler::sponsorRequest(domain, op, bundler::SponsorStage::Final, address(4)) ||
        bundler::sponsorRequest(domain, op, bundler::SponsorStage::Stub, address(4), "[]") ||
        bundler::sponsorRequest(domain, op, bundler::SponsorStage::Stub, address(4),
            R"({"x":1,"x":2})")) {
        return 28;
    }
    const auto prefix = R"({"paymaster":")" + address(4).toHex() + R"(","paymasterData":"0x00ab")";
    const auto result = bundler::decodeSponsor(*stub, {
        prefix + R"(,"paymasterPostOpGasLimit":"0x5","isFinal":true})"});
    if (!result || result->paymaster != address(4) || !result->isFinal ||
        result->data != std::vector<std::uint8_t>{0, 0xab} ||
        result->verificationGasLimit || result->postOpGasLimit != quantity("0x5")) {
        return 29;
    }
    if (!fails(bundler::decodeSponsor(*stub, {prefix + "}"}), bundler::Error::InvalidSponsorData) ||
        !fails(bundler::decodeSponsor(*stub, {prefix + R"(,"paymasterPostOpGasLimit":"0x05"})"}),
            bundler::Error::InvalidQuantity) ||
        !fails(bundler::decodeSponsor(*stub, {prefix + R"(,"paymasterAndData":"0x"})"}),
            bundler::Error::InvalidSponsorData) ||
        bundler::decodeSponsor(*stub, {R"({"paymaster":")" + address(4).toHex() +
            R"(","paymasterData":"0x1","paymasterPostOpGasLimit":"0x5"})"})) {
        return 30;
    }
    const auto wrong = R"({"paymaster":")" + address(5).toHex() +
        R"(","paymasterData":"0x","paymasterPostOpGasLimit":"0x5"})";
    if (!fails(bundler::decodeSponsor(*stub, {wrong}), bundler::Error::SponsorMismatch)) {
        return 31;
    }
    const auto appliedStub = bundler::applySponsorResponse(domain, op, *stub,
        {prefix + R"(,"paymasterPostOpGasLimit":"0x5","isFinal":true})"},
        R"({"policyId":"example"})");
    const auto expectedStub = operation::packPaymaster(address(4), {}, quantity("0x5"),
        result->data);
    if (!appliedStub || !expectedStub ||
        *appliedStub != *expectedStub ||
        !fails(bundler::applySponsorResponse(domain, op, *stub,
            {prefix + R"(,"paymasterPostOpGasLimit":"0x5"})"}, "{}"),
            bundler::Error::SnapshotMismatch)) {
        return 32;
    }
    auto sponsored = op;
    sponsored.paymasterAndData = *appliedStub;
    const auto final = bundler::sponsorRequest(domain, sponsored, bundler::SponsorStage::Final,
        address(4));
    if (!final || final->method != "pm_getPaymasterData" ||
        !codec::encodeRequest({2}, final->method, final->params) ||
        final->params.find(R"("paymasterData":"0x00ab")") == std::string::npos ||
        bundler::sponsorRequest(domain, sponsored, bundler::SponsorStage::Final, address(5))) {
        return 33;
    }
    const auto observed = bundler::decodeSponsor(*final, {prefix + "}"});
    const auto appliedFinal = bundler::applySponsorResponse(domain, sponsored, *final,
        {prefix + "}"});
    if (!observed || !observed->isFinal || observed->postOpGasLimit ||
        observed->verificationGasLimit || !appliedFinal ||
        appliedFinal->size() != sponsored.paymasterAndData.size() ||
        !std::ranges::equal(*appliedFinal, sponsored.paymasterAndData) ||
        bundler::decodeSponsor(*final, {prefix + R"(,"isFinal":false})"}) ||
        !fails(bundler::applySponsorResponse(domain, sponsored, *final,
            {prefix + "}"}, R"({"policyId":"wrong"})"),
            bundler::Error::SnapshotMismatch)) {
        return 34;
    }
    return 0;
}

auto lookup() -> int
{
    const bundler::Domain domain{quantity("0x2105"), address(2), bundler::Version::V09};
    auto op = sample();
    constexpr std::array<std::uint8_t, 2> signature{0xab, 0xcd};
    const auto plan = bundler::lookupRequest(domain, hash(1), op, signature);
    if (!plan || plan->request.method != "eth_getUserOperationByHash" ||
        plan->request.params != "[\"" + hash(1).toHex() + "\"]" ||
        !codec::encodeRequest({3}, plan->request.method, plan->request.params) ||
        bundler::lookupRequest(domain, hash(0), op, signature) ||
        bundler::lookupRequest(domain, hash(1), op, {})) {
        return 35;
    }
    const auto prefix = R"({"entryPoint":")" + address(2).toHex() +
        R"(","userOperation":)" + plan->expectedOperationJson;
    const auto pending = prefix + R"(,"transactionHash":null,"blockHash":null,"blockNumber":null})";
    const auto included = prefix + R"(,"transactionHash":")" + hash(5).toHex() +
        R"(","blockHash":")" + hash(6).toHex() + R"(","blockNumber":"0x20"})";
    const auto absent = bundler::decodeLookup(*plan, {"null"});
    const auto waiting = bundler::decodeLookup(*plan, {pending});
    const auto observed = bundler::decodeLookup(*plan, {included});
    if (!absent || *absent || !waiting || !*waiting || (**waiting).inclusion ||
        !observed || !*observed || !(**observed).inclusion ||
        (**observed).userOpHash != hash(1) ||
        (**observed).inclusion->transactionHash != hash(5) ||
        (**observed).inclusion->blockHash != hash(6) ||
        (**observed).inclusion->blockNumber != quantity("0x20")) {
        return 36;
    }
    auto changed = pending;
    changed.replace(changed.find("0xabcd"), 6, "0xABCD");
    if (!bundler::decodeLookup(*plan, {changed})) {
        return 37;
    }
    changed.replace(changed.find("0xABCD"), 6, "0xABCE");
    if (!fails(bundler::decodeLookup(*plan, {changed}), bundler::Error::IdentityMismatch)) {
        return 38;
    }
    changed = pending;
    changed.replace(changed.find("0x1200ab"), 8, "0x1200ac");
    if (!fails(bundler::decodeLookup(*plan, {changed}), bundler::Error::IdentityMismatch)) {
        return 39;
    }
    changed = pending;
    changed.insert(changed.find("\"sender\""), R"("eip7702Auth":{},)");
    if (!fails(bundler::decodeLookup(*plan, {changed}), bundler::Error::IdentityMismatch) ||
        !fails(bundler::decodeLookup(*plan, {
            prefix + R"(,"transactionHash":null,"blockHash":null})"}),
            bundler::Error::IncompleteInclusion) ||
        !fails(bundler::decodeLookup(*plan, {
            prefix + R"(,"transactionHash":null,"blockHash":null,"blockNumber":"0x20"})"}),
            bundler::Error::IncompleteInclusion)) {
        return 40;
    }
    auto expectedReceipt = identity();
    expectedReceipt.paymaster.reset();
    const auto receiptJson = receipt(expectedReceipt);
    const auto recovered = bundler::reconcileRecovery(*plan, {included}, {receiptJson});
    const auto unobserved = bundler::reconcileRecovery(*plan, {"null"}, {"null"});
    const auto lookupOnly = bundler::reconcileRecovery(*plan, {included}, {"null"});
    const auto receiptOnly = bundler::reconcileRecovery(*plan, {"null"}, {receiptJson});
    const auto pendingOnly = bundler::reconcileRecovery(*plan, {pending}, {"null"});
    const auto reverted = bundler::reconcileRecovery(*plan, {included},
        {receipt(expectedReceipt, false)});
    if (!recovered || !recovered->lookup || !recovered->receipt ||
        !recovered->receipt->succeeded || !unobserved || unobserved->lookup ||
        unobserved->receipt || !lookupOnly || !lookupOnly->lookup || lookupOnly->receipt ||
        !receiptOnly || receiptOnly->lookup || !receiptOnly->receipt ||
        !pendingOnly || !pendingOnly->lookup || pendingOnly->lookup->inclusion ||
        pendingOnly->receipt || !reverted || !reverted->receipt || reverted->receipt->succeeded) {
        return 55;
    }
    if (!fails(bundler::reconcileRecovery(*plan, {pending}, {receiptJson}),
            bundler::Error::IdentityMismatch)) {
        return 56;
    }
    for (const auto& [oldValue, newValue] : std::array{
            std::pair{hash(5).toHex(), hash(8).toHex()},
            std::pair{hash(6).toHex(), hash(9).toHex()},
            std::pair{std::string{"0x20"}, std::string{"0x21"}}}) {
        auto mismatched = receiptJson;
        mismatched.replace(mismatched.find(oldValue), oldValue.size(), newValue);
        if (!fails(bundler::reconcileRecovery(*plan, {included}, {mismatched}),
                bundler::Error::IdentityMismatch)) {
            return 57;
        }
    }
    expectedReceipt.sender = address(9);
    if (!fails(bundler::reconcileRecovery(*plan, {"null"}, {receipt(expectedReceipt)}),
            bundler::Error::IdentityMismatch)) {
        return 58;
    }
    auto invalidSnapshot = *plan;
    invalidSnapshot.expectedOperationJson.replace(
        invalidSnapshot.expectedOperationJson.find("0xabcd"), 6, "0x");
    if (!fails(bundler::reconcileRecovery(invalidSnapshot, {"null"}, {"null"}),
            bundler::Error::InvalidSignature)) {
        return 59;
    }

    // The snapshot owns its data; the caller may mutate the original buffers.
    std::vector<std::uint8_t> mutableCall{0x12, 0x00, 0xab};
    op.callData = mutableCall;
    const auto owned = bundler::lookupRequest(domain, hash(1), op, signature);
    mutableCall[0] = 0xff;
    if (!owned || !bundler::decodeLookup(*owned, {pending})) {
        return 41;
    }
    return 0;
}

class TestHash final : public onchain::crypto::KeccakProvider {
public:
    auto digest(std::span<const std::byte>) const
        -> std::expected<core::Hash256, onchain::crypto::Error> override
    {
        return hash(0x5a);
    }
};

class SelectorHash final : public onchain::crypto::KeccakProvider {
public:
    mutable std::vector<std::string> inputs;

    auto digest(std::span<const std::byte> bytes) const
        -> std::expected<core::Hash256, onchain::crypto::Error> override
    {
        const std::string_view input{reinterpret_cast<const char*>(bytes.data()), bytes.size()};
        inputs.emplace_back(input);
        core::Hash256::Bytes output{};
        if (input ==
            "handleOps((address,uint256,bytes,bytes,bytes32,uint256,bytes32,bytes,bytes)[],address)") {
            constexpr std::array<std::uint8_t, 4> selector{0x76, 0x5e, 0x82, 0x7f};
            std::ranges::copy(selector, output.begin());
            return core::Hash256{output};
        }
        if (input == "FailedOp(uint256,string)") {
            constexpr std::array<std::uint8_t, 4> selector{0x22, 0x02, 0x66, 0xb6};
            std::ranges::copy(selector, output.begin());
            return core::Hash256{output};
        }
        if (input ==
            "simulateHandleOp((address,uint256,bytes,bytes,bytes32,uint256,bytes32,bytes,bytes),address,bytes)") {
            constexpr std::array<std::uint8_t, 4> selector{0x97, 0xb2, 0xdc, 0xb9};
            std::ranges::copy(selector, output.begin());
            return core::Hash256{output};
        }
        if (input ==
            "validateUserOpSignature((address,uint256,bytes,bytes,bytes32,uint256,bytes32,bytes,bytes))") {
            constexpr std::array<std::uint8_t, 4> selector{0x06, 0x2a, 0x42, 0x2b};
            std::ranges::copy(selector, output.begin());
            return core::Hash256{output};
        }
        if (input ==
            "aggregateSignatures((address,uint256,bytes,bytes,bytes32,uint256,bytes32,bytes,bytes)[])") {
            constexpr std::array<std::uint8_t, 4> selector{0xae, 0x57, 0x4a, 0x43};
            std::ranges::copy(selector, output.begin());
            return core::Hash256{output};
        }
        if (input ==
            "validateSignatures((address,uint256,bytes,bytes,bytes32,uint256,bytes32,bytes,bytes)[],bytes)") {
            constexpr std::array<std::uint8_t, 4> selector{0x2d, 0xd8, 0x11, 0x33};
            std::ranges::copy(selector, output.begin());
            return core::Hash256{output};
        }
        if (input ==
            "handleAggregatedOps(((address,uint256,bytes,bytes,bytes32,uint256,bytes32,bytes,bytes)[],address,bytes)[],address)") {
            constexpr std::array<std::uint8_t, 4> selector{0xdb, 0xed, 0x18, 0xe0};
            std::ranges::copy(selector, output.begin());
            return core::Hash256{output};
        }
        if (input == "getDepositInfo(address)") {
            return core::Hash256::fromHex(
                "0x5287ce12fb32cdc71716c6f4e900b0867a4f5dc87114ca25fab4629b1f214d56")
                .value();
        }
        if (input == "UserOperationEvent(bytes32,address,address,uint256,bool,uint256,uint256)") {
            return core::Hash256::fromHex(
                       "0x49628fd1471006c1482da88028e9ce4dbb080b815c9b0344d39e5a8e6ec1419f")
                .value();
        }
        return hash(0x5a);
    }
};

auto entryPointSimulation() -> int
{
    const SelectorHash provider;
    const bundler::Domain domain{quantity("0x2105"), address(2), bundler::Version::V09};
    const auto input = sample();
    constexpr std::array<std::uint8_t, 2> signature{0xab, 0xcd};
    const auto prepared = bundler::PreparedOperation::capture(domain, input, {}, provider);
    if (!prepared) {
        return 90;
    }
    const auto lookup = bundler::lookupRequest(domain, prepared->digest(), input, signature);
    if (!lookup || lookup->encodedOperation.empty()) {
        return 91;
    }
    const bundler::BlockObservation block{domain.chainId, quantity("0x100"), hash(0x11)};
    const auto plan = bundler::entryPointSimulationRequest(*lookup, block,
        address(8), address(9), quantity("0x1c9c380"), provider);
    if (!plan || plan->request.method != "eth_call" ||
        plan->failedOpSelector != std::array<std::uint8_t, 4>{0x22, 0x02, 0x66, 0xb6} ||
        plan->request.params.find("\"data\":\"0x765e827f") == std::string::npos ||
        plan->request.params.find("\"to\":\"" + address(2).toHex()) == std::string::npos ||
        plan->request.params.find("\"from\":\"" + address(8).toHex()) == std::string::npos ||
        plan->request.params.find(block.hash.toHex()) == std::string::npos ||
        plan->request.params.find("\"requireCanonical\":true") == std::string::npos) {
        return 92;
    }
    const auto makeFailure = [&](std::uint8_t index, std::string_view reason) {
        std::vector<std::uint8_t> bytes(plan->failedOpSelector.begin(),
            plan->failedOpSelector.end());
        const auto appendWord = [&bytes](std::uint64_t value) {
            std::array<std::uint8_t, 32> word{};
            word.back() = static_cast<std::uint8_t>(value);
            bytes.insert(bytes.end(), word.begin(), word.end());
        };
        appendWord(index);
        appendWord(64);
        appendWord(reason.size());
        for (const auto character : reason) {
            bytes.push_back(static_cast<std::uint8_t>(character));
        }
        while ((bytes.size() - 4) % 32 != 0) {
            bytes.push_back(0);
        }
        constexpr char digits[]{"0123456789abcdef"};
        std::string hex{"0x"};
        for (const auto byte : bytes) {
            hex.push_back(digits[byte >> 4U]);
            hex.push_back(digits[byte & 0x0fU]);
        }
        return std::string{"\""} + hex + "\"";
    };
    const codec::Reply sentinel{
        codec::RemoteError{-32000, "execution reverted",
            makeFailure(1, "AA20 account not deployed")}};
    const auto outcome = bundler::decodeEntryPointSimulation(*plan, sentinel);
    const auto evidence = bundler::SimulationEvidence::record(*prepared, *plan, sentinel);
    if (!outcome || *outcome != bundler::SimulationOutcome::Succeeded || !evidence ||
        !bundler::ApprovedOperation::approve(*prepared, *evidence, block,
            bundler::ApprovalDecision::Approve)) {
        return 93;
    }
    const codec::Reply firstOperationFailed{
        codec::RemoteError{-32000, "execution reverted",
            makeFailure(0, "AA20 account not deployed")}};
    const codec::Reply wrongReason{
        codec::RemoteError{-32000, "execution reverted",
            makeFailure(1, "AA23 reverted")}};
    if (bundler::decodeEntryPointSimulation(*plan, firstOperationFailed) !=
            bundler::SimulationOutcome::Reverted ||
        bundler::decodeEntryPointSimulation(*plan, wrongReason) !=
            bundler::SimulationOutcome::Reverted ||
        bundler::decodeEntryPointSimulation(*plan, {codec::Success{"\"0x\"" }}) ||
        !fails(bundler::SimulationEvidence::record(*prepared, *plan, firstOperationFailed),
            bundler::Error::SimulationUnsuccessful)) {
        return 94;
    }
    auto mismatched = *plan;
    mismatched.userOpHash = hash(0x77);
    if (!fails(bundler::SimulationEvidence::record(*prepared, mismatched, sentinel),
            bundler::Error::IdentityMismatch)) {
        return 95;
    }
    return 0;
}

auto entryPointExecutionSimulation() -> int
{
    const SelectorHash provider;
    const bundler::Domain domain{quantity("0x2105"), address(2), bundler::Version::V09};
    const auto input = sample();
    constexpr std::array<std::uint8_t, 2> signature{0xab, 0xcd};
    const auto prepared = bundler::PreparedOperation::capture(domain, input, {}, provider);
    if (!prepared) {
        return 96;
    }
    const auto lookup = bundler::lookupRequest(domain, prepared->digest(), input, signature);
    if (!lookup) {
        return 97;
    }
    const bundler::BlockObservation block{domain.chainId, quantity("0x100"), hash(0x11)};
    const bundler::EntryPointSimulationArtifact artifact{
        bundler::Version::V09, hash(0x5a), {0x60, 0x00}};
    constexpr std::array<std::uint8_t, 2> targetCallData{0xaa, 0xbb};
    const auto plan = bundler::entryPointExecutionSimulationRequest(*lookup, block,
        address(8), quantity("0x1c9c380"), address(10), targetCallData, artifact, provider);
    const auto preparationFails = [](const auto& result, bundler::Error expected) {
        return !result && std::holds_alternative<bundler::Error>(result.error()) &&
            std::get<bundler::Error>(result.error()) == expected;
    };
    if (!plan || plan->request.method != "eth_call" ||
        plan->traceRequest.method != "debug_traceCall" ||
        plan->traceRequest.params.find("\"tracer\":\"callTracer\"") == std::string::npos ||
        plan->traceRequest.params.find("\"withLog\":true") == std::string::npos ||
        plan->traceRequest.params.find("\"stateOverrides\"") == std::string::npos ||
        plan->request.params.find("\"data\":\"0x97b2dcb9") == std::string::npos ||
        plan->request.params.find("\"code\":\"0x6000\"") == std::string::npos ||
        plan->simulationCodeHash != hash(0x5a)) {
        return 98;
    }
    std::vector<std::uint8_t> resultBytes;
    const auto appendWord = [&resultBytes](std::uint64_t value) {
        std::array<std::uint8_t, 32> word{};
        for (std::size_t index{}; index < sizeof(value); ++index) {
            word[31 - index] = static_cast<std::uint8_t>(value);
            value >>= 8U;
        }
        resultBytes.insert(resultBytes.end(), word.begin(), word.end());
    };
    appendWord(32); // Single dynamic tuple return offset.
    appendWord(0x123); // preOpGas
    appendWord(0x456); // paid
    appendWord(0); // accountValidationData
    appendWord(0); // paymasterValidationData
    appendWord(1); // targetSuccess
    appendWord(192); // targetResult offset in tuple.
    appendWord(targetCallData.size());
    resultBytes.insert(resultBytes.end(), targetCallData.begin(), targetCallData.end());
    resultBytes.insert(resultBytes.end(), 30, 0);
    constexpr char digits[]{"0123456789abcdef"};
    std::string hex{"0x"};
    for (const auto byte : resultBytes) {
        hex.push_back(digits[byte >> 4U]);
        hex.push_back(digits[byte & 0x0fU]);
    }
    const auto decoded = bundler::decodeEntryPointExecutionSimulation(
        *plan, {codec::Success{"\"" + hex + "\""}});
    if (!decoded || decoded->preOpGas != quantity("0x123") ||
        decoded->paid != quantity("0x456") || decoded->accountValidationData != quantity("0x0") ||
        decoded->paymasterValidationData != quantity("0x0") ||
        decoded->accountValidation.signatureFailed ||
        decoded->accountValidation.requiresAggregator ||
        decoded->accountValidation.validUntil != 0xffffffffffffULL ||
        !decoded->accountValidation.withinTimeRange(0) || !decoded->targetSuccess ||
        !decoded->targetRequested ||
        decoded->targetResult != std::vector<std::uint8_t>{0xaa, 0xbb}) {
        return 99;
    }
    auto tamperedExecutionRequest = *plan;
    tamperedExecutionRequest.request.params += " ";
    if (!fails(
            bundler::decodeEntryPointExecutionSimulation(
                tamperedExecutionRequest, {codec::Success{"\"" + hex + "\""}}),
            bundler::Error::SnapshotMismatch)) {
        return 168;
    }
    auto tamperedExecutionIdentity = *plan;
    tamperedExecutionIdentity.block.number = quantity("0x101");
    if (!fails(
            bundler::decodeEntryPointExecutionSimulation(
                tamperedExecutionIdentity, {codec::Success{"\"" + hex + "\""}}),
            bundler::Error::SnapshotMismatch)) {
        return 169;
    }
    core::UInt256::Bytes validationBytes{};
    validationBytes[5] = 0x50;
    validationBytes[10] = 0x01;
    validationBytes[30] = 0x12;
    validationBytes[31] = 0x34;
    core::Address::Bytes expectedAggregatorBytes{};
    expectedAggregatorBytes[18] = 0x12;
    expectedAggregatorBytes[19] = 0x34;
    const auto expectedAggregator = core::Address{expectedAggregatorBytes};
    const auto validation = bundler::decodeValidationData(core::UInt256{validationBytes});
    if (validation.aggregator != expectedAggregator || validation.validAfter != 0x50 ||
        validation.validUntil != 0x100 || validation.signatureFailed ||
        !validation.requiresAggregator || !validation.withinTimeRange(0x50) ||
        !validation.withinTimeRange(0x100) || validation.withinTimeRange(0x4f) ||
        validation.withinTimeRange(0x101)) {
        return 104;
    }
    const core::UInt256 timeWord{validationBytes};
    for (const auto version : {bundler::Version::V07, bundler::Version::V08,
             bundler::Version::V09}) {
        if (bundler::validationDataWithinRange(version, timeWord, 0x50, block.number) !=
                (version == bundler::Version::V07) ||
            !bundler::validationDataWithinRange(version, timeWord, 0x51, block.number) ||
            !bundler::validationDataWithinRange(version, timeWord, 0x100, block.number) ||
            bundler::validationDataWithinRange(version, timeWord, 0x4f, block.number) ||
            bundler::validationDataWithinRange(version, timeWord, 0x101, block.number) ||
            !bundler::validationDataWithinRange(
                version, core::UInt256{}, 0xffffffffffffffffULL, block.number)) {
            return 181;
        }
    }
    auto blockRangeBytes = validationBytes;
    blockRangeBytes[0] = 0x80;
    blockRangeBytes[6] = 0x80;
    const core::UInt256 blockWord{blockRangeBytes};
    if (bundler::validationDataWithinRange(bundler::Version::V09, blockWord, 0,
            quantity("0x50")) ||
        !bundler::validationDataWithinRange(bundler::Version::V09, blockWord, 0,
            quantity("0x51")) ||
        !bundler::validationDataWithinRange(bundler::Version::V09, blockWord, 0,
            quantity("0x100")) ||
        bundler::validationDataWithinRange(bundler::Version::V09, blockWord, 0,
            quantity("0x101")) ||
        bundler::validationDataWithinRange(bundler::Version::V09, blockWord, 0,
            quantity("0x100000000000051"))) {
        return 182;
    }
    if (bundler::validationDataWithinRange(bundler::Version::V08, blockWord, 0,
            block.number) ||
        !bundler::validationDataWithinRange(bundler::Version::V08, blockWord,
            0x800000000051ULL, block.number) ||
        !bundler::validationDataWithinRange(bundler::Version::V07, blockWord,
            0x800000000050ULL, block.number)) {
        return 183;
    }
    auto singleFlagBytes = validationBytes;
    singleFlagBytes[6] = 0x80;
    if (!bundler::validationDataWithinRange(bundler::Version::V09,
            core::UInt256{singleFlagBytes}, 0x51, quantity("0x0")) ||
        bundler::validationDataWithinRange(bundler::Version::V09,
            core::UInt256{singleFlagBytes}, 0x50, block.number)) {
        return 184;
    }
    auto unboundedBlockBytes = blockRangeBytes;
    std::ranges::fill(std::span{unboundedBlockBytes}.subspan(6, 6), 0);
    if (!bundler::validationDataWithinRange(bundler::Version::V09,
            core::UInt256{unboundedBlockBytes}, 0, quantity("0x7fffffffffff")) ||
        bundler::validationDataWithinRange(bundler::Version::V09,
            core::UInt256{unboundedBlockBytes}, 0, quantity("0x800000000000"))) {
        return 185;
    }
    auto blockPaymasterBytes = blockRangeBytes;
    std::ranges::fill(std::span{blockPaymasterBytes}.last<20>(), std::uint8_t{0});
    auto timePaymasterBytes = validationBytes;
    std::ranges::fill(std::span{timePaymasterBytes}.last<20>(), std::uint8_t{0});
    const codec::Reply inRangeReply{
        codec::Success{executionResultJson(timeWord, core::UInt256{blockPaymasterBytes})}};
    const codec::Reply expiredPaymasterReply{
        codec::Success{executionResultJson(core::UInt256{}, core::UInt256{timePaymasterBytes})}};
    auto changedValidityBlock = block;
    changedValidityBlock.hash = hash(0x12);
    if (!bundler::decodeEntryPointExecutionSimulation(*plan, inRangeReply, block, 0x51) ||
        !fails(bundler::decodeEntryPointExecutionSimulation(
            *plan, inRangeReply, block, 0x50), bundler::Error::InvalidValidityRange) ||
        !fails(bundler::decodeEntryPointExecutionSimulation(
            *plan, expiredPaymasterReply, block, 0x101), bundler::Error::InvalidValidityRange) ||
        !fails(bundler::decodeEntryPointExecutionSimulation(
            *plan, inRangeReply, changedValidityBlock, 0x51), bundler::Error::BlockChanged)) {
        return 186;
    }
    core::UInt256::Bytes failedValidationBytes{};
    failedValidationBytes.back() = 1;
    const auto failedValidation =
        bundler::decodeValidationData(core::UInt256{failedValidationBytes});
    if (!failedValidation.signatureFailed || failedValidation.requiresAggregator) {
        return 105;
    }
    auto wrongHash = artifact;
    wrongHash.expectedRuntimeCodeHash = hash(0x6a);
    if (!preparationFails(bundler::entryPointExecutionSimulationRequest(*lookup, block,
            address(8), quantity("0x1c9c380"), address(10), targetCallData,
            wrongHash, provider), bundler::Error::IdentityMismatch)) {
        return 100;
    }
    auto wrongVersion = artifact;
    wrongVersion.version = bundler::Version::V08;
    if (!preparationFails(bundler::entryPointExecutionSimulationRequest(*lookup, block,
            address(8), quantity("0x1c9c380"), address(10), targetCallData,
            wrongVersion, provider), bundler::Error::InvalidIdentity) ||
        !preparationFails(bundler::entryPointExecutionSimulationRequest(*lookup, block,
            address(8), quantity("0x1c9c380"), address(0), targetCallData,
            artifact, provider), bundler::Error::InvalidIdentity) ||
        !fails(bundler::decodeEntryPointExecutionSimulation(*plan,
            {codec::RemoteError{-32000, "execution reverted", std::nullopt}}),
            bundler::Error::SimulationUnsuccessful)) {
        return 101;
    }
    auto noTargetPlan = bundler::entryPointExecutionSimulationRequest(*lookup, block,
        address(8), quantity("0x1c9c380"), address(0), {}, artifact, provider);
    if (!noTargetPlan) {
        return 102;
    }
    resultBytes.clear();
    appendWord(32);
    appendWord(0x123);
    appendWord(0x456);
    appendWord(0);
    appendWord(0);
    appendWord(0);
    appendWord(192);
    appendWord(0);
    hex = "0x";
    for (const auto byte : resultBytes) {
        hex.push_back(digits[byte >> 4U]);
        hex.push_back(digits[byte & 0x0fU]);
    }
    const auto noTarget = bundler::decodeEntryPointExecutionSimulation(
        *noTargetPlan, {codec::Success{"\"" + hex + "\""}});
    if (!noTarget || noTarget->targetRequested || noTarget->targetSuccess ||
        !noTarget->targetResult.empty()) {
        return 103;
    }
    const auto topicAddress = [](const core::Address& value) {
        return "0x" + std::string(24, '0') + value.toHex().substr(2);
    };
    const auto hexWord = [](const core::UInt256& value) {
        constexpr char hexDigits[]{"0123456789abcdef"};
        const auto bytes = value.bytes();
        std::string result;
        result.reserve(bytes.size() * 2);
        for (const auto byte : bytes) {
            result.push_back(hexDigits[byte >> 4U]);
            result.push_back(hexDigits[byte & 0x0fU]);
        }
        return result;
    };
    const auto paymaster = plan->identity.paymaster.value_or(address(0));
    const auto makeTrace = [&](bool success, bool duplicate) {
        const auto nonceWord = hexWord(plan->identity.nonce);
        const auto successWord = std::string(63, '0') + (success ? "1" : "0");
        const auto data = nonceWord + successWord +
            hexWord(quantity("0x123")) + hexWord(quantity("0x456"));
        const auto log = "{\"address\":\"" + domain.entryPoint.toHex() +
            "\",\"topics\":[\"" + plan->userOperationEventTopic.toHex() +
            "\",\"" + plan->identity.userOpHash.toHex() +
            "\",\"" + topicAddress(plan->identity.sender) +
            "\",\"" + topicAddress(paymaster) +
            "\"],\"data\":\"0x" + data + "\"}";
        return "{\"type\":\"CALL\",\"from\":\"" +
            plan->simulationCaller.toHex() + "\",\"to\":\"" +
            domain.entryPoint.toHex() + "\",\"logs\":[" + log +
            (duplicate ? "," + log : "") + "]}";
    };
    const auto trace = bundler::decodeEntryPointExecutionTrace(*plan,
        {codec::Success{makeTrace(true, false)}});
    const auto revertedTrace = bundler::decodeEntryPointExecutionTrace(*plan,
        {codec::Success{makeTrace(false, false)}});
    if (!trace || !trace->success || trace->identity != plan->identity ||
        trace->actualGasCost != quantity("0x123") ||
        trace->actualGasUsed != quantity("0x456") ||
        !revertedTrace || revertedTrace->success ||
        !fails(bundler::decodeEntryPointExecutionTrace(*plan,
            {codec::Success{makeTrace(true, true)}}), bundler::Error::InvalidResult)) {
        return 106;
    }
    auto nested = makeTrace(true, false);
    const auto logsOffset = nested.find("\"logs\":");
    if (logsOffset == std::string::npos) {
        return 107;
    }
    const auto logs = nested.substr(logsOffset, nested.size() - logsOffset - 1);
    nested.resize(logsOffset);
    nested += "\"calls\":[{\"type\":\"CALL\",\"from\":\"" +
        domain.entryPoint.toHex() + "\",\"to\":\"" + domain.entryPoint.toHex() +
        "\"," + logs + "}]}";
    const auto nestedResult = bundler::decodeEntryPointExecutionTrace(
        *plan, {codec::Success{nested}});
    if (!nestedResult || !nestedResult->success) {
        return 108;
    }
    const auto child = nested.find("\"calls\":[{");
    nested.insert(
        child + std::string_view{"\"calls\":[{"}.size(), "\"error\":\"execution reverted\",");
    if (bundler::decodeEntryPointExecutionTrace(*plan, {codec::Success{nested}})) {
        return 109;
    }
    return 0;
}

auto aggregatorReputation() -> int
{
    const bundler::Domain domain{quantity("0x2105"), address(2), bundler::Version::V09};
    const bundler::BlockObservation block{domain.chainId, quantity("0x100"), hash(0x11)};
    const bundler::AggregatorObservation allowed{domain, block, address(4), hash(0x5a)};
    const auto source = hash(0x71);
    bundler::AggregatorReputationObservation reputation{allowed, source};
    const auto rejected = [&](bundler::Error error) {
        const auto checked = bundler::checkAggregatorReputation(reputation, allowed, source);
        return !checked && checked.error() == error;
    };
    if (!rejected(bundler::Error::NotApproved)) {
        return 194;
    }
    for (const auto status : {bundler::AggregatorReputation::Throttled,
             bundler::AggregatorReputation::Banned,
             static_cast<bundler::AggregatorReputation>(99)}) {
        reputation.status = status;
        if (!rejected(bundler::Error::NotApproved)) {
            return 195;
        }
    }
    reputation.status = bundler::AggregatorReputation::Ok;
    if (!bundler::checkAggregatorReputation(reputation, allowed, source) ||
        bundler::checkAggregatorReputation(reputation, allowed, hash(0)) ||
        bundler::checkAggregatorReputation(reputation, allowed, hash(0x72))) {
        return 196;
    }
    reputation.aggregator.block.hash = hash(0x66);
    if (!rejected(bundler::Error::InvalidIdentity)) {
        return 197;
    }
    reputation.aggregator = allowed;
    reputation.aggregator.runtimeCodeHash = hash(0x73);
    if (!rejected(bundler::Error::InvalidIdentity)) {
        return 198;
    }
    reputation.aggregator = allowed;
    reputation.source = hash(0);
    if (!rejected(bundler::Error::InvalidIdentity)) {
        return 199;
    }
    return 0;
}

auto aggregation() -> int
{
    const SelectorHash provider;
    const bundler::Domain domain{quantity("0x2105"), address(2), bundler::Version::V09};
    const bundler::BlockObservation block{domain.chainId, quantity("0x100"), hash(0x11)};
    const auto aggregatorAddress = address(4);
    const auto codePlan =
        bundler::aggregatorCodeReadRequest(domain, block, aggregatorAddress, hash(0x5a));
    if (!codePlan || codePlan->request.method != "eth_getCode" ||
        codePlan->request.params != "[\"" + aggregatorAddress.toHex() + "\",{\"blockHash\":\"" +
                                        block.hash.toHex() + "\",\"requireCanonical\":true}]") {
        return 130;
    }
    const auto observation =
        bundler::decodeAggregatorCodeRead(*codePlan, {R"("0x6001600055")"}, provider);
    if (!observation || observation->aggregator != aggregatorAddress ||
        observation->runtimeCodeHash != hash(0x5a) || observation->block != block) {
        return 131;
    }
    const auto wrongCodePlan =
        bundler::aggregatorCodeReadRequest(domain, block, aggregatorAddress, hash(0x6a));
    if (!wrongCodePlan ||
        !fails(
            bundler::decodeAggregatorCodeRead(*wrongCodePlan, {R"("0x6001600055")"}, provider),
            bundler::Error::IdentityMismatch)) {
        return 132;
    }
    auto tamperedCodePlan = *codePlan;
    tamperedCodePlan.request.params += " ";
    if (!fails(
            bundler::decodeAggregatorCodeRead(tamperedCodePlan, {R"("0x6001600055")"}, provider),
            bundler::Error::SnapshotMismatch) ||
        bundler::decodeAggregatorCodeRead(*codePlan, {R"("0x")"}, provider)) {
        return 133;
    }

    const auto stakePlan = bundler::aggregatorStakeReadRequest(*observation, address(8), provider);
    const auto expectedStakeParams = "[{\"from\":\"" + address(8).toHex() +
        "\",\"to\":\"" + domain.entryPoint.toHex() +
        "\",\"data\":\"0x5287ce12" + std::string(24, '0') +
        aggregatorAddress.toHex().substr(2) + "\"},{\"blockHash\":\"" +
        block.hash.toHex() + "\",\"requireCanonical\":true}]";
    if (!stakePlan || stakePlan->request.method != "eth_call" ||
        stakePlan->request.params != expectedStakeParams ||
        provider.inputs.back() != "getDepositInfo(address)") {
        return 187;
    }
    const auto stakeReply = [](const std::vector<std::uint8_t>& bytes) -> codec::Reply {
        return codec::Success{"\"" + hexData(bytes) + "\""};
    };
    std::vector<std::uint8_t> stakeWords;
    appendAbiWord(stakeWords, quantity("0x1234"));
    appendAbiWord(stakeWords, std::uint64_t{1});
    appendAbiWord(stakeWords, quantity("0x123456789abcdef0123456789abc"));
    appendAbiWord(stakeWords, std::uint64_t{86400});
    appendAbiWord(stakeWords, std::uint64_t{0});
    const auto stake = bundler::decodeAggregatorStakeRead(*stakePlan, stakeReply(stakeWords), provider);
    if (!stake || stake->deposit != quantity("0x1234") || !stake->staked ||
        stake->stake != quantity("0x123456789abcdef0123456789abc") ||
        stake->unstakeDelaySec != 86400 || stake->withdrawTime != 0 ||
        !bundler::checkAggregatorStake(*stake, *observation, stake->stake, 86400) ||
        bundler::checkAggregatorStake(*stake, *observation, stake->stake, 86401) ||
        bundler::checkAggregatorStake(*stake, *observation,
            quantity("0x123456789abcdef0123456789abd"), 86400) ||
        bundler::checkAggregatorStake(*stake, *observation, core::UInt256{}, 86400)) {
        return 188;
    }
    for (const auto offset : {std::size_t{32}, std::size_t{64}, std::size_t{96},
             std::size_t{128}}) {
        auto malformed = stakeWords;
        malformed[offset] = 1;
        if (!fails(bundler::decodeAggregatorStakeRead(
                *stakePlan, stakeReply(malformed), provider), bundler::Error::InvalidResult)) {
            return 189;
        }
    }
    auto malformedBool = stakeWords;
    malformedBool[63] = 2;
    auto shortStake = stakeWords;
    shortStake.pop_back();
    auto longStake = stakeWords;
    longStake.push_back(0);
    if (!fails(bundler::decodeAggregatorStakeRead(
            *stakePlan, stakeReply(malformedBool), provider), bundler::Error::InvalidResult) ||
        !fails(bundler::decodeAggregatorStakeRead(
            *stakePlan, stakeReply(shortStake), provider), bundler::Error::InvalidResult) ||
        !fails(bundler::decodeAggregatorStakeRead(
            *stakePlan, stakeReply(longStake), provider), bundler::Error::SizeLimit)) {
        return 190;
    }
    auto unlockedWords = stakeWords;
    unlockedWords[63] = 0;
    unlockedWords.back() = 1;
    const auto unlocked = bundler::decodeAggregatorStakeRead(
        *stakePlan, stakeReply(unlockedWords), provider);
    auto wrongStakePlan = *stakePlan;
    wrongStakePlan.request.params += " ";
    auto wrongAllowed = *observation;
    wrongAllowed.block.hash = hash(0x66);
    if (!unlocked || unlocked->withdrawTime != 1 ||
        bundler::checkAggregatorStake(*unlocked, *observation, quantity("0x1"), 1) ||
        bundler::checkAggregatorStake(*stake, wrongAllowed, quantity("0x1"), 1) ||
        !fails(bundler::decodeAggregatorStakeRead(
            wrongStakePlan, stakeReply(stakeWords), provider), bundler::Error::SnapshotMismatch)) {
        return 191;
    }

    // Recorded network-none Anvil reference v0.7/v0.8 getDepositInfo replies.
    // The counterfactual account addresses are not qualified aggregators;
    // the code-hash marker is only for exercising the passive read contract.
    struct ReferenceDeposit final {
        bundler::Version version;
        std::string_view entryPoint;
        std::string_view subject;
    };
    constexpr std::array referenceDeposits{
        ReferenceDeposit{bundler::Version::V07,
            "0xe7f1725e7734ce288f8367e1bb143e90bb3f0512",
            "0xd14ef05d49e92465d19d6e895ae1fa9b73a23299"},
        ReferenceDeposit{bundler::Version::V08,
            "0x5fbdb2315678afecb367f032d93f642f64180aa3",
            "0xa2ce981660f25e441481b67fd59e2920dc1f4447"}};
    constexpr std::string_view referenceReply{
        "\"0x"
        "0000000000000000000000000000000000000000000000000de0b6b3a7640000"
        "0000000000000000000000000000000000000000000000000000000000000000"
        "0000000000000000000000000000000000000000000000000000000000000000"
        "0000000000000000000000000000000000000000000000000000000000000000"
        "0000000000000000000000000000000000000000000000000000000000000000\""};
    const auto referenceChain = quantity("0x7a69");
    const bundler::BlockObservation referenceBlock{referenceChain, quantity("0x6"),
        core::Hash256::fromHex(
            "0xb63ade1f2ed1f1b53d45309edbacc27e169ef0282254ef006c54367cf8f12ea1").value()};
    const auto referenceCaller =
        core::Address::fromHex("0xf39fd6e51aad88f6f4ce6ab8827279cfffb92266").value();
    for (const auto& fixture : referenceDeposits) {
        const bundler::Domain referenceDomain{
            referenceChain, core::Address::fromHex(fixture.entryPoint).value(), fixture.version};
        const bundler::AggregatorObservation referenceSubject{referenceDomain, referenceBlock,
            core::Address::fromHex(fixture.subject).value(), hash(0x5a)};
        const auto referencePlan =
            bundler::aggregatorStakeReadRequest(referenceSubject, referenceCaller, provider);
        const auto capturedParams = "[{\"from\":\"" + referenceCaller.toHex() +
            "\",\"to\":\"" + std::string{fixture.entryPoint} +
            "\",\"data\":\"0x5287ce12" + std::string(24, '0') +
            std::string{fixture.subject.substr(2)} + "\"},{\"blockHash\":\"" +
            referenceBlock.hash.toHex() + "\",\"requireCanonical\":true}]";
        if (!referencePlan || referencePlan->request.method != "eth_call" ||
            referencePlan->request.params != capturedParams) {
            return 192;
        }
        const auto referenceResult = bundler::decodeAggregatorStakeRead(
            *referencePlan, {codec::Success{std::string{referenceReply}}}, provider);
        if (!referenceResult || referenceResult->deposit != quantity("0xde0b6b3a7640000") ||
            referenceResult->staked || referenceResult->stake != core::UInt256{} ||
            referenceResult->unstakeDelaySec != 0 || referenceResult->withdrawTime != 0 ||
            bundler::checkAggregatorStake(
                *referenceResult, referenceSubject, quantity("0x1"), 1)) {
            return 193;
        }
    }

    core::UInt256::Bytes validationBytes{};
    std::ranges::copy(aggregatorAddress.bytes(), validationBytes.begin() + 12);
    const core::UInt256 accountValidation{validationBytes};
    const core::UInt256 paymasterValidation{};
    const auto resultJson = executionResultJson(accountValidation, paymasterValidation);
    const bundler::EntryPointSimulationArtifact artifact{
        bundler::Version::V09, hash(0x5a), {0x60, 0x00}};
    const auto gasLimit = quantity("0x1c9c380");

    auto firstInput = sample();
    constexpr std::array<std::uint8_t, 2> firstAccountSignature{0xab, 0xcd};
    const auto firstLookup =
        bundler::lookupRequest(domain, hash(1), firstInput, firstAccountSignature);
    if (!firstLookup) {
        return 134;
    }
    const auto firstSimulation = bundler::entryPointExecutionSimulationRequest(
        *firstLookup, block, address(8), gasLimit, address(0), {}, artifact, provider);
    if (!firstSimulation) {
        return 135;
    }
    const auto firstResult = bundler::decodeEntryPointExecutionSimulation(
        *firstSimulation, {codec::Success{resultJson}});
    if (!firstResult || firstResult->identity != firstSimulation->identity ||
        firstResult->block != block || !firstResult->accountValidation.requiresAggregator ||
        firstResult->accountValidation.aggregator != aggregatorAddress) {
        return 136;
    }
    auto tamperedOriginalSimulation = *firstSimulation;
    tamperedOriginalSimulation.request.params += " ";
    const auto tamperedOriginalPlanResult = bundler::aggregatorUserOpSignatureRequest(
        tamperedOriginalSimulation, *firstResult, *observation, address(8), provider);
    if (tamperedOriginalPlanResult ||
        !std::holds_alternative<bundler::Error>(tamperedOriginalPlanResult.error()) ||
        std::get<bundler::Error>(tamperedOriginalPlanResult.error()) !=
            bundler::Error::SnapshotMismatch) {
        return 170;
    }
    const auto firstSignaturePlan = bundler::aggregatorUserOpSignatureRequest(
        *firstSimulation, *firstResult, *observation, address(8), provider);
    if (!firstSignaturePlan || firstSignaturePlan->request.method != "eth_call" ||
        firstSignaturePlan->request.params.find("\"to\":\"" + aggregatorAddress.toHex() + "\"") ==
            std::string::npos ||
        firstSignaturePlan->request.params.find("\"blockHash\":\"" + block.hash.toHex() + "\"") ==
            std::string::npos ||
        firstSignaturePlan->calldata.size() <= 4 + 32) {
        return 137;
    }
    constexpr std::array<std::uint8_t, 2> firstFragment{0x11, 0x22};
    const auto firstSignature = bundler::decodeAggregatorUserOpSignature(
        *firstSignaturePlan, {codec::Success{dynamicBytesResult(firstFragment)}});
    if (!firstSignature || firstSignature->signature != std::vector<std::uint8_t>{0x11, 0x22} ||
        firstSignature->identity != firstSimulation->identity) {
        return 138;
    }
    if (!fails(
            bundler::decodeAggregatorUserOpSignature(
                *firstSignaturePlan, {codec::Success{R"("0x00")"}}),
            bundler::Error::InvalidResult)) {
        return 139;
    }
    auto tamperedSignaturePlan = *firstSignaturePlan;
    tamperedSignaturePlan.request.params += " ";
    if (!fails(
            bundler::decodeAggregatorUserOpSignature(
                tamperedSignaturePlan, {codec::Success{dynamicBytesResult(firstFragment)}}),
            bundler::Error::SnapshotMismatch)) {
        return 140;
    }
    const auto firstReplacementSimulation =
        bundler::aggregatorReplacementExecutionSimulationRequest(
            *firstSimulation, *firstSignature, artifact, provider);
    if (!firstReplacementSimulation ||
        firstReplacementSimulation->encodedOperation == firstSimulation->encodedOperation ||
        firstReplacementSimulation->request.params == firstSimulation->request.params) {
        return 161;
    }
    auto tamperedReplacementSimulation = *firstReplacementSimulation;
    tamperedReplacementSimulation.request.params += " ";
    if (!fails(
            bundler::decodeAggregatorReplacementExecutionSimulation(
                *firstSimulation,
                *firstResult,
                *firstSignature,
                tamperedReplacementSimulation,
                {codec::Success{resultJson}}),
            bundler::Error::SnapshotMismatch)) {
        return 171;
    }
    const auto firstValidatedSignature = bundler::decodeAggregatorReplacementExecutionSimulation(
        *firstSimulation,
        *firstResult,
        *firstSignature,
        *firstReplacementSimulation,
        {codec::Success{resultJson}});
    if (!firstValidatedSignature || !firstValidatedSignature->replacementValidated()) {
        return 162;
    }
    auto changedValidation = validationBytes;
    changedValidation[0] = 1;
    const auto changedResultJson =
        executionResultJson(core::UInt256{changedValidation}, paymasterValidation);
    if (!fails(
            bundler::decodeAggregatorReplacementExecutionSimulation(
                *firstSimulation,
                *firstResult,
                *firstSignature,
                *firstReplacementSimulation,
                {codec::Success{changedResultJson}}),
            bundler::Error::IdentityMismatch)) {
        return 163;
    }

    auto secondInput = sample();
    secondInput.sender = address(6);
    secondInput.nonce = quantity("0x8");
    constexpr std::array<std::uint8_t, 2> secondAccountSignature{0x99, 0x88};
    const auto secondLookup =
        bundler::lookupRequest(domain, hash(7), secondInput, secondAccountSignature);
    if (!secondLookup) {
        return 141;
    }
    const auto secondSimulation = bundler::entryPointExecutionSimulationRequest(
        *secondLookup, block, address(8), gasLimit, address(0), {}, artifact, provider);
    if (!secondSimulation) {
        return 142;
    }
    const auto secondResult = bundler::decodeEntryPointExecutionSimulation(
        *secondSimulation, {codec::Success{resultJson}});
    if (!secondResult) {
        return 143;
    }
    const auto secondSignaturePlan = bundler::aggregatorUserOpSignatureRequest(
        *secondSimulation, *secondResult, *observation, address(8), provider);
    if (!secondSignaturePlan) {
        return 144;
    }
    constexpr std::array<std::uint8_t, 2> secondFragment{0x33, 0x44};
    const auto secondSignature = bundler::decodeAggregatorUserOpSignature(
        *secondSignaturePlan, {codec::Success{dynamicBytesResult(secondFragment)}});
    if (!secondSignature) {
        return 145;
    }
    const auto secondReplacementSimulation =
        bundler::aggregatorReplacementExecutionSimulationRequest(
            *secondSimulation, *secondSignature, artifact, provider);
    if (!secondReplacementSimulation) {
        return 164;
    }
    const auto secondValidatedSignature = bundler::decodeAggregatorReplacementExecutionSimulation(
        *secondSimulation,
        *secondResult,
        *secondSignature,
        *secondReplacementSimulation,
        {codec::Success{resultJson}});
    if (!secondValidatedSignature || !secondValidatedSignature->replacementValidated()) {
        return 165;
    }

    const std::array<bundler::AggregatorUserOpSignature, 2> operations{
        *firstValidatedSignature, *secondValidatedSignature};
    const auto groupPlan = bundler::aggregatorAggregateSignaturesRequest(
        operations, *observation, address(8), provider);
    if (!groupPlan || groupPlan->request.method != "eth_call" ||
        groupPlan->calldata.size() <= 4 + 32 ||
        !std::ranges::all_of(
            std::span{groupPlan->calldata}.subspan(4, 31),
            [](std::uint8_t byte) {
                return byte == 0;
            }) ||
        groupPlan->calldata[35] != 32) {
        return 146;
    }
    const auto hasSignature = [&provider](std::string_view signature) {
        return std::ranges::find(provider.inputs, signature) != provider.inputs.end();
    };
    if (!hasSignature(
            "validateUserOpSignature((address,uint256,bytes,bytes,bytes32,uint256,bytes32,bytes,bytes))") ||
        !hasSignature(
            "aggregateSignatures((address,uint256,bytes,bytes,bytes32,uint256,bytes32,bytes,bytes)[])")) {
        return 147;
    }
    constexpr std::array<std::uint8_t, 4> aggregateSignature{0xa1, 0xb2, 0xc3, 0xd4};
    const auto group = bundler::decodeAggregatorAggregateSignatures(
        *groupPlan, {codec::Success{dynamicBytesResult(aggregateSignature)}});
    if (!group || group->signature != std::vector<std::uint8_t>{0xa1, 0xb2, 0xc3, 0xd4} ||
        group->operations.size() != 2) {
        return 148;
    }
    if (!fails(
            bundler::decodeAggregatorAggregateSignatures(*groupPlan, {codec::Success{R"("0x")"}}),
            bundler::Error::InvalidResult)) {
        return 149;
    }
    const auto preparationFails = [](const auto& result, bundler::Error expected) {
        return !result && std::holds_alternative<bundler::Error>(result.error()) &&
               std::get<bundler::Error>(result.error()) == expected;
    };
    const std::array<bundler::AggregatorUserOpSignature, 1> unvalidatedOperations{*firstSignature};
    if (!preparationFails(
            bundler::aggregatorAggregateSignaturesRequest(
                unvalidatedOperations, *observation, address(8), provider),
            bundler::Error::InvalidSignature)) {
        return 166;
    }
    auto mutatedValidatedSignature = *firstValidatedSignature;
    mutatedValidatedSignature.signature.front() ^= 0xff;
    const std::array<bundler::AggregatorUserOpSignature, 1> mutatedOperations{
        mutatedValidatedSignature};
    if (mutatedValidatedSignature.replacementValidated() ||
        !preparationFails(
            bundler::aggregatorAggregateSignaturesRequest(
                mutatedOperations, *observation, address(8), provider),
            bundler::Error::InvalidSignature)) {
        return 167;
    }
    const std::array<bundler::AggregatorUserOpSignature, 2> duplicateOperations{
        *firstValidatedSignature, *firstValidatedSignature};
    if (!preparationFails(
            bundler::aggregatorAggregateSignaturesRequest(
                duplicateOperations, *observation, address(8), provider),
            bundler::Error::IdentityMismatch)) {
        return 150;
    }
    const std::vector<bundler::AggregatorUserOpSignature> oversizedGroup(
        33, *firstValidatedSignature);
    if (!preparationFails(
            bundler::aggregatorAggregateSignaturesRequest(
                oversizedGroup, *observation, address(8), provider),
            bundler::Error::SizeLimit)) {
        return 151;
    }

    const auto validationPlan =
        bundler::aggregatorValidateSignaturesRequest(*group, address(8), provider);
    if (!validationPlan || validationPlan->request.method != "eth_call" ||
        !hasSignature(
            "validateSignatures((address,uint256,bytes,bytes,bytes32,uint256,bytes32,bytes,bytes)[],bytes)")) {
        return 152;
    }
    const auto evidence =
        bundler::decodeAggregatorValidation(*validationPlan, {codec::Success{R"("0x")"}});
    if (!evidence || evidence->group().signature != group->signature ||
        evidence->group().operations.size() != 2) {
        return 153;
    }
    if (!fails(
            bundler::decodeAggregatorValidation(
                *validationPlan,
                {codec::RemoteError{-32000, "aggregator rejected signature", std::nullopt}}),
            bundler::Error::SimulationUnsuccessful) ||
        !fails(
            bundler::decodeAggregatorValidation(*validationPlan, {codec::Success{R"("0x00")"}}),
            bundler::Error::InvalidResult)) {
        return 154;
    }
    auto tamperedValidationPlan = *validationPlan;
    tamperedValidationPlan.request.params += " ";
    if (!fails(
            bundler::decodeAggregatorValidation(
                tamperedValidationPlan, {codec::Success{R"("0x")"}}),
            bundler::Error::SnapshotMismatch)) {
        return 155;
    }

    const std::array<bundler::AggregatorValidationEvidence, 1> evidenceGroups{*evidence};
    const auto handleCalldata =
        bundler::handleAggregatedOpsCalldata(evidenceGroups, address(9), provider);
    if (!handleCalldata || handleCalldata->size() <= 4 + 64 ||
        !hasSignature(
            "handleAggregatedOps(((address,uint256,bytes,bytes,bytes32,uint256,bytes32,bytes,bytes)[],address,bytes)[],address)")) {
        return 156;
    }
    const std::array<bundler::AggregatorValidationEvidence, 2> duplicateGroups{
        *evidence, *evidence};
    if (!preparationFails(
            bundler::handleAggregatedOpsCalldata(duplicateGroups, address(9), provider),
            bundler::Error::IdentityMismatch) ||
        !preparationFails(
            bundler::handleAggregatedOpsCalldata(evidenceGroups, address(0), provider),
            bundler::Error::InvalidIdentity)) {
        return 157;
    }

    auto ordinaryInput = sample();
    ordinaryInput.sender = address(12);
    constexpr std::array<std::uint8_t, 3> ordinarySignature{0x71, 0x72, 0x73};
    const auto ordinaryLookup =
        bundler::lookupRequest(domain, hash(12), ordinaryInput, ordinarySignature);
    if (!ordinaryLookup) {
        return 172;
    }
    const auto ordinarySimulation = bundler::entryPointExecutionSimulationRequest(
        *ordinaryLookup, block, address(8), gasLimit, address(0), {}, artifact, provider);
    if (!ordinarySimulation) {
        return 173;
    }
    const std::array ordinaryPlans{*ordinarySimulation};
    const std::array<codec::Reply, 1> ordinaryReplies{
        codec::Success{executionResultJson(core::UInt256{}, core::UInt256{})}};
    const auto mixed = bundler::handleMixedAggregatedOpsCalldata(
        evidenceGroups, ordinaryPlans, ordinaryReplies, address(9), provider);

    // Independent ABI layout for two groups, retaining the ordinary signature.
    constexpr std::size_t argumentHeadEnd = 4 + 2 * 32;
    constexpr std::size_t singleGroupStart = argumentHeadEnd + 2 * 32;
    if (handleCalldata->size() <= singleGroupStart) {
        return 174;
    }
    const auto aggregateTuple = std::span{*handleCalldata}.subspan(singleGroupStart);
    std::vector<std::uint8_t> expectedMixed(
        handleCalldata->begin(),
        handleCalldata->begin() + static_cast<std::ptrdiff_t>(argumentHeadEnd));
    appendAbiWord(expectedMixed, std::uint64_t{2});
    appendAbiWord(expectedMixed, std::uint64_t{64});
    appendAbiWord(expectedMixed, static_cast<std::uint64_t>(64 + aggregateTuple.size()));
    expectedMixed.insert(expectedMixed.end(), aggregateTuple.begin(), aggregateTuple.end());
    appendAbiWord(expectedMixed, std::uint64_t{96});
    appendAbiWord(expectedMixed, std::uint64_t{0}); // Zero aggregator address.
    appendAbiWord(expectedMixed,
        static_cast<std::uint64_t>(96 + 64 + ordinarySimulation->encodedOperation.size()));
    appendAbiWord(expectedMixed, std::uint64_t{1});
    appendAbiWord(expectedMixed, std::uint64_t{32});
    expectedMixed.insert(expectedMixed.end(), ordinarySimulation->encodedOperation.begin(),
        ordinarySimulation->encodedOperation.end());
    appendAbiWord(expectedMixed, std::uint64_t{0}); // Empty group signature.
    if (!mixed || *mixed != expectedMixed) {
        return 175;
    }
    const std::array<codec::Reply, 1> aggregationRequiredReplies{codec::Success{resultJson}};
    const std::array<codec::Reply, 1> failedPaymasterReplies{codec::Success{
        executionResultJson(core::UInt256{}, quantity("0x1"))}};
    if (!fails(bundler::handleMixedAggregatedOpsCalldata(
            evidenceGroups, ordinaryPlans, aggregationRequiredReplies, address(9), provider),
            bundler::Error::InvalidSignature) ||
        !fails(bundler::handleMixedAggregatedOpsCalldata(
            evidenceGroups, ordinaryPlans, failedPaymasterReplies, address(9), provider),
            bundler::Error::InvalidSignature) ||
        !fails(bundler::handleMixedAggregatedOpsCalldata(
            evidenceGroups, ordinaryPlans, {}, address(9), provider),
            bundler::Error::InvalidOperation)) {
        return 176;
    }
    const std::array duplicateOrdinary{*firstSimulation};
    if (!fails(bundler::handleMixedAggregatedOpsCalldata(
            evidenceGroups, duplicateOrdinary, ordinaryReplies, address(9), provider),
            bundler::Error::IdentityMismatch)) {
        return 177;
    }
    auto differentBlock = block;
    differentBlock.hash = hash(0x33);
    const auto otherSimulation = bundler::entryPointExecutionSimulationRequest(
        *ordinaryLookup, differentBlock, address(8), gasLimit, address(0), {}, artifact, provider);
    if (!otherSimulation) {
        return 178;
    }
    const std::array otherPlans{*otherSimulation};
    if (!fails(bundler::handleMixedAggregatedOpsCalldata(
            evidenceGroups, otherPlans, ordinaryReplies, address(9), provider),
            bundler::Error::IdentityMismatch)) {
        return 179;
    }
    auto alteredSimulation = *ordinarySimulation;
    alteredSimulation.request.params += " ";
    const std::array alteredPlans{alteredSimulation};
    if (!fails(bundler::handleMixedAggregatedOpsCalldata(
            evidenceGroups, alteredPlans, ordinaryReplies, address(9), provider),
            bundler::Error::SnapshotMismatch)) {
        return 180;
    }

    auto wrongAggregatorResult = *firstResult;
    core::UInt256::Bytes wrongAggregatorBytes{};
    std::ranges::copy(address(5).bytes(), wrongAggregatorBytes.begin() + 12);
    wrongAggregatorResult.accountValidationData = core::UInt256{wrongAggregatorBytes};
    wrongAggregatorResult.accountValidation =
        bundler::decodeValidationData(wrongAggregatorResult.accountValidationData);
    if (!preparationFails(
            bundler::aggregatorUserOpSignatureRequest(
                *firstSimulation, wrongAggregatorResult, *observation, address(8), provider),
            bundler::Error::IdentityMismatch)) {
        return 158;
    }
    const auto paymasterAggregatorResult = bundler::decodeEntryPointExecutionSimulation(
        *firstSimulation,
        {codec::Success{executionResultJson(accountValidation, core::UInt256{validationBytes})}});
    if (!paymasterAggregatorResult ||
        !preparationFails(
            bundler::aggregatorUserOpSignatureRequest(
                *firstSimulation, *paymasterAggregatorResult, *observation, address(8), provider),
            bundler::Error::InvalidOperation)) {
        return 159;
    }
    auto wrongBlockAggregator = *observation;
    wrongBlockAggregator.block.number = quantity("0x101");
    if (!preparationFails(
            bundler::aggregatorUserOpSignatureRequest(
                *firstSimulation, *firstResult, wrongBlockAggregator, address(8), provider),
            bundler::Error::InvalidIdentity)) {
        return 160;
    }
    return 0;
}

auto sponsorBudget() -> int
{
    const TestHash provider;
    for (const auto version : {bundler::Version::V07, bundler::Version::V08,
             bundler::Version::V09}) {
        const bundler::Domain domain{quantity("0x2105"), address(2), version};
        auto input = sample();
        constexpr std::string_view context{R"({"policyId":"example"})"};
        const auto stubRequest = bundler::sponsorRequest(domain, input,
            bundler::SponsorStage::Stub, address(4), context);
        const auto stubPrefix = R"({"paymaster":")" + address(4).toHex() +
            R"(","paymasterData":"0x","paymasterVerificationGasLimit":"0x4","paymasterPostOpGasLimit":"0x5"})";
        const codec::Success stubResult{stubPrefix};
        if (!stubRequest) {
            return 74;
        }
        const auto stubData = bundler::applySponsorResponse(
            domain, input, *stubRequest, stubResult, context);
        if (!stubData) {
            return 75;
        }
        input.paymasterAndData = *stubData;
        const auto prepared = bundler::PreparedOperation::capture(domain, input, {}, provider);
        if (!prepared) {
            return 75;
        }
        const bundler::SponsorBudget budget{domain, address(3), address(4),
            quantity("0x609"), quantity("0x2"), quantity("0xc12")};
        const auto reviewed = bundler::reviewSponsorBudget(*prepared, budget);
        if (!reviewed || reviewed->declaredGas != quantity("0x609") ||
            reviewed->feePerGas != quantity("0x2") ||
            reviewed->declaredGasCost != quantity("0xc12")) {
            return 76;
        }
        // Final sponsor data may change, but no other reviewed field may.
        const auto request = bundler::sponsorRequest(domain, input,
            bundler::SponsorStage::Final, address(4), context);
        const auto prefix = R"({"paymaster":")" + address(4).toHex() +
            R"(","paymasterData":"0x00ab")";
        const codec::Success finalResult{prefix + "}"};
        if (!request) {
            return 86;
        }
        const auto applied = bundler::applySponsorResponse(
            domain, input, *request, finalResult, context);
        if (!applied) {
            return 86;
        }
        auto candidateInput = input;
        candidateInput.paymasterAndData = *applied;
        const auto candidate = bundler::PreparedOperation::capture(domain, candidateInput,
            {}, provider);
        if (!candidate) {
            return 87;
        }
        const auto finalReview = bundler::reviewFinalSponsor(*prepared, *candidate,
            *request, finalResult, context, budget);
        if (!finalReview || finalReview->declaredGasCost != reviewed->declaredGasCost ||
            !bundler::reviewFinalSponsor(*prepared, *candidate, *request,
                {prefix + R"(,"paymasterVerificationGasLimit":"0x4","paymasterPostOpGasLimit":"0x5"})"},
                context, budget) ||
            !fails(bundler::reviewFinalSponsor(*prepared, *candidate, *request,
                finalResult, "{}", budget), bundler::Error::SnapshotMismatch) ||
            !fails(bundler::reviewFinalSponsor(*prepared, *prepared, *request,
                finalResult, context, budget), bundler::Error::SnapshotMismatch) ||
            !fails(bundler::reviewFinalSponsor(*prepared, *candidate, *request,
                {prefix + R"(,"paymasterPostOpGasLimit":"0x6"})"}, context, budget),
                bundler::Error::SnapshotMismatch)) {
            return 88;
        }
        candidateInput.callGasLimit = quantity("0x201");
        const auto changed = bundler::PreparedOperation::capture(domain, candidateInput,
            {}, provider);
        auto changedRequest = *request;
        changedRequest.params += " ";
        if (!changed ||
            !fails(bundler::reviewFinalSponsor(*prepared, *changed, *request,
                finalResult, context, budget), bundler::Error::SnapshotMismatch) ||
            !fails(bundler::reviewFinalSponsor(*prepared, *candidate, changedRequest,
                finalResult, context, budget), bundler::Error::SnapshotMismatch) ||
            bundler::reviewFinalSponsor(*prepared, *candidate, *request,
                {prefix + R"(,"isFinal":false})"}, context, budget)) {
            return 89;
        }
        auto lower = budget;
        lower.maximumDeclaredGas = quantity("0x608");
        if (!fails(bundler::reviewSponsorBudget(*prepared, lower),
                bundler::Error::BudgetExceeded)) {
            return 77;
        }
        lower = budget;
        lower.maximumFeePerGas = quantity("0x1");
        if (!fails(bundler::reviewSponsorBudget(*prepared, lower),
                bundler::Error::BudgetExceeded)) {
            return 78;
        }
        lower = budget;
        lower.maximumDeclaredGasCost = quantity("0xc11");
        if (!fails(bundler::reviewSponsorBudget(*prepared, lower),
                bundler::Error::BudgetExceeded)) {
            return 79;
        }
        lower.maximumDeclaredGasCost = {};
        if (!fails(bundler::reviewSponsorBudget(*prepared, lower),
                bundler::Error::InvalidBudget)) {
            return 80;
        }
        auto wrong = budget;
        wrong.paymaster = address(5);
        if (!fails(bundler::reviewSponsorBudget(*prepared, wrong),
                bundler::Error::SponsorMismatch)) {
            return 81;
        }
        wrong = budget;
        wrong.domain.chainId = quantity("0x1");
        if (!fails(bundler::reviewSponsorBudget(*prepared, wrong),
                bundler::Error::SponsorMismatch)) {
            return 82;
        }
        const auto unsponsored = bundler::PreparedOperation::capture(domain, sample(), {}, provider);
        if (!unsponsored || !fails(bundler::reviewSponsorBudget(*unsponsored, budget),
                bundler::Error::SponsorMismatch)) {
            return 83;
        }
        const auto maximum = quantity(
            "0xffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffff");
        auto overflow = input;
        overflow.preVerificationGas = maximum;
        const auto excessive = bundler::PreparedOperation::capture(domain, overflow, {}, provider);
        const bundler::SponsorBudget large{domain, address(3), address(4),
            maximum, maximum, maximum};
        if (!excessive || !fails(bundler::reviewSponsorBudget(*excessive, large),
                bundler::Error::CostOverflow)) {
            return 84;
        }
        overflow.preVerificationGas = quantity(
            "0x8000000000000000000000000000000000000000000000000000000000000000");
        const auto excessiveProduct =
            bundler::PreparedOperation::capture(domain, overflow, {}, provider);
        if (!excessiveProduct || !fails(bundler::reviewSponsorBudget(*excessiveProduct, large),
                bundler::Error::CostOverflow)) {
            return 85;
        }
    }
    return 0;
}

class TestSigner final : public bundler::AccountSigner {
public:
    int calls{};
    std::vector<std::uint8_t> bytes{0xaa, 0xbb};
    std::optional<bundler::SignatureProviderError> error;

    auto sign(const bundler::ApprovedOperation& approved)
        -> std::expected<std::vector<std::uint8_t>, bundler::SignatureProviderError> override
    {
        ++calls;
        if (error) {
            return std::unexpected{*error};
        }
        if (approved.prepared().digest() != hash(0x5a)) {
            return std::unexpected{bundler::SignatureProviderError::Failed};
        }
        return bytes;
    }
};

class TestVerifier final : public bundler::AccountVerifier {
public:
    mutable int calls{};
    bool reject{};

    auto verify(const bundler::ApprovedOperation& approved,
        std::span<const std::uint8_t> signature) const
        -> std::expected<void, bundler::SignatureProviderError> override
    {
        ++calls;
        constexpr std::array<std::uint8_t, 2> expected{0xaa, 0xbb};
        if (reject || approved.prepared().digest() != hash(0x5a) ||
            !std::ranges::equal(signature, expected)) {
            return std::unexpected{bundler::SignatureProviderError::Rejected};
        }
        return {};
    }
};

class TestOwnerRecovery final : public onchain::crypto::RecoveryProvider {
public:
    mutable int calls{};
    std::optional<onchain::crypto::Error> error;

    auto recover(const core::Hash256& digest, const onchain::crypto::Signature& signature) const
        -> std::expected<onchain::crypto::PublicKey, onchain::crypto::Error> override
    {
        ++calls;
        if (error) {
            return std::unexpected{*error};
        }
        if (digest != hash(0x5a) || signature.parity() != 0) {
            return std::unexpected{onchain::crypto::Error::InvalidSignature};
        }
        onchain::crypto::PublicKey::Bytes key{};
        key.front() = 4;
        key.back() = 1;
        return onchain::crypto::PublicKey::fromUncompressed(key);
    }
};

auto authorization() -> int
{
    const bundler::Domain domain{quantity("0x2105"), address(2), bundler::Version::V09};
    auto input = sample();
    std::vector<std::uint8_t> call{0x12, 0x00, 0xab};
    input.callData = call;
    const TestHash provider;
    const auto prepared = bundler::PreparedOperation::capture(domain, input, {}, provider);
    if (!prepared || prepared->digest() != hash(0x5a) ||
        prepared->unsignedJson().find(R"("callData":"0x1200ab")") == std::string::npos ||
        prepared->unsignedJson().find("\"signature\"") != std::string::npos) {
        return 42;
    }
    call.front() = 0xff;
    const auto changed = bundler::PreparedOperation::capture(domain, input, {}, provider);
    if (!changed || prepared->sameCapture(*changed) ||
        prepared->digest() != changed->digest() ||
        prepared->unsignedJson().find("0x1200ab") == std::string::npos) {
        return 43;
    }
    const bundler::BlockObservation block{domain.chainId, quantity("0x20"), hash(6)};
    const bundler::BlockObservation later{domain.chainId, quantity("0x21"), hash(7)};
    const auto evidence = bundler::SimulationEvidence::record(*prepared, block,
        bundler::SimulationOutcome::Succeeded);
    if (!evidence || bundler::SimulationEvidence::record(*prepared, block,
            bundler::SimulationOutcome::Reverted) ||
        bundler::SimulationEvidence::record(*prepared,
            {quantity("0x1"), block.number, block.hash}, bundler::SimulationOutcome::Succeeded)) {
        return 44;
    }
    if (bundler::ApprovedOperation::approve(*changed, *evidence, block,
            bundler::ApprovalDecision::Approve) ||
        bundler::ApprovedOperation::approve(*prepared, *evidence, later,
            bundler::ApprovalDecision::Approve) ||
        bundler::ApprovedOperation::approve(*prepared, *evidence, block,
            bundler::ApprovalDecision::Reject)) {
        return 45;
    }
    const auto copy = *prepared;
    const auto approved = bundler::ApprovedOperation::approve(copy, *evidence, block,
        bundler::ApprovalDecision::Approve);
    if (!approved || !approved->prepared().sameCapture(*prepared)) {
        return 46;
    }
    TestSigner signer;
    TestVerifier verifier;
    if (bundler::SignedOperation::request(*approved, later, signer, verifier) ||
        signer.calls != 0 || verifier.calls != 0) {
        return 47;
    }
    signer.error = bundler::SignatureProviderError::UnknownOutcome;
    const auto uncertain = bundler::SignedOperation::request(*approved, block, signer, verifier);
    if (uncertain || uncertain.error() != bundler::SigningFailure{
            bundler::SignatureProviderError::UnknownOutcome} ||
        signer.calls != 1 || verifier.calls != 0) {
        return 48;
    }
    signer.error.reset();
    signer.bytes.clear();
    if (bundler::SignedOperation::request(*approved, block, signer, verifier) ||
        signer.calls != 2 || verifier.calls != 0) {
        return 49;
    }
    signer.bytes = {0xaa, 0xbb};
    verifier.reject = true;
    if (bundler::SignedOperation::request(*approved, block, signer, verifier) ||
        signer.calls != 3 || verifier.calls != 1) {
        return 50;
    }
    verifier.reject = false;
    const auto signedOp = bundler::SignedOperation::request(*approved, block, signer, verifier);
    if (!signedOp || signer.calls != 4 || verifier.calls != 2 ||
        signedOp->submission(later)) {
        return 51;
    }
    const auto submission = signedOp->submission(block);
    const auto plan = signedOp->lookup();
    if (!submission || submission->method != "eth_sendUserOperation" ||
        submission->expectedHash != hash(0x5a) ||
        !codec::encodeRequest({4}, submission->method, submission->params) ||
        plan.expectedOperationJson.find(R"("signature":"0xaabb")") == std::string::npos ||
        plan.expectedOperationJson.find("0x1200ab") == std::string::npos ||
        submission->params != "[" + plan.expectedOperationJson + ",\"" + address(2).toHex() + "\"]") {
        return 52;
    }
    const auto accepted = bundler::decodeSubmission(*submission, {"\"" + hash(0x5a).toHex() + "\""});
    if (!accepted || *accepted != hash(0x5a) ||
        !fails(bundler::decodeSubmission(*submission, {"\"" + hash(1).toHex() + "\""}),
            bundler::Error::IdentityMismatch) ||
        bundler::decodeSubmission(*submission, {"null"})) {
        return 53;
    }
    const auto pending = R"({"entryPoint":")" + address(2).toHex() +
        R"(","userOperation":)" + plan.expectedOperationJson +
        R"(,"transactionHash":null,"blockHash":null,"blockNumber":null})";
    const auto observed = bundler::decodeLookup(plan, {pending});
    if (!observed || !*observed || (**observed).inclusion) {
        return 54;
    }

    TestOwnerRecovery recovery;
    const bundler::DirectOwnerObservation owner{
        domain, block, address(3), address(0x5a), hash(0x5a)};
    const bundler::DirectOwnerVerifier direct{owner, std::cref(recovery), std::cref(provider)};
    std::array<std::uint8_t, 65> signature{};
    signature[31] = 1;
    signature[63] = 1;
    signature[64] = 27;
    if (!direct.verify(*approved, signature) || recovery.calls != 1) {
        return 60;
    }
    auto wrongOwner = owner;
    wrongOwner.owner = address(8);
    const bundler::DirectOwnerVerifier other{wrongOwner, std::cref(recovery), std::cref(provider)};
    const auto mismatch = other.verify(*approved, signature);
    if (mismatch || mismatch.error() != bundler::SignatureProviderError::Rejected) {
        return 61;
    }
    for (auto changedOwner : {bundler::DirectOwnerObservation{domain, later, owner.account, owner.owner},
            bundler::DirectOwnerObservation{domain, block, address(8), owner.owner},
            bundler::DirectOwnerObservation{{domain.chainId, address(8), domain.version},
                block, owner.account, owner.owner},
            bundler::DirectOwnerObservation{{domain.chainId, domain.entryPoint, bundler::Version::V07},
                block, owner.account, owner.owner}}) {
        const bundler::DirectOwnerVerifier invalid{changedOwner, std::cref(recovery), std::cref(provider)};
        if (invalid.verify(*approved, signature)) {
            return 62;
        }
    }
    signature.back() = 0;
    if (direct.verify(*approved, signature) || direct.verify(*approved, std::span{signature}.first<64>()) ||
        recovery.calls != 2) {
        return 63;
    }
    signature.back() = 27;
    signature[63] = 0;
    if (direct.verify(*approved, signature) || recovery.calls != 2) {
        return 64;
    }
    signature[63] = 1;
    recovery.error = onchain::crypto::Error::ProviderUnavailable;
    const auto unavailable = direct.verify(*approved, signature);
    if (unavailable || unavailable.error() != bundler::SignatureProviderError::Unavailable) {
        return 65;
    }
    recovery.error.reset();
    const auto factory = operation::packFactory(address(8), {});
    if (!factory) {
        return 66;
    }
    input.initCode = *factory;
    const auto initializing = bundler::PreparedOperation::capture(domain, input, {}, provider);
    if (!initializing) {
        return 67;
    }
    const auto initializingEvidence = bundler::SimulationEvidence::record(*initializing, block,
        bundler::SimulationOutcome::Succeeded);
    if (!initializingEvidence) {
        return 68;
    }
    const auto initializingApproval = bundler::ApprovedOperation::approve(*initializing,
        *initializingEvidence, block, bundler::ApprovalDecision::Approve);
    if (!initializingApproval || direct.verify(*initializingApproval, signature) || recovery.calls != 3) {
        return 69;
    }

    input.initCode = {};
    input.nonce = quantity("0x10000000000000007");
    const auto keyed = bundler::PreparedOperation::capture(domain, input, {}, provider);
    if (!keyed) {
        return 70;
    }
    const auto reads = bundler::directOwnerReadRequest(*keyed, block, owner.owner);
    const auto anchoredCall = [&block](const core::Address& target, std::string_view data) {
        return "[{\"to\":\"" + target.toHex() + "\",\"data\":\"" + std::string{data} +
            "\"},{\"blockHash\":\"" + block.hash.toHex() + "\",\"requireCanonical\":true}]";
    };
    const auto addressWord = [](const core::Address& value) {
        return std::string(24, '0') + value.toHex().substr(2);
    };
    const auto nonceData = "0x35567e1a" + addressWord(address(3)) + std::string(63, '0') + "1";
    if (!reads || reads->owner.method != "eth_call" || reads->entryPoint.method != "eth_call" ||
        reads->keyedNonce.method != "eth_call" ||
        reads->owner.params != anchoredCall(address(3), "0x8da5cb5b") ||
        reads->entryPoint.params != anchoredCall(address(3), "0xb0d691fe") ||
        reads->keyedNonce.params != anchoredCall(domain.entryPoint, nonceData) ||
        reads->nonce != input.nonce) {
        return 71;
    }
    const codec::Success ownerResult{"\"0x" + addressWord(owner.owner) + "\""};
    const codec::Success entryResult{"\"0x" + addressWord(domain.entryPoint) + "\""};
    const codec::Success nonceResult{"\"" + core::Hash256{input.nonce.bytes()}.toHex() + "\""};
    const auto checked = bundler::decodeDirectOwnerRead(*reads, ownerResult, entryResult, nonceResult);
    if (!checked || checked->owner != owner.owner || checked->account != address(3) ||
        checked->block != block || checked->domain.entryPoint != domain.entryPoint ||
        !fails(bundler::decodeDirectOwnerRead(*reads, entryResult, entryResult, nonceResult),
            bundler::Error::IdentityMismatch) ||
        !fails(bundler::decodeDirectOwnerRead(*reads, ownerResult, ownerResult, nonceResult),
            bundler::Error::IdentityMismatch) ||
        !fails(bundler::decodeDirectOwnerRead(*reads, ownerResult, entryResult, {ownerResult.json}),
            bundler::Error::IdentityMismatch) ||
        bundler::decodeDirectOwnerRead(*reads, {"\"0x1\""}, entryResult, nonceResult) ||
        bundler::decodeDirectOwnerRead(*reads, {"null"}, entryResult, nonceResult)) {
        return 72;
    }
    const auto codePlan = bundler::directOwnerCodeReadRequest(*checked, hash(0x5a));
    if (!codePlan || codePlan->request.method != "eth_getCode" ||
        codePlan->request.params != "[\"" + address(3).toHex() +
            "\",{\"blockHash\":\"" + block.hash.toHex() +
            "\",\"requireCanonical\":true}]") {
        return 74;
    }
    const codec::Success codeResult{"\"0x6001600055\""};
    const auto codeObservation =
        bundler::decodeDirectOwnerCodeRead(*codePlan, codeResult, provider);
    if (!codeObservation || codeObservation->runtimeCodeHash != hash(0x5a)) {
        return 75;
    }
    const auto wrongCodePlan = bundler::directOwnerCodeReadRequest(*checked, hash(0x6a));
    if (!wrongCodePlan) {
        return 76;
    }
    const auto wrongCode = bundler::decodeDirectOwnerCodeRead(*wrongCodePlan, codeResult, provider);
    if (wrongCode || !std::holds_alternative<bundler::Error>(wrongCode.error()) ||
        std::get<bundler::Error>(wrongCode.error()) != bundler::Error::IdentityMismatch ||
        bundler::decodeDirectOwnerCodeRead(*codePlan, {"\"0x\""}, provider)) {
        return 77;
    }
    auto tamperedCodePlan = *codePlan;
    tamperedCodePlan.request.params += " ";
    if (bundler::decodeDirectOwnerCodeRead(tamperedCodePlan, codeResult, provider)) {
        return 78;
    }
    auto paddedOwner = ownerResult;
    paddedOwner.json[3] = '1';
    if (bundler::decodeDirectOwnerRead(*reads, paddedOwner, entryResult, nonceResult) ||
        bundler::directOwnerReadRequest(*initializing, block, owner.owner) ||
        bundler::directOwnerReadRequest(*keyed, {quantity("0x1"), block.number, block.hash},
            owner.owner) ||
        bundler::directOwnerReadRequest(*keyed, block, address(0))) {
        return 73;
    }
    return 0;
}

}

auto main(int argc, char** argv) -> int
{
    if (argc != 2) {
        return 16;
    }
    const std::string_view mode{argv[1]};
    if (mode == "discovery") {
        return discovery();
    }
    if (mode == "receipt") {
        return receiptValues();
    }
    if (mode == "rejection") {
        return rejection();
    }
    if (mode == "estimation") {
        return estimation();
    }
    if (mode == "sponsorship") {
        const auto result = sponsorship();
        return result == 0 ? sponsorBudget() : result;
    }
    if (mode == "lookup") {
        return lookup();
    }
    if (mode == "simulation") {
        return entryPointSimulation();
    }
    if (mode == "execution-simulation") {
        return entryPointExecutionSimulation();
    }
    if (mode == "aggregator") {
        return aggregation();
    }
    if (mode == "aggregator-reputation") {
        return aggregatorReputation();
    }
    if (mode == "authorization") {
        return authorization();
    }
    return 17;
}
