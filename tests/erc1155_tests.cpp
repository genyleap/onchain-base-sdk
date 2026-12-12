#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <initializer_list>
#include <span>
#include <string>
#include <string_view>
#include <vector>

import onchain.core;
import onchain.encoding.abi;
import onchain.evm.contract;
import onchain.evm.contract.erc1155;

namespace {

namespace core = onchain::core;
namespace abi = onchain::encoding::abi;
namespace contract = onchain::evm::contract;
namespace erc1155 = contract::erc1155;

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

auto sizeWord(std::size_t value) -> abi::Word
{
    abi::Word word{};
    for (std::size_t index{}; index < word.size(); ++index) {
        word[word.size() - 1 - index] = static_cast<std::uint8_t>(value & 0xffu);
        value >>= 8u;
    }
    return word;
}

bool matches(const erc1155::PreparedCall& result, const contract::Target& target,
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
    const auto operatorAddress = address(4);
    const core::UInt256 idOne = *core::UInt256::fromQuantity("0x11");
    const core::UInt256 idTwo = *core::UInt256::fromQuantity("0x22");
    const core::UInt256 amountOne = *core::UInt256::fromQuantity("0x1234");
    const core::UInt256 amountTwo = *core::UInt256::fromQuantity("0x5678");
    const abi::Word yes = sizeWord(1);
    const std::array interfaceId{
        std::uint8_t{0xd9}, std::uint8_t{0xb6}, std::uint8_t{0x7a}, std::uint8_t{0x26}};

    if (!matches(erc1155::balanceOf(token, owner, idOne), token,
                 {0x00, 0xfd, 0xd5, 0x8e},
                 {addressWord(owner), amountWord(idOne)})) {
        return 1;
    }
    if (!matches(erc1155::isApprovedForAll(token, owner, operatorAddress), token,
                 {0xe9, 0x85, 0xe9, 0xc5},
                 {addressWord(owner), addressWord(operatorAddress)})) {
        return 2;
    }
    if (!matches(erc1155::setApprovalForAll(token, operatorAddress, true), token,
                 {0xa2, 0x2c, 0xb4, 0x65}, {addressWord(operatorAddress), yes})) {
        return 3;
    }
    if (!matches(erc1155::uri(token, idOne), token, {0x0e, 0x89, 0x34, 0x1c},
                 {amountWord(idOne)})) {
        return 4;
    }
    if (!matches(erc1155::supportsInterface(token, interfaceId), token,
                 {0x01, 0xff, 0xc9, 0xa7},
                 {abi::Word{0xd9, 0xb6, 0x7a, 0x26}})) {
        return 5;
    }

    const std::array owners{owner, recipient};
    const std::array ids{idOne, idTwo};
    auto batch = erc1155::balanceOfBatch(token, owners, ids);
    if (!batch || batch->calldata.size() != 4 + 8 * 32 ||
        batch->calldata[4 + 31] != 64 || batch->calldata[4 + 63] != 160 ||
        batch->calldata[4 + 64 + 31] != 2 ||
        !std::ranges::equal(std::span{batch->calldata}.subspan(4 + 96, 32), addressWord(owner)) ||
        !std::ranges::equal(
            std::span{batch->calldata}.subspan(4 + 128, 32), addressWord(recipient)) ||
        batch->calldata[4 + 160 + 31] != 2) {
        return 2;
    }

    const std::array data{std::uint8_t{0xaa}, std::uint8_t{0xbb}};
    auto single = erc1155::safeTransferFrom(token, owner, recipient, idOne, amountOne, data);
    if (!single || single->calldata.size() != 4 + 5 * 32 + 64 ||
        single->calldata[3] != 0x2a || single->calldata[4 + 4 * 32 + 31] != 160 ||
        single->calldata[4 + 5 * 32 + 31] != 2 ||
        single->calldata[4 + 6 * 32] != 0xaa ||
        single->calldata[4 + 6 * 32 + 1] != 0xbb) {
        return 3;
    }

    auto batchTransfer = erc1155::safeBatchTransferFrom(token, owner, recipient, ids,
                                                        std::array{amountOne, amountTwo}, data);
    if (!batchTransfer || batchTransfer->calldata.size() != 4 + 13 * 32 ||
        !std::ranges::equal(std::span{batchTransfer->calldata}.subspan(4 + 2 * 32, 32),
                            sizeWord(160)) ||
        !std::ranges::equal(std::span{batchTransfer->calldata}.subspan(4 + 3 * 32, 32),
                            sizeWord(256)) ||
        !std::ranges::equal(std::span{batchTransfer->calldata}.subspan(4 + 4 * 32, 32),
                            sizeWord(352))) {
        return 4;
    }

    const auto invalid = erc1155::balanceOf({core::UInt256{}, token.address}, owner, idOne);
    if (invalid || invalid.error() != erc1155::Failure{contract::Error::InvalidChain}) {
        return 5;
    }
    return 0;
}

int results()
{
    abi::Word word{};
    word.fill(0xff);
    if (erc1155::decodeAmount(word) != core::UInt256{word} ||
        erc1155::decodeAmount(std::span{word}.first<31>()) ||
        erc1155::decodeSuccess(word)) {
        return 10;
    }
    word.fill(0);
    if (erc1155::decodeSuccess(word) != false) {
        return 11;
    }
    word.back() = 1;
    if (erc1155::decodeSuccess(word) != true) {
        return 12;
    }
    word.back() = 2;
    if (erc1155::decodeSuccess(word)) {
        return 13;
    }

    std::vector<std::uint8_t> encoded(128, 0);
    const auto offset = sizeWord(32);
    const auto count = sizeWord(2);
    const auto first = sizeWord(0x1234);
    const auto second = sizeWord(0x5678);
    std::ranges::copy(offset, encoded.begin());
    std::ranges::copy(count, encoded.begin() + 32);
    std::ranges::copy(first, encoded.begin() + 64);
    std::ranges::copy(second, encoded.begin() + 96);
    const auto decoded = erc1155::decodeAmounts(encoded);
    if (!decoded || *decoded != std::vector<core::UInt256>{
            *core::UInt256::fromQuantity("0x1234"), *core::UInt256::fromQuantity("0x5678")}) {
        return 14;
    }
    std::vector<std::uint8_t> empty(64, 0);
    std::ranges::copy(offset, empty.begin());
    if (erc1155::decodeAmounts(empty) != std::vector<core::UInt256>{}) {
        return 15;
    }
    encoded[31] = 64;
    if (erc1155::decodeAmounts(encoded)) {
        return 16;
    }
    encoded[31] = 32;
    encoded.push_back(0);
    if (erc1155::decodeAmounts(encoded)) {
        return 17;
    }
    std::vector<std::uint8_t> oversized(64 + erc1155::maximumBatchItems * 32 + 32, 0);
    std::ranges::copy(offset, oversized.begin());
    std::ranges::copy(sizeWord(erc1155::maximumBatchItems + 1), oversized.begin() + 32);
    const auto tooMany = erc1155::decodeAmounts(oversized);
    if (tooMany || tooMany.error() != abi::Error::SizeLimit) {
        return 21;
    }

    std::array<std::uint8_t, 96> text{};
    text[31] = 32;
    text[63] = 4;
    text[64] = 'B';
    text[65] = 'a';
    text[66] = 's';
    text[67] = 'e';
    if (erc1155::decodeText(text) != std::string{"Base"}) {
        return 18;
    }
    text[95] = 1;
    if (erc1155::decodeText(text)) {
        return 19;
    }
    text[95] = 0;
    text[64] = 0xff;
    return erc1155::decodeText(text) || erc1155::decodeText({}) ? 20 : 0;
}

int limits()
{
    const contract::Target token{chain(), address(1)};
    const auto owner = address(2);
    const auto recipient = address(3);
    const std::array oneId{core::UInt256{}};
    const std::array oneAmount{core::UInt256{}};
    const std::array noOwners{address(0)};
    const std::array noIds{core::UInt256{}};

    const auto mismatch = erc1155::balanceOfBatch(
        token, noOwners, std::span<const core::UInt256>{});
    if (mismatch || mismatch.error() != erc1155::Failure{erc1155::Error::MismatchedBatch}) {
        return 30;
    }
    std::vector<core::Address> tooManyOwners(erc1155::maximumBatchItems + 1, owner);
    std::vector<core::UInt256> tooManyIds(erc1155::maximumBatchItems + 1);
    const auto oversized = erc1155::balanceOfBatch(token, tooManyOwners, tooManyIds);
    if (oversized || oversized.error() != erc1155::Failure{erc1155::Error::SizeLimit}) {
        return 31;
    }
    const auto empty = erc1155::balanceOfBatch(
        token, std::span<const core::Address>{}, std::span<const core::UInt256>{});
    if (!empty || empty->calldata.size() != 4 + 4 * 32) {
        return 32;
    }
    const auto mismatchTransfer = erc1155::safeBatchTransferFrom(
        token, owner, recipient, noIds, std::span<const core::UInt256>{});
    if (mismatchTransfer ||
        mismatchTransfer.error() != erc1155::Failure{erc1155::Error::MismatchedBatch}) {
        return 33;
    }
    const auto tooManyTransfer = erc1155::safeBatchTransferFrom(
        token, owner, recipient, tooManyIds, tooManyIds);
    if (tooManyTransfer ||
        tooManyTransfer.error() != erc1155::Failure{erc1155::Error::SizeLimit}) {
        return 34;
    }

    std::vector<std::uint8_t> data{0x42};
    const auto result = erc1155::safeTransferFrom(token, owner, recipient, oneId.front(),
                                                  oneAmount.front(), data);
    if (!result || result->calldata[4 + 6 * 32] != 0x42) {
        return 35;
    }
    data.front() = 0;
    if (result->calldata[4 + 6 * 32] != 0x42) {
        return 36;
    }
    data.resize(abi::maximumEncodedSize + 1);
    const auto tooMuchData = erc1155::safeTransferFrom(
        token, owner, recipient, oneId.front(), oneAmount.front(), data);
    if (tooMuchData ||
        tooMuchData.error() != erc1155::Failure{abi::Error::SizeLimit}) {
        return 37;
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
