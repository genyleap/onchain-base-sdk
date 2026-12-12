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
import onchain.evm.contract.erc721;

namespace {

namespace core = onchain::core;
namespace abi = onchain::encoding::abi;
namespace contract = onchain::evm::contract;
namespace erc721 = contract::erc721;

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

auto amountWord(const core::UInt256& amount) -> abi::Word
{
    return amount.bytes();
}

bool matches(
    const erc721::PreparedCall& result,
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

auto sizeWord(std::uint8_t value) -> abi::Word
{
    abi::Word word{};
    word.back() = value;
    return word;
}

int calls()
{
    const contract::Target token{chain(), address(1)};
    const auto owner = address(2);
    const auto recipient = address(3);
    const auto approved = address(4);
    const core::UInt256 tokenId = *core::UInt256::fromQuantity("0x123456789abcdef");
    const abi::Word yes = sizeWord(1);
    const std::array interfaceId{
        std::uint8_t{0x80}, std::uint8_t{0xac}, std::uint8_t{0x58}, std::uint8_t{0xcd}};
    const abi::Word interfaceWord{0x80, 0xac, 0x58, 0xcd};

    if (!matches(
            erc721::balanceOf(token, owner),
            token,
            {0x70, 0xa0, 0x82, 0x31},
            {addressWord(owner)}) ||
        !matches(
            erc721::ownerOf(token, tokenId),
            token,
            {0x63, 0x52, 0x21, 0x1e},
            {amountWord(tokenId)}) ||
        !matches(
            erc721::getApproved(token, tokenId),
            token,
            {0x08, 0x18, 0x12, 0xfc},
            {amountWord(tokenId)}) ||
        !matches(
            erc721::isApprovedForAll(token, owner, approved),
            token,
            {0xe9, 0x85, 0xe9, 0xc5},
            {addressWord(owner), addressWord(approved)})) {
        return 1;
    }
    if (!matches(
            erc721::transferFrom(token, owner, recipient, tokenId),
            token,
            {0x23, 0xb8, 0x72, 0xdd},
            {addressWord(owner), addressWord(recipient), amountWord(tokenId)}) ||
        !matches(
            erc721::safeTransferFrom(token, owner, recipient, tokenId),
            token,
            {0x42, 0x84, 0x2e, 0x0e},
            {addressWord(owner), addressWord(recipient), amountWord(tokenId)}) ||
        !matches(
            erc721::approve(token, approved, tokenId),
            token,
            {0x09, 0x5e, 0xa7, 0xb3},
            {addressWord(approved), amountWord(tokenId)}) ||
        !matches(
            erc721::setApprovalForAll(token, approved, true),
            token,
            {0xa2, 0x2c, 0xb4, 0x65},
            {addressWord(approved), yes})) {
        return 2;
    }
    if (!matches(erc721::name(token), token, {0x06, 0xfd, 0xde, 0x03}, {}) ||
        !matches(erc721::symbol(token), token, {0x95, 0xd8, 0x9b, 0x41}, {}) ||
        !matches(
            erc721::tokenUri(token, tokenId),
            token,
            {0xc8, 0x7b, 0x56, 0xdd},
            {amountWord(tokenId)}) ||
        !matches(
            erc721::supportsInterface(token, interfaceId),
            token,
            {0x01, 0xff, 0xc9, 0xa7},
            {interfaceWord})) {
        return 3;
    }

    const std::array data{std::uint8_t{0xaa}, std::uint8_t{0xbb}};
    auto dynamic = erc721::safeTransferFrom(token, owner, recipient, tokenId, data);
    if (!dynamic || dynamic->calldata.size() != 4 + 5 * 32 + 32 || dynamic->calldata[3] != 0xde ||
        dynamic->calldata[4 + 3 * 32 + 31] != 128 || dynamic->calldata[4 + 4 * 32 + 31] != 2 ||
        dynamic->calldata[4 + 5 * 32] != 0xaa || dynamic->calldata[4 + 5 * 32 + 1] != 0xbb) {
        return 4;
    }

    const auto invalid = erc721::ownerOf({core::UInt256{}, token.address}, tokenId);
    if (invalid || invalid.error() != erc721::Failure{contract::Error::InvalidChain}) {
        return 5;
    }
    return 0;
}

int results()
{
    abi::Word word{};
    word.fill(0xff);
    if (erc721::decodeAmount(word) != core::UInt256{word} ||
        erc721::decodeAmount(std::span{word}.first<31>())) {
        return 10;
    }
    word.fill(0);
    const auto zeroAddress = erc721::decodeAddress(word);
    const core::Address::Bytes zeroBytes{};
    if (!zeroAddress || *zeroAddress != core::Address{zeroBytes} ||
        erc721::decodeSuccess(word) != false) {
        return 11;
    }
    word[12] = 1;
    word.back() = 0x42;
    core::Address::Bytes addressBytes{};
    std::ranges::copy(std::span{word}.last<20>(), addressBytes.begin());
    if (erc721::decodeAddress(word) != core::Address{addressBytes}) {
        return 12;
    }
    word[0] = 1;
    if (erc721::decodeAddress(word)) {
        return 13;
    }
    word.fill(0);
    word.back() = 1;
    if (erc721::decodeSuccess(word) != true) {
        return 14;
    }
    word.back() = 2;
    if (erc721::decodeSuccess(word)) {
        return 15;
    }

    std::array<std::uint8_t, 96> text{};
    text[31] = 32;
    text[63] = 4;
    text[64] = 'B';
    text[65] = 'a';
    text[66] = 's';
    text[67] = 'e';
    if (erc721::decodeText(text) != std::string{"Base"}) {
        return 16;
    }
    text[95] = 1;
    if (erc721::decodeText(text)) {
        return 17;
    }
    text[95] = 0;
    text[64] = 0xff;
    if (erc721::decodeText(text) || erc721::decodeText({}) ||
        erc721::decodeText(std::span{text}.first<64>())) {
        return 18;
    }
    return 0;
}

int limits()
{
    const contract::Target token{chain(), address(1)};
    const auto owner = address(2);
    const auto recipient = address(3);
    const core::UInt256 tokenId{};
    std::vector<std::uint8_t> data{0x42, 0x43};
    const auto result = erc721::safeTransferFrom(token, owner, recipient, tokenId, data);
    if (!result || result->calldata[4 + 5 * 32] != 0x42) {
        return 20;
    }
    data.front() = 0;
    if (result->calldata[4 + 5 * 32] != 0x42) {
        return 21;
    }
    data.resize(abi::maximumEncodedSize + 1);
    const auto oversized = erc721::safeTransferFrom(token, owner, recipient, tokenId, data);
    if (oversized || oversized.error() != erc721::Failure{abi::Error::SizeLimit}) {
        return 22;
    }
    const std::array<std::uint8_t, 4> interfaceId{};
    const auto valid = erc721::supportsInterface(token, interfaceId);
    return valid ? 0 : 23;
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
