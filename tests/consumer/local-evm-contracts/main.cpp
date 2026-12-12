#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <cstdio>
#include <optional>
#include <print>
#include <string>
#include <string_view>
#include <vector>

import onchain.core;
import onchain.encoding.abi;
import onchain.evm.contract;
import onchain.evm.contract.erc721;
import onchain.evm.contract.erc1155;

namespace {

namespace core = onchain::core;
namespace abi = onchain::encoding::abi;
namespace contract = onchain::evm::contract;
namespace erc721 = onchain::evm::contract::erc721;
namespace erc1155 = onchain::evm::contract::erc1155;

auto exchange(std::string_view request) -> std::optional<std::string>
{
    std::println("{}", request);
    if (std::fflush(stdout) != 0) {
        return std::nullopt;
    }
    std::string reply;
    constexpr std::size_t maximumReply{4 * 1024 * 1024};
    while (reply.size() < maximumReply) {
        const auto character = std::fgetc(stdin);
        if (character == EOF) {
            return std::nullopt;
        }
        if (character == '\n') {
            return reply;
        }
        reply.push_back(static_cast<char>(character));
    }
    return std::nullopt;
}

template <typename Bytes>
auto toHex(const Bytes& bytes) -> std::string
{
    constexpr std::string_view digits{"0123456789abcdef"};
    std::string result{"0x"};
    result.reserve(2 + bytes.size() * 2);
    for (const auto byte : bytes) {
        result.push_back(digits[byte >> 4u]);
        result.push_back(digits[byte & 0x0fu]);
    }
    return result;
}

auto fromHex(std::string_view text) -> std::optional<std::vector<std::uint8_t>>
{
    if (!text.starts_with("0x") || (text.size() - 2) % 2 != 0) {
        return std::nullopt;
    }
    const auto digit = [](char value) -> int {
        if (value >= '0' && value <= '9') {
            return value - '0';
        }
        if (value >= 'a' && value <= 'f') {
            return value - 'a' + 10;
        }
        if (value >= 'A' && value <= 'F') {
            return value - 'A' + 10;
        }
        return -1;
    };
    std::vector<std::uint8_t> bytes{};
    bytes.reserve((text.size() - 2) / 2);
    for (std::size_t index{2}; index < text.size(); index += 2) {
        const auto high = digit(text[index]);
        const auto low = digit(text[index + 1]);
        if (high < 0 || low < 0) {
            return std::nullopt;
        }
        bytes.push_back(static_cast<std::uint8_t>((high << 4) | low));
    }
    return bytes;
}

auto install(
    std::array<std::uint8_t, 4> selector,
    std::size_t calldataSize,
    const std::vector<std::uint8_t>& response) -> bool
{
    const auto request =
        "SET " + toHex(selector) + " " + std::to_string(calldataSize) + " " + toHex(response);
    const auto result = exchange(request);
    return result && *result == "OK";
}

template <typename Prepared>
auto execute(const Prepared& prepared) -> std::optional<std::vector<std::uint8_t>>
{
    if (!prepared) {
        return std::nullopt;
    }
    const auto response = exchange("CALL " + toHex(prepared->calldata));
    return response ? fromHex(*response) : std::nullopt;
}

auto addressWord(const core::Address& address) -> abi::Word
{
    abi::Word word{};
    const auto bytes = address.bytes();
    std::ranges::copy(bytes, word.begin() + 12);
    return word;
}

auto amountWord(const core::UInt256& amount) -> abi::Word
{
    return amount.bytes();
}

auto bytesOf(const abi::Word& word) -> std::vector<std::uint8_t>
{
    return {word.begin(), word.end()};
}

auto textResult(std::string_view text) -> std::vector<std::uint8_t>
{
    std::vector<std::uint8_t> result(64 + ((text.size() + 31) / 32) * 32, 0);
    result[31] = 32;
    result[63] = static_cast<std::uint8_t>(text.size());
    for (std::size_t index{}; index < text.size(); ++index) {
        result[64 + index] = static_cast<std::uint8_t>(text[index]);
    }
    return result;
}

auto amountsResult(const core::UInt256& first, const core::UInt256& second)
    -> std::vector<std::uint8_t>
{
    std::vector<std::uint8_t> result(128, 0);
    result[31] = 32;
    result[63] = 2;
    const auto firstWord = amountWord(first);
    const auto secondWord = amountWord(second);
    std::ranges::copy(firstWord, result.begin() + 64);
    std::ranges::copy(secondWord, result.begin() + 96);
    return result;
}

auto runErc721(const contract::Target& token) -> int
{
    const auto owner = core::Address::fromHex("0x0000000000000000000000000000000000000002");
    const auto operatorAddress =
        core::Address::fromHex("0x0000000000000000000000000000000000000003");
    const auto tokenId = core::UInt256::fromQuantity("0x1234");
    const auto balance = core::UInt256::fromQuantity("0x2a");
    const auto approved = core::UInt256::fromQuantity("0x1");
    if (!owner || !operatorAddress || !tokenId || !balance || !approved) {
        return 10;
    }

    const std::array balanceSelector{
        std::uint8_t{0x70}, std::uint8_t{0xa0}, std::uint8_t{0x82}, std::uint8_t{0x31}};
    const auto balanceCall = erc721::balanceOf(token, *owner);
    const auto balanceResponse = bytesOf(amountWord(*balance));
    if (!balanceCall || !install(balanceSelector, balanceCall->calldata.size(), balanceResponse)) {
        return 11;
    }
    const auto balanceBytes = execute(balanceCall);
    const auto decodedBalance =
        balanceBytes
            ? erc721::decodeAmount(*balanceBytes)
            : std::expected<core::UInt256, abi::Error>{std::unexpected{abi::Error::Truncated}};
    if (!decodedBalance || *decodedBalance != *balance) {
        return 12;
    }

    const std::array ownerSelector{
        std::uint8_t{0x63}, std::uint8_t{0x52}, std::uint8_t{0x21}, std::uint8_t{0x1e}};
    const auto ownerCall = erc721::ownerOf(token, *tokenId);
    const auto ownerResponse = addressWord(*owner);
    if (!ownerCall || !install(ownerSelector, ownerCall->calldata.size(), bytesOf(ownerResponse))) {
        return 13;
    }
    const auto ownerBytes = execute(ownerCall);
    const auto decodedOwner =
        ownerBytes
            ? erc721::decodeAddress(*ownerBytes)
            : std::expected<core::Address, abi::Error>{std::unexpected{abi::Error::Truncated}};
    if (!decodedOwner || *decodedOwner != *owner) {
        return 14;
    }

    const std::array approvalSelector{
        std::uint8_t{0xe9}, std::uint8_t{0x85}, std::uint8_t{0xe9}, std::uint8_t{0xc5}};
    const auto approvalCall = erc721::isApprovedForAll(token, *owner, *operatorAddress);
    const auto trueWord = amountWord(*approved);
    if (!approvalCall ||
        !install(approvalSelector, approvalCall->calldata.size(), bytesOf(trueWord))) {
        return 15;
    }
    const auto approvalBytes = execute(approvalCall);
    const auto decodedApproval =
        approvalBytes ? erc721::decodeSuccess(*approvalBytes)
                      : std::expected<bool, abi::Error>{std::unexpected{abi::Error::Truncated}};
    if (!decodedApproval || !*decodedApproval) {
        return 16;
    }

    const std::array nameSelector{
        std::uint8_t{0x06}, std::uint8_t{0xfd}, std::uint8_t{0xde}, std::uint8_t{0x03}};
    const auto nameCall = erc721::name(token);
    if (!nameCall || !install(nameSelector, nameCall->calldata.size(), textResult("Base"))) {
        return 17;
    }
    const auto nameBytes = execute(nameCall);
    const auto decodedName =
        nameBytes ? erc721::decodeText(*nameBytes)
                  : std::expected<std::string, abi::Error>{std::unexpected{abi::Error::Truncated}};
    if (!decodedName || *decodedName != "Base") {
        return 18;
    }

    const std::array transferSelector{
        std::uint8_t{0x23}, std::uint8_t{0xb8}, std::uint8_t{0x72}, std::uint8_t{0xdd}};
    const auto transferCall = erc721::transferFrom(token, *owner, *operatorAddress, *tokenId);
    if (!transferCall || !install(transferSelector, transferCall->calldata.size(), {})) {
        return 19;
    }
    const auto transferBytes = execute(transferCall);
    if (!transferBytes || !transferBytes->empty()) {
        return 20;
    }

    const std::array interfaceId{
        std::uint8_t{0x80}, std::uint8_t{0xac}, std::uint8_t{0x58}, std::uint8_t{0xcd}};
    const std::array interfaceSelector{
        std::uint8_t{0x01}, std::uint8_t{0xff}, std::uint8_t{0xc9}, std::uint8_t{0xa7}};
    const auto interfaceCall = erc721::supportsInterface(token, interfaceId);
    if (!interfaceCall ||
        !install(interfaceSelector, interfaceCall->calldata.size(), bytesOf(trueWord))) {
        return 21;
    }
    const auto interfaceBytes = execute(interfaceCall);
    const auto decodedInterface =
        interfaceBytes ? erc721::decodeSuccess(*interfaceBytes)
                       : std::expected<bool, abi::Error>{std::unexpected{abi::Error::Truncated}};
    return decodedInterface && *decodedInterface ? 0 : 22;
}

auto runErc1155(const contract::Target& token) -> int
{
    const auto owner = core::Address::fromHex("0x0000000000000000000000000000000000000002");
    const auto recipient = core::Address::fromHex("0x0000000000000000000000000000000000000003");
    const auto id = core::UInt256::fromQuantity("0x11");
    const auto first = core::UInt256::fromQuantity("0x7");
    const auto second = core::UInt256::fromQuantity("0x8");
    const auto approved = core::UInt256::fromQuantity("0x1");
    if (!owner || !recipient || !id || !first || !second || !approved) {
        return 30;
    }

    const std::array balanceSelector{
        std::uint8_t{0x00}, std::uint8_t{0xfd}, std::uint8_t{0xd5}, std::uint8_t{0x8e}};
    const auto balanceCall = erc1155::balanceOf(token, *owner, *id);
    const auto firstWord = amountWord(*first);
    if (!balanceCall ||
        !install(balanceSelector, balanceCall->calldata.size(), bytesOf(firstWord))) {
        return 31;
    }
    const auto balanceBytes = execute(balanceCall);
    const auto decodedBalance =
        balanceBytes
            ? erc1155::decodeAmount(*balanceBytes)
            : std::expected<core::UInt256, abi::Error>{std::unexpected{abi::Error::Truncated}};
    if (!decodedBalance || *decodedBalance != *first) {
        return 32;
    }

    const std::array batchSelector{
        std::uint8_t{0x4e}, std::uint8_t{0x12}, std::uint8_t{0x73}, std::uint8_t{0xf4}};
    const std::array owners{*owner, *recipient};
    const std::array ids{*id, *id};
    const auto batchCall = erc1155::balanceOfBatch(token, owners, ids);
    if (!batchCall ||
        !install(batchSelector, batchCall->calldata.size(), amountsResult(*first, *second))) {
        return 33;
    }
    const auto batchBytes = execute(batchCall);
    const auto decodedBatch = batchBytes ? erc1155::decodeAmounts(*batchBytes)
                                         : std::expected<std::vector<core::UInt256>, abi::Error>{
                                               std::unexpected{abi::Error::Truncated}};
    if (!decodedBatch || *decodedBatch != std::vector<core::UInt256>{*first, *second}) {
        return 34;
    }

    const std::array uriSelector{
        std::uint8_t{0x0e}, std::uint8_t{0x89}, std::uint8_t{0x34}, std::uint8_t{0x1c}};
    const auto uriCall = erc1155::uri(token, *id);
    if (!uriCall || !install(uriSelector, uriCall->calldata.size(), textResult("ipfs://test"))) {
        return 35;
    }
    const auto uriBytes = execute(uriCall);
    const auto decodedUri =
        uriBytes ? erc1155::decodeText(*uriBytes)
                 : std::expected<std::string, abi::Error>{std::unexpected{abi::Error::Truncated}};
    if (!decodedUri || *decodedUri != "ipfs://test") {
        return 36;
    }

    const std::array approvalSelector{
        std::uint8_t{0xa2}, std::uint8_t{0x2c}, std::uint8_t{0xb4}, std::uint8_t{0x65}};
    const auto approvalCall = erc1155::setApprovalForAll(token, *recipient, true);
    if (!approvalCall || !install(approvalSelector, approvalCall->calldata.size(), {})) {
        return 37;
    }
    const auto approvalBytes = execute(approvalCall);
    if (!approvalBytes || !approvalBytes->empty()) {
        return 38;
    }

    const std::array safeTransferSelector{
        std::uint8_t{0xf2}, std::uint8_t{0x42}, std::uint8_t{0x43}, std::uint8_t{0x2a}};
    const auto safeTransfer = erc1155::safeTransferFrom(token, *owner, *recipient, *id, *first);
    if (!safeTransfer || !install(safeTransferSelector, safeTransfer->calldata.size(), {})) {
        return 39;
    }
    const auto safeTransferBytes = execute(safeTransfer);
    return safeTransferBytes && safeTransferBytes->empty() ? 0 : 40;
}

int run()
{
    const auto chain = core::UInt256::fromQuantity("0x7a69");
    const auto deployed = exchange("ADDRESS");
    if (!chain || !deployed) {
        return 1;
    }
    const auto address = core::Address::fromHex(*deployed);
    if (!address) {
        return 2;
    }
    const contract::Target token{*chain, *address};
    const auto erc721Result = runErc721(token);
    return erc721Result == 0 ? runErc1155(token) : erc721Result;
}

}

int main()
{
    return run();
}
