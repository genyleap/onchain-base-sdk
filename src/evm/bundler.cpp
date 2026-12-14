module;

#include <algorithm>
#include <cstddef>
#include <expected>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

module onchain.evm.account.bundler;

import onchain.core;
import onchain.rpc.codec;
import onchain.encoding.json;

namespace onchain::evm::account::bundler {

namespace {

namespace json = encoding::json;

constexpr std::size_t maxEntryPoints = 32;

constexpr core::Address zeroAddress{core::Address::Bytes{}};
constexpr core::Hash256 zeroHash{core::Hash256::Bytes{}};

auto textField(const json::Node& object, std::string_view key)
    -> std::expected<std::string_view, Error>
{
    const auto* node = json::field(object, key);
    if (!node || node->kind != json::Kind::String) {
        return std::unexpected{Error::InvalidResult};
    }
    return node->text;
}

auto addressField(const json::Node& object, std::string_view key)
    -> std::expected<core::Address, Error>
{
    const auto text = textField(object, key);
    if (!text) {
        return std::unexpected{text.error()};
    }
    const auto address = core::Address::fromHex(*text);
    if (!address || *address == zeroAddress) {
        return std::unexpected{Error::InvalidIdentity};
    }
    return *address;
}

auto hashField(const json::Node& object, std::string_view key)
    -> std::expected<core::Hash256, Error>
{
    const auto text = textField(object, key);
    if (!text) {
        return std::unexpected{text.error()};
    }
    const auto hash = core::Hash256::fromHex(*text);
    if (!hash || *hash == zeroHash) {
        return std::unexpected{Error::InvalidIdentity};
    }
    return *hash;
}

auto quantityField(const json::Node& object, std::string_view key)
    -> std::expected<core::UInt256, Error>
{
    const auto text = textField(object, key);
    if (!text) {
        return std::unexpected{text.error()};
    }
    const auto quantity = core::UInt256::fromQuantity(*text);
    if (!quantity) {
        return std::unexpected{Error::InvalidQuantity};
    }
    return *quantity;
}

auto paymasterField(const json::Node& object)
    -> std::expected<std::optional<core::Address>, Error>
{
    const auto* node = json::field(object, "paymaster");
    if (!node || node->kind == json::Kind::Null) {
        return std::nullopt;
    }
    if (node->kind != json::Kind::String) {
        return std::unexpected{Error::InvalidResult};
    }
    if (node->text.empty() || node->text == "0x") {
        return std::nullopt;
    }
    const auto address = core::Address::fromHex(node->text);
    if (!address) {
        return std::unexpected{Error::InvalidIdentity};
    }
    return *address == zeroAddress ? std::nullopt : std::optional{*address};
}

}

auto supportedEntryPointsRequest() -> ReadRequest
{
    return {"eth_supportedEntryPoints", "[]"};
}

auto receiptRequest(const core::Hash256& hash) -> std::expected<ReadRequest, Error>
{
    if (hash == zeroHash) {
        return std::unexpected{Error::InvalidIdentity};
    }
    return ReadRequest{"eth_getUserOperationReceipt", "[\"" + hash.toHex() + "\"]"};
}

auto decodeSupportedEntryPoints(const rpc::codec::Success& result)
    -> std::expected<std::vector<core::Address>, Failure>
{
    const auto root = json::parse(result.json);
    if (!root) {
        return std::unexpected{Failure{root.error()}};
    }
    if (root->kind != json::Kind::Array) {
        return std::unexpected{Failure{Error::InvalidResult}};
    }
    if (root->children.size() > maxEntryPoints) {
        return std::unexpected{Failure{Error::EntryPointLimit}};
    }
    std::vector<core::Address> addresses;
    addresses.reserve(root->children.size());
    for (const auto& row : root->children) {
        if (row.kind != json::Kind::String) {
            return std::unexpected{Failure{Error::InvalidResult}};
        }
        const auto address = core::Address::fromHex(row.text);
        if (!address || *address == zeroAddress) {
            return std::unexpected{Failure{Error::InvalidIdentity}};
        }
        if (std::ranges::find(addresses, *address) != addresses.end()) {
            return std::unexpected{Failure{Error::DuplicateEntryPoint}};
        }
        addresses.push_back(*address);
    }
    return addresses;
}

auto decodeReceipt(const ReceiptIdentity& expected, const rpc::codec::Success& result)
    -> std::expected<std::optional<Receipt>, Failure>
{
    if (expected.chainId == core::UInt256{} || expected.userOpHash == zeroHash ||
        expected.entryPoint == zeroAddress || expected.sender == zeroAddress ||
        (expected.paymaster && *expected.paymaster == zeroAddress)) {
        return std::unexpected{Failure{Error::InvalidIdentity}};
    }
    const auto root = json::parse(result.json);
    if (!root) {
        return std::unexpected{Failure{root.error()}};
    }
    if (root->kind == json::Kind::Null) {
        return std::nullopt;
    }
    if (root->kind != json::Kind::Object) {
        return std::unexpected{Failure{Error::InvalidResult}};
    }
    const auto hash = hashField(*root, "userOpHash");
    const auto entry = addressField(*root, "entryPoint");
    const auto sender = addressField(*root, "sender");
    const auto nonce = quantityField(*root, "nonce");
    const auto paymaster = paymasterField(*root);
    if (!hash) {
        return std::unexpected{Failure{hash.error()}};
    }
    if (!entry) {
        return std::unexpected{Failure{entry.error()}};
    }
    if (!sender) {
        return std::unexpected{Failure{sender.error()}};
    }
    if (!nonce) {
        return std::unexpected{Failure{nonce.error()}};
    }
    if (!paymaster) {
        return std::unexpected{Failure{paymaster.error()}};
    }
    if (*hash != expected.userOpHash || *entry != expected.entryPoint ||
        *sender != expected.sender || *nonce != expected.nonce ||
        *paymaster != expected.paymaster) {
        return std::unexpected{Failure{Error::IdentityMismatch}};
    }
    const auto cost = quantityField(*root, "actualGasCost");
    const auto gas = quantityField(*root, "actualGasUsed");
    if (!cost) {
        return std::unexpected{Failure{cost.error()}};
    }
    if (!gas) {
        return std::unexpected{Failure{gas.error()}};
    }
    const auto* success = json::field(*root, "success");
    const auto* receipt = json::field(*root, "receipt");
    if (!success || success->kind != json::Kind::Bool ||
        !receipt || receipt->kind != json::Kind::Object) {
        return std::unexpected{Failure{Error::InvalidResult}};
    }
    const auto transactionHash = hashField(*receipt, "transactionHash");
    const auto blockHash = hashField(*receipt, "blockHash");
    const auto height = quantityField(*receipt, "blockNumber");
    const auto status = quantityField(*receipt, "status");
    if (!transactionHash) {
        return std::unexpected{Failure{transactionHash.error()}};
    }
    if (!blockHash) {
        return std::unexpected{Failure{blockHash.error()}};
    }
    if (!height) {
        return std::unexpected{Failure{height.error()}};
    }
    if (!status || *status != core::UInt256::fromQuantity("0x1").value()) {
        return std::unexpected{Failure{Error::InvalidBundleStatus}};
    }
    return Receipt{expected, *cost, *gas, success->text == "true", *transactionHash,
        *blockHash, *height};
}

}
