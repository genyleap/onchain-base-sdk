module;

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <optional>
#include <span>
#include <string_view>
#include <vector>

module onchain.evm.account.operation;

import onchain.core;
import onchain.crypto;

namespace onchain::evm::account::operation {

namespace {

constexpr std::size_t maxData = 128 * 1024;
constexpr std::size_t addressSize = 20;
constexpr std::size_t halfWord = 16;
constexpr std::size_t wordSize = 32;
constexpr std::size_t paymasterPrefix = addressSize + 2 * halfWord;

auto isZero(const core::Address& address) -> bool
{
    return address == core::Address{core::Address::Bytes{}};
}

auto validPrefix(std::span<const std::uint8_t> data, std::size_t minimum) -> bool
{
    return data.empty() ||
        (data.size() >= minimum &&
         std::ranges::any_of(data.first(addressSize), [](auto byte) { return byte != 0; }));
}

auto addressWord(const core::Address& address) -> core::UInt256::Bytes
{
    core::UInt256::Bytes word{};
    std::ranges::copy(address.bytes(), word.begin() + 12);
    return word;
}

auto digest(const crypto::KeccakProvider& provider, std::span<const std::uint8_t> input)
    -> std::expected<core::Hash256, Failure>
{
    const auto result = provider.digest(std::as_bytes(input));
    if (!result) {
        return std::unexpected{Failure{result.error()}};
    }
    return *result;
}

using Word = core::UInt256::Bytes;

struct CheckedGas final {
    GasPair gas;
    GasPair fees;
};

constexpr std::array<std::uint8_t, addressSize> delegationMarker{0x77, 0x02};
constexpr std::array<std::uint8_t, 8> signatureMagic{0x22, 0xe3, 0x25, 0xa2, 0x97, 0x43, 0x96, 0x56};
constexpr std::size_t signatureSuffixSize = signatureMagic.size() + 2;

auto validate(const PackedOperation& operation, const core::Address& entryPoint,
    const core::UInt256& chainId) -> std::expected<CheckedGas, Failure>
{
    if (operation.initCode.size() > maxData || operation.callData.size() > maxData ||
        operation.paymasterAndData.size() > maxData) {
        return std::unexpected{Failure{Error::SizeLimit}};
    }
    if (isZero(operation.sender) || isZero(entryPoint) || chainId == core::UInt256{} ||
        !validPrefix(operation.initCode, addressSize) ||
        !validPrefix(operation.paymasterAndData, paymasterPrefix)) {
        return std::unexpected{Failure{Error::InvalidIdentity}};
    }
    const auto gas = packGasPair(operation.verificationGasLimit, operation.callGasLimit);
    const auto fees = packGasPair(operation.maxPriorityFeePerGas, operation.maxFeePerGas);
    if (!gas || !fees) {
        return std::unexpected{Failure{Error::GasWidth}};
    }
    if (!operation.maxFeePerGas.checkedSubtract(operation.maxPriorityFeePerGas)) {
        return std::unexpected{Failure{Error::FeeOrder}};
    }
    return CheckedGas{*gas, *fees};
}

template<std::size_t Count>
auto encodeWords(const std::array<Word, Count>& words)
{
    std::array<std::uint8_t, Count * wordSize> encoded{};
    auto out = encoded.begin();
    for (const auto& word : words) {
        out = std::ranges::copy(word, out).out;
    }
    return encoded;
}

auto hashWords(const PackedOperation& operation, const CheckedGas& checked,
    std::span<const std::uint8_t> initCode, std::span<const std::uint8_t> paymasterData,
    bool hasInitOverride, const crypto::KeccakProvider& provider)
    -> std::expected<std::array<Word, 8>, Failure>
{
    const auto init = digest(provider, initCode);
    if (!init) {
        return std::unexpected{init.error()};
    }
    // The reference treats a zero override hash as absence.
    const auto initHash = hasInitOverride &&
            *init == core::Hash256{Word{}}
        ? digest(provider, operation.initCode)
        : init;
    if (!initHash) {
        return std::unexpected{initHash.error()};
    }
    const auto call = digest(provider, operation.callData);
    if (!call) {
        return std::unexpected{call.error()};
    }
    const auto paymaster = digest(provider, paymasterData);
    if (!paymaster) {
        return std::unexpected{paymaster.error()};
    }
    return std::array{addressWord(operation.sender), operation.nonce.bytes(), initHash->bytes(),
        call->bytes(), checked.gas, operation.preVerificationGas.bytes(), checked.fees,
        paymaster->bytes()};
}

auto digestText(const crypto::KeccakProvider& provider, std::string_view text)
    -> std::expected<core::Hash256, Failure>
{
    const auto result = provider.digest(std::as_bytes(std::span{text.data(), text.size()}));
    if (!result) {
        return std::unexpected{Failure{result.error()}};
    }
    return *result;
}

auto signatureLength(std::span<const std::uint8_t> data) -> std::expected<std::size_t, Failure>
{
    constexpr auto minimum = paymasterPrefix + signatureSuffixSize;
    if (data.size() < minimum ||
        !std::ranges::equal(data.last<signatureMagic.size()>(), signatureMagic)) {
        return std::size_t{0};
    }
    const auto length = data.subspan(data.size() - signatureSuffixSize, 2);
    const auto size = static_cast<std::size_t>(length.front()) * 256 + length.back();
    if (size > data.size() - minimum) {
        return std::unexpected{Failure{Error::InvalidPaymasterSignature}};
    }
    return size;
}

auto typedHash(const PackedOperation& operation, const core::Address& entryPoint,
    const core::UInt256& chainId, const std::optional<core::Address>& delegate,
    bool excludePaymasterSignature, const crypto::KeccakProvider& provider)
    -> std::expected<core::Hash256, Failure>
{
    const auto checked = validate(operation, entryPoint, chainId);
    if (!checked) {
        return std::unexpected{checked.error()};
    }
    const bool hasMarker = !operation.initCode.empty() &&
        std::ranges::equal(operation.initCode.first<addressSize>(), delegationMarker);
    if (hasMarker != delegate.has_value() || (delegate && isZero(*delegate))) {
        return std::unexpected{Failure{Error::DelegationMismatch}};
    }
    const auto sigLength = excludePaymasterSignature
        ? signatureLength(operation.paymasterAndData)
        : std::expected<std::size_t, Failure>{std::size_t{0}};
    if (!sigLength) {
        return std::unexpected{sigLength.error()};
    }

    auto initCode = operation.initCode;
    std::vector<std::uint8_t> delegated;
    if (delegate) {
        delegated.assign(initCode.begin(), initCode.end());
        std::ranges::copy(delegate->bytes(), delegated.begin());
        initCode = delegated;
    }

    auto paymasterData = operation.paymasterAndData;
    std::vector<std::uint8_t> signedPaymaster;
    if (*sigLength != 0) {
        const auto prefix = paymasterData.first(
            paymasterData.size() - *sigLength - signatureSuffixSize);
        signedPaymaster.reserve(prefix.size() + signatureMagic.size());
        signedPaymaster.insert(signedPaymaster.end(), prefix.begin(), prefix.end());
        signedPaymaster.insert(signedPaymaster.end(), signatureMagic.begin(), signatureMagic.end());
        paymasterData = signedPaymaster;
    }

    const auto fields = hashWords(operation, *checked, initCode, paymasterData,
        hasMarker, provider);
    if (!fields) {
        return std::unexpected{fields.error()};
    }
    const auto typeHash = digestText(provider,
        "PackedUserOperation(address sender,uint256 nonce,bytes initCode,bytes callData,"
        "bytes32 accountGasLimits,uint256 preVerificationGas,bytes32 gasFees,bytes paymasterAndData)");
    if (!typeHash) {
        return std::unexpected{typeHash.error()};
    }
    std::array<Word, 9> structWords{};
    structWords.front() = typeHash->bytes();
    std::ranges::copy(*fields, structWords.begin() + 1);
    const auto structHash = digest(provider, encodeWords(structWords));
    if (!structHash) {
        return std::unexpected{structHash.error()};
    }

    const auto domainType = digestText(provider,
        "EIP712Domain(string name,string version,uint256 chainId,address verifyingContract)");
    if (!domainType) {
        return std::unexpected{domainType.error()};
    }
    const auto name = digestText(provider, "ERC4337");
    if (!name) {
        return std::unexpected{name.error()};
    }
    const auto version = digestText(provider, "1");
    if (!version) {
        return std::unexpected{version.error()};
    }
    const std::array domainWords{domainType->bytes(), name->bytes(), version->bytes(),
        chainId.bytes(), addressWord(entryPoint)};
    const auto domain = digest(provider, encodeWords(domainWords));
    if (!domain) {
        return std::unexpected{domain.error()};
    }
    std::array<std::uint8_t, 2 + 2 * wordSize> bound{0x19, 0x01};
    std::ranges::copy(domain->bytes(), bound.begin() + 2);
    std::ranges::copy(structHash->bytes(), bound.begin() + 2 + wordSize);
    return digest(provider, bound);
}

}

auto packGasPair(const core::UInt256& high, const core::UInt256& low)
    -> std::expected<GasPair, Error>
{
    const auto highBytes = high.bytes();
    const auto lowBytes = low.bytes();
    const auto isNonzero = [](auto byte) { return byte != 0; };
    if (std::ranges::any_of(std::span{highBytes}.first<halfWord>(), isNonzero) ||
        std::ranges::any_of(std::span{lowBytes}.first<halfWord>(), isNonzero)) {
        return std::unexpected{Error::GasWidth};
    }
    GasPair result{};
    std::ranges::copy(std::span{highBytes}.last<halfWord>(), result.begin());
    std::ranges::copy(std::span{lowBytes}.last<halfWord>(), result.begin() + halfWord);
    return result;
}

auto packFactory(const core::Address& factory, std::span<const std::uint8_t> data)
    -> std::expected<std::vector<std::uint8_t>, Error>
{
    if (isZero(factory)) {
        return std::unexpected{Error::InvalidIdentity};
    }
    if (data.size() > maxData - addressSize) {
        return std::unexpected{Error::SizeLimit};
    }
    const auto bytes = factory.bytes();
    std::vector<std::uint8_t> result;
    result.reserve(addressSize + data.size());
    result.insert(result.end(), bytes.begin(), bytes.end());
    result.insert(result.end(), data.begin(), data.end());
    return result;
}

auto packPaymaster(
    const core::Address& paymaster,
    const core::UInt256& verificationGas,
    const core::UInt256& postOpGas,
    std::span<const std::uint8_t> data) -> std::expected<std::vector<std::uint8_t>, Error>
{
    if (isZero(paymaster)) {
        return std::unexpected{Error::InvalidIdentity};
    }
    if (data.size() > maxData - paymasterPrefix) {
        return std::unexpected{Error::SizeLimit};
    }
    const auto gas = packGasPair(verificationGas, postOpGas);
    if (!gas) {
        return std::unexpected{gas.error()};
    }
    const auto bytes = paymaster.bytes();
    std::vector<std::uint8_t> result;
    result.reserve(paymasterPrefix + data.size());
    result.insert(result.end(), bytes.begin(), bytes.end());
    result.insert(result.end(), gas->begin(), gas->end());
    result.insert(result.end(), data.begin(), data.end());
    return result;
}

auto hashV07(
    const UnsignedV07& operation,
    const core::Address& entryPoint,
    const core::UInt256& chainId,
    const crypto::KeccakProvider& provider) -> std::expected<core::Hash256, Failure>
{
    const auto checked = validate(operation, entryPoint, chainId);
    if (!checked) {
        return std::unexpected{checked.error()};
    }
    const auto words = hashWords(operation, *checked, operation.initCode,
        operation.paymasterAndData, false, provider);
    if (!words) {
        return std::unexpected{words.error()};
    }
    const auto inner = digest(provider, encodeWords(*words));
    if (!inner) {
        return std::unexpected{inner.error()};
    }
    const std::array domain{inner->bytes(), addressWord(entryPoint), chainId.bytes()};
    return digest(provider, encodeWords(domain));
}

auto packDelegatedInitCode(std::span<const std::uint8_t> data)
    -> std::expected<std::vector<std::uint8_t>, Error>
{
    return packFactory(core::Address{delegationMarker}, data);
}

auto hashV08(
    const PackedOperation& operation,
    const core::Address& entryPoint,
    const core::UInt256& chainId,
    const std::optional<core::Address>& delegate,
    const crypto::KeccakProvider& provider) -> std::expected<core::Hash256, Failure>
{
    return typedHash(operation, entryPoint, chainId, delegate, false, provider);
}

auto hashV09(
    const PackedOperation& operation,
    const core::Address& entryPoint,
    const core::UInt256& chainId,
    const std::optional<core::Address>& delegate,
    const crypto::KeccakProvider& provider) -> std::expected<core::Hash256, Failure>
{
    return typedHash(operation, entryPoint, chainId, delegate, true, provider);
}

}
