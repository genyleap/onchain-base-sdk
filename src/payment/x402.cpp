module;

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <string>
#include <string_view>

module onchain.payment.x402;

import onchain.core;

namespace onchain::payment::x402 {

namespace {

using core::Address;

using core::UInt256;

constexpr std::size_t maximumResourceLength{2048};

constexpr std::size_t maximumDomainLength{128};

constexpr Address zeroAddress{Address::Bytes{}};

bool isBoundedText(std::string_view text, std::size_t maximum, char first)
{
    return !text.empty() && text.size() <= maximum &&
           std::ranges::all_of(text, [first](char ch) {
               return ch >= first && ch <= '~';
           });
}

bool isResource(std::string_view text)
{
    return isBoundedText(text, maximumResourceLength, '!');
}

bool isDomain(std::string_view text)
{
    return isBoundedText(text, maximumDomainLength, ' ');
}

auto networkChain(std::string_view network) -> std::expected<UInt256, Error>
{
    if (network == "eip155:8453") {
        return *UInt256::fromQuantity("0x2105");
    }
    if (network == "eip155:84532") {
        return *UInt256::fromQuantity("0x14a34");
    }
    return std::unexpected{Error::UnsupportedNetwork};
}

}

auto validate(const RequirementFields& fields, const Policy& policy)
    -> std::expected<Requirement, Error>
{
    if ((policy.chainId != *UInt256::fromQuantity("0x2105") &&
         policy.chainId != *UInt256::fromQuantity("0x14a34")) ||
        policy.asset == zeroAddress || policy.recipient == zeroAddress ||
        policy.maximumAmount == UInt256{} || policy.maximumTimeoutSeconds == 0 ||
        !isResource(policy.resource) || !isDomain(policy.domainName) ||
        !isDomain(policy.domainVersion)) {
        return std::unexpected{Error::InvalidPolicy};
    }
    if (fields.version != 2) {
        return std::unexpected{Error::UnsupportedVersion};
    }
    if (fields.scheme != "exact") {
        return std::unexpected{Error::UnsupportedScheme};
    }
    const auto chain = networkChain(fields.network);
    if (!chain) {
        return std::unexpected{chain.error()};
    }
    if (*chain != policy.chainId) {
        return std::unexpected{Error::ChainMismatch};
    }
    if (!isResource(fields.resource) || fields.resource != policy.resource) {
        return std::unexpected{Error::ResourceMismatch};
    }
    if (fields.assetTransferMethod && *fields.assetTransferMethod != "eip3009") {
        return std::unexpected{Error::UnsupportedTransferMethod};
    }
    if (fields.paymentFlow && *fields.paymentFlow != "authorization") {
        return std::unexpected{Error::UnsupportedPaymentFlow};
    }
    const auto asset = Address::fromHex(fields.asset);
    if (!asset || *asset == zeroAddress) {
        return std::unexpected{Error::InvalidAsset};
    }
    if (*asset != policy.asset) {
        return std::unexpected{Error::AssetMismatch};
    }
    const auto recipient = Address::fromHex(fields.payTo);
    if (!recipient || *recipient == zeroAddress) {
        return std::unexpected{Error::InvalidRecipient};
    }
    if (*recipient != policy.recipient) {
        return std::unexpected{Error::RecipientMismatch};
    }
    const auto amount = UInt256::fromDecimal(fields.amount);
    if (!amount || *amount == UInt256{}) {
        return std::unexpected{Error::InvalidAmount};
    }
    // Big-endian fixed-width bytes have unsigned numeric lexicographic order.
    if (amount->bytes() > policy.maximumAmount.bytes()) {
        return std::unexpected{Error::AmountExceedsLimit};
    }
    if (fields.maxTimeoutSeconds == 0 ||
        fields.maxTimeoutSeconds > policy.maximumTimeoutSeconds) {
        return std::unexpected{Error::InvalidTimeout};
    }
    if (!isDomain(fields.domainName) || !isDomain(fields.domainVersion) ||
        fields.domainName != policy.domainName || fields.domainVersion != policy.domainVersion) {
        return std::unexpected{Error::DomainMismatch};
    }
    return Requirement{
        .chainId = *chain,
        .asset = *asset,
        .recipient = *recipient,
        .amount = *amount,
        .maxTimeoutSeconds = static_cast<std::uint32_t>(fields.maxTimeoutSeconds),
        .resource = std::string{fields.resource},
        .domainName = std::string{fields.domainName},
        .domainVersion = std::string{fields.domainVersion}};
}

}
