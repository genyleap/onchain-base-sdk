#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <span>
#include <string>
#include <string_view>
#include <vector>

import onchain.core;
import onchain.encoding.abi;
import onchain.evm.contract;
import onchain.generated.sample;

namespace {

namespace core = onchain::core;
namespace abi = onchain::encoding::abi;
namespace contract = onchain::evm::contract;
namespace sample = onchain::generated::sample;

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
    abi::Word word{};
    std::ranges::copy(account.bytes(), word.begin() + 12);
    return word;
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

void appendWord(std::vector<std::uint8_t>& bytes, const abi::Word& word)
{
    bytes.insert(bytes.end(), word.begin(), word.end());
}

bool matches(
    const sample::PreparedCall& call,
    const contract::Target& target,
    std::array<std::uint8_t, 4> selector,
    std::initializer_list<abi::Word> words)
{
    std::vector<std::uint8_t> expected(selector.begin(), selector.end());
    for (const auto& word : words) {
        appendWord(expected, word);
    }
    return call && call->target.chainId == target.chainId &&
           call->target.address == target.address && call->calldata == expected;
}

int mainTests()
{
    const contract::Target target{chain(), address(1)};
    const auto owner = address(2);
    const auto recipient = address(3);
    const auto idOne = *core::UInt256::fromQuantity("0x1234");
    const auto idTwo = *core::UInt256::fromQuantity("0x5678");

    if (!matches(
            sample::transfer(target, recipient, idOne),
            target,
            {0xa9, 0x05, 0x9c, 0xbb},
            {addressWord(recipient), amountWord(idOne)}) ||
        !matches(
            sample::setApprovalForAll(target, recipient, true),
            target,
            {0xa2, 0x2c, 0xb4, 0x65},
            {addressWord(recipient), sizeWord(1)}) ||
        !matches(
            sample::foo_2fbebd38(target, idOne),
            target,
            {0x2f, 0xbe, 0xbd, 0x38},
            {amountWord(idOne)}) ||
        !matches(
            sample::foo_fdf80bda(target, recipient),
            target,
            {0xfd, 0xf8, 0x0b, 0xda},
            {addressWord(recipient)}) ||
        !matches(sample::totalSupply(target), target, {0x18, 0x16, 0x0d, 0xdd}, {})) {
        return 1;
    }

    const std::vector<core::Address> owners{owner, recipient};
    const std::vector<core::UInt256> ids{idOne, idTwo};
    auto batch = sample::balanceOfBatch(target, owners, ids);
    std::vector<std::uint8_t> expectedBatch{0x4e, 0x12, 0x73, 0xf4};
    appendWord(expectedBatch, sizeWord(64));
    appendWord(expectedBatch, sizeWord(160));
    appendWord(expectedBatch, sizeWord(2));
    appendWord(expectedBatch, addressWord(owner));
    appendWord(expectedBatch, addressWord(recipient));
    appendWord(expectedBatch, sizeWord(2));
    appendWord(expectedBatch, amountWord(idOne));
    appendWord(expectedBatch, amountWord(idTwo));
    if (!batch || batch->calldata != expectedBatch) {
        return 2;
    }

    const sample::Tuple_setPair_p0 pair{owner, idOne};
    if (!matches(
            sample::setPair(target, pair),
            target,
            {0x0b, 0x22, 0xdf, 0xe4},
            {addressWord(owner), amountWord(idOne)})) {
        return 3;
    }

    std::vector<std::uint8_t> data{0xaa, 0xbb};
    auto dynamic = sample::setData(target, recipient, data);
    std::vector<std::uint8_t> expectedData{0xec, 0xec, 0x2d, 0x16};
    appendWord(expectedData, addressWord(recipient));
    appendWord(expectedData, sizeWord(64));
    appendWord(expectedData, sizeWord(2));
    abi::Word dataWord{};
    dataWord[0] = 0xaa;
    dataWord[1] = 0xbb;
    appendWord(expectedData, dataWord);
    if (!dynamic || dynamic->calldata != expectedData) {
        return 4;
    }
    data.front() = 0;
    if (dynamic->calldata != expectedData) {
        return 5;
    }

    const std::string text{"Base SDK"};
    const auto textCall = sample::setText(target, text);
    std::vector<std::uint8_t> expectedText{0x5d, 0x3a, 0x1f, 0x9d};
    appendWord(expectedText, sizeWord(32));
    appendWord(expectedText, sizeWord(text.size()));
    abi::Word textWord{};
    for (std::size_t index{}; index < text.size(); ++index) {
        textWord[index] = static_cast<std::uint8_t>(text[index]);
    }
    appendWord(expectedText, textWord);
    if (!textCall || textCall->calldata != expectedText) {
        return 6;
    }

    using NestedPair = sample::Tuple_setNested_p0;
    const std::vector<std::vector<NestedPair>> groups{
        {NestedPair{owner, idOne}}, {NestedPair{recipient, idTwo}, NestedPair{owner, idTwo}}};
    const auto nested = sample::setNested(target, groups);
    std::vector<std::uint8_t> expectedNested{0x30, 0xfa, 0x4e, 0x65};
    appendWord(expectedNested, sizeWord(32));
    appendWord(expectedNested, sizeWord(64));
    appendWord(expectedNested, sizeWord(160));
    appendWord(expectedNested, sizeWord(1));
    appendWord(expectedNested, addressWord(owner));
    appendWord(expectedNested, amountWord(idOne));
    appendWord(expectedNested, sizeWord(2));
    appendWord(expectedNested, addressWord(recipient));
    appendWord(expectedNested, amountWord(idTwo));
    appendWord(expectedNested, addressWord(owner));
    appendWord(expectedNested, amountWord(idTwo));
    if (!nested || nested->calldata != expectedNested) {
        return 7;
    }

    const std::vector<std::uint8_t> excessiveData(abi::maximumEncodedSize + 1, 0x42);
    const auto rejectedData = sample::setData(target, recipient, excessiveData);
    if (rejectedData || rejectedData.error() != sample::Failure{abi::Error::SizeLimit}) {
        return 8;
    }

    const std::vector<core::Address> excessiveOwners(4096, owner);
    const std::vector<core::UInt256> excessiveIds(4096, idOne);
    const auto rejectedBatch = sample::balanceOfBatch(target, excessiveOwners, excessiveIds);
    if (rejectedBatch || rejectedBatch.error() != sample::Failure{abi::Error::SizeLimit}) {
        return 9;
    }

    abi::SignedWord signedValue{};
    const auto signedCall = sample::setSigned(target, signedValue);
    const std::array<std::uint8_t, 4> fixedBytes{0x01, 0x02, 0x03, 0x04};
    const auto fixedCall = sample::setFixed(target, fixedBytes);
    const std::array<std::uint8_t, 24> callback{};
    const auto callbackCall = sample::setCallback(target, callback);
    if (!signedCall || !fixedCall || !callbackCall) {
        return 10;
    }

    const std::vector<core::UInt256> fixedValues{idOne, idTwo};
    if (!sample::setFixedArray(target, fixedValues)) {
        return 11;
    }
    const std::vector<core::UInt256> invalidFixedValues{idOne};
    const auto invalidFixed = sample::setFixedArray(target, invalidFixedValues);
    if (invalidFixed || invalidFixed.error() != sample::Failure{abi::Error::InvalidType}) {
        return 12;
    }
    return 0;
}

}

int main()
{
    return mainTests();
}
