#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <span>
#include <string_view>
#include <variant>
#include <vector>

import onchain.core;
import onchain.crypto;
import onchain.evm.account.operation;

namespace {

namespace core = onchain::core;
namespace crypto = onchain::crypto;
namespace operation = onchain::evm::account::operation;

auto quantity(std::string_view text) -> core::UInt256
{
    return core::UInt256::fromDecimal(text).value();
}

auto address(std::uint8_t marker) -> core::Address
{
    core::Address::Bytes bytes{};
    bytes.fill(marker);
    return core::Address{bytes};
}

auto packing() -> int
{
    const auto max = *core::UInt256::fromQuantity("0xffffffffffffffffffffffffffffffff");
    const auto wide = *core::UInt256::fromQuantity("0x100000000000000000000000000000000");
    const auto pair = operation::packGasPair(max, quantity("1"));
    if (!pair || !std::ranges::all_of(std::span{*pair}.first<16>(),
                      [](auto byte) { return byte == 0xff; }) ||
        pair->back() != 1 ||
        !std::ranges::all_of(std::span{*pair}.subspan(16, 15),
            [](auto byte) { return byte == 0; }) ||
        operation::packGasPair(wide, {}) || operation::packGasPair({}, wide)) {
        return 1;
    }
    constexpr std::array<std::uint8_t, 2> data{0x12, 0x34};
    const auto init = operation::packFactory(address(0x33), data);
    const auto sponsor = operation::packPaymaster(address(0x44), quantity("300"),
        quantity("400"), data);
    if (!init || init->size() != 22 || init->front() != 0x33 ||
        (*init)[19] != 0x33 || (*init)[20] != 0x12 || init->back() != 0x34 ||
        !sponsor || sponsor->size() != 54 || sponsor->front() != 0x44 ||
        (*sponsor)[19] != 0x44 || (*sponsor)[34] != 1 || (*sponsor)[35] != 44 ||
        (*sponsor)[50] != 1 || (*sponsor)[51] != 144 || (*sponsor)[52] != 0x12 ||
        sponsor->back() != 0x34) {
        return 2;
    }
    const std::vector<std::uint8_t> large(128 * 1024);
    if (operation::packFactory(address(0), data) ||
        operation::packFactory(address(1), large) ||
        operation::packPaymaster(address(0), {}, {}, data) ||
        operation::packPaymaster(address(1), wide, {}, data) ||
        operation::packPaymaster(address(1), {}, {}, large) ||
        !operation::packFactory(address(1), std::span{large}.first(large.size() - 20)) ||
        !operation::packPaymaster(address(1), {}, {},
            std::span{large}.first(large.size() - 52))) {
        return 3;
    }
    return 0;
}

class RecordingHash final : public crypto::KeccakProvider {
public:
    mutable std::vector<std::vector<std::uint8_t>> inputs;
    std::size_t failAt{};

    auto digest(std::span<const std::byte> bytes) const
        -> std::expected<core::Hash256, crypto::Error> override
    {
        auto& input = inputs.emplace_back();
        for (const auto byte : bytes) {
            input.push_back(std::to_integer<std::uint8_t>(byte));
        }
        if (inputs.size() == failAt) {
            return std::unexpected{crypto::Error::ProviderFailure};
        }
        core::Hash256::Bytes result{};
        result.fill(static_cast<std::uint8_t>(inputs.size()));
        return core::Hash256{result};
    }
};

auto sample() -> operation::UnsignedV07
{
    static constexpr std::array<std::uint8_t, 2> call{0xab, 0xcd};
    return {address(0x11), quantity("7"), {}, call, quantity("100000"),
        quantity("200000"), quantity("50000"), quantity("100"), quantity("200"), {}};
}

auto hash() -> int
{
    auto op = sample();
    constexpr std::array<std::uint8_t, 1> data{0x99};
    const auto sponsor = operation::packPaymaster(address(0x44), quantity("300"),
        quantity("400"), data);
    const auto init = operation::packFactory(address(0x33), data);
    if (!sponsor || !init) {
        return 4;
    }
    op.initCode = *init;
    op.paymasterAndData = *sponsor;
    RecordingHash provider;
    const auto result = operation::hashV07(op, address(0x22), quantity("8453"), provider);
    if (!result || provider.inputs.size() != 5 || provider.inputs[0] != *init ||
        provider.inputs[1] != std::vector<std::uint8_t>{0xab, 0xcd} ||
        provider.inputs[2] != *sponsor || provider.inputs[3].size() != 256 ||
        provider.inputs[4].size() != 96) {
        return 5;
    }
    // Independent ABI word layout fixture: address, nonce, three dynamic hashes,
    // high/low gas words, full pre-verification gas, and chain/entrypoint domain.
    std::vector<std::uint8_t> expected(256);
    std::fill_n(expected.begin() + 12, 20, 0x11);
    expected[63] = 7;
    std::fill_n(expected.begin() + 64, 32, 1);
    std::fill_n(expected.begin() + 96, 32, 2);
    expected[141] = 1;
    expected[142] = 0x86;
    expected[143] = 0xa0;
    expected[157] = 3;
    expected[158] = 0x0d;
    expected[159] = 0x40;
    expected[190] = 0xc3;
    expected[191] = 0x50;
    expected[207] = 100;
    expected[223] = 200;
    std::fill_n(expected.begin() + 224, 32, 3);
    std::vector<std::uint8_t> domain(96);
    std::fill_n(domain.begin(), 32, 4);
    std::fill_n(domain.begin() + 44, 20, 0x22);
    domain[94] = 0x21;
    domain[95] = 0x05;
    core::Hash256::Bytes digest{};
    digest.fill(5);
    if (provider.inputs[3] != expected || provider.inputs[4] != domain ||
        *result != core::Hash256{digest}) {
        return 6;
    }
    RecordingHash noSponsor;
    const auto plain = operation::hashV07(sample(), address(0x22), quantity("8453"), noSponsor);
    if (!plain || noSponsor.inputs.size() != 5 || !noSponsor.inputs[0].empty() ||
        !noSponsor.inputs[2].empty()) {
        return 7;
    }
    return 0;
}

auto rejection() -> int
{
    auto op = sample();
    RecordingHash provider;
    const auto chain = quantity("8453");
    const auto entry = address(0x22);
    if (operation::hashV07(op, address(0), chain, provider) ||
        operation::hashV07(op, entry, {}, provider)) {
        return 8;
    }
    op.maxPriorityFeePerGas = quantity("201");
    const auto invalid = operation::hashV07(op, entry, chain, provider);
    if (invalid || invalid.error() != operation::Failure{operation::Error::FeeOrder} ||
        !provider.inputs.empty()) {
        return 9;
    }
    op = sample();
    constexpr std::array<std::uint8_t, 51> truncated{};
    op.paymasterAndData = truncated;
    if (operation::hashV07(op, entry, chain, provider) || !provider.inputs.empty()) {
        return 10;
    }
    for (std::size_t step = 1; step <= 5; ++step) {
        RecordingHash failing;
        failing.failAt = step;
        const auto result = operation::hashV07(sample(), entry, chain, failing);
        if (result || result.error() != operation::Failure{crypto::Error::ProviderFailure} ||
            failing.inputs.size() != step) {
            return 11;
        }
    }
    const auto marker = operation::packDelegatedInitCode({});
    if (!marker || marker->size() != 20 || marker->front() != 0x77 ||
        (*marker)[1] != 0x02 ||
        !std::ranges::all_of(std::span{*marker}.subspan(2),
            [](auto byte) { return byte == 0; })) {
        return 14;
    }
    op = sample();
    const auto mismatch = operation::hashV08(op, entry, chain, address(0x55), provider);
    if (mismatch || mismatch.error() != operation::Failure{operation::Error::DelegationMismatch}) {
        return 15;
    }
    op.initCode = *marker;
    const auto missing = operation::hashV09(op, entry, chain, {}, provider);
    const auto zero = operation::hashV09(op, entry, chain, address(0), provider);
    if (missing || zero ||
        missing.error() != operation::Failure{operation::Error::DelegationMismatch} ||
        zero.error() != operation::Failure{operation::Error::DelegationMismatch}) {
        return 16;
    }
    op = sample();
    constexpr std::array<std::uint8_t, 2> shortMarker{0x77, 0x02};
    op.initCode = shortMarker;
    if (operation::hashV08(op, entry, chain, address(0x55), provider)) {
        return 17;
    }
    const auto paymaster = operation::packPaymaster(address(0x44), {}, {}, {});
    if (!paymaster) {
        return 18;
    }
    auto malformed = *paymaster;
    malformed.insert(malformed.end(), {0, 1, 0x22, 0xe3, 0x25, 0xa2, 0x97, 0x43, 0x96, 0x56});
    op = sample();
    op.paymasterAndData = malformed;
    const auto invalidSuffix = operation::hashV09(op, entry, chain, {}, provider);
    if (invalidSuffix ||
        invalidSuffix.error() != operation::Failure{operation::Error::InvalidPaymasterSignature} ||
        !provider.inputs.empty()) {
        return 19;
    }
    if (!operation::hashV08(op, entry, chain, {}, provider)) {
        return 20;
    }
    for (std::size_t step = 1; step <= 10; ++step) {
        RecordingHash failing;
        failing.failAt = step;
        const auto result = operation::hashV09(sample(), entry, chain, {}, failing);
        if (result || result.error() != operation::Failure{crypto::Error::ProviderFailure} ||
            failing.inputs.size() != step) {
            return 21;
        }
    }
    return 0;
}

}

auto main(int argc, char** argv) -> int
{
    if (argc != 2) {
        return 12;
    }
    const std::string_view mode{argv[1]};
    if (mode == "packing") {
        return packing();
    }
    if (mode == "hash") {
        return hash();
    }
    if (mode == "rejection") {
        return rejection();
    }
    return 13;
}
