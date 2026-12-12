#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <initializer_list>
#include <span>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

import onchain.core;
import onchain.encoding.abi;
import onchain.evm.contract;
import onchain.evm.contract.erc20;

namespace {

namespace core = onchain::core;
namespace abi = onchain::encoding::abi;
namespace contract = onchain::evm::contract;
namespace erc20 = contract::erc20;

auto address(std::uint8_t marker) -> core::Address
{
    core::Address::Bytes bytes{};
    bytes.front() = marker;
    bytes.back() = static_cast<std::uint8_t>(marker + 1);
    return core::Address{bytes};
}

auto chain() -> core::UInt256
{
    return *core::UInt256::fromQuantity("0x2105");
}

auto addressWord(const core::Address& account) -> abi::Word
{
    abi::Word bytes{};
    std::ranges::copy(account.bytes(), bytes.begin() + 12);
    return bytes;
}

bool matches(
    const erc20::PreparedCall& result,
    const contract::Target& target,
    std::array<std::uint8_t, 4> selector,
    std::initializer_list<abi::Word> words)
{
    std::vector<std::uint8_t> expected(selector.begin(), selector.end());
    for (const auto& word : words) {
        expected.insert(expected.end(), word.begin(), word.end());
    }
    return result && result->target.chainId == target.chainId &&
           result->target.address == target.address && result->calldata == expected;
}

int calls()
{
    const contract::Target token{chain(), address(1)};
    const auto owner = address(2);
    const auto recipient = address(3);
    const auto spender = address(4);
    core::UInt256::Bytes full{};
    full.fill(0xff);
    const core::UInt256 amount{full};
    const abi::Word zero{};
    if (!matches(erc20::totalSupply(token), token, {0x18, 0x16, 0x0d, 0xdd}, {}) ||
        !matches(
            erc20::balanceOf(token, owner),
            token,
            {0x70, 0xa0, 0x82, 0x31},
            {addressWord(owner)}) ||
        !matches(
            erc20::allowance(token, owner, spender),
            token,
            {0xdd, 0x62, 0xed, 0x3e},
            {addressWord(owner), addressWord(spender)})) {
        return 1;
    }
    if (!matches(
            erc20::transfer(token, recipient, amount),
            token,
            {0xa9, 0x05, 0x9c, 0xbb},
            {addressWord(recipient), full}) ||
        !matches(
            erc20::transfer(token, recipient, core::UInt256{}),
            token,
            {0xa9, 0x05, 0x9c, 0xbb},
            {addressWord(recipient), zero}) ||
        !matches(
            erc20::approve(token, spender, amount),
            token,
            {0x09, 0x5e, 0xa7, 0xb3},
            {addressWord(spender), full}) ||
        !matches(
            erc20::transferFrom(token, owner, recipient, amount),
            token,
            {0x23, 0xb8, 0x72, 0xdd},
            {addressWord(owner), addressWord(recipient), full})) {
        return 2;
    }
    if (!matches(erc20::name(token), token, {0x06, 0xfd, 0xde, 0x03}, {}) ||
        !matches(erc20::symbol(token), token, {0x95, 0xd8, 0x9b, 0x41}, {}) ||
        !matches(erc20::decimals(token), token, {0x31, 0x3c, 0xe5, 0x67}, {})) {
        return 3;
    }
    const auto invalid = erc20::balanceOf({core::UInt256{}, token.address}, owner);
    if (invalid || invalid.error() != erc20::Failure{contract::Error::InvalidChain}) {
        return 4;
    }
    return 0;
}

int results()
{
    abi::Word word{};
    word.fill(0xff);
    if (erc20::decodeAmount(word) != core::UInt256{word} ||
        erc20::decodeAmount(std::span{word}.first<31>()) || erc20::decodeDecimals(word) ||
        erc20::decodeSuccess(word)) {
        return 10;
    }
    word.fill(0);
    const auto negative = erc20::decodeSuccess(word);
    if (!negative || *negative || erc20::decodeAmount(word) != core::UInt256{} ||
        erc20::decodeDecimals(word) != std::uint8_t{0} || erc20::decodeSuccess({})) {
        return 11;
    }
    word.back() = 1;
    if (erc20::decodeSuccess(word) != true) {
        return 12;
    }
    word.back() = 2;
    if (erc20::decodeSuccess(word)) {
        return 13;
    }
    word.back() = 255;
    if (erc20::decodeDecimals(word) != std::uint8_t{255}) {
        return 14;
    }
    word[30] = 1;
    word.back() = 0;
    if (erc20::decodeDecimals(word)) {
        return 15;
    }

    // Independent canonical ABI string fixture: offset, length, UTF-8 bytes, padding.
    std::array<std::uint8_t, 96> text{};
    text[31] = 32;
    text[63] = 4;
    text[64] = 'B';
    text[65] = 'a';
    text[66] = 's';
    text[67] = 'e';
    if (erc20::decodeText(text) != std::string{"Base"}) {
        return 16;
    }
    text[95] = 1;
    if (erc20::decodeText(text)) {
        return 17;
    }
    text[95] = 0;
    text[64] = 0xff;
    if (erc20::decodeText(text) || erc20::decodeText({}) ||
        erc20::decodeText(std::span{text}.first<64>())) {
        return 18;
    }
    std::array<std::uint8_t, 64> trailing{};
    if (erc20::decodeAmount(trailing) || erc20::decodeSuccess(trailing) ||
        erc20::decodeDecimals(trailing)) {
        return 19;
    }
    return 0;
}

int limits()
{
    const contract::Target token{chain(), address(1)};
    const std::array<std::uint8_t, 4> selector{1, 2, 3, 4};
    std::vector<std::uint8_t> bytes(abi::maximumEncodedSize, 0x42);
    const auto result = contract::bindCall(token, selector, bytes);
    if (!result || result->calldata.size() != abi::maximumEncodedSize + selector.size() ||
        !std::ranges::equal(std::span{result->calldata}.first<4>(), selector) ||
        !std::ranges::equal(std::span{result->calldata}.subspan(4), bytes)) {
        return 20;
    }
    bytes.front() = 0;
    if (result->calldata[4] != 0x42) {
        return 21;
    }
    bytes.resize(abi::maximumEncodedSize + 32);
    const auto oversized = contract::bindCall(token, selector, bytes);
    const auto unaligned = contract::bindCall(token, selector, std::span{bytes}.first<1>());
    const auto empty = contract::bindCall(token, selector, {});
    if (oversized || oversized.error() != contract::Error::SizeLimit || unaligned ||
        unaligned.error() != contract::Error::InvalidAlignment || !empty ||
        !std::ranges::equal(empty->calldata, selector)) {
        return 22;
    }
    return 0;
}

}

int main(int argc, char** argv)
{
    if (argc != 2) {
        return 100;
    }
    const std::string_view test{argv[1]};
    if (test == "calls") {
        return calls();
    }
    if (test == "results") {
        return results();
    }
    if (test == "limits") {
        return limits();
    }
    return 101;
}
