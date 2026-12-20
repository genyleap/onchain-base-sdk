#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <span>
#include <string>
#include <string_view>
#include <vector>

import onchain.core;
import onchain.crypto;
import onchain.payment.x402;
import onchain.payment.x402.authorization;
import onchain.payment.x402.digest;

namespace {

namespace core = onchain::core;
namespace crypto = onchain::crypto;
namespace x402 = onchain::payment::x402;
namespace auth = x402::authorization;
namespace digest = x402::digest;

auto prepared() -> std::expected<auth::PreparedAuthorization, auth::Failure>
{
    const x402::Policy policy{.chainId = *core::UInt256::fromDecimal("84532"),
        .asset = *core::Address::fromHex("0x0000000000000000000000000000000000000011"),
        .recipient = *core::Address::fromHex("0x0000000000000000000000000000000000000022"),
        .maximumAmount = *core::UInt256::fromDecimal("10000"),
        .maximumTimeoutSeconds = 60,
        .resource = "https://example.invalid/test",
        .domainName = "Fixture Token",
        .domainVersion = "1"};
    const auto payer = *core::Address::fromHex("0x0000000000000000000000000000000000000033");
    return auth::PreparedAuthorization::capture({.chainId = policy.chainId,
                                                    .asset = policy.asset,
                                                    .recipient = policy.recipient,
                                                    .amount = policy.maximumAmount,
                                                    .maxTimeoutSeconds = policy.maximumTimeoutSeconds,
                                                    .resource = std::string{policy.resource},
                                                    .domainName = std::string{policy.domainName},
                                                    .domainVersion = std::string{policy.domainVersion}},
        {.payer = payer,
            .nonce =
                *core::Hash256::fromHex("0x0000000000000000000000000000000000000000000000000000000000000001"),
            .validAfter = 970,
            .validBefore = 1060},
        {.requirement = policy, .expectedPayer = payer, .nowUnixSeconds = 1000, .maximumBackdateSeconds = 30});
}

class RecordingProvider final : public crypto::KeccakProvider {
public:
    explicit RecordingProvider(std::size_t failAt = 0) : m_failAt(failAt)
    {
    }

    auto digest(std::span<const std::byte> bytes) const -> std::expected<core::Hash256, crypto::Error> override
    {
        inputs.emplace_back(bytes.begin(), bytes.end());
        if (inputs.size() == m_failAt) {
            return std::unexpected{crypto::Error::ProviderFailure};
        }
        core::Hash256::Bytes output{};
        output.fill(static_cast<std::uint8_t>(inputs.size()));
        return core::Hash256{output};
    }

    mutable std::vector<std::vector<std::byte>> inputs;

private:
    std::size_t m_failAt{};
};

std::string hex(std::span<const std::byte> bytes)
{
    constexpr std::string_view digits{"0123456789abcdef"};
    std::string result;
    for (const auto value : bytes) {
        const auto byte = std::to_integer<unsigned>(value);
        result += digits[byte >> 4];
        result += digits[byte & 15];
    }
    return result;
}

bool textEquals(std::span<const std::byte> bytes, std::string_view value)
{
    return std::ranges::equal(bytes, std::as_bytes(std::span{value.data(), value.size()}));
}

int encoding()
{
    const auto input = prepared();
    if (!input) {
        return 1;
    }
    const RecordingProvider provider;
    const auto result = digest::derive(*input, provider);
    const auto& calls = provider.inputs;
    if (!result || calls.size() != 7 ||
        !textEquals(
            calls[0], "EIP712Domain(string name,string version,uint256 chainId,address verifyingContract)") ||
        !textEquals(calls[1], "Fixture Token") || !textEquals(calls[2], "1") ||
        !textEquals(calls[4],
            "TransferWithAuthorization(address from,address to,uint256 value,uint256 validAfter,uint256 validBefore,bytes32 nonce)")) {
        return 2;
    }
    const auto pad = [](std::string_view value) {
        return std::string(64 - value.size(), '0') + std::string{value};
    };
    const auto filled = [](char digit) {
        std::string result;
        for (std::size_t index{}; index < 32; ++index) {
            result += '0';
            result += digit;
        }
        return result;
    };
    return hex(calls[3]) == filled('1') + filled('2') + filled('3') + pad("14a34") + pad("11") &&
                   hex(calls[5]) == filled('5') + pad("33") + pad("22") + pad("2710") + pad("3ca") +
                                        pad("424") + pad("1") &&
                   hex(calls[6]) == "1901" + filled('4') + filled('6') &&
                   result->domainSeparator.toHex() == "0x" + filled('4') &&
                   result->structHash.toHex() == "0x" + filled('6') &&
                   result->value.toHex() == "0x" + filled('7')
               ? 0
               : 3;
}

int failures()
{
    const auto input = prepared();
    if (!input) {
        return 1;
    }
    for (std::size_t stage{1}; stage <= 7; ++stage) {
        const RecordingProvider provider{stage};
        const auto result = digest::derive(*input, provider);
        if (result || result.error() != crypto::Error::ProviderFailure || provider.inputs.size() != stage) {
            return 2;
        }
    }
    return 0;
}

}

int main(int argc, char** argv)
{
    if (argc != 2) {
        return 2;
    }
    const std::string_view name{argv[1]};
    if (name == "encoding") {
        return encoding();
    }
    if (name == "failures") {
        return failures();
    }
    return 2;
}
