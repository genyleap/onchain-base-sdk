module;

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <span>
#include <string>
#include <string_view>

module onchain.identity.basenames;

import onchain.core;
import onchain.crypto;

namespace onchain::identity::basenames {

namespace {

auto validateName(std::string_view name) -> std::expected<void, crypto::Error>
{
    if (name.size() > maximumNameSize) {
        return std::unexpected{crypto::Error::SizeLimit};
    }
    if (name.empty()) {
        return {};
    }
    while (true) {
        const auto separator = name.find('.');
        const auto label = name.substr(0, separator);
        if (label.size() > maximumLabelSize) {
            return std::unexpected{crypto::Error::SizeLimit};
        }
        if (label.empty() || !std::ranges::all_of(label, [](char character) {
                return (character >= 'a' && character <= 'z') ||
                       (character >= '0' && character <= '9');
            })) {
            return std::unexpected{crypto::Error::InvalidInput};
        }
        if (separator == std::string_view::npos) {
            return {};
        }
        name.remove_prefix(separator + 1);
    }
}

}

auto normalizeAsciiName(std::string_view name) -> std::expected<std::string, crypto::Error>
{
    if (name.size() > maximumNameSize) {
        return std::unexpected{crypto::Error::SizeLimit};
    }
    std::string normalized{name};
    for (auto& character : normalized) {
        if (character >= 'A' && character <= 'Z') {
            character = static_cast<char>(character - 'A' + 'a');
        }
    }
    if (const auto valid = validateName(normalized); !valid) {
        return std::unexpected{valid.error()};
    }
    return normalized;
}

auto nameHash(std::string_view name, const crypto::KeccakProvider& provider)
    -> std::expected<core::Hash256, crypto::Error>
{
    const auto valid = validateName(name);
    if (!valid) {
        return std::unexpected{valid.error()};
    }
    core::Hash256 node{core::Hash256::Bytes{}};
    while (!name.empty()) {
        const auto separator = name.rfind('.');
        const auto label = separator == std::string_view::npos ? name : name.substr(separator + 1);
        const auto labelHash = provider.digest(std::as_bytes(std::span{label}));
        if (!labelHash) {
            return std::unexpected{labelHash.error()};
        }

        const auto parent = node.bytes();
        const auto child = labelHash->bytes();
        std::array<std::uint8_t, 64> pair{};
        std::ranges::copy(parent, pair.begin());
        std::ranges::copy(child, pair.begin() + parent.size());
        const auto next = provider.digest(std::as_bytes(std::span{pair}));
        if (!next) {
            return std::unexpected{next.error()};
        }
        node = *next;
        if (separator == std::string_view::npos) {
            break;
        }
        name = name.substr(0, separator);
    }
    return node;
}

auto coinType(const core::UInt256& chainId) -> std::expected<core::UInt256, crypto::Error>
{
    if (chainId == *core::UInt256::fromDecimal("8453")) {
        return *core::UInt256::fromQuantity("0x80002105");
    }
    if (chainId == *core::UInt256::fromDecimal("84532")) {
        return *core::UInt256::fromQuantity("0x80014a34");
    }
    return std::unexpected{crypto::Error::InvalidInput};
}

auto reverseNode(
    const core::Address& account,
    const core::UInt256& chainId,
    const crypto::KeccakProvider& provider) -> std::expected<core::Hash256, crypto::Error>
{
    const auto coin = coinType(chainId);
    if (!coin) {
        return std::unexpected{coin.error()};
    }
    auto name = account.toHex();
    name.erase(0, 2);
    name.append(".");
    name.append(coin->toQuantity().substr(2));
    name.append(".reverse");
    return nameHash(name, provider);
}

}
