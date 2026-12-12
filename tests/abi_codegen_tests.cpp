#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <span>
#include <string>
#include <string_view>
#include <variant>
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

    const auto decodedTransfer = sample::decodeResult_transfer(sizeWord(1));
    if (!decodedTransfer || !*decodedTransfer) {
        return 13;
    }
    std::vector<std::uint8_t> amountResults{};
    appendWord(amountResults, sizeWord(32));
    appendWord(amountResults, sizeWord(2));
    appendWord(amountResults, amountWord(idOne));
    appendWord(amountResults, amountWord(idTwo));
    const auto decodedAmounts = sample::decodeResult_balanceOfBatch(amountResults);
    if (!decodedAmounts || *decodedAmounts != std::vector<core::UInt256>{idOne, idTwo}) {
        return 14;
    }

    std::vector<std::uint8_t> pairResult{};
    appendWord(pairResult, addressWord(owner));
    appendWord(pairResult, amountWord(idOne));
    const auto decodedPair = sample::decodeResult_getPair(pairResult);
    if (!decodedPair || decodedPair->owner != owner || decodedPair->id != idOne) {
        return 15;
    }

    std::vector<std::uint8_t> metadataResult{};
    appendWord(metadataResult, sizeWord(64));
    appendWord(metadataResult, addressWord(owner));
    appendWord(metadataResult, sizeWord(4));
    abi::Word nameWord{};
    nameWord[0] = 'B';
    nameWord[1] = 'a';
    nameWord[2] = 's';
    nameWord[3] = 'e';
    appendWord(metadataResult, nameWord);
    const auto decodedMetadata = sample::decodeResult_getMetadata(metadataResult);
    if (!decodedMetadata || decodedMetadata->name != "Base" || decodedMetadata->owner != owner) {
        return 16;
    }

    if (!sample::decodeResult_setPair(std::span<const std::uint8_t>{})) {
        return 17;
    }
    const std::array extraByte{std::uint8_t{0}};
    const auto unexpectedOutput = sample::decodeResult_setPair(extraByte);
    if (unexpectedOutput || unexpectedOutput.error() != abi::Error::TrailingData) {
        return 18;
    }
    const std::array<std::uint8_t, 31> truncated{};
    const auto truncatedOutput = sample::decodeResult_transfer(truncated);
    if (truncatedOutput || truncatedOutput.error() != abi::Error::Truncated) {
        return 19;
    }
    amountResults.push_back(0);
    const auto trailingArray = sample::decodeResult_balanceOfBatch(amountResults);
    if (trailingArray || trailingArray.error() != abi::Error::TrailingData) {
        return 20;
    }

    abi::Word signedResult{};
    signedResult.fill(0xff);
    const auto decodedSigned = sample::decodeResult_getSigned(signedResult);
    if (!decodedSigned || !std::ranges::all_of(decodedSigned->bytes, [](std::uint8_t byte) {
            return byte == 0xff;
        })) {
        return 21;
    }

    abi::Word fixedResult{};
    fixedResult[0] = 0xaa;
    fixedResult[1] = 0xbb;
    fixedResult[2] = 0xcc;
    fixedResult[3] = 0xdd;
    const auto decodedFixed = sample::decodeResult_getFixed(fixedResult);
    if (!decodedFixed || *decodedFixed != std::array<std::uint8_t, 4>{0xaa, 0xbb, 0xcc, 0xdd}) {
        return 22;
    }

    abi::Word callbackResult{};
    for (std::size_t index{}; index < 24; ++index) {
        callbackResult[index] = static_cast<std::uint8_t>(index + 1);
    }
    const auto decodedCallback = sample::decodeResult_getCallback(callbackResult);
    if (!decodedCallback) {
        return 23;
    }
    for (std::size_t index{}; index < 24; ++index) {
        if ((*decodedCallback)[index] != static_cast<std::uint8_t>(index + 1)) {
            return 24;
        }
    }

    std::vector<std::uint8_t> dynamicBytesResult{};
    appendWord(dynamicBytesResult, sizeWord(32));
    appendWord(dynamicBytesResult, sizeWord(4));
    abi::Word dynamicBytesWord{};
    dynamicBytesWord[0] = 'B';
    dynamicBytesWord[1] = 'a';
    dynamicBytesWord[2] = 's';
    dynamicBytesWord[3] = 'e';
    appendWord(dynamicBytesResult, dynamicBytesWord);
    const auto decodedBytes = sample::decodeResult_getData(dynamicBytesResult);
    if (!decodedBytes || *decodedBytes != std::vector<std::uint8_t>{'B', 'a', 's', 'e'}) {
        return 25;
    }

    std::vector<std::uint8_t> pairArrayResult{};
    appendWord(pairArrayResult, sizeWord(32));
    appendWord(pairArrayResult, sizeWord(2));
    appendWord(pairArrayResult, addressWord(owner));
    appendWord(pairArrayResult, amountWord(idOne));
    appendWord(pairArrayResult, addressWord(recipient));
    appendWord(pairArrayResult, amountWord(idTwo));
    const auto decodedPairs = sample::decodeResult_getPairs(pairArrayResult);
    if (!decodedPairs || decodedPairs->size() != 2 || (*decodedPairs)[0].owner != owner ||
        (*decodedPairs)[0].id != idOne || (*decodedPairs)[1].owner != recipient ||
        (*decodedPairs)[1].id != idTwo) {
        return 26;
    }
    return 0;
}

}

int main()
{
    return mainTests();
}
