module;

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <span>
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
    const auto init = digest(provider, operation.initCode);
    if (!init) {
        return std::unexpected{init.error()};
    }
    const auto call = digest(provider, operation.callData);
    if (!call) {
        return std::unexpected{call.error()};
    }
    const auto paymaster = digest(provider, operation.paymasterAndData);
    if (!paymaster) {
        return std::unexpected{paymaster.error()};
    }
    const std::array words{
        addressWord(operation.sender), operation.nonce.bytes(), init->bytes(), call->bytes(),
        *gas, operation.preVerificationGas.bytes(), *fees, paymaster->bytes()};
    std::array<std::uint8_t, 8 * wordSize> encoded{};
    auto out = encoded.begin();
    for (const auto& word : words) {
        out = std::ranges::copy(word, out).out;
    }
    const auto inner = digest(provider, encoded);
    if (!inner) {
        return std::unexpected{inner.error()};
    }
    const std::array domain{inner->bytes(), addressWord(entryPoint), chainId.bytes()};
    std::array<std::uint8_t, 3 * wordSize> bound{};
    auto next = bound.begin();
    for (const auto& word : domain) {
        next = std::ranges::copy(word, next).out;
    }
    return digest(provider, bound);
}

}
