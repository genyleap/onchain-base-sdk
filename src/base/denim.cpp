module;

#include <array>
#include <cstdint>
#include <expected>
#include <limits>
#include <optional>
#include <string>
#include <string_view>

module onchain.base.denim;

import onchain.core;
import onchain.evm.events;
import onchain.evm.events.rpc;
import onchain.rpc.codec;

namespace onchain::base::denim {

namespace {

namespace codec = onchain::rpc::codec;
constexpr core::Hash256 zeroHash{core::Hash256::Bytes{}};
constexpr std::uint64_t millisecondsPerSecond{1000};
constexpr std::uint64_t blockInterval{200};

auto supported(const core::UInt256& chain) -> bool
{
    return chain == core::UInt256::fromQuantity("0x2105").value() ||
        chain == core::UInt256::fromQuantity("0x14a34").value();
}

auto quantity64(std::string_view text) -> std::optional<std::uint64_t>
{
    const auto quantity = core::UInt256::fromQuantity(text);
    if (!quantity) {
        return std::nullopt;
    }
    const auto bytes = quantity->bytes();
    for (std::size_t i = 0; i < 24; ++i) {
        if (bytes[i] != 0) {
            return std::nullopt;
        }
    }
    std::uint64_t result{};
    for (std::size_t i = 24; i < bytes.size(); ++i) {
        result = (result << 8u) | bytes[i];
    }
    return result;
}

auto validTime(const TimedHeader& header) noexcept -> bool
{
    if (!header.timestampMilliseconds) {
        return true;
    }
    const auto milliseconds = *header.timestampMilliseconds;
    return milliseconds / millisecondsPerSecond == header.timestampSeconds &&
        milliseconds % blockInterval == 0;
}

}

auto decodeHeader(const core::UInt256& chain, const codec::Success& result)
    -> std::expected<TimedHeader, Failure>
{
    if (!supported(chain)) {
        return std::unexpected{Failure{Error::UnsupportedChain}};
    }
    const auto header = evm::events::rpc::decodeHeader(chain, result);
    if (!header) {
        return std::unexpected{Failure{header.error()}};
    }
    if (header->position.hash == zeroHash ||
        (header->position.number != 0 && header->parentHash == zeroHash)) {
        return std::unexpected{Failure{Error::InvalidIdentity}};
    }
    constexpr std::array secondsKey{std::string_view{"timestamp"}};
    constexpr std::array millisecondsKey{std::string_view{"timestampMs"}};
    const auto seconds = codec::projectStrings(result, secondsKey);
    const auto milliseconds = codec::projectOptionalStrings(result, millisecondsKey);
    if (!seconds) {
        return std::unexpected{Failure{seconds.error()}};
    }
    if (!milliseconds) {
        return std::unexpected{Failure{milliseconds.error()}};
    }
    const auto whole = quantity64(seconds->front());
    if (!whole) {
        return std::unexpected{Failure{Error::InvalidTimestamp}};
    }
    std::optional<std::uint64_t> full;
    if (milliseconds->front()) {
        full = quantity64(*milliseconds->front());
        if (!full) {
            return std::unexpected{Failure{Error::InvalidTimestamp}};
        }
    }
    const TimedHeader observed{*header, *whole, full};
    if (!validTime(observed)) {
        return std::unexpected{Failure{Error::InvalidTimestamp}};
    }
    return observed;
}

auto validateAdjacent(const TimedHeader& parent, const TimedHeader& child)
    noexcept -> std::expected<void, Error>
{
    const auto& a = parent.header.position;
    const auto& b = child.header.position;
    if (!supported(a.chainId) || a.chainId != b.chainId ||
        a.hash == zeroHash || b.hash == zeroHash || a.hash == b.hash) {
        return std::unexpected{Error::InvalidIdentity};
    }
    if (b.number <= a.number || b.number - a.number != 1 ||
        child.header.parentHash != a.hash) {
        return std::unexpected{Error::NonAdjacent};
    }
    if (!validTime(parent) || !validTime(child)) {
        return std::unexpected{Error::InvalidTimestamp};
    }
    if (!parent.timestampMilliseconds || !child.timestampMilliseconds) {
        return std::unexpected{Error::MissingMilliseconds};
    }
    const auto first = *parent.timestampMilliseconds;
    const auto second = *child.timestampMilliseconds;
    if (second <= first || second - first != blockInterval) {
        return std::unexpected{Error::InvalidCadence};
    }
    return {};
}

auto subscribeHeads() -> Request
{
    return {"eth_subscribe", "[\"newHeads\"]"};
}

auto latestBlock() -> Request
{
    return {"eth_getBlockByNumber", "[\"latest\",false]"};
}

auto blockByHash(const core::Hash256& hash) -> std::expected<Request, Error>
{
    if (hash == zeroHash) {
        return std::unexpected{Error::InvalidIdentity};
    }
    return Request{"eth_getBlockByHash", "[\"" + hash.toHex() + "\",false]"};
}

}
