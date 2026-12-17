module;

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <functional>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

module onchain.evm.account.bundler;

import onchain.core;
import onchain.crypto;
import onchain.rpc.codec;
import onchain.encoding.json;
import onchain.evm.account.operation;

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

constexpr std::size_t maxData = 128 * 1024;
constexpr std::size_t maxSignature = 64 * 1024;
constexpr std::size_t maxContext = 16 * 1024;
constexpr std::size_t addressSize = 20;
constexpr std::size_t gasSize = 16;
constexpr std::size_t paymasterPrefix = addressSize + 2 * gasSize;
constexpr core::Address::Bytes delegationMarker{0x77, 0x02};

auto validVersion(Version version) -> bool
{
    switch (version) {
    case Version::V07:
    case Version::V08:
    case Version::V09:
        return true;
    }
    return false;
}

auto prefixAddress(std::span<const std::uint8_t> input) -> core::Address
{
    core::Address::Bytes bytes{};
    std::ranges::copy(input.first<addressSize>(), bytes.begin());
    return core::Address{bytes};
}

auto gasQuantity(std::span<const std::uint8_t, gasSize> input) -> core::UInt256
{
    core::UInt256::Bytes bytes{};
    std::ranges::copy(input, bytes.begin() + gasSize);
    return core::UInt256{bytes};
}

auto hexBytes(std::span<const std::uint8_t> bytes) -> std::string
{
    constexpr std::string_view alphabet{"0123456789abcdef"};
    std::string result{"0x"};
    result.reserve(2 + 2 * bytes.size());
    for (const auto byte : bytes) {
        result.push_back(alphabet[byte >> 4]);
        result.push_back(alphabet[byte & 0x0f]);
    }
    return result;
}

auto hexNibble(char value) -> std::optional<std::uint8_t>
{
    constexpr std::string_view lower{"0123456789abcdef"};
    constexpr std::string_view upper{"0123456789ABCDEF"};
    const auto index = lower.find(value);
    if (index != std::string_view::npos) {
        return static_cast<std::uint8_t>(index);
    }
    const auto upperIndex = upper.find(value);
    if (upperIndex != std::string_view::npos) {
        return static_cast<std::uint8_t>(upperIndex);
    }
    return std::nullopt;
}

auto parseData(std::string_view text) -> std::expected<std::vector<std::uint8_t>, Error>
{
    if (text.size() < 2 || !text.starts_with("0x") || (text.size() - 2) % 2 != 0) {
        return std::unexpected{Error::InvalidSponsorData};
    }
    const auto size = (text.size() - 2) / 2;
    if (size > maxData - paymasterPrefix) {
        return std::unexpected{Error::SizeLimit};
    }
    std::vector<std::uint8_t> result;
    result.reserve(size);
    for (std::size_t index = 2; index < text.size(); index += 2) {
        const auto high = hexNibble(text[index]);
        const auto low = hexNibble(text[index + 1]);
        if (!high || !low) {
            return std::unexpected{Error::InvalidSponsorData};
        }
        result.push_back(static_cast<std::uint8_t>((*high << 4) | *low));
    }
    return result;
}

// All values supplied here are internally encoded hex; keys are fixed literals.
auto appendField(std::string& body, std::string_view key, std::string_view value) -> void
{
    if (body.size() != 1) {
        body += ',';
    }
    body += '"';
    body += key;
    body += "\":\"";
    body += value;
    body += '"';
}

auto wireOperation(const Domain& domain, const operation::PackedOperation& input,
    std::optional<std::span<const std::uint8_t>> signature) -> std::expected<std::string, Error>
{
    if (!validVersion(domain.version)) {
        return std::unexpected{Error::UnsupportedVersion};
    }
    if (domain.chainId == core::UInt256{} || domain.entryPoint == zeroAddress ||
        input.sender == zeroAddress) {
        return std::unexpected{Error::InvalidIdentity};
    }
    if (input.initCode.size() > maxData || input.callData.size() > maxData ||
        input.paymasterAndData.size() > maxData ||
        (signature && signature->size() > maxSignature)) {
        return std::unexpected{Error::SizeLimit};
    }
    if (!operation::packGasPair(input.verificationGasLimit, input.callGasLimit) ||
        !operation::packGasPair(input.maxPriorityFeePerGas, input.maxFeePerGas) ||
        !input.maxFeePerGas.checkedSubtract(input.maxPriorityFeePerGas)) {
        return std::unexpected{Error::InvalidOperation};
    }
    std::string body{"{"};
    appendField(body, "sender", input.sender.toHex());
    appendField(body, "nonce", input.nonce.toQuantity());
    if (!input.initCode.empty()) {
        if (input.initCode.size() < addressSize) {
            return std::unexpected{Error::InvalidOperation};
        }
        const auto factory = prefixAddress(input.initCode);
        if (factory == zeroAddress ||
            (factory.bytes() == delegationMarker && domain.version == Version::V07)) {
            return std::unexpected{Error::InvalidOperation};
        }
        appendField(body, "factory", factory.bytes() == delegationMarker
            ? "0x7702" : factory.toHex());
        appendField(body, "factoryData", hexBytes(input.initCode.subspan(addressSize)));
    }
    appendField(body, "callData", hexBytes(input.callData));
    appendField(body, "callGasLimit", input.callGasLimit.toQuantity());
    appendField(body, "verificationGasLimit", input.verificationGasLimit.toQuantity());
    appendField(body, "preVerificationGas", input.preVerificationGas.toQuantity());
    appendField(body, "maxFeePerGas", input.maxFeePerGas.toQuantity());
    appendField(body, "maxPriorityFeePerGas", input.maxPriorityFeePerGas.toQuantity());
    if (!input.paymasterAndData.empty()) {
        if (input.paymasterAndData.size() < paymasterPrefix) {
            return std::unexpected{Error::InvalidOperation};
        }
        const auto paymaster = prefixAddress(input.paymasterAndData);
        if (paymaster == zeroAddress) {
            return std::unexpected{Error::InvalidIdentity};
        }
        appendField(body, "paymaster", paymaster.toHex());
        appendField(body, "paymasterVerificationGasLimit",
            gasQuantity(input.paymasterAndData.subspan<addressSize, gasSize>()).toQuantity());
        appendField(body, "paymasterPostOpGasLimit",
            gasQuantity(input.paymasterAndData.subspan<addressSize + gasSize, gasSize>()).toQuantity());
        appendField(body, "paymasterData", hexBytes(input.paymasterAndData.subspan(paymasterPrefix)));
    }
    if (signature) {
        appendField(body, "signature", hexBytes(*signature));
    }
    body += '}';
    return body;
}

auto abiSizeWord(std::size_t size) noexcept -> std::array<std::uint8_t, 32>
{
    std::array<std::uint8_t, 32> word{};
    auto value = static_cast<std::uint64_t>(size);
    for (std::size_t index{}; index < sizeof(value); ++index) {
        word[31 - index] = static_cast<std::uint8_t>(value);
        value >>= 8U;
    }
    return word;
}

auto encodePackedOperationTuple(const operation::PackedOperation& input,
    std::span<const std::uint8_t> signature) -> std::expected<std::vector<std::uint8_t>, Error>
{
    const auto accountGas = operation::packGasPair(input.verificationGasLimit, input.callGasLimit);
    const auto fees = operation::packGasPair(input.maxPriorityFeePerGas, input.maxFeePerGas);
    if (!accountGas || !fees) {
        return std::unexpected{Error::InvalidOperation};
    }
    constexpr std::size_t wordSize = 32;
    constexpr std::size_t headSize = 9 * wordSize;
    std::vector<std::uint8_t> tuple(headSize);
    std::array<std::uint8_t, wordSize> sender{};
    std::ranges::copy(input.sender.bytes(), sender.begin() + 12);
    std::ranges::copy(sender, tuple.begin());
    std::ranges::copy(input.nonce.bytes(), tuple.begin() + wordSize);
    std::ranges::copy(*accountGas, tuple.begin() + 4 * wordSize);
    std::ranges::copy(input.preVerificationGas.bytes(), tuple.begin() + 5 * wordSize);
    std::ranges::copy(*fees, tuple.begin() + 6 * wordSize);

    const auto appendDynamic = [&tuple](std::size_t slot, std::span<const std::uint8_t> bytes) {
        const auto offset = abiSizeWord(tuple.size());
        std::ranges::copy(offset, tuple.begin() + static_cast<std::ptrdiff_t>(slot * wordSize));
        const auto length = abiSizeWord(bytes.size());
        tuple.insert(tuple.end(), length.begin(), length.end());
        tuple.insert(tuple.end(), bytes.begin(), bytes.end());
        const auto padding = (wordSize - (bytes.size() % wordSize)) % wordSize;
        tuple.insert(tuple.end(), padding, 0);
    };
    appendDynamic(2, input.initCode);
    appendDynamic(3, input.callData);
    appendDynamic(7, input.paymasterAndData);
    appendDynamic(8, signature);
    if (tuple.size() > rpc::codec::maximumMessageSize) {
        return std::unexpected{Error::SizeLimit};
    }
    return tuple;
}

auto encodeHandleOpsCalldata(std::span<const std::uint8_t> operationTuple,
    const core::Address& beneficiary, const std::array<std::uint8_t, 4>& selector,
    std::span<const std::uint8_t> sentinelTuple) -> std::expected<std::vector<std::uint8_t>, Error>
{
    constexpr std::size_t wordSize = 32;
    if (operationTuple.empty() || sentinelTuple.empty() ||
        operationTuple.size() % wordSize != 0 || sentinelTuple.size() % wordSize != 0) {
        return std::unexpected{Error::InvalidOperation};
    }
    const auto appendWord = [](std::vector<std::uint8_t>& output,
        const std::array<std::uint8_t, wordSize>& word) {
        output.insert(output.end(), word.begin(), word.end());
    };
    std::vector<std::uint8_t> array;
    appendWord(array, abiSizeWord(2));
    appendWord(array, abiSizeWord(2 * wordSize));
    appendWord(array, abiSizeWord(2 * wordSize + operationTuple.size()));
    array.insert(array.end(), operationTuple.begin(), operationTuple.end());
    array.insert(array.end(), sentinelTuple.begin(), sentinelTuple.end());

    std::vector<std::uint8_t> arguments(2 * wordSize);
    const auto arrayOffset = abiSizeWord(2 * wordSize);
    std::ranges::copy(arrayOffset, arguments.begin());
    std::array<std::uint8_t, wordSize> beneficiaryWord{};
    std::ranges::copy(beneficiary.bytes(), beneficiaryWord.begin() + 12);
    std::ranges::copy(beneficiaryWord, arguments.begin() + wordSize);
    arguments.insert(arguments.end(), array.begin(), array.end());

    std::vector<std::uint8_t> calldata;
    calldata.reserve(selector.size() + arguments.size());
    calldata.insert(calldata.end(), selector.begin(), selector.end());
    calldata.insert(calldata.end(), arguments.begin(), arguments.end());
    if (calldata.size() > rpc::codec::maximumMessageSize) {
        return std::unexpected{Error::SizeLimit};
    }
    return calldata;
}

auto encodeSimulateHandleOpCalldata(std::span<const std::uint8_t> operationTuple,
    const core::Address& target, std::span<const std::uint8_t> targetCallData,
    const std::array<std::uint8_t, 4>& selector)
    -> std::expected<std::vector<std::uint8_t>, Error>
{
    constexpr std::size_t wordSize = 32;
    if (operationTuple.empty() || operationTuple.size() % wordSize != 0 ||
        targetCallData.size() > rpc::codec::maximumMessageSize) {
        return std::unexpected{Error::InvalidOperation};
    }
    std::vector<std::uint8_t> arguments(3 * wordSize);
    const auto operationOffset = abiSizeWord(3 * wordSize);
    const auto targetDataOffset = abiSizeWord(3 * wordSize + operationTuple.size());
    std::ranges::copy(operationOffset, arguments.begin());
    std::array<std::uint8_t, wordSize> targetWord{};
    std::ranges::copy(target.bytes(), targetWord.begin() + 12);
    std::ranges::copy(targetWord, arguments.begin() + wordSize);
    std::ranges::copy(targetDataOffset, arguments.begin() + 2 * wordSize);
    arguments.insert(arguments.end(), operationTuple.begin(), operationTuple.end());
    const auto targetLength = abiSizeWord(targetCallData.size());
    arguments.insert(arguments.end(), targetLength.begin(), targetLength.end());
    arguments.insert(arguments.end(), targetCallData.begin(), targetCallData.end());
    const auto padding = (wordSize - (targetCallData.size() % wordSize)) % wordSize;
    arguments.insert(arguments.end(), padding, 0);

    std::vector<std::uint8_t> calldata;
    calldata.reserve(selector.size() + arguments.size());
    calldata.insert(calldata.end(), selector.begin(), selector.end());
    calldata.insert(calldata.end(), arguments.begin(), arguments.end());
    if (calldata.size() > rpc::codec::maximumMessageSize) {
        return std::unexpected{Error::SizeLimit};
    }
    return calldata;
}

constexpr std::size_t maxAggregatorOperations = 32;
constexpr std::size_t maxAggregatorGroups = 32;
constexpr std::size_t maxRuntimeCodeSize = 24 * 1024;
constexpr std::size_t abiWordSize = 32;
constexpr std::size_t packedOperationHeadSize = 9 * abiWordSize;

struct PackedOperationLayout final {
    std::size_t paymasterOffset;
    std::size_t paymasterLength;
    std::size_t signatureOffset;
    std::size_t signatureLength;
};

auto aggregatorFailureSentinel() -> core::Address
{
    core::Address::Bytes bytes{};
    bytes.back() = 1;
    return core::Address{bytes};
}

auto sameDomain(const Domain& left, const Domain& right) -> bool
{
    return left.chainId == right.chainId && left.entryPoint == right.entryPoint &&
           left.version == right.version;
}

auto validBlock(const Domain& domain, const BlockObservation& block) -> bool
{
    return block.chainId == domain.chainId && block.hash != zeroHash;
}

auto validAggregatorObservation(const AggregatorObservation& observation) -> bool
{
    return validVersion(observation.domain.version) &&
           observation.domain.chainId != core::UInt256{} &&
           observation.domain.entryPoint != zeroAddress &&
           validBlock(observation.domain, observation.block) &&
           observation.aggregator != zeroAddress &&
           observation.aggregator != aggregatorFailureSentinel() &&
           observation.runtimeCodeHash != zeroHash;
}

auto sameAggregator(const AggregatorObservation& left, const AggregatorObservation& right) -> bool
{
    return sameDomain(left.domain, right.domain) && left.block == right.block &&
           left.aggregator == right.aggregator && left.runtimeCodeHash == right.runtimeCodeHash;
}

auto parseHexBytes(std::string_view text, std::size_t maximum)
    -> std::expected<std::vector<std::uint8_t>, Error>
{
    if (text.size() < 2 || !text.starts_with("0x") || (text.size() - 2) % 2 != 0) {
        return std::unexpected{Error::InvalidResult};
    }
    const auto size = (text.size() - 2) / 2;
    if (size > maximum) {
        return std::unexpected{Error::SizeLimit};
    }
    std::vector<std::uint8_t> result;
    result.reserve(size);
    for (std::size_t index = 2; index < text.size(); index += 2) {
        const auto high = hexNibble(text[index]);
        const auto low = hexNibble(text[index + 1]);
        if (!high || !low) {
            return std::unexpected{Error::InvalidResult};
        }
        result.push_back(static_cast<std::uint8_t>((*high << 4U) | *low));
    }
    return result;
}

auto abiSizeAt(std::span<const std::uint8_t> bytes, std::size_t offset)
    -> std::expected<std::size_t, Error>
{
    if (offset > bytes.size() || bytes.size() - offset < abiWordSize) {
        return std::unexpected{Error::InvalidResult};
    }
    const auto word = bytes.subspan(offset, abiWordSize);
    if (!std::ranges::all_of(word.first<24>(), [](std::uint8_t byte) {
            return byte == 0;
        })) {
        return std::unexpected{Error::InvalidResult};
    }
    std::uint64_t value{};
    for (const auto byte : word.last<8>()) {
        value = (value << 8U) | byte;
    }
    if (!std::in_range<std::size_t>(value)) {
        return std::unexpected{Error::SizeLimit};
    }
    return static_cast<std::size_t>(value);
}

auto paddedAbiSize(std::size_t size) -> std::expected<std::size_t, Error>
{
    if (size > rpc::codec::maximumMessageSize - (abiWordSize - 1)) {
        return std::unexpected{Error::SizeLimit};
    }
    return ((size + abiWordSize - 1) / abiWordSize) * abiWordSize;
}

auto packedOperationLayout(std::span<const std::uint8_t> tuple)
    -> std::expected<PackedOperationLayout, Error>
{
    if (tuple.size() < packedOperationHeadSize || tuple.size() > rpc::codec::maximumMessageSize ||
        tuple.size() % abiWordSize != 0) {
        return std::unexpected{Error::InvalidOperation};
    }
    constexpr std::array<std::size_t, 4> slots{2, 3, 7, 8};
    std::size_t expectedOffset = packedOperationHeadSize;
    std::array<std::size_t, 4> lengths{};
    std::array<std::size_t, 4> offsets{};
    for (std::size_t index{}; index < slots.size(); ++index) {
        const auto offset = abiSizeAt(tuple, slots[index] * abiWordSize);
        if (!offset || *offset != expectedOffset || *offset % abiWordSize != 0) {
            return std::unexpected{Error::InvalidOperation};
        }
        const auto length = abiSizeAt(tuple, *offset);
        if (!length) {
            return std::unexpected{length.error()};
        }
        const auto maximum = slots[index] == 8 ? maxSignature : maxData;
        if (*length > maximum) {
            return std::unexpected{Error::SizeLimit};
        }
        const auto padded = paddedAbiSize(*length);
        if (!padded || *offset > tuple.size() || tuple.size() - *offset < abiWordSize ||
            *padded > tuple.size() - *offset - abiWordSize) {
            return std::unexpected{padded ? Error::InvalidOperation : padded.error()};
        }
        const auto paddingOffset = *offset + abiWordSize + *length;
        if (!std::ranges::all_of(
                tuple.subspan(paddingOffset, *padded - *length), [](std::uint8_t byte) {
                    return byte == 0;
                })) {
            return std::unexpected{Error::InvalidOperation};
        }
        offsets[index] = *offset;
        lengths[index] = *length;
        expectedOffset = *offset + abiWordSize + *padded;
    }
    if (expectedOffset != tuple.size()) {
        return std::unexpected{Error::InvalidOperation};
    }
    return PackedOperationLayout{offsets[2], lengths[2], offsets[3], lengths[3]};
}

auto validatePackedOperationIdentity(
    std::span<const std::uint8_t> tuple,
    const ReceiptIdentity& identity) -> std::expected<PackedOperationLayout, Error>
{
    if (identity.chainId == core::UInt256{} || identity.userOpHash == zeroHash ||
        identity.entryPoint == zeroAddress || identity.sender == zeroAddress ||
        (identity.paymaster && *identity.paymaster == zeroAddress)) {
        return std::unexpected{Error::InvalidIdentity};
    }
    const auto layout = packedOperationLayout(tuple);
    if (!layout) {
        return std::unexpected{layout.error()};
    }
    const auto senderWord = tuple.first<abiWordSize>();
    if (!std::ranges::all_of(
            senderWord.first<12>(),
            [](std::uint8_t byte) {
                return byte == 0;
            }) ||
        !std::ranges::equal(senderWord.last<20>(), identity.sender.bytes()) ||
        !std::ranges::equal(tuple.subspan(abiWordSize, abiWordSize), identity.nonce.bytes())) {
        return std::unexpected{Error::IdentityMismatch};
    }
    const auto paymasterData =
        tuple.subspan(layout->paymasterOffset + abiWordSize, layout->paymasterLength);
    if (identity.paymaster) {
        if (paymasterData.size() < paymasterPrefix ||
            !std::ranges::equal(paymasterData.first<addressSize>(), identity.paymaster->bytes())) {
            return std::unexpected{Error::IdentityMismatch};
        }
    } else if (!paymasterData.empty()) {
        return std::unexpected{Error::IdentityMismatch};
    }
    return *layout;
}

auto replacePackedOperationSignature(
    std::span<const std::uint8_t> tuple,
    std::span<const std::uint8_t> signature) -> std::expected<std::vector<std::uint8_t>, Error>
{
    if (signature.size() > maxSignature) {
        return std::unexpected{Error::SizeLimit};
    }
    const auto layout = packedOperationLayout(tuple);
    if (!layout) {
        return std::unexpected{layout.error()};
    }
    const auto padded = paddedAbiSize(signature.size());
    if (!padded || layout->signatureOffset > rpc::codec::maximumMessageSize ||
        abiWordSize + *padded > rpc::codec::maximumMessageSize - layout->signatureOffset) {
        return std::unexpected{padded ? Error::SizeLimit : padded.error()};
    }
    std::vector<std::uint8_t> result;
    result.reserve(layout->signatureOffset + abiWordSize + *padded);
    result.insert(
        result.end(),
        tuple.begin(),
        tuple.begin() + static_cast<std::ptrdiff_t>(layout->signatureOffset));
    const auto length = abiSizeWord(signature.size());
    result.insert(result.end(), length.begin(), length.end());
    result.insert(result.end(), signature.begin(), signature.end());
    result.insert(result.end(), *padded - signature.size(), 0);
    return result;
}

auto encodeDynamicTupleArray(
    std::span<const std::vector<std::uint8_t>> tuples,
    std::size_t maximumCount) -> std::expected<std::vector<std::uint8_t>, Error>
{
    if (tuples.empty() || tuples.size() > maximumCount) {
        return std::unexpected{tuples.empty() ? Error::InvalidOperation : Error::SizeLimit};
    }
    const auto headSize = tuples.size() * abiWordSize;
    std::size_t totalSize = abiWordSize + headSize;
    for (const auto& tuple : tuples) {
        if (tuple.empty() || tuple.size() % abiWordSize != 0) {
            return std::unexpected{Error::InvalidOperation};
        }
        if (tuple.size() > rpc::codec::maximumMessageSize - totalSize) {
            return std::unexpected{Error::SizeLimit};
        }
        totalSize += tuple.size();
    }
    std::vector<std::uint8_t> result;
    result.reserve(totalSize);
    const auto count = abiSizeWord(tuples.size());
    result.insert(result.end(), count.begin(), count.end());
    std::size_t offset = headSize;
    for (const auto& tuple : tuples) {
        const auto encodedOffset = abiSizeWord(offset);
        result.insert(result.end(), encodedOffset.begin(), encodedOffset.end());
        offset += tuple.size();
    }
    for (const auto& tuple : tuples) {
        result.insert(result.end(), tuple.begin(), tuple.end());
    }
    return result;
}

auto validateAggregatorOperations(
    std::span<const AggregatorUserOpSignature> operations,
    const AggregatorObservation& aggregator) -> std::expected<void, Error>;

auto encodePackedOperationArray(
    std::span<const AggregatorUserOpSignature> operations,
    const AggregatorObservation& aggregator) -> std::expected<std::vector<std::uint8_t>, Error>
{
    const auto valid = validateAggregatorOperations(operations, aggregator);
    if (!valid) {
        return std::unexpected{valid.error()};
    }
    std::vector<std::vector<std::uint8_t>> tuples;
    tuples.reserve(operations.size());
    for (const auto& operation : operations) {
        const auto tuple =
            replacePackedOperationSignature(operation.encodedOperation, operation.signature);
        if (!tuple) {
            return std::unexpected{tuple.error()};
        }
        tuples.push_back(*tuple);
    }
    return encodeDynamicTupleArray(tuples, maxAggregatorOperations);
}

auto encodeDynamicBytes(std::vector<std::uint8_t>& output, std::span<const std::uint8_t> bytes)
    -> std::expected<void, Error>
{
    const auto padded = paddedAbiSize(bytes.size());
    if (!padded || output.size() > rpc::codec::maximumMessageSize ||
        abiWordSize + *padded > rpc::codec::maximumMessageSize - output.size()) {
        return std::unexpected{padded ? Error::SizeLimit : padded.error()};
    }
    const auto length = abiSizeWord(bytes.size());
    output.insert(output.end(), length.begin(), length.end());
    output.insert(output.end(), bytes.begin(), bytes.end());
    output.insert(output.end(), *padded - bytes.size(), 0);
    return {};
}

auto encodeOperationGroupTuple(
    std::span<const std::uint8_t> operations,
    const core::Address& aggregator,
    std::span<const std::uint8_t> signature) -> std::expected<std::vector<std::uint8_t>, Error>
{
    constexpr std::size_t headSize = 3 * abiWordSize;
    if (signature.size() > maxSignature ||
        operations.size() > rpc::codec::maximumMessageSize - headSize) {
        return std::unexpected{Error::SizeLimit};
    }
    std::vector<std::uint8_t> tuple(headSize);
    const auto operationsOffset = abiSizeWord(headSize);
    std::ranges::copy(operationsOffset, tuple.begin());
    std::array<std::uint8_t, abiWordSize> aggregatorWord{};
    std::ranges::copy(aggregator.bytes(), aggregatorWord.begin() + 12);
    std::ranges::copy(aggregatorWord, tuple.begin() + static_cast<std::ptrdiff_t>(abiWordSize));
    const auto signatureOffset = abiSizeWord(headSize + operations.size());
    std::ranges::copy(
        signatureOffset, tuple.begin() + static_cast<std::ptrdiff_t>(2 * abiWordSize));
    tuple.insert(tuple.end(), operations.begin(), operations.end());
    const auto appended = encodeDynamicBytes(tuple, signature);
    if (!appended) {
        return std::unexpected{appended.error()};
    }
    return tuple;
}

auto encodeAggregatorGroupTuple(const AggregatorGroupSignature& group)
    -> std::expected<std::vector<std::uint8_t>, Error>
{
    if (!validAggregatorObservation(group.aggregator)) {
        return std::unexpected{Error::InvalidIdentity};
    }
    if (group.signature.size() > maxSignature) {
        return std::unexpected{Error::SizeLimit};
    }
    const auto operations = encodePackedOperationArray(group.operations, group.aggregator);
    if (!operations) {
        return std::unexpected{operations.error()};
    }
    return encodeOperationGroupTuple(*operations, group.aggregator.aggregator, group.signature);
}

auto encodeHandleAggregatedOpsArguments(
    std::span<const AggregatorValidationEvidence> groups,
    const core::Address& beneficiary,
    std::span<const ExecutionSimulationPlan> ordinaryOperations = {})
    -> std::expected<std::vector<std::uint8_t>, Error>
{
    if (groups.empty() || groups.size() > maxAggregatorGroups || beneficiary == zeroAddress) {
        return std::unexpected{Error::InvalidIdentity};
    }
    if (ordinaryOperations.size() > maxAggregatorOperations ||
        (!ordinaryOperations.empty() && groups.size() == maxAggregatorGroups)) {
        return std::unexpected{Error::SizeLimit};
    }
    const auto groupCount = groups.size() + (ordinaryOperations.empty() ? 0U : 1U);
    std::vector<std::vector<std::uint8_t>> tuples;
    tuples.reserve(groupCount);
    std::vector<core::Address> aggregators;
    std::vector<core::Hash256> hashes;
    std::optional<Domain> domain;
    std::optional<BlockObservation> block;
    std::vector<const AggregatorValidationEvidence*> ordered;
    ordered.reserve(groups.size());
    for (const auto& evidence : groups) {
        ordered.push_back(&evidence);
    }
    std::ranges::sort(ordered, [](const auto* left, const auto* right) {
        return std::ranges::lexicographical_compare(
            left->group().aggregator.aggregator.bytes(),
            right->group().aggregator.aggregator.bytes());
    });
    for (const auto* evidence : ordered) {
        const auto& group = evidence->group();
        if (!validAggregatorObservation(group.aggregator) ||
            group.signature.size() > maxSignature ||
            (domain && !sameDomain(*domain, group.aggregator.domain)) ||
            (block && *block != group.aggregator.block) ||
            std::ranges::find(aggregators, group.aggregator.aggregator) != aggregators.end()) {
            return std::unexpected{Error::IdentityMismatch};
        }
        domain = group.aggregator.domain;
        block = group.aggregator.block;
        aggregators.push_back(group.aggregator.aggregator);
        for (const auto& operation : group.operations) {
            if (!sameAggregator(operation.aggregator, group.aggregator) ||
                !validatePackedOperationIdentity(operation.encodedOperation, operation.identity) ||
                std::ranges::find(hashes, operation.identity.userOpHash) != hashes.end()) {
                return std::unexpected{Error::IdentityMismatch};
            }
            hashes.push_back(operation.identity.userOpHash);
        }
        const auto tuple = encodeAggregatorGroupTuple(group);
        if (!tuple) {
            return std::unexpected{tuple.error()};
        }
        tuples.push_back(*tuple);
    }
    if (!ordinaryOperations.empty()) {
        std::vector<std::vector<std::uint8_t>> ordinaryTuples;
        ordinaryTuples.reserve(ordinaryOperations.size());
        std::size_t ordinarySize = abiWordSize * (1 + ordinaryOperations.size());
        for (const auto& operation : ordinaryOperations) {
            if (!operation.intact() || !sameDomain(*domain, operation.domain) ||
                *block != operation.block ||
                !validatePackedOperationIdentity(operation.encodedOperation, operation.identity) ||
                std::ranges::find(hashes, operation.identity.userOpHash) != hashes.end()) {
                return std::unexpected{Error::IdentityMismatch};
            }
            if (operation.encodedOperation.size() >
                rpc::codec::maximumMessageSize - ordinarySize) {
                return std::unexpected{Error::SizeLimit};
            }
            ordinarySize += operation.encodedOperation.size();
            hashes.push_back(operation.identity.userOpHash);
            ordinaryTuples.push_back(operation.encodedOperation);
        }
        const auto operations = encodeDynamicTupleArray(ordinaryTuples, maxAggregatorOperations);
        if (!operations) {
            return std::unexpected{operations.error()};
        }
        const auto tuple = encodeOperationGroupTuple(*operations, zeroAddress, {});
        if (!tuple) {
            return std::unexpected{tuple.error()};
        }
        tuples.push_back(*tuple);
    }
    const auto array = encodeDynamicTupleArray(tuples, maxAggregatorGroups);
    if (!array) {
        return std::unexpected{array.error()};
    }
    constexpr std::size_t headSize = 2 * abiWordSize;
    std::vector<std::uint8_t> arguments(headSize);
    const auto arrayOffset = abiSizeWord(headSize);
    std::ranges::copy(arrayOffset, arguments.begin());
    std::array<std::uint8_t, abiWordSize> beneficiaryWord{};
    std::ranges::copy(beneficiary.bytes(), beneficiaryWord.begin() + 12);
    std::ranges::copy(
        beneficiaryWord, arguments.begin() + static_cast<std::ptrdiff_t>(abiWordSize));
    arguments.insert(arguments.end(), array->begin(), array->end());
    if (arguments.size() > rpc::codec::maximumMessageSize) {
        return std::unexpected{Error::SizeLimit};
    }
    return arguments;
}

auto ethCallParams(
    const core::Address& caller,
    const core::Address& target,
    std::span<const std::uint8_t> calldata,
    const BlockObservation& block) -> std::expected<std::string, Error>
{
    if (caller == zeroAddress || target == zeroAddress || block.hash == zeroHash) {
        return std::unexpected{Error::InvalidIdentity};
    }
    auto params = "[{\"from\":\"" + caller.toHex() + "\",\"to\":\"" + target.toHex() +
                  "\",\"data\":\"" + hexBytes(calldata) + "\"},{\"blockHash\":\"" +
                  block.hash.toHex() + "\",\"requireCanonical\":true}]";
    if (params.size() > rpc::codec::maximumMessageSize) {
        return std::unexpected{Error::SizeLimit};
    }
    return params;
}

auto functionSelector(std::string_view signature, const crypto::KeccakProvider& keccak)
    -> std::expected<std::array<std::uint8_t, 4>, crypto::Error>
{
    const auto input = std::as_bytes(std::span<const char>{signature.data(), signature.size()});
    const auto digest = keccak.digest(input);
    if (!digest) {
        return std::unexpected{digest.error()};
    }
    std::array<std::uint8_t, 4> selector{};
    const auto digestBytes = digest->bytes();
    std::copy_n(digestBytes.begin(), selector.size(), selector.begin());
    return selector;
}

auto withSelector(
    const std::array<std::uint8_t, 4>& selector,
    std::span<const std::uint8_t> arguments) -> std::expected<std::vector<std::uint8_t>, Error>
{
    if (arguments.size() > rpc::codec::maximumMessageSize - selector.size()) {
        return std::unexpected{Error::SizeLimit};
    }
    std::vector<std::uint8_t> calldata;
    calldata.reserve(selector.size() + arguments.size());
    calldata.insert(calldata.end(), selector.begin(), selector.end());
    calldata.insert(calldata.end(), arguments.begin(), arguments.end());
    return calldata;
}

auto decodeDynamicBytesResult(const rpc::codec::Reply& reply, std::size_t maximum)
    -> std::expected<std::vector<std::uint8_t>, Failure>
{
    const auto* success = std::get_if<rpc::codec::Success>(&reply);
    if (!success) {
        return std::unexpected{Failure{Error::SimulationUnsuccessful}};
    }
    const auto result = json::parse(success->json);
    if (!result) {
        return std::unexpected{Failure{result.error()}};
    }
    if (result->kind != json::Kind::String) {
        return std::unexpected{Failure{Error::InvalidResult}};
    }
    const auto bytes = parseHexBytes(result->text, maximum + 2 * abiWordSize);
    if (!bytes) {
        return std::unexpected{Failure{bytes.error()}};
    }
    if (bytes->size() < 2 * abiWordSize ||
        !std::ranges::equal(std::span{*bytes}.first<abiWordSize>(), abiSizeWord(abiWordSize))) {
        return std::unexpected{Failure{Error::InvalidResult}};
    }
    const auto length = abiSizeAt(*bytes, abiWordSize);
    if (!length) {
        return std::unexpected{Failure{length.error()}};
    }
    if (*length > maximum) {
        return std::unexpected{Failure{Error::SizeLimit}};
    }
    const auto padded = paddedAbiSize(*length);
    if (!padded || bytes->size() != 2 * abiWordSize + *padded) {
        return std::unexpected{Failure{padded ? Error::InvalidResult : padded.error()}};
    }
    const auto dataOffset = 2 * abiWordSize;
    if (!std::ranges::all_of(
            std::span{*bytes}.subspan(dataOffset + *length, *padded - *length),
            [](std::uint8_t byte) {
                return byte == 0;
            })) {
        return std::unexpected{Failure{Error::InvalidResult}};
    }
    std::vector<std::uint8_t> decoded;
    decoded.reserve(*length);
    decoded.insert(
        decoded.end(),
        bytes->begin() + static_cast<std::ptrdiff_t>(dataOffset),
        bytes->begin() + static_cast<std::ptrdiff_t>(dataOffset + *length));
    return decoded;
}

auto validateAggregatorOperations(
    std::span<const AggregatorUserOpSignature> operations,
    const AggregatorObservation& aggregator) -> std::expected<void, Error>
{
    if (!validAggregatorObservation(aggregator)) {
        return std::unexpected{Error::InvalidIdentity};
    }
    if (operations.empty()) {
        return std::unexpected{Error::InvalidOperation};
    }
    if (operations.size() > maxAggregatorOperations) {
        return std::unexpected{Error::SizeLimit};
    }
    std::vector<core::Hash256> hashes;
    hashes.reserve(operations.size());
    for (const auto& operation : operations) {
        if (!operation.replacementValidated()) {
            return std::unexpected{Error::InvalidSignature};
        }
        if (!sameAggregator(operation.aggregator, aggregator) ||
            operation.identity.chainId != aggregator.domain.chainId ||
            operation.identity.entryPoint != aggregator.domain.entryPoint ||
            operation.identity.userOpHash == zeroHash || operation.identity.sender == zeroAddress) {
            return std::unexpected{Error::IdentityMismatch};
        }
        const auto layout =
            validatePackedOperationIdentity(operation.encodedOperation, operation.identity);
        if (!layout) {
            return std::unexpected{layout.error()};
        }
        if (layout->signatureLength == 0) {
            return std::unexpected{Error::InvalidSignature};
        }
        if (operation.signature.size() > maxSignature) {
            return std::unexpected{Error::SizeLimit};
        }
        if (std::ranges::find(hashes, operation.identity.userOpHash) != hashes.end()) {
            return std::unexpected{Error::IdentityMismatch};
        }
        hashes.push_back(operation.identity.userOpHash);
    }
    return {};
}

auto optionalGas(const json::Node& root, std::string_view key)
    -> std::expected<std::optional<core::UInt256>, Error>
{
    if (!json::field(root, key)) {
        return std::nullopt;
    }
    const auto gas = quantityField(root, key);
    if (!gas || !operation::packGasPair(*gas, {})) {
        return std::unexpected{Error::InvalidQuantity};
    }
    return std::optional{*gas};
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

auto estimateRequest(const Domain& domain, const operation::PackedOperation& input,
    std::span<const std::uint8_t> stubSignature) -> std::expected<EstimateRequest, Error>
{
    const auto body = wireOperation(domain, input, stubSignature);
    if (!body) {
        return std::unexpected{body.error()};
    }
    return EstimateRequest{{"eth_estimateUserOperationGas",
        "[" + *body + ",\"" + domain.entryPoint.toHex() + "\"]"},
        !input.paymasterAndData.empty()};
}

auto decodeEstimate(const EstimateRequest& request, const rpc::codec::Success& result)
    -> std::expected<GasEstimate, Failure>
{
    if (request.request.method != "eth_estimateUserOperationGas") {
        return std::unexpected{Failure{Error::InvalidOperation}};
    }
    const auto root = json::parse(result.json);
    if (!root) {
        return std::unexpected{Failure{root.error()}};
    }
    if (root->kind != json::Kind::Object) {
        return std::unexpected{Failure{Error::InvalidResult}};
    }
    const auto pre = quantityField(*root, "preVerificationGas");
    const auto verification = quantityField(*root, "verificationGasLimit");
    const auto call = quantityField(*root, "callGasLimit");
    const auto sponsor = optionalGas(*root, "paymasterVerificationGasLimit");
    const auto post = optionalGas(*root, "paymasterPostOpGasLimit");
    if (!pre || !verification || !call || !sponsor || !post ||
        !operation::packGasPair(*verification, *call)) {
        return std::unexpected{Failure{Error::InvalidQuantity}};
    }
    if (sponsor->has_value() != request.sponsored ||
        (!request.sponsored && post->has_value())) {
        return std::unexpected{Failure{Error::InvalidSponsorData}};
    }
    return GasEstimate{*pre, *verification, *call, *sponsor, *post};
}

auto sponsorRequest(const Domain& domain, const operation::PackedOperation& input,
    SponsorStage stage, const core::Address& expectedPaymaster, std::string_view context)
    -> std::expected<SponsorRequest, Failure>
{
    if (stage != SponsorStage::Stub && stage != SponsorStage::Final) {
        return std::unexpected{Failure{Error::InvalidOperation}};
    }
    if (expectedPaymaster == zeroAddress) {
        return std::unexpected{Failure{Error::InvalidIdentity}};
    }
    const auto body = wireOperation(domain, input, std::nullopt);
    if (!body) {
        return std::unexpected{Failure{body.error()}};
    }
    if ((!input.paymasterAndData.empty() &&
            prefixAddress(input.paymasterAndData) != expectedPaymaster) ||
        (stage == SponsorStage::Final && input.paymasterAndData.empty())) {
        return std::unexpected{Failure{Error::SponsorMismatch}};
    }
    if (context.size() > maxContext) {
        return std::unexpected{Failure{Error::SizeLimit}};
    }
    const auto parsed = json::parse(context, 28, 4000);
    if (!parsed) {
        return std::unexpected{Failure{parsed.error()}};
    }
    if (parsed->kind != json::Kind::Object) {
        return std::unexpected{Failure{Error::InvalidResult}};
    }
    return SponsorRequest{stage == SponsorStage::Stub
        ? "pm_getPaymasterStubData" : "pm_getPaymasterData",
        "[" + *body + ",\"" + domain.entryPoint.toHex() + "\",\"" +
        domain.chainId.toQuantity() + "\"," + std::string{context} + "]",
        stage, expectedPaymaster};
}

auto decodeSponsor(const SponsorRequest& request, const rpc::codec::Success& result)
    -> std::expected<SponsorData, Failure>
{
    if (request.expectedPaymaster == zeroAddress ||
        (request.stage != SponsorStage::Stub && request.stage != SponsorStage::Final) ||
        request.method != (request.stage == SponsorStage::Stub
            ? "pm_getPaymasterStubData" : "pm_getPaymasterData")) {
        return std::unexpected{Failure{Error::InvalidOperation}};
    }
    const auto root = json::parse(result.json);
    if (!root) {
        return std::unexpected{Failure{root.error()}};
    }
    if (root->kind != json::Kind::Object || json::field(*root, "paymasterAndData")) {
        return std::unexpected{Failure{Error::InvalidSponsorData}};
    }
    const auto paymaster = addressField(*root, "paymaster");
    if (!paymaster) {
        return std::unexpected{Failure{paymaster.error()}};
    }
    if (*paymaster != request.expectedPaymaster) {
        return std::unexpected{Failure{Error::SponsorMismatch}};
    }
    const auto dataText = textField(*root, "paymasterData");
    if (!dataText) {
        return std::unexpected{Failure{dataText.error()}};
    }
    auto data = parseData(*dataText);
    if (!data) {
        return std::unexpected{Failure{data.error()}};
    }
    const auto verification = optionalGas(*root, "paymasterVerificationGasLimit");
    const auto post = optionalGas(*root, "paymasterPostOpGasLimit");
    if (!verification || !post) {
        return std::unexpected{Failure{Error::InvalidQuantity}};
    }
    if (request.stage == SponsorStage::Stub && !post->has_value()) {
        return std::unexpected{Failure{Error::InvalidSponsorData}};
    }
    const auto* final = json::field(*root, "isFinal");
    if (final && (final->kind != json::Kind::Bool ||
            (request.stage == SponsorStage::Final && final->text != "true"))) {
        return std::unexpected{Failure{Error::InvalidSponsorData}};
    }
    return SponsorData{*paymaster, std::move(*data), *verification, *post,
        request.stage == SponsorStage::Final || (final && final->text == "true")};
}

auto applySponsorResponse(const Domain& domain, const operation::PackedOperation& input,
    const SponsorRequest& request, const rpc::codec::Success& result,
    std::string_view expectedContext) -> std::expected<std::vector<std::uint8_t>, Failure>
{
    const auto expected = sponsorRequest(domain, input, request.stage,
        request.expectedPaymaster, expectedContext);
    if (!expected) {
        return std::unexpected{expected.error()};
    }
    if (request.method != expected->method || request.params != expected->params ||
        request.expectedPaymaster != expected->expectedPaymaster) {
        return std::unexpected{Failure{Error::SnapshotMismatch}};
    }
    const auto sponsor = decodeSponsor(request, result);
    if (!sponsor) {
        return std::unexpected{sponsor.error()};
    }

    auto verificationGas = sponsor->verificationGasLimit.value_or(core::UInt256{});
    auto postOpGas = sponsor->postOpGasLimit.value_or(core::UInt256{});
    if (!input.paymasterAndData.empty()) {
        if (input.paymasterAndData.size() < paymasterPrefix ||
            prefixAddress(input.paymasterAndData) != request.expectedPaymaster) {
            return std::unexpected{Failure{Error::SponsorMismatch}};
        }
        const auto existingVerification =
            gasQuantity(input.paymasterAndData.subspan<addressSize, gasSize>());
        const auto existingPostOp =
            gasQuantity(input.paymasterAndData.subspan<addressSize + gasSize, gasSize>());
        if (!sponsor->verificationGasLimit) {
            verificationGas = existingVerification;
        }
        if (!sponsor->postOpGasLimit) {
            postOpGas = existingPostOp;
        }
    }
    const auto packed = operation::packPaymaster(request.expectedPaymaster,
        verificationGas, postOpGas, sponsor->data);
    if (!packed) {
        return std::unexpected{Failure{Error::InvalidSponsorData}};
    }
    return *packed;
}

auto lookupRequest(const Domain& domain, const core::Hash256& hash,
    const operation::PackedOperation& input, std::span<const std::uint8_t> signature)
    -> std::expected<LookupPlan, Error>
{
    if (hash == zeroHash) {
        return std::unexpected{Error::InvalidIdentity};
    }
    if (signature.empty()) {
        return std::unexpected{Error::InvalidOperation};
    }
    auto body = wireOperation(domain, input, signature);
    if (!body) {
        return std::unexpected{body.error()};
    }
    auto encodedOperation = encodePackedOperationTuple(input, signature);
    if (!encodedOperation) {
        return std::unexpected{encodedOperation.error()};
    }
    std::optional<core::Address> paymaster;
    if (!input.paymasterAndData.empty()) {
        const auto candidate = prefixAddress(input.paymasterAndData);
        if (candidate != zeroAddress) {
            paymaster = candidate;
        }
    }
    const ReceiptIdentity identity{domain.chainId, hash, domain.entryPoint,
        input.sender, input.nonce, paymaster};
    return LookupPlan{{"eth_getUserOperationByHash", "[\"" + hash.toHex() + "\"]"},
        domain, hash, std::move(*body), identity, std::move(*encodedOperation)};
}

auto entryPointSimulationRequest(const LookupPlan& signedOperation,
    const BlockObservation& block, const core::Address& simulationCaller,
    const core::Address& beneficiary, const core::UInt256& gasLimit,
    const crypto::KeccakProvider& keccak)
    -> std::expected<SimulationPlan, PreparationFailure>
{
    if (!validVersion(signedOperation.domain.version) ||
        signedOperation.domain.chainId == core::UInt256{} ||
        signedOperation.domain.entryPoint == zeroAddress ||
        signedOperation.userOpHash == zeroHash ||
        signedOperation.request.method != "eth_getUserOperationByHash" ||
        signedOperation.request.params != "[\"" + signedOperation.userOpHash.toHex() + "\"]" ||
        signedOperation.encodedOperation.empty() ||
        block.chainId != signedOperation.domain.chainId || block.hash == zeroHash ||
        simulationCaller == zeroAddress || beneficiary == zeroAddress || gasLimit == core::UInt256{}) {
        return std::unexpected{PreparationFailure{Error::InvalidIdentity}};
    }

    constexpr std::string_view handleOpsSignature{
        "handleOps((address,uint256,bytes,bytes,bytes32,uint256,bytes32,bytes,bytes)[],address)"};
    constexpr std::string_view failedOpSignature{"FailedOp(uint256,string)"};
    const auto handleHash = keccak.digest(
        std::as_bytes(std::span{handleOpsSignature.data(), handleOpsSignature.size()}));
    const auto failedHash = keccak.digest(
        std::as_bytes(std::span{failedOpSignature.data(), failedOpSignature.size()}));
    if (!handleHash || !failedHash) {
        return std::unexpected{PreparationFailure{!handleHash
            ? crypto::Error{handleHash.error()} : crypto::Error{failedHash.error()}}};
    }
    std::array<std::uint8_t, 4> handleSelector{};
    std::array<std::uint8_t, 4> failedSelector{};
    const auto handleBytes = handleHash->bytes();
    const auto failedBytes = failedHash->bytes();
    std::ranges::copy(std::span<const std::uint8_t, 32>{handleBytes}.first<4>(),
        handleSelector.begin());
    std::ranges::copy(std::span<const std::uint8_t, 32>{failedBytes}.first<4>(),
        failedSelector.begin());

    const operation::PackedOperation sentinel{
        zeroAddress, {}, {}, {}, {}, {}, {}, {}, {}, {}};
    const auto sentinelTuple = encodePackedOperationTuple(sentinel, {});
    if (!sentinelTuple) {
        return std::unexpected{PreparationFailure{sentinelTuple.error()}};
    }
    const auto calldata = encodeHandleOpsCalldata(signedOperation.encodedOperation,
        beneficiary, handleSelector, *sentinelTuple);
    if (!calldata) {
        return std::unexpected{PreparationFailure{calldata.error()}};
    }
    const auto params = "[{\"from\":\"" + simulationCaller.toHex() +
        "\",\"to\":\"" + signedOperation.domain.entryPoint.toHex() +
        "\",\"gas\":\"" + gasLimit.toQuantity() +
        "\",\"data\":\"" + hexBytes(*calldata) +
        "\"},{\"blockHash\":\"" + block.hash.toHex() +
        "\",\"requireCanonical\":true}]";
    if (params.size() > rpc::codec::maximumMessageSize) {
        return std::unexpected{PreparationFailure{Error::SizeLimit}};
    }
    return SimulationPlan{{"eth_call", params}, signedOperation.domain,
        signedOperation.userOpHash, block, simulationCaller, beneficiary, gasLimit, failedSelector};
}

auto decodeEntryPointSimulation(const SimulationPlan& plan, const rpc::codec::Reply& reply)
    -> std::expected<SimulationOutcome, Failure>
{
    if (!validVersion(plan.domain.version) || plan.domain.chainId == core::UInt256{} ||
        plan.domain.entryPoint == zeroAddress || plan.userOpHash == zeroHash ||
        plan.block.chainId != plan.domain.chainId || plan.block.hash == zeroHash ||
        plan.request.method != "eth_call" || plan.simulationCaller == zeroAddress ||
        plan.beneficiary == zeroAddress || plan.gasLimit == core::UInt256{}) {
        return std::unexpected{Failure{Error::InvalidIdentity}};
    }
    const auto* remote = std::get_if<rpc::codec::RemoteError>(&reply);
    if (!remote || !remote->data) {
        return std::unexpected{Failure{Error::InvalidResult}};
    }
    const auto dataNode = json::parse(*remote->data);
    if (!dataNode) {
        return std::unexpected{Failure{dataNode.error()}};
    }
    std::string_view revertHex;
    if (dataNode->kind == json::Kind::String) {
        revertHex = dataNode->text;
    } else if (dataNode->kind == json::Kind::Object) {
        const auto* direct = json::field(*dataNode, "data");
        const auto* original = json::field(*dataNode, "originalError");
        if (direct && direct->kind == json::Kind::String) {
            revertHex = direct->text;
        } else if (original && original->kind == json::Kind::Object) {
            const auto* nested = json::field(*original, "data");
            if (!nested || nested->kind != json::Kind::String) {
                return std::unexpected{Failure{Error::InvalidResult}};
            }
            revertHex = nested->text;
        } else {
            return std::unexpected{Failure{Error::InvalidResult}};
        }
    } else {
        return std::unexpected{Failure{Error::InvalidResult}};
    }
    const auto revert = parseData(revertHex);
    if (!revert) {
        return std::unexpected{Failure{revert.error()}};
    }
    if (revert->size() < 4) {
        return std::unexpected{Failure{Error::InvalidResult}};
    }
    if (!std::ranges::equal(std::span{*revert}.first<4>(), plan.failedOpSelector)) {
        return SimulationOutcome::Reverted;
    }
    constexpr std::size_t selectorSize = 4;
    constexpr std::size_t wordSize = 32;
    constexpr std::size_t reasonOffsetWord = selectorSize + wordSize;
    constexpr std::size_t reasonLengthWord = reasonOffsetWord + wordSize;
    constexpr std::size_t reasonBytesOffset = reasonLengthWord + wordSize;
    if (revert->size() < reasonBytesOffset ||
        !std::ranges::equal(std::span{*revert}.subspan(reasonOffsetWord, wordSize),
            abiSizeWord(wordSize * 2))) {
        return std::unexpected{Failure{Error::InvalidResult}};
    }
    if (!std::ranges::all_of(std::span{*revert}.subspan(reasonLengthWord, wordSize).first<24>(),
            [](std::uint8_t byte) { return byte == 0; })) {
        return std::unexpected{Failure{Error::InvalidResult}};
    }
    std::uint64_t reasonLength{};
    for (const auto byte : std::span{*revert}.subspan(reasonLengthWord + 24, 8)) {
        reasonLength = (reasonLength << 8U) | byte;
    }
    if (reasonLength == 0 || reasonLength > 256) {
        return std::unexpected{Failure{Error::InvalidResult}};
    }
    const auto paddedLength = ((reasonLength + wordSize - 1) / wordSize) * wordSize;
    if (revert->size() != reasonBytesOffset + paddedLength ||
        !std::ranges::all_of(std::span{*revert}.subspan(reasonBytesOffset + reasonLength),
            [](std::uint8_t byte) { return byte == 0; })) {
        return std::unexpected{Failure{Error::InvalidResult}};
    }
    if (!std::ranges::all_of(std::span{*revert}.subspan(selectorSize, 31),
            [](std::uint8_t byte) { return byte == 0; })) {
        return std::unexpected{Failure{Error::InvalidResult}};
    }
    const auto operationIndex = (*revert)[selectorSize + 31];
    const std::string_view reason{
        reinterpret_cast<const char*>(revert->data() + reasonBytesOffset),
        static_cast<std::size_t>(reasonLength)};
    return operationIndex == 1 && reason == "AA20 account not deployed"
        ? SimulationOutcome::Succeeded : SimulationOutcome::Reverted;
}

auto decodeValidationData(const core::UInt256& value) noexcept -> ValidationData
{
    const auto bytes = value.bytes();
    core::Address::Bytes aggregatorBytes{};
    std::ranges::copy(std::span<const std::uint8_t, 32>{bytes}.subspan(12, 20),
        aggregatorBytes.begin());
    const core::Address aggregator{aggregatorBytes};
    std::uint64_t validAfter{};
    std::uint64_t validUntil{};
    for (const auto byte : std::span<const std::uint8_t, 32>{bytes}.first<6>()) {
        validAfter = (validAfter << 8U) | byte;
    }
    for (const auto byte : std::span<const std::uint8_t, 32>{bytes}.subspan(6, 6)) {
        validUntil = (validUntil << 8U) | byte;
    }
    if (validUntil == 0) {
        validUntil = (std::uint64_t{1} << 48U) - 1U;
    }
    core::Address::Bytes failedBytes{};
    failedBytes.back() = 1;
    const bool signatureFailed = aggregator == core::Address{failedBytes};
    return ValidationData{aggregator, validAfter, validUntil, signatureFailed,
        aggregator != zeroAddress && !signatureFailed};
}

auto validationDataWithinRange(Version version,
    const core::UInt256& value, std::uint64_t blockTimestamp,
    const core::UInt256& blockNumber) noexcept -> bool
{
    if (!validVersion(version)) {
        return false;
    }
    if (value == core::UInt256{}) {
        return true;
    }
    const auto validation = decodeValidationData(value);
    constexpr std::uint64_t blockRangeFlag{std::uint64_t{1} << 47U};
    constexpr std::uint64_t blockRangeMask{blockRangeFlag - 1U};
    if (version == Version::V09 &&
        (validation.validAfter & blockRangeFlag) != 0 &&
        (validation.validUntil & blockRangeFlag) != 0) {
        const auto bytes = blockNumber.bytes();
        const auto span = std::span{bytes};
        if (!std::ranges::all_of(span.first<26>(), [](std::uint8_t byte) {
                return byte == 0;
            })) {
            return false;
        }
        std::uint64_t height{};
        for (const auto byte : span.last<6>()) {
            height = (height << 8U) | byte;
        }
        return height > (validation.validAfter & blockRangeMask) &&
               height <= (validation.validUntil & blockRangeMask);
    }
    if (version == Version::V07) {
        return validation.withinTimeRange(blockTimestamp);
    }
    return blockTimestamp > validation.validAfter && blockTimestamp <= validation.validUntil;
}

auto entryPointExecutionSimulationRequest(const LookupPlan& signedOperation,
    const BlockObservation& block, const core::Address& simulationCaller,
    const core::UInt256& gasLimit, const core::Address& target,
    std::span<const std::uint8_t> targetCallData,
    const EntryPointSimulationArtifact& artifact, const crypto::KeccakProvider& keccak)
    -> std::expected<ExecutionSimulationPlan, PreparationFailure>
{
    if (!validVersion(signedOperation.domain.version) ||
        signedOperation.domain.version != artifact.version ||
        signedOperation.domain.chainId == core::UInt256{} ||
        signedOperation.domain.entryPoint == zeroAddress ||
        signedOperation.userOpHash == zeroHash ||
        signedOperation.request.method != "eth_getUserOperationByHash" ||
        signedOperation.request.params != "[\"" + signedOperation.userOpHash.toHex() + "\"]" ||
        signedOperation.encodedOperation.empty() ||
        block.chainId != signedOperation.domain.chainId || block.hash == zeroHash ||
        simulationCaller == zeroAddress || gasLimit == core::UInt256{} ||
        artifact.expectedRuntimeCodeHash == zeroHash || artifact.runtimeCode.empty() ||
        artifact.runtimeCode.size() > 24'576 || signedOperation.expectedOperationJson.empty() ||
        signedOperation.identity.chainId != signedOperation.domain.chainId ||
        signedOperation.identity.userOpHash != signedOperation.userOpHash ||
        signedOperation.identity.entryPoint != signedOperation.domain.entryPoint ||
        signedOperation.identity.sender == zeroAddress ||
        (target == zeroAddress && !targetCallData.empty())) {
        return std::unexpected{PreparationFailure{Error::InvalidIdentity}};
    }
    const auto operationLayout =
        validatePackedOperationIdentity(signedOperation.encodedOperation, signedOperation.identity);
    if (!operationLayout || operationLayout->signatureLength == 0) {
        return std::unexpected{PreparationFailure{Error::InvalidIdentity}};
    }
    const auto identity = signedOperation.identity;
    const auto codeHash = keccak.digest(std::as_bytes(std::span{artifact.runtimeCode}));
    if (!codeHash) {
        return std::unexpected{PreparationFailure{crypto::Error{codeHash.error()}}};
    }
    if (*codeHash != artifact.expectedRuntimeCodeHash) {
        return std::unexpected{PreparationFailure{Error::IdentityMismatch}};
    }

    constexpr std::string_view signature{
        "simulateHandleOp((address,uint256,bytes,bytes,bytes32,uint256,bytes32,bytes,bytes),address,bytes)"};
    constexpr std::string_view eventSignature{
        "UserOperationEvent(bytes32,address,address,uint256,bool,uint256,uint256)"};
    const auto selectorHash =
        keccak.digest(std::as_bytes(std::span{signature.data(), signature.size()}));
    const auto eventHash =
        keccak.digest(std::as_bytes(std::span{eventSignature.data(), eventSignature.size()}));
    if (!selectorHash || !eventHash) {
        return std::unexpected{PreparationFailure{
            crypto::Error{!selectorHash ? selectorHash.error() : eventHash.error()}}};
    }
    const auto selectorBytes = selectorHash->bytes();
    std::array<std::uint8_t, 4> selector{};
    std::ranges::copy(
        std::span<const std::uint8_t, 32>{selectorBytes}.first<4>(), selector.begin());
    const auto calldata = encodeSimulateHandleOpCalldata(
        signedOperation.encodedOperation, target, targetCallData, selector);
    if (!calldata) {
        return std::unexpected{PreparationFailure{calldata.error()}};
    }
    const auto callObject = "{\"from\":\"" + simulationCaller.toHex() + "\",\"to\":\"" +
                            signedOperation.domain.entryPoint.toHex() + "\",\"gas\":\"" +
                            gasLimit.toQuantity() + "\",\"data\":\"" + hexBytes(*calldata) + "\"}";
    const auto blockObject =
        "{\"blockHash\":\"" + block.hash.toHex() + "\",\"requireCanonical\":true}";
    const auto stateOverride = "{\"" + signedOperation.domain.entryPoint.toHex() +
                               "\":{\"code\":\"" + hexBytes(artifact.runtimeCode) + "\"}}";
    const auto params = "[" + callObject + "," + blockObject + "," + stateOverride + "]";
    const auto traceParams = "[" + callObject + "," + blockObject +
                             ",{\"tracer\":\"callTracer\",\"tracerConfig\":{\"withLog\":true},"
                             "\"stateOverrides\":" +
                             stateOverride + "}]";
    if (params.size() > rpc::codec::maximumMessageSize ||
        traceParams.size() > rpc::codec::maximumMessageSize) {
        return std::unexpected{PreparationFailure{Error::SizeLimit}};
    }
    return ExecutionSimulationPlan{
        {"eth_call", params},
        {"debug_traceCall", traceParams},
        signedOperation.domain,
        signedOperation.userOpHash,
        identity,
        block,
        simulationCaller,
        target,
        *codeHash,
        *eventHash,
        gasLimit,
        std::vector<std::uint8_t>{targetCallData.begin(), targetCallData.end()},
        signedOperation.encodedOperation};
}

auto decodeEntryPointExecutionSimulation(
    const ExecutionSimulationPlan& plan,
    const rpc::codec::Reply& reply) -> std::expected<ExecutionSimulationResult, Failure>
{
    if (!plan.intact()) {
        return std::unexpected{Failure{Error::SnapshotMismatch}};
    }
    if (!validVersion(plan.domain.version) || plan.domain.chainId == core::UInt256{} ||
        plan.domain.entryPoint == zeroAddress || plan.userOpHash == zeroHash ||
        plan.identity.chainId != plan.domain.chainId ||
        plan.identity.entryPoint != plan.domain.entryPoint ||
        plan.identity.userOpHash != plan.userOpHash || plan.identity.sender == zeroAddress ||
        plan.block.chainId != plan.domain.chainId || plan.block.hash == zeroHash ||
        plan.simulationCaller == zeroAddress || plan.simulationCodeHash == zeroHash ||
        plan.userOperationEventTopic == zeroHash || plan.gasLimit == core::UInt256{} ||
        (plan.target == zeroAddress && !plan.targetCallData.empty()) ||
        plan.request.method != "eth_call" || plan.traceRequest.method != "debug_traceCall" ||
        !validatePackedOperationIdentity(plan.encodedOperation, plan.identity)) {
        return std::unexpected{Failure{Error::InvalidIdentity}};
    }
    const auto* success = std::get_if<rpc::codec::Success>(&reply);
    if (!success) {
        return std::unexpected{Failure{Error::SimulationUnsuccessful}};
    }
    const auto resultNode = json::parse(success->json);
    if (!resultNode) {
        return std::unexpected{Failure{resultNode.error()}};
    }
    if (resultNode->kind != json::Kind::String) {
        return std::unexpected{Failure{Error::InvalidResult}};
    }
    const auto bytes = parseData(resultNode->text);
    if (!bytes) {
        return std::unexpected{Failure{bytes.error()}};
    }
    constexpr std::size_t wordSize = 32;
    constexpr std::size_t tupleOffset = wordSize;
    constexpr std::size_t tupleHeadSize = 6 * wordSize;
    constexpr std::size_t resultOffsetWord = tupleOffset + 5 * wordSize;
    constexpr std::size_t resultLengthWord = tupleOffset + tupleHeadSize;
    constexpr std::size_t resultBytesOffset = resultLengthWord + wordSize;
    if (bytes->size() < resultBytesOffset ||
        !std::ranges::equal(std::span{*bytes}.first<wordSize>(), abiSizeWord(wordSize)) ||
        !std::ranges::equal(
            std::span{*bytes}.subspan(resultOffsetWord, wordSize), abiSizeWord(tupleHeadSize))) {
        return std::unexpected{Failure{Error::InvalidResult}};
    }
    const auto readUInt = [&bytes](std::size_t offset) {
        core::UInt256::Bytes word{};
        std::ranges::copy(std::span{*bytes}.subspan(offset, word.size()), word.begin());
        return core::UInt256{word};
    };
    const auto boolWord = std::span{*bytes}.subspan(tupleOffset + 4 * wordSize, wordSize);
    if (!std::ranges::all_of(
            boolWord.first<31>(),
            [](std::uint8_t byte) {
                return byte == 0;
            }) ||
        boolWord.back() > 1 ||
        !std::ranges::all_of(
            std::span{*bytes}.subspan(resultLengthWord, 24), [](std::uint8_t byte) {
                return byte == 0;
            })) {
        return std::unexpected{Failure{Error::InvalidResult}};
    }
    std::uint64_t resultLength{};
    for (const auto byte : std::span{*bytes}.subspan(resultLengthWord + 24, 8)) {
        resultLength = (resultLength << 8U) | byte;
    }
    if (resultLength > maxData) {
        return std::unexpected{Failure{Error::SizeLimit}};
    }
    const auto paddedLength = ((resultLength + wordSize - 1) / wordSize) * wordSize;
    if (bytes->size() != resultBytesOffset + paddedLength ||
        !std::ranges::all_of(
            std::span{*bytes}.subspan(resultBytesOffset + resultLength), [](std::uint8_t byte) {
                return byte == 0;
            })) {
        return std::unexpected{Failure{Error::InvalidResult}};
    }
    const bool targetSuccess = boolWord.back() == 1;
    std::vector<std::uint8_t> targetResult;
    targetResult.reserve(static_cast<std::size_t>(resultLength));
    for (const auto byte :
         std::span{*bytes}.subspan(resultBytesOffset, static_cast<std::size_t>(resultLength))) {
        targetResult.push_back(byte);
    }
    if (plan.target == zeroAddress && (targetSuccess || !targetResult.empty())) {
        return std::unexpected{Failure{Error::InvalidResult}};
    }
    const auto accountValidationData = readUInt(tupleOffset + 2 * wordSize);
    const auto paymasterValidationData = readUInt(tupleOffset + 3 * wordSize);
    return ExecutionSimulationResult{
        readUInt(tupleOffset),
        readUInt(tupleOffset + wordSize),
        accountValidationData,
        paymasterValidationData,
        decodeValidationData(accountValidationData),
        decodeValidationData(paymasterValidationData),
        targetSuccess,
        std::move(targetResult),
        plan.target != zeroAddress,
        plan.identity,
        plan.block};
}

auto decodeEntryPointExecutionSimulation(const ExecutionSimulationPlan& plan,
    const rpc::codec::Reply& reply, const BlockObservation& authenticatedBlock,
    std::uint64_t blockTimestamp) -> std::expected<ExecutionSimulationResult, Failure>
{
    auto result = decodeEntryPointExecutionSimulation(plan, reply);
    if (!result) {
        return std::unexpected{result.error()};
    }
    if (result->block != authenticatedBlock) {
        return std::unexpected{Failure{Error::BlockChanged}};
    }
    if (!validationDataWithinRange(plan.domain.version, result->accountValidationData,
            blockTimestamp, authenticatedBlock.number) ||
        !validationDataWithinRange(plan.domain.version, result->paymasterValidationData,
            blockTimestamp, authenticatedBlock.number)) {
        return std::unexpected{Failure{Error::InvalidValidityRange}};
    }
    return std::move(*result);
}

auto decodeEntryPointExecutionTrace(
    const ExecutionSimulationPlan& plan,
    const rpc::codec::Reply& reply) -> std::expected<ExecutionTraceResult, Failure>
{
    if (!plan.intact()) {
        return std::unexpected{Failure{Error::SnapshotMismatch}};
    }
    if (!validVersion(plan.domain.version) || plan.domain.chainId == core::UInt256{} ||
        plan.domain.entryPoint == zeroAddress || plan.userOpHash == zeroHash ||
        plan.identity.chainId != plan.domain.chainId ||
        plan.identity.entryPoint != plan.domain.entryPoint ||
        plan.identity.userOpHash != plan.userOpHash || plan.identity.sender == zeroAddress ||
        plan.block.chainId != plan.domain.chainId || plan.block.hash == zeroHash ||
        plan.simulationCaller == zeroAddress || plan.simulationCodeHash == zeroHash ||
        plan.userOperationEventTopic == zeroHash || plan.gasLimit == core::UInt256{} ||
        (plan.target == zeroAddress && !plan.targetCallData.empty()) ||
        plan.traceRequest.method != "debug_traceCall" ||
        !validatePackedOperationIdentity(plan.encodedOperation, plan.identity)) {
        return std::unexpected{Failure{Error::InvalidIdentity}};
    }
    const auto* success = std::get_if<rpc::codec::Success>(&reply);
    if (!success) {
        return std::unexpected{Failure{Error::SimulationUnsuccessful}};
    }
    const auto root = json::parse(success->json);
    if (!root) {
        return std::unexpected{Failure{root.error()}};
    }
    if (root->kind != json::Kind::Object) {
        return std::unexpected{Failure{Error::InvalidResult}};
    }
    const auto traceFrom = addressField(*root, "from");
    const auto traceTo = addressField(*root, "to");
    if (!traceFrom || !traceTo || *traceFrom != plan.simulationCaller ||
        *traceTo != plan.domain.entryPoint) {
        return std::unexpected{Failure{Error::IdentityMismatch}};
    }
    const auto* traceError = json::field(*root, "error");
    const auto traceType = textField(*root, "type");
    if (!traceType || *traceType != "CALL") {
        return std::unexpected{Failure{Error::InvalidResult}};
    }
    if (traceError) {
        if (traceError->kind != json::Kind::String) {
            return std::unexpected{Failure{Error::InvalidResult}};
        }
        if (!traceError->text.empty()) {
            return std::unexpected{Failure{Error::SimulationUnsuccessful}};
        }
    }
    const auto topicForAddress = [](const core::Address& address) {
        core::Hash256::Bytes word{};
        std::ranges::copy(address.bytes(), word.begin() + 12);
        return core::Hash256{word};
    };
    const auto expectedPaymaster = topicForAddress(
        plan.identity.paymaster.value_or(zeroAddress));
    std::optional<ExecutionTraceResult> observed;
    bool duplicate{};
    const auto visit = [&](const json::Node& frame) -> void {
        const auto* logs = json::field(frame, "logs");
        if (logs && logs->kind != json::Kind::Array) {
            duplicate = true;
            return;
        }
        if (logs) {
            for (const auto& log : logs->children) {
                if (log.kind != json::Kind::Object) {
                    continue;
                }
                const auto logAddress = addressField(log, "address");
                const auto* topics = json::field(log, "topics");
                const auto* data = json::field(log, "data");
                if (!logAddress || *logAddress != plan.domain.entryPoint ||
                    !topics || topics->kind != json::Kind::Array || topics->children.size() != 4 ||
                    !data || data->kind != json::Kind::String) {
                    continue;
                }
                std::array<core::Hash256, 4> decodedTopics{zeroHash, zeroHash, zeroHash, zeroHash};
                bool validTopics = true;
                for (std::size_t index{}; index < decodedTopics.size(); ++index) {
                    const auto& topic = topics->children[index];
                    if (topic.kind != json::Kind::String) {
                        validTopics = false;
                        break;
                    }
                    const auto decoded = core::Hash256::fromHex(topic.text);
                    if (!decoded) {
                        validTopics = false;
                        break;
                    }
                    decodedTopics[index] = *decoded;
                }
                if (!validTopics || decodedTopics[0] != plan.userOperationEventTopic ||
                    decodedTopics[1] != plan.identity.userOpHash ||
                    decodedTopics[2] != topicForAddress(plan.identity.sender) ||
                    decodedTopics[3] != expectedPaymaster) {
                    continue;
                }
                const auto eventData = parseData(data->text);
                if (!eventData || eventData->size() != 4 * 32) {
                    duplicate = true;
                    continue;
                }
                const auto nonce = [&eventData] {
                    core::UInt256::Bytes word{};
                    std::ranges::copy(std::span{*eventData}.first<32>(), word.begin());
                    return core::UInt256{word};
                }();
                const auto successWord = std::span{*eventData}.subspan(32, 32);
                if (nonce != plan.identity.nonce ||
                    !std::ranges::all_of(successWord.first<31>(),
                        [](std::uint8_t byte) { return byte == 0; }) ||
                    successWord.back() > 1) {
                    duplicate = true;
                    continue;
                }
                const auto readUInt = [&eventData](std::size_t offset) {
                    core::UInt256::Bytes word{};
                    std::ranges::copy(std::span{*eventData}.subspan(offset, word.size()),
                        word.begin());
                    return core::UInt256{word};
                };
                if (observed) {
                    duplicate = true;
                    continue;
                }
                observed = ExecutionTraceResult{plan.identity, successWord.back() == 1,
                    readUInt(64), readUInt(96)};
            }
        }
    };
    visit(*root);
    // Reference EntryPoint emits from the root or its direct innerHandleOp
    // self-call. Do not attribute logs from reverted or unrelated subtrees.
    const auto* calls = json::field(*root, "calls");
    if (calls && calls->kind != json::Kind::Array) {
        return std::unexpected{Failure{Error::InvalidResult}};
    }
    if (calls) {
        for (const auto& child : calls->children) {
            if (child.kind != json::Kind::Object) {
                return std::unexpected{Failure{Error::InvalidResult}};
            }
            const auto from = addressField(child, "from");
            const auto to = addressField(child, "to");
            const auto type = textField(child, "type");
            if (!from || !to || !type || *type != "CALL" || *from != plan.domain.entryPoint ||
                *to != plan.domain.entryPoint) {
                continue;
            }
            const auto* error = json::field(child, "error");
            if (error && error->kind != json::Kind::String) {
                return std::unexpected{Failure{Error::InvalidResult}};
            }
            if (!error || error->text.empty()) {
                visit(child);
            }
        }
    }
    if (duplicate || !observed) {
        return std::unexpected{Failure{Error::InvalidResult}};
    }
    return *observed;
}

auto aggregatorCodeReadRequest(
    const Domain& domain,
    const BlockObservation& block,
    const core::Address& aggregator,
    const core::Hash256& expectedRuntimeCodeHash) -> std::expected<AggregatorCodeReadPlan, Error>
{
    if (!validVersion(domain.version) || domain.chainId == core::UInt256{} ||
        domain.entryPoint == zeroAddress || !validBlock(domain, block) ||
        aggregator == zeroAddress || aggregator == aggregatorFailureSentinel() ||
        expectedRuntimeCodeHash == zeroHash) {
        return std::unexpected{Error::InvalidIdentity};
    }
    const auto params = "[\"" + aggregator.toHex() + "\",{\"blockHash\":\"" + block.hash.toHex() +
                        "\",\"requireCanonical\":true}]";
    if (params.size() > rpc::codec::maximumMessageSize) {
        return std::unexpected{Error::SizeLimit};
    }
    const AggregatorObservation expected{domain, block, aggregator, expectedRuntimeCodeHash};
    return AggregatorCodeReadPlan{expected, {"eth_getCode", params}};
}

auto decodeAggregatorCodeRead(
    const AggregatorCodeReadPlan& plan,
    const rpc::codec::Success& code,
    const crypto::KeccakProvider& keccak) -> std::expected<AggregatorObservation, CodeFailure>
{
    if (!validAggregatorObservation(plan.expected) || plan.request.method != "eth_getCode") {
        return std::unexpected{CodeFailure{Error::InvalidIdentity}};
    }
    const auto expectedParams = "[\"" + plan.expected.aggregator.toHex() + "\",{\"blockHash\":\"" +
                                plan.expected.block.hash.toHex() + "\",\"requireCanonical\":true}]";
    if (plan.request.params != expectedParams) {
        return std::unexpected{CodeFailure{Error::SnapshotMismatch}};
    }
    const auto result = json::parse(code.json);
    if (!result) {
        return std::unexpected{CodeFailure{result.error()}};
    }
    if (result->kind != json::Kind::String) {
        return std::unexpected{CodeFailure{Error::InvalidResult}};
    }
    const auto bytes = parseHexBytes(result->text, maxRuntimeCodeSize);
    if (!bytes) {
        return std::unexpected{CodeFailure{bytes.error()}};
    }
    if (bytes->empty()) {
        return std::unexpected{CodeFailure{Error::InvalidResult}};
    }
    const auto digest = keccak.digest(std::as_bytes(std::span{*bytes}));
    if (!digest) {
        return std::unexpected{CodeFailure{digest.error()}};
    }
    if (*digest != plan.expected.runtimeCodeHash) {
        return std::unexpected{CodeFailure{Error::IdentityMismatch}};
    }
    return plan.expected;
}

auto aggregatorStakeReadRequest(
    const AggregatorObservation& aggregator, const core::Address& caller,
    const crypto::KeccakProvider& keccak) -> std::expected<AggregatorStakeReadPlan, Failure>
{
    if (!validAggregatorObservation(aggregator) || caller == zeroAddress) {
        return std::unexpected{Failure{Error::InvalidIdentity}};
    }
    const auto selector = functionSelector("getDepositInfo(address)", keccak);
    if (!selector) {
        return std::unexpected{Failure{selector.error()}};
    }
    std::array<std::uint8_t, abiWordSize> argument{};
    std::ranges::copy(aggregator.aggregator.bytes(), argument.begin() + 12);
    const auto calldata = withSelector(*selector, argument);
    if (!calldata) {
        return std::unexpected{Failure{calldata.error()}};
    }
    const auto params =
        ethCallParams(caller, aggregator.domain.entryPoint, *calldata, aggregator.block);
    if (!params) {
        return std::unexpected{Failure{params.error()}};
    }
    return AggregatorStakeReadPlan{aggregator, caller, {"eth_call", *params}};
}

auto decodeAggregatorStakeRead(
    const AggregatorStakeReadPlan& plan, const rpc::codec::Reply& reply,
    const crypto::KeccakProvider& keccak) -> std::expected<AggregatorStakeObservation, Failure>
{
    const auto expected = aggregatorStakeReadRequest(plan.expected, plan.caller, keccak);
    if (!expected) {
        return std::unexpected{expected.error()};
    }
    if (expected->request.method != plan.request.method ||
        expected->request.params != plan.request.params) {
        return std::unexpected{Failure{Error::SnapshotMismatch}};
    }
    const auto* success = std::get_if<rpc::codec::Success>(&reply);
    if (!success) {
        return std::unexpected{Failure{Error::SimulationUnsuccessful}};
    }
    const auto result = json::parse(success->json);
    if (!result) {
        return std::unexpected{Failure{result.error()}};
    }
    if (result->kind != json::Kind::String) {
        return std::unexpected{Failure{Error::InvalidResult}};
    }
    constexpr std::size_t resultSize{5 * abiWordSize};
    const auto bytes = parseHexBytes(result->text, resultSize);
    if (!bytes) {
        return std::unexpected{Failure{bytes.error()}};
    }
    if (bytes->size() != resultSize) {
        return std::unexpected{Failure{Error::InvalidResult}};
    }
    const auto data = std::span{*bytes};
    const auto isZero = [](auto prefix) {
        return std::ranges::all_of(prefix, [](std::uint8_t byte) { return byte == 0; });
    };
    const auto staked = data.subspan(abiWordSize, abiWordSize);
    const auto stake = data.subspan(2 * abiWordSize, abiWordSize);
    const auto delay = data.subspan(3 * abiWordSize, abiWordSize);
    const auto withdrawal = data.subspan(4 * abiWordSize, abiWordSize);
    if (!isZero(staked.first<31>()) || staked.back() > 1 ||
        !isZero(stake.first<18>()) || !isZero(delay.first<28>()) ||
        !isZero(withdrawal.first<26>())) {
        return std::unexpected{Failure{Error::InvalidResult}};
    }
    core::UInt256::Bytes depositBytes{};
    core::UInt256::Bytes stakeBytes{};
    std::ranges::copy(data.first<abiWordSize>(), depositBytes.begin());
    std::ranges::copy(stake, stakeBytes.begin());
    std::uint32_t delaySeconds{};
    for (const auto byte : delay.last<4>()) {
        delaySeconds = (delaySeconds << 8U) | byte;
    }
    std::uint64_t withdrawalTime{};
    for (const auto byte : withdrawal.last<6>()) {
        withdrawalTime = (withdrawalTime << 8U) | byte;
    }
    return AggregatorStakeObservation{plan.expected, core::UInt256{depositBytes},
        staked.back() == 1, core::UInt256{stakeBytes}, delaySeconds, withdrawalTime};
}

auto checkAggregatorStake(
    const AggregatorStakeObservation& observation, const AggregatorObservation& allowed,
    const core::UInt256& minimumStake, std::uint32_t minimumDelaySec)
    -> std::expected<void, Error>
{
    if (!validAggregatorObservation(allowed) ||
        !sameAggregator(observation.aggregator, allowed)) {
        return std::unexpected{Error::InvalidIdentity};
    }
    if (minimumStake == core::UInt256{} || minimumDelaySec == 0) {
        return std::unexpected{Error::InvalidOperation};
    }
    if (!observation.staked || observation.withdrawTime != 0 ||
        observation.unstakeDelaySec < minimumDelaySec ||
        !observation.stake.checkedSubtract(minimumStake)) {
        return std::unexpected{Error::NotApproved};
    }
    return {};
}

auto checkAggregatorReputation(
    const AggregatorReputationObservation& observation, const AggregatorObservation& allowed,
    const core::Hash256& trustedSource) noexcept -> std::expected<void, Error>
{
    if (!validAggregatorObservation(allowed) ||
        !sameAggregator(observation.aggregator, allowed) ||
        trustedSource == zeroHash || observation.source != trustedSource) {
        return std::unexpected{Error::InvalidIdentity};
    }
    if (observation.status != AggregatorReputation::Ok) {
        return std::unexpected{Error::NotApproved};
    }
    return {};
}

auto aggregatorUserOpSignatureRequest(
    const ExecutionSimulationPlan& simulation,
    const ExecutionSimulationResult& result,
    const AggregatorObservation& aggregator,
    const core::Address& caller,
    const crypto::KeccakProvider& keccak)
    -> std::expected<AggregatorUserOpSignaturePlan, PreparationFailure>
{
    if (!simulation.intact()) {
        return std::unexpected{PreparationFailure{Error::SnapshotMismatch}};
    }
    if (!validAggregatorObservation(aggregator) ||
        !sameDomain(simulation.domain, aggregator.domain) || simulation.block != aggregator.block ||
        simulation.identity.chainId != simulation.domain.chainId ||
        simulation.identity.entryPoint != simulation.domain.entryPoint ||
        simulation.identity.userOpHash != simulation.userOpHash ||
        simulation.userOpHash == zeroHash || simulation.simulationCaller == zeroAddress ||
        simulation.request.method != "eth_call" ||
        simulation.traceRequest.method != "debug_traceCall" ||
        result.identity != simulation.identity || result.block != simulation.block ||
        caller == zeroAddress) {
        return std::unexpected{PreparationFailure{Error::InvalidIdentity}};
    }
    const auto layout =
        validatePackedOperationIdentity(simulation.encodedOperation, simulation.identity);
    if (!layout || layout->signatureLength == 0) {
        return std::unexpected{
            PreparationFailure{layout ? Error::InvalidSignature : layout.error()}};
    }
    const auto accountValidation = decodeValidationData(result.accountValidationData);
    const auto paymasterValidation = decodeValidationData(result.paymasterValidationData);
    const auto sameValidation = [](const ValidationData& left, const ValidationData& right) {
        return left.aggregator == right.aggregator && left.validAfter == right.validAfter &&
               left.validUntil == right.validUntil &&
               left.signatureFailed == right.signatureFailed &&
               left.requiresAggregator == right.requiresAggregator;
    };
    if (!sameValidation(accountValidation, result.accountValidation) ||
        !sameValidation(paymasterValidation, result.paymasterValidation)) {
        return std::unexpected{PreparationFailure{Error::InvalidResult}};
    }
    if (!accountValidation.requiresAggregator || accountValidation.signatureFailed ||
        accountValidation.aggregator != aggregator.aggregator) {
        return std::unexpected{PreparationFailure{Error::IdentityMismatch}};
    }
    if (paymasterValidation.requiresAggregator || paymasterValidation.signatureFailed ||
        paymasterValidation.aggregator != zeroAddress) {
        return std::unexpected{PreparationFailure{Error::InvalidOperation}};
    }

    constexpr std::string_view signature{
        "validateUserOpSignature((address,uint256,bytes,bytes,bytes32,uint256,bytes32,bytes,bytes))"};
    const auto selector = functionSelector(signature, keccak);
    if (!selector) {
        return std::unexpected{PreparationFailure{selector.error()}};
    }
    std::vector<std::uint8_t> arguments;
    const auto operationOffset = abiSizeWord(abiWordSize);
    arguments.insert(arguments.end(), operationOffset.begin(), operationOffset.end());
    arguments.insert(
        arguments.end(), simulation.encodedOperation.begin(), simulation.encodedOperation.end());
    const auto calldata = withSelector(*selector, arguments);
    if (!calldata) {
        return std::unexpected{PreparationFailure{calldata.error()}};
    }
    const auto params = ethCallParams(caller, aggregator.aggregator, *calldata, aggregator.block);
    if (!params) {
        return std::unexpected{PreparationFailure{params.error()}};
    }
    return AggregatorUserOpSignaturePlan{
        aggregator,
        simulation.identity,
        simulation.encodedOperation,
        caller,
        *calldata,
        {"eth_call", *params}};
}

auto decodeAggregatorUserOpSignature(
    const AggregatorUserOpSignaturePlan& plan,
    const rpc::codec::Reply& reply) -> std::expected<AggregatorUserOpSignature, Failure>
{
    if (!validAggregatorObservation(plan.aggregator) ||
        plan.identity.chainId != plan.aggregator.domain.chainId ||
        plan.identity.entryPoint != plan.aggregator.domain.entryPoint ||
        plan.caller == zeroAddress || plan.request.method != "eth_call") {
        return std::unexpected{Failure{Error::InvalidIdentity}};
    }
    const auto layout = validatePackedOperationIdentity(plan.encodedOperation, plan.identity);
    if (!layout || layout->signatureLength == 0) {
        return std::unexpected{Failure{layout ? Error::InvalidSignature : layout.error()}};
    }
    if (plan.calldata.size() != 4 + abiWordSize + plan.encodedOperation.size() ||
        !std::ranges::equal(
            std::span{plan.calldata}.subspan(4, abiWordSize), abiSizeWord(abiWordSize)) ||
        !std::ranges::equal(
            std::span{plan.calldata}.subspan(4 + abiWordSize), plan.encodedOperation)) {
        return std::unexpected{Failure{Error::SnapshotMismatch}};
    }
    const auto params = ethCallParams(
        plan.caller, plan.aggregator.aggregator, plan.calldata, plan.aggregator.block);
    if (!params || *params != plan.request.params) {
        return std::unexpected{Failure{Error::SnapshotMismatch}};
    }
    const auto signature = decodeDynamicBytesResult(reply, maxSignature);
    if (!signature) {
        return std::unexpected{signature.error()};
    }
    return AggregatorUserOpSignature{
        plan.aggregator, plan.identity, plan.encodedOperation, *signature, false};
}

auto aggregatorReplacementExecutionSimulationRequest(
    const ExecutionSimulationPlan& originalSimulation,
    const AggregatorUserOpSignature& signature,
    const EntryPointSimulationArtifact& artifact,
    const crypto::KeccakProvider& keccak)
    -> std::expected<ExecutionSimulationPlan, PreparationFailure>
{
    if (!originalSimulation.intact()) {
        return std::unexpected{PreparationFailure{Error::SnapshotMismatch}};
    }
    if (!signature.responseIntact() || !validAggregatorObservation(signature.aggregator) ||
        !sameDomain(originalSimulation.domain, signature.aggregator.domain) ||
        originalSimulation.block != signature.aggregator.block ||
        signature.identity != originalSimulation.identity ||
        signature.encodedOperation != originalSimulation.encodedOperation ||
        originalSimulation.userOpHash != originalSimulation.identity.userOpHash ||
        originalSimulation.domain.version != artifact.version ||
        originalSimulation.simulationCaller == zeroAddress ||
        originalSimulation.gasLimit == core::UInt256{} ||
        originalSimulation.simulationCodeHash == zeroHash ||
        originalSimulation.userOperationEventTopic == zeroHash ||
        originalSimulation.request.method != "eth_call" ||
        originalSimulation.traceRequest.method != "debug_traceCall" ||
        artifact.expectedRuntimeCodeHash != originalSimulation.simulationCodeHash ||
        artifact.runtimeCode.empty() || artifact.runtimeCode.size() > maxRuntimeCodeSize ||
        (originalSimulation.target == zeroAddress && !originalSimulation.targetCallData.empty()) ||
        !validatePackedOperationIdentity(
            originalSimulation.encodedOperation, originalSimulation.identity)) {
        return std::unexpected{PreparationFailure{Error::InvalidIdentity}};
    }

    const auto codeHash = keccak.digest(std::as_bytes(std::span{artifact.runtimeCode}));
    if (!codeHash) {
        return std::unexpected{PreparationFailure{crypto::Error{codeHash.error()}}};
    }
    if (*codeHash != originalSimulation.simulationCodeHash) {
        return std::unexpected{PreparationFailure{Error::IdentityMismatch}};
    }
    const auto replacementOperation =
        replacePackedOperationSignature(originalSimulation.encodedOperation, signature.signature);
    if (!replacementOperation) {
        return std::unexpected{PreparationFailure{replacementOperation.error()}};
    }
    const auto replacementIdentity =
        validatePackedOperationIdentity(*replacementOperation, originalSimulation.identity);
    if (!replacementIdentity) {
        return std::unexpected{PreparationFailure{replacementIdentity.error()}};
    }

    constexpr std::string_view signatureText{
        "simulateHandleOp((address,uint256,bytes,bytes,bytes32,uint256,bytes32,bytes,bytes),address,bytes)"};
    const auto selector = functionSelector(signatureText, keccak);
    if (!selector) {
        return std::unexpected{PreparationFailure{selector.error()}};
    }
    const auto calldata = encodeSimulateHandleOpCalldata(
        *replacementOperation,
        originalSimulation.target,
        originalSimulation.targetCallData,
        *selector);
    if (!calldata) {
        return std::unexpected{PreparationFailure{calldata.error()}};
    }
    const auto callObject = "{\"from\":\"" + originalSimulation.simulationCaller.toHex() +
                            "\",\"to\":\"" + originalSimulation.domain.entryPoint.toHex() +
                            "\",\"gas\":\"" + originalSimulation.gasLimit.toQuantity() +
                            "\",\"data\":\"" + hexBytes(*calldata) + "\"}";
    const auto blockObject = "{\"blockHash\":\"" + originalSimulation.block.hash.toHex() +
                             "\",\"requireCanonical\":true}";
    const auto stateOverride = "{\"" + originalSimulation.domain.entryPoint.toHex() +
                               "\":{\"code\":\"" + hexBytes(artifact.runtimeCode) + "\"}}";
    const auto params = "[" + callObject + "," + blockObject + "," + stateOverride + "]";
    const auto traceParams = "[" + callObject + "," + blockObject +
                             ",{\"tracer\":\"callTracer\",\"tracerConfig\":{\"withLog\":true},"
                             "\"stateOverrides\":" +
                             stateOverride + "}]";
    if (params.size() > rpc::codec::maximumMessageSize ||
        traceParams.size() > rpc::codec::maximumMessageSize) {
        return std::unexpected{PreparationFailure{Error::SizeLimit}};
    }
    return ExecutionSimulationPlan{
        {"eth_call", params},
        {"debug_traceCall", traceParams},
        originalSimulation.domain,
        originalSimulation.userOpHash,
        originalSimulation.identity,
        originalSimulation.block,
        originalSimulation.simulationCaller,
        originalSimulation.target,
        originalSimulation.simulationCodeHash,
        originalSimulation.userOperationEventTopic,
        originalSimulation.gasLimit,
        originalSimulation.targetCallData,
        *replacementOperation};
}

auto decodeAggregatorReplacementExecutionSimulation(
    const ExecutionSimulationPlan& originalSimulation,
    const ExecutionSimulationResult& originalResult,
    const AggregatorUserOpSignature& signature,
    const ExecutionSimulationPlan& replacementSimulation,
    const rpc::codec::Reply& reply) -> std::expected<AggregatorUserOpSignature, Failure>
{
    if (!originalSimulation.intact() || !replacementSimulation.intact()) {
        return std::unexpected{Failure{Error::SnapshotMismatch}};
    }
    if (!signature.responseIntact() || !validAggregatorObservation(signature.aggregator) ||
        !sameDomain(originalSimulation.domain, signature.aggregator.domain) ||
        originalSimulation.block != signature.aggregator.block ||
        signature.identity != originalSimulation.identity ||
        signature.encodedOperation != originalSimulation.encodedOperation ||
        originalResult.identity != originalSimulation.identity ||
        originalResult.block != originalSimulation.block ||
        !sameDomain(originalSimulation.domain, replacementSimulation.domain) ||
        originalSimulation.userOpHash != replacementSimulation.userOpHash ||
        originalSimulation.identity != replacementSimulation.identity ||
        originalSimulation.block != replacementSimulation.block ||
        originalSimulation.simulationCaller != replacementSimulation.simulationCaller ||
        originalSimulation.target != replacementSimulation.target ||
        originalSimulation.simulationCodeHash != replacementSimulation.simulationCodeHash ||
        originalSimulation.userOperationEventTopic !=
            replacementSimulation.userOperationEventTopic ||
        originalSimulation.gasLimit != replacementSimulation.gasLimit ||
        originalSimulation.targetCallData != replacementSimulation.targetCallData ||
        replacementSimulation.request.method != "eth_call" ||
        replacementSimulation.traceRequest.method != "debug_traceCall") {
        return std::unexpected{Failure{Error::InvalidIdentity}};
    }
    const auto expectedOperation =
        replacePackedOperationSignature(originalSimulation.encodedOperation, signature.signature);
    if (!expectedOperation || *expectedOperation != replacementSimulation.encodedOperation) {
        return std::unexpected{Failure{Error::SnapshotMismatch}};
    }

    const auto replacementResult =
        decodeEntryPointExecutionSimulation(replacementSimulation, reply);
    if (!replacementResult) {
        return std::unexpected{replacementResult.error()};
    }
    if (replacementResult->identity != originalResult.identity ||
        replacementResult->block != originalResult.block ||
        replacementResult->accountValidationData != originalResult.accountValidationData ||
        replacementResult->paymasterValidationData != originalResult.paymasterValidationData) {
        return std::unexpected{Failure{Error::IdentityMismatch}};
    }
    const auto accountValidation = decodeValidationData(originalResult.accountValidationData);
    const auto paymasterValidation = decodeValidationData(originalResult.paymasterValidationData);
    const auto sameValidation = [](const ValidationData& left, const ValidationData& right) {
        return left.aggregator == right.aggregator && left.validAfter == right.validAfter &&
               left.validUntil == right.validUntil &&
               left.signatureFailed == right.signatureFailed &&
               left.requiresAggregator == right.requiresAggregator;
    };
    if (!sameValidation(accountValidation, originalResult.accountValidation) ||
        !sameValidation(paymasterValidation, originalResult.paymasterValidation)) {
        return std::unexpected{Failure{Error::InvalidResult}};
    }
    if (accountValidation.signatureFailed || !accountValidation.requiresAggregator ||
        accountValidation.aggregator != signature.aggregator.aggregator) {
        return std::unexpected{Failure{Error::IdentityMismatch}};
    }
    if (paymasterValidation.signatureFailed || paymasterValidation.requiresAggregator ||
        paymasterValidation.aggregator != zeroAddress) {
        return std::unexpected{Failure{Error::InvalidOperation}};
    }
    return AggregatorUserOpSignature{
        signature.aggregator,
        signature.identity,
        signature.encodedOperation,
        signature.signature,
        true};
}

auto aggregatorAggregateSignaturesRequest(
    std::span<const AggregatorUserOpSignature> operations,
    const AggregatorObservation& aggregator,
    const core::Address& caller,
    const crypto::KeccakProvider& keccak) -> std::expected<AggregatorGroupPlan, PreparationFailure>
{
    if (caller == zeroAddress) {
        return std::unexpected{PreparationFailure{Error::InvalidIdentity}};
    }
    const auto valid = validateAggregatorOperations(operations, aggregator);
    if (!valid) {
        return std::unexpected{PreparationFailure{valid.error()}};
    }
    const auto operationArray = encodePackedOperationArray(operations, aggregator);
    if (!operationArray) {
        return std::unexpected{PreparationFailure{operationArray.error()}};
    }
    constexpr std::string_view signature{
        "aggregateSignatures((address,uint256,bytes,bytes,bytes32,uint256,bytes32,bytes,bytes)[])"};
    const auto selector = functionSelector(signature, keccak);
    if (!selector) {
        return std::unexpected{PreparationFailure{selector.error()}};
    }
    std::vector<std::uint8_t> arguments;
    const auto arrayOffset = abiSizeWord(abiWordSize);
    arguments.insert(arguments.end(), arrayOffset.begin(), arrayOffset.end());
    arguments.insert(arguments.end(), operationArray->begin(), operationArray->end());
    const auto calldata = withSelector(*selector, arguments);
    if (!calldata) {
        return std::unexpected{PreparationFailure{calldata.error()}};
    }
    const auto params = ethCallParams(caller, aggregator.aggregator, *calldata, aggregator.block);
    if (!params) {
        return std::unexpected{PreparationFailure{params.error()}};
    }
    std::vector<AggregatorUserOpSignature> ownedOperations(operations.begin(), operations.end());
    return AggregatorGroupPlan{
        aggregator, caller, std::move(ownedOperations), *calldata, {"eth_call", *params}};
}

auto decodeAggregatorAggregateSignatures(
    const AggregatorGroupPlan& plan,
    const rpc::codec::Reply& reply) -> std::expected<AggregatorGroupSignature, Failure>
{
    if (plan.caller == zeroAddress || plan.request.method != "eth_call") {
        return std::unexpected{Failure{Error::InvalidIdentity}};
    }
    const auto valid = validateAggregatorOperations(plan.operations, plan.aggregator);
    if (!valid) {
        return std::unexpected{Failure{valid.error()}};
    }
    const auto operationArray = encodePackedOperationArray(plan.operations, plan.aggregator);
    if (!operationArray) {
        return std::unexpected{Failure{operationArray.error()}};
    }
    std::vector<std::uint8_t> arguments;
    const auto arrayOffset = abiSizeWord(abiWordSize);
    arguments.insert(arguments.end(), arrayOffset.begin(), arrayOffset.end());
    arguments.insert(arguments.end(), operationArray->begin(), operationArray->end());
    if (plan.calldata.size() < 4 ||
        !std::ranges::equal(std::span{plan.calldata}.subspan(4), arguments)) {
        return std::unexpected{Failure{Error::SnapshotMismatch}};
    }
    const auto params = ethCallParams(
        plan.caller, plan.aggregator.aggregator, plan.calldata, plan.aggregator.block);
    if (!params || *params != plan.request.params) {
        return std::unexpected{Failure{Error::SnapshotMismatch}};
    }
    const auto signature = decodeDynamicBytesResult(reply, maxSignature);
    if (!signature) {
        return std::unexpected{signature.error()};
    }
    return AggregatorGroupSignature{plan.aggregator, plan.operations, *signature};
}

auto aggregatorValidateSignaturesRequest(
    const AggregatorGroupSignature& group,
    const core::Address& caller,
    const crypto::KeccakProvider& keccak)
    -> std::expected<AggregatorValidationPlan, PreparationFailure>
{
    if (caller == zeroAddress || group.signature.size() > maxSignature) {
        return std::unexpected{PreparationFailure{
            group.signature.size() > maxSignature ? Error::SizeLimit : Error::InvalidIdentity}};
    }
    const auto valid = validateAggregatorOperations(group.operations, group.aggregator);
    if (!valid) {
        return std::unexpected{PreparationFailure{valid.error()}};
    }
    const auto operationArray = encodePackedOperationArray(group.operations, group.aggregator);
    if (!operationArray) {
        return std::unexpected{PreparationFailure{operationArray.error()}};
    }
    constexpr std::size_t headSize = 2 * abiWordSize;
    if (operationArray->size() > rpc::codec::maximumMessageSize - headSize) {
        return std::unexpected{PreparationFailure{Error::SizeLimit}};
    }
    std::vector<std::uint8_t> arguments(headSize);
    const auto arrayOffset = abiSizeWord(headSize);
    const auto signatureOffset = abiSizeWord(headSize + operationArray->size());
    std::ranges::copy(arrayOffset, arguments.begin());
    std::ranges::copy(
        signatureOffset, arguments.begin() + static_cast<std::ptrdiff_t>(abiWordSize));
    arguments.insert(arguments.end(), operationArray->begin(), operationArray->end());
    const auto appended = encodeDynamicBytes(arguments, group.signature);
    if (!appended) {
        return std::unexpected{PreparationFailure{appended.error()}};
    }
    constexpr std::string_view signature{
        "validateSignatures((address,uint256,bytes,bytes,bytes32,uint256,bytes32,bytes,bytes)[],bytes)"};
    const auto selector = functionSelector(signature, keccak);
    if (!selector) {
        return std::unexpected{PreparationFailure{selector.error()}};
    }
    const auto calldata = withSelector(*selector, arguments);
    if (!calldata) {
        return std::unexpected{PreparationFailure{calldata.error()}};
    }
    const auto params =
        ethCallParams(caller, group.aggregator.aggregator, *calldata, group.aggregator.block);
    if (!params) {
        return std::unexpected{PreparationFailure{params.error()}};
    }
    return AggregatorValidationPlan{group, caller, *calldata, {"eth_call", *params}};
}

auto decodeAggregatorValidation(
    const AggregatorValidationPlan& plan,
    const rpc::codec::Reply& reply) -> std::expected<AggregatorValidationEvidence, Failure>
{
    if (plan.caller == zeroAddress || plan.request.method != "eth_call" ||
        plan.group.signature.size() > maxSignature) {
        return std::unexpected{Failure{Error::InvalidIdentity}};
    }
    const auto valid = validateAggregatorOperations(plan.group.operations, plan.group.aggregator);
    if (!valid) {
        return std::unexpected{Failure{valid.error()}};
    }
    const auto operationArray =
        encodePackedOperationArray(plan.group.operations, plan.group.aggregator);
    if (!operationArray) {
        return std::unexpected{Failure{operationArray.error()}};
    }
    constexpr std::size_t headSize = 2 * abiWordSize;
    std::vector<std::uint8_t> arguments(headSize);
    const auto arrayOffset = abiSizeWord(headSize);
    const auto signatureOffset = abiSizeWord(headSize + operationArray->size());
    std::ranges::copy(arrayOffset, arguments.begin());
    std::ranges::copy(
        signatureOffset, arguments.begin() + static_cast<std::ptrdiff_t>(abiWordSize));
    arguments.insert(arguments.end(), operationArray->begin(), operationArray->end());
    const auto appended = encodeDynamicBytes(arguments, plan.group.signature);
    if (!appended) {
        return std::unexpected{Failure{appended.error()}};
    }
    if (plan.calldata.size() < 4 ||
        !std::ranges::equal(std::span{plan.calldata}.subspan(4), arguments)) {
        return std::unexpected{Failure{Error::SnapshotMismatch}};
    }
    const auto params = ethCallParams(
        plan.caller, plan.group.aggregator.aggregator, plan.calldata, plan.group.aggregator.block);
    if (!params || *params != plan.request.params) {
        return std::unexpected{Failure{Error::SnapshotMismatch}};
    }
    const auto* success = std::get_if<rpc::codec::Success>(&reply);
    if (!success) {
        return std::unexpected{Failure{Error::SimulationUnsuccessful}};
    }
    const auto result = json::parse(success->json);
    if (!result) {
        return std::unexpected{Failure{result.error()}};
    }
    if (result->kind != json::Kind::String || result->text != "0x") {
        return std::unexpected{Failure{Error::InvalidResult}};
    }
    return AggregatorValidationEvidence{plan.group};
}

auto handleAggregatedOpsCalldata(
    std::span<const AggregatorValidationEvidence> groups,
    const core::Address& beneficiary,
    const crypto::KeccakProvider& keccak)
    -> std::expected<std::vector<std::uint8_t>, PreparationFailure>
{
    const auto arguments = encodeHandleAggregatedOpsArguments(groups, beneficiary);
    if (!arguments) {
        return std::unexpected{PreparationFailure{arguments.error()}};
    }
    constexpr std::string_view signature{
        "handleAggregatedOps(((address,uint256,bytes,bytes,bytes32,uint256,bytes32,bytes,bytes)[],address,bytes)[],address)"};
    const auto selector = functionSelector(signature, keccak);
    if (!selector) {
        return std::unexpected{PreparationFailure{selector.error()}};
    }
    const auto calldata = withSelector(*selector, *arguments);
    if (!calldata) {
        return std::unexpected{PreparationFailure{calldata.error()}};
    }
    return *calldata;
}

auto handleMixedAggregatedOpsCalldata(
    std::span<const AggregatorValidationEvidence> groups,
    std::span<const ExecutionSimulationPlan> ordinaryOperations,
    std::span<const rpc::codec::Reply> ordinaryReplies,
    const core::Address& beneficiary,
    const crypto::KeccakProvider& keccak)
    -> std::expected<std::vector<std::uint8_t>, Failure>
{
    if (groups.empty() || ordinaryOperations.empty() ||
        ordinaryOperations.size() != ordinaryReplies.size()) {
        return std::unexpected{Failure{Error::InvalidOperation}};
    }
    if (groups.size() >= maxAggregatorGroups ||
        ordinaryOperations.size() > maxAggregatorOperations) {
        return std::unexpected{Failure{Error::SizeLimit}};
    }
    for (std::size_t index{}; index < ordinaryOperations.size(); ++index) {
        const auto result =
            decodeEntryPointExecutionSimulation(ordinaryOperations[index], ordinaryReplies[index]);
        if (!result) {
            return std::unexpected{result.error()};
        }
        if (result->accountValidation.signatureFailed ||
            result->accountValidation.requiresAggregator ||
            result->paymasterValidation.signatureFailed ||
            result->paymasterValidation.requiresAggregator) {
            return std::unexpected{Failure{Error::InvalidSignature}};
        }
    }
    const auto arguments = encodeHandleAggregatedOpsArguments(groups, beneficiary, ordinaryOperations);
    if (!arguments) {
        return std::unexpected{Failure{arguments.error()}};
    }
    constexpr std::string_view signature{
        "handleAggregatedOps(((address,uint256,bytes,bytes,bytes32,uint256,bytes32,bytes,bytes)[],address,bytes)[],address)"};
    const auto selector = functionSelector(signature, keccak);
    if (!selector) {
        return std::unexpected{Failure{selector.error()}};
    }
    auto calldata = withSelector(*selector, *arguments);
    if (!calldata) {
        return std::unexpected{Failure{calldata.error()}};
    }
    return std::move(*calldata);
}

auto decodeLookup(const LookupPlan& plan, const rpc::codec::Success& result)
    -> std::expected<std::optional<LookupObservation>, Failure>
{
    if (!validVersion(plan.domain.version) || plan.domain.chainId == core::UInt256{} ||
        plan.domain.entryPoint == zeroAddress || plan.userOpHash == zeroHash ||
        plan.request.method != "eth_getUserOperationByHash" ||
        plan.request.params != "[\"" + plan.userOpHash.toHex() + "\"]") {
        return std::unexpected{Failure{Error::InvalidIdentity}};
    }
    const auto expected = json::parse(plan.expectedOperationJson);
    if (!expected || expected->kind != json::Kind::Object ||
        !json::field(*expected, "signature")) {
        return std::unexpected{Failure{Error::InvalidOperation}};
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
    const auto entry = addressField(*root, "entryPoint");
    if (!entry || *entry != plan.domain.entryPoint) {
        return std::unexpected{Failure{Error::IdentityMismatch}};
    }
    const auto* observed = json::field(*root, "userOperation");
    if (!observed || observed->kind != json::Kind::Object ||
        observed->children.size() != expected->children.size()) {
        return std::unexpected{Failure{Error::IdentityMismatch}};
    }
    // All snapshot fields are generated hex strings. Compare their decoded
    // nibbles without accepting alternative lengths or quantity spellings.
    for (const auto& field : expected->children) {
        const auto* actual = json::field(*observed, field.key);
        if (field.kind != json::Kind::String || !actual || actual->kind != json::Kind::String ||
            !field.text.starts_with("0x") || !actual->text.starts_with("0x") ||
            !std::ranges::equal(std::string_view{field.text}.substr(2),
                std::string_view{actual->text}.substr(2), [](char lhs, char rhs) {
                    const auto a = hexNibble(lhs);
                    const auto b = hexNibble(rhs);
                    return a && b && *a == *b;
                })) {
            return std::unexpected{Failure{Error::IdentityMismatch}};
        }
    }
    const auto* transaction = json::field(*root, "transactionHash");
    const auto* block = json::field(*root, "blockHash");
    const auto* height = json::field(*root, "blockNumber");
    if (!transaction || !block || !height) {
        return std::unexpected{Failure{Error::IncompleteInclusion}};
    }
    const bool transactionNull = transaction->kind == json::Kind::Null;
    const bool blockNull = block->kind == json::Kind::Null;
    const bool heightNull = height->kind == json::Kind::Null;
    if (transactionNull && blockNull && heightNull) {
        return LookupObservation{plan.userOpHash, plan.domain, std::nullopt};
    }
    if (transactionNull || blockNull || heightNull) {
        return std::unexpected{Failure{Error::IncompleteInclusion}};
    }
    const auto tx = hashField(*root, "transactionHash");
    const auto blockId = hashField(*root, "blockHash");
    const auto number = quantityField(*root, "blockNumber");
    if (!tx || !blockId || !number) {
        return std::unexpected{Failure{Error::InvalidResult}};
    }
    return LookupObservation{plan.userOpHash, plan.domain, Inclusion{*tx, *blockId, *number}};
}

auto reconcileRecovery(const LookupPlan& plan, const rpc::codec::Success& lookupResult,
    const rpc::codec::Success& receiptResult) -> std::expected<RecoveryObservation, Failure>
{
    auto lookup = decodeLookup(plan, lookupResult);
    if (!lookup) {
        return std::unexpected{lookup.error()};
    }
    const auto snapshot = json::parse(plan.expectedOperationJson);
    if (!snapshot || snapshot->kind != json::Kind::Object) {
        return std::unexpected{Failure{Error::InvalidOperation}};
    }
    const auto sender = addressField(*snapshot, "sender");
    const auto nonce = quantityField(*snapshot, "nonce");
    const auto paymaster = paymasterField(*snapshot);
    const auto signature = textField(*snapshot, "signature");
    if (!sender || !nonce || !paymaster || !signature) {
        return std::unexpected{Failure{Error::InvalidOperation}};
    }
    const auto signatureBytes = parseData(*signature);
    if (!signatureBytes || signatureBytes->empty() || signatureBytes->size() > maxSignature) {
        return std::unexpected{Failure{Error::InvalidSignature}};
    }
    const ReceiptIdentity identity{plan.domain.chainId, plan.userOpHash,
        plan.domain.entryPoint, *sender, *nonce, *paymaster};
    auto receipt = decodeReceipt(identity, receiptResult);
    if (!receipt) {
        return std::unexpected{receipt.error()};
    }
    if (*lookup && *receipt) {
        const auto& inclusion = (*lookup)->inclusion;
        const auto& observed = **receipt;
        if (!inclusion || inclusion->transactionHash != observed.transactionHash ||
            inclusion->blockHash != observed.blockHash ||
            inclusion->blockNumber != observed.blockNumber) {
            return std::unexpected{Failure{Error::IdentityMismatch}};
        }
    }
    return RecoveryObservation{std::move(*lookup), std::move(*receipt)};
}

PreparedOperation::PreparedOperation(std::shared_ptr<const State> state) noexcept
    : m_state{std::move(state)}
{
}

auto PreparedOperation::capture(const Domain& domain, const operation::PackedOperation& input,
    const std::optional<core::Address>& delegate, const crypto::KeccakProvider& provider)
    -> std::expected<PreparedOperation, PreparationFailure>
{
    auto json = wireOperation(domain, input, std::nullopt);
    if (!json) {
        return std::unexpected{PreparationFailure{json.error()}};
    }
    if (domain.version == Version::V07 && delegate) {
        return std::unexpected{PreparationFailure{Error::InvalidOperation}};
    }
    const auto hash = [&] {
        switch (domain.version) {
        case Version::V07:
            return operation::hashV07(input, domain.entryPoint, domain.chainId, provider);
        case Version::V08:
            return operation::hashV08(input, domain.entryPoint, domain.chainId, delegate, provider);
        case Version::V09:
            return operation::hashV09(input, domain.entryPoint, domain.chainId, delegate, provider);
        }
        return std::expected<core::Hash256, operation::Failure>{
            std::unexpected{operation::Failure{operation::Error::InvalidIdentity}}};
    }();
    if (!hash) {
        return std::unexpected{std::visit([](auto error) -> PreparationFailure {
            return error;
        }, hash.error())};
    }
    if (*hash == zeroHash) {
        return std::unexpected{PreparationFailure{Error::InvalidIdentity}};
    }
    // wireOperation already validates the nonempty paymaster prefix and address.
    const auto paymaster = input.paymasterAndData.empty() ? std::nullopt :
        std::optional{prefixAddress(input.paymasterAndData)};
    const ReceiptIdentity identity{domain.chainId, *hash, domain.entryPoint,
        input.sender, input.nonce, paymaster};
    return PreparedOperation{std::make_shared<const State>(
        State{domain, identity, delegate, std::move(*json)})};
}

auto PreparedOperation::domain() const noexcept -> Domain
{
    return m_state->domain;
}

auto PreparedOperation::digest() const noexcept -> core::Hash256
{
    return m_state->identity.userOpHash;
}

auto PreparedOperation::receiptIdentity() const noexcept -> ReceiptIdentity
{
    return m_state->identity;
}

auto PreparedOperation::delegate() const noexcept -> std::optional<core::Address>
{
    return m_state->delegate;
}

auto PreparedOperation::unsignedJson() const -> std::string
{
    return m_state->json;
}

bool PreparedOperation::sameCapture(const PreparedOperation& other) const noexcept
{
    return m_state == other.m_state;
}

auto reviewSponsorBudget(const PreparedOperation& prepared,
    const SponsorBudget& budget) -> std::expected<SponsorExposure, Failure>
{
    const auto domain = prepared.domain();
    const auto identity = prepared.receiptIdentity();
    const core::UInt256 zero{};
    if (budget.sender == zeroAddress || budget.paymaster == zeroAddress ||
        budget.maximumDeclaredGas == zero || budget.maximumFeePerGas == zero ||
        budget.maximumDeclaredGasCost == zero) {
        return std::unexpected{Failure{Error::InvalidBudget}};
    }
    if (domain.chainId != budget.domain.chainId ||
        domain.entryPoint != budget.domain.entryPoint ||
        domain.version != budget.domain.version || identity.sender != budget.sender ||
        identity.paymaster != budget.paymaster) {
        return std::unexpected{Failure{Error::SponsorMismatch}};
    }

    const auto snapshot = json::parse(prepared.unsignedJson());
    if (!snapshot) {
        return std::unexpected{Failure{snapshot.error()}};
    }
    constexpr std::array<std::string_view, 5> gasFields{
        "verificationGasLimit", "callGasLimit", "preVerificationGas",
        "paymasterVerificationGasLimit", "paymasterPostOpGasLimit"};
    core::UInt256 declaredGas{};
    for (const auto field : gasFields) {
        const auto gas = quantityField(*snapshot, field);
        if (!gas) {
            return std::unexpected{Failure{gas.error()}};
        }
        const auto sum = declaredGas.checkedAdd(*gas);
        if (!sum) {
            return std::unexpected{Failure{Error::CostOverflow}};
        }
        declaredGas = *sum;
    }

    const auto fee = quantityField(*snapshot, "maxFeePerGas");
    if (!fee) {
        return std::unexpected{Failure{fee.error()}};
    }
    if (declaredGas == zero || *fee == zero) {
        return std::unexpected{Failure{Error::InvalidBudget}};
    }
    if (!budget.maximumDeclaredGas.checkedSubtract(declaredGas) ||
        !budget.maximumFeePerGas.checkedSubtract(*fee)) {
        return std::unexpected{Failure{Error::BudgetExceeded}};
    }

    // Horner evaluation over the exact big-endian fee bits. Every
    // intermediate uses checked unsigned arithmetic; no widened-after-wrap
    // product or floating-point approximation.
    core::UInt256 cost{};
    for (const auto byte : fee->bytes()) {
        for (unsigned int bit{8}; bit != 0; --bit) {
            const auto doubled = cost.checkedAdd(cost);
            if (!doubled) {
                return std::unexpected{Failure{Error::CostOverflow}};
            }
            cost = *doubled;
            if ((static_cast<unsigned int>(byte) & (1U << (bit - 1U))) != 0U) {
                const auto increased = cost.checkedAdd(declaredGas);
                if (!increased) {
                    return std::unexpected{Failure{Error::CostOverflow}};
                }
                cost = *increased;
            }
        }
    }
    if (!budget.maximumDeclaredGasCost.checkedSubtract(cost)) {
        return std::unexpected{Failure{Error::BudgetExceeded}};
    }
    return SponsorExposure{declaredGas, *fee, cost};
}

auto reviewFinalSponsor(const PreparedOperation& requested,
    const PreparedOperation& candidate, const SponsorRequest& request,
    const rpc::codec::Success& result, std::string_view expectedContext,
    const SponsorBudget& budget) -> std::expected<SponsorExposure, Failure>
{
    const auto domain = requested.domain();
    const auto candidateDomain = candidate.domain();
    const auto identity = requested.receiptIdentity();
    if (!identity.paymaster || request.stage != SponsorStage::Final ||
        request.expectedPaymaster != *identity.paymaster ||
        candidateDomain.chainId != domain.chainId ||
        candidateDomain.entryPoint != domain.entryPoint ||
        candidateDomain.version != domain.version ||
        candidate.delegate() != requested.delegate()) {
        return std::unexpected{Failure{Error::SponsorMismatch}};
    }
    if (expectedContext.size() > maxContext) {
        return std::unexpected{Failure{Error::SizeLimit}};
    }
    const auto context = json::parse(expectedContext, 28, 4000);
    if (!context) {
        return std::unexpected{Failure{context.error()}};
    }
    if (context->kind != json::Kind::Object) {
        return std::unexpected{Failure{Error::InvalidResult}};
    }
    const auto originalJson = requested.unsignedJson();
    const auto expectedParams = "[" + originalJson + ",\"" + domain.entryPoint.toHex() +
        "\",\"" + domain.chainId.toQuantity() + "\"," + std::string{expectedContext} + "]";
    if (request.method != "pm_getPaymasterData" || request.params != expectedParams) {
        return std::unexpected{Failure{Error::SnapshotMismatch}};
    }
    const auto observed = decodeSponsor(request, result);
    if (!observed) {
        return std::unexpected{observed.error()};
    }
    const auto before = json::parse(originalJson);
    const auto after = json::parse(candidate.unsignedJson());
    if (!before || !after || before->kind != json::Kind::Object ||
        after->kind != json::Kind::Object || before->children.size() != after->children.size()) {
        return std::unexpected{Failure{Error::SnapshotMismatch}};
    }
    for (const auto& field : before->children) {
        const auto* actual = json::field(*after, field.key);
        if (!actual || actual->kind != json::Kind::String ||
            field.kind != json::Kind::String ||
            (field.key != "paymasterData" && field.text != actual->text)) {
            return std::unexpected{Failure{Error::SnapshotMismatch}};
        }
    }
    const auto data = textField(*after, "paymasterData");
    const auto verification = quantityField(*after, "paymasterVerificationGasLimit");
    const auto post = quantityField(*after, "paymasterPostOpGasLimit");
    if (!data || !verification || !post || *data != hexBytes(observed->data) ||
        (observed->verificationGasLimit && *observed->verificationGasLimit != *verification) ||
        (observed->postOpGasLimit && *observed->postOpGasLimit != *post)) {
        return std::unexpected{Failure{Error::SnapshotMismatch}};
    }
    return reviewSponsorBudget(candidate, budget);
}

SimulationEvidence::SimulationEvidence(const PreparedOperation& prepared,
    const BlockObservation& block) noexcept : m_prepared{prepared}, m_block{block}
{
}

auto SimulationEvidence::record(const PreparedOperation& prepared, const BlockObservation& block,
    SimulationOutcome outcome) noexcept -> std::expected<SimulationEvidence, Error>
{
    if (block.chainId != prepared.domain().chainId || block.hash == zeroHash) {
        return std::unexpected{Error::InvalidObservation};
    }
    if (outcome != SimulationOutcome::Succeeded) {
        return std::unexpected{Error::SimulationUnsuccessful};
    }
    return SimulationEvidence{prepared, block};
}

auto SimulationEvidence::record(const PreparedOperation& prepared,
    const SimulationPlan& plan, const rpc::codec::Reply& reply)
    -> std::expected<SimulationEvidence, Failure>
{
    const auto domain = prepared.domain();
    if (plan.domain.chainId != domain.chainId ||
        plan.domain.entryPoint != domain.entryPoint ||
        plan.domain.version != domain.version || plan.userOpHash != prepared.digest() ||
        plan.block.chainId != domain.chainId || plan.block.hash == zeroHash) {
        return std::unexpected{Failure{Error::IdentityMismatch}};
    }
    const auto outcome = decodeEntryPointSimulation(plan, reply);
    if (!outcome) {
        return std::unexpected{outcome.error()};
    }
    if (*outcome != SimulationOutcome::Succeeded) {
        return std::unexpected{Failure{Error::SimulationUnsuccessful}};
    }
    return SimulationEvidence{prepared, plan.block};
}

auto SimulationEvidence::prepared() const noexcept -> PreparedOperation
{
    return m_prepared;
}

auto SimulationEvidence::block() const noexcept -> BlockObservation
{
    return m_block;
}

ApprovedOperation::ApprovedOperation(const SimulationEvidence& evidence) noexcept
    : m_evidence{evidence}
{
}

auto ApprovedOperation::approve(const PreparedOperation& reviewed,
    const SimulationEvidence& evidence, const BlockObservation& current,
    ApprovalDecision decision) noexcept -> std::expected<ApprovedOperation, Error>
{
    if (!reviewed.sameCapture(evidence.prepared())) {
        return std::unexpected{Error::SnapshotMismatch};
    }
    if (decision != ApprovalDecision::Approve) {
        return std::unexpected{Error::NotApproved};
    }
    if (current != evidence.block()) {
        return std::unexpected{Error::BlockChanged};
    }
    return ApprovedOperation{evidence};
}

auto ApprovedOperation::prepared() const noexcept -> PreparedOperation
{
    return m_evidence.prepared();
}

auto ApprovedOperation::block() const noexcept -> BlockObservation
{
    return m_evidence.block();
}

auto ApprovedOperation::checkCurrent(const BlockObservation& current) const noexcept
    -> std::expected<void, Error>
{
    if (current != block()) {
        return std::unexpected{Error::BlockChanged};
    }
    return {};
}

auto directOwnerReadRequest(const PreparedOperation& prepared,
    const BlockObservation& block, const core::Address& expectedOwner)
    -> std::expected<DirectOwnerReadPlan, Failure>
{
    const auto domain = prepared.domain();
    const auto identity = prepared.receiptIdentity();
    if ((domain.version != Version::V08 && domain.version != Version::V09) ||
        prepared.delegate()) {
        return std::unexpected{Failure{Error::UnsupportedVersion}};
    }
    if (block.chainId != domain.chainId || block.hash == zeroHash ||
        expectedOwner == zeroAddress) {
        return std::unexpected{Failure{Error::InvalidObservation}};
    }
    const auto snapshot = json::parse(prepared.unsignedJson());
    if (!snapshot) {
        return std::unexpected{Failure{snapshot.error()}};
    }
    if (json::field(*snapshot, "factory") || json::field(*snapshot, "factoryData")) {
        return std::unexpected{Failure{Error::InvalidOperation}};
    }
    const auto call = [&block](const core::Address& target, std::string data) -> ReadRequest {
        return {"eth_call", "[{\"to\":\"" + target.toHex() + "\",\"data\":\"" +
            data + "\"},{\"blockHash\":\"" + block.hash.toHex() +
            "\",\"requireCanonical\":true}]"};
    };
    core::UInt256::Bytes key{};
    const auto nonce = identity.nonce.bytes();
    std::ranges::copy(std::span{nonce}.first<24>(), key.begin() + 8);
    core::UInt256::Bytes sender{};
    std::ranges::copy(identity.sender.bytes(), sender.begin() + 12);
    return DirectOwnerReadPlan{
        {domain, block, identity.sender, expectedOwner}, identity.nonce,
        call(identity.sender, "0x8da5cb5b"),
        call(identity.sender, "0xb0d691fe"),
        call(domain.entryPoint, "0x35567e1a" + hexBytes(sender).substr(2) +
            hexBytes(key).substr(2))};
}

auto decodeDirectOwnerRead(const DirectOwnerReadPlan& plan,
    const rpc::codec::Success& owner, const rpc::codec::Success& entryPoint,
    const rpc::codec::Success& keyedNonce) -> std::expected<DirectOwnerObservation, Failure>
{
    const auto& expected = plan.expected;
    if ((expected.domain.version != Version::V08 && expected.domain.version != Version::V09) ||
        expected.domain.chainId == core::UInt256{} ||
        expected.block.chainId != expected.domain.chainId || expected.block.hash == zeroHash ||
        expected.domain.entryPoint == zeroAddress || expected.account == zeroAddress ||
        expected.owner == zeroAddress) {
        return std::unexpected{Failure{Error::InvalidObservation}};
    }
    const auto word = [](const rpc::codec::Success& result)
        -> std::expected<core::Hash256::Bytes, Failure> {
        const auto decoded = json::parse(result.json);
        if (!decoded) {
            return std::unexpected{Failure{decoded.error()}};
        }
        if (decoded->kind != json::Kind::String) {
            return std::unexpected{Failure{Error::InvalidResult}};
        }
        const auto bytes = core::Hash256::fromHex(decoded->text);
        if (!bytes) {
            return std::unexpected{Failure{Error::InvalidResult}};
        }
        return bytes->bytes();
    };
    const auto matchesAddress = [&word](const rpc::codec::Success& result,
        const core::Address& address) -> std::expected<void, Failure> {
        const auto actual = word(result);
        if (!actual) {
            return std::unexpected{actual.error()};
        }
        core::UInt256::Bytes expectedWord{};
        std::ranges::copy(address.bytes(), expectedWord.begin() + 12);
        if (*actual != expectedWord) {
            return std::unexpected{Failure{Error::IdentityMismatch}};
        }
        return {};
    };
    if (const auto matched = matchesAddress(owner, expected.owner); !matched) {
        return std::unexpected{matched.error()};
    }
    if (const auto matched = matchesAddress(entryPoint, expected.domain.entryPoint); !matched) {
        return std::unexpected{matched.error()};
    }
    const auto nonce = word(keyedNonce);
    if (!nonce) {
        return std::unexpected{nonce.error()};
    }
    if (*nonce != plan.nonce.bytes()) {
        return std::unexpected{Failure{Error::IdentityMismatch}};
    }
    return expected;
}

auto directOwnerCodeReadRequest(const DirectOwnerObservation& observation,
    const core::Hash256& expectedRuntimeCodeHash)
    -> std::expected<DirectOwnerCodeReadPlan, Failure>
{
    if (observation.domain.chainId == core::UInt256{} ||
        observation.block.chainId != observation.domain.chainId ||
        observation.block.hash == zeroHash || observation.domain.entryPoint == zeroAddress ||
        observation.account == zeroAddress || observation.owner == zeroAddress ||
        expectedRuntimeCodeHash == zeroHash ||
        (observation.runtimeCodeHash != zeroHash &&
            observation.runtimeCodeHash != expectedRuntimeCodeHash)) {
        return std::unexpected{Failure{Error::InvalidObservation}};
    }
    return DirectOwnerCodeReadPlan{observation, expectedRuntimeCodeHash,
        {"eth_getCode", "[\"" + observation.account.toHex() +
            "\",{\"blockHash\":\"" + observation.block.hash.toHex() +
            "\",\"requireCanonical\":true}]"}};
}

auto decodeDirectOwnerCodeRead(const DirectOwnerCodeReadPlan& plan,
    const rpc::codec::Success& code, const crypto::KeccakProvider& keccak)
    -> std::expected<DirectOwnerObservation, CodeFailure>
{
    const auto expected = directOwnerCodeReadRequest(plan.expected,
        plan.expectedRuntimeCodeHash);
    if (!expected || expected->request.method != plan.request.method ||
        expected->request.params != plan.request.params) {
        return std::unexpected{CodeFailure{Error::InvalidObservation}};
    }
    const auto decoded = json::parse(code.json);
    if (!decoded) {
        return std::unexpected{CodeFailure{decoded.error()}};
    }
    if (decoded->kind != json::Kind::String) {
        return std::unexpected{CodeFailure{Error::InvalidResult}};
    }
    const auto bytes = parseData(decoded->text);
    if (!bytes) {
        return std::unexpected{CodeFailure{bytes.error()}};
    }
    if (bytes->empty() || bytes->size() > 24'576) {
        return std::unexpected{CodeFailure{Error::InvalidResult}};
    }
    const auto digest = keccak.digest(std::as_bytes(std::span{*bytes}));
    if (!digest) {
        return std::unexpected{CodeFailure{digest.error()}};
    }
    if (*digest != plan.expectedRuntimeCodeHash) {
        return std::unexpected{CodeFailure{Error::IdentityMismatch}};
    }
    auto observation = plan.expected;
    observation.runtimeCodeHash = *digest;
    return observation;
}

DirectOwnerVerifier::DirectOwnerVerifier(DirectOwnerObservation observation,
    std::reference_wrapper<const crypto::RecoveryProvider> recovery,
    std::reference_wrapper<const crypto::KeccakProvider> keccak) noexcept
    : m_observation{observation}, m_recovery{recovery}, m_keccak{keccak}
{
}

auto DirectOwnerVerifier::verify(const ApprovedOperation& approved,
    std::span<const std::uint8_t> signature) const
    -> std::expected<void, SignatureProviderError>
{
    const auto prepared = approved.prepared();
    const auto domain = prepared.domain();
    const auto& observed = m_observation;
    if ((domain.version != Version::V08 && domain.version != Version::V09) ||
        domain.version != observed.domain.version || domain.chainId != observed.domain.chainId ||
        domain.entryPoint != observed.domain.entryPoint || approved.block() != observed.block ||
        observed.account == zeroAddress || observed.owner == zeroAddress ||
        observed.runtimeCodeHash == zeroHash || prepared.delegate()) {
        return std::unexpected{SignatureProviderError::Rejected};
    }
    const auto snapshot = json::parse(prepared.unsignedJson());
    if (!snapshot || snapshot->kind != json::Kind::Object) {
        return std::unexpected{SignatureProviderError::Failed};
    }
    const auto sender = addressField(*snapshot, "sender");
    if (!sender || *sender != observed.account || json::field(*snapshot, "factory") ||
        json::field(*snapshot, "factoryData")) {
        return std::unexpected{SignatureProviderError::Rejected};
    }
    if (signature.size() != 65 || (signature.back() != 27 && signature.back() != 28)) {
        return std::unexpected{SignatureProviderError::Rejected};
    }
    const auto canonical = crypto::Signature::fromCompact(signature.first<64>(),
        static_cast<std::uint8_t>(signature.back() - 27));
    if (!canonical) {
        return std::unexpected{SignatureProviderError::Rejected};
    }
    const auto recovered = crypto::recoverAddress(m_recovery.get(), m_keccak.get(),
        prepared.digest(), *canonical);
    if (!recovered) {
        switch (recovered.error()) {
        case crypto::Error::ProviderUnavailable:
            return std::unexpected{SignatureProviderError::Unavailable};
        case crypto::Error::InvalidSignature:
        case crypto::Error::InvalidScalar:
        case crypto::Error::HighS:
        case crypto::Error::InvalidParity:
            return std::unexpected{SignatureProviderError::Rejected};
        default:
            return std::unexpected{SignatureProviderError::Failed};
        }
    }
    if (*recovered != observed.owner) {
        return std::unexpected{SignatureProviderError::Rejected};
    }
    return {};
}

SignedOperation::SignedOperation(const ApprovedOperation& approved, std::string signedJson)
    : m_approved{approved}, m_signedJson{std::move(signedJson)}
{
}

auto SignedOperation::request(const ApprovedOperation& approved, const BlockObservation& current,
    AccountSigner& signer, const AccountVerifier& verifier)
    -> std::expected<SignedOperation, SigningFailure>
{
    const auto check = approved.checkCurrent(current);
    if (!check) {
        return std::unexpected{SigningFailure{check.error()}};
    }
    const auto signature = signer.sign(approved);
    if (!signature) {
        return std::unexpected{SigningFailure{signature.error()}};
    }
    if (signature->empty() || signature->size() > maxSignature) {
        return std::unexpected{SigningFailure{Error::InvalidSignature}};
    }
    const auto verified = verifier.verify(approved, *signature);
    if (!verified) {
        return std::unexpected{SigningFailure{verified.error()}};
    }
    auto json = approved.prepared().unsignedJson();
    json.pop_back();
    appendField(json, "signature", hexBytes(*signature));
    json += '}';
    return SignedOperation{approved, std::move(json)};
}

auto SignedOperation::submission(const BlockObservation& current) const
    -> std::expected<SubmissionRequest, Error>
{
    const auto checked = m_approved.checkCurrent(current);
    if (!checked) {
        return std::unexpected{checked.error()};
    }
    const auto prepared = m_approved.prepared();
    return SubmissionRequest{"eth_sendUserOperation",
        "[" + m_signedJson + ",\"" + prepared.domain().entryPoint.toHex() + "\"]",
        prepared.digest()};
}

auto SignedOperation::lookup() const -> LookupPlan
{
    const auto prepared = m_approved.prepared();
    const auto hash = prepared.digest();
    return {{"eth_getUserOperationByHash", "[\"" + hash.toHex() + "\"]"},
        prepared.domain(), hash, m_signedJson, prepared.receiptIdentity(), {}};
}

auto SignedOperation::receiptIdentity() const noexcept -> ReceiptIdentity
{
    return m_approved.prepared().receiptIdentity();
}

auto decodeSubmission(const SubmissionRequest& request, const rpc::codec::Success& result)
    -> std::expected<core::Hash256, Failure>
{
    if (request.method != "eth_sendUserOperation" || request.expectedHash == zeroHash) {
        return std::unexpected{Failure{Error::InvalidOperation}};
    }
    const auto root = json::parse(result.json);
    if (!root) {
        return std::unexpected{Failure{root.error()}};
    }
    if (root->kind != json::Kind::String) {
        return std::unexpected{Failure{Error::InvalidResult}};
    }
    const auto hash = core::Hash256::fromHex(root->text);
    if (!hash || *hash != request.expectedHash) {
        return std::unexpected{Failure{Error::IdentityMismatch}};
    }
    return *hash;
}

}
