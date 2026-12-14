#include <cstdint>
#include <expected>
#include <optional>
#include <string>
#include <string_view>
#include <variant>

import onchain.core;
import onchain.rpc.codec;
import onchain.evm.account.bundler;

namespace {

namespace core = onchain::core;
namespace bundler = onchain::evm::account::bundler;
namespace codec = onchain::rpc::codec;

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
    return 17;
}
