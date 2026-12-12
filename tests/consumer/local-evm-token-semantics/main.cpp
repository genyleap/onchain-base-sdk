#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <expected>
#include <optional>
#include <print>
#include <string>
#include <string_view>
#include <vector>

import onchain.core;
import onchain.encoding.abi;
import onchain.evm.contract;
import onchain.evm.contract.erc20;
import onchain.evm.contract.erc721;
import onchain.evm.contract.erc1155;
import onchain.generated.test_erc20;
import onchain.generated.test_erc721;
import onchain.generated.test_erc1155;

namespace {

namespace core = onchain::core;
namespace abi = onchain::encoding::abi;
namespace contract = onchain::evm::contract;
namespace erc20 = onchain::evm::contract::erc20;
namespace erc721 = onchain::evm::contract::erc721;
namespace erc1155 = onchain::evm::contract::erc1155;
namespace generated20 = onchain::generated::test_erc20;
namespace generated721 = onchain::generated::test_erc721;
namespace generated1155 = onchain::generated::test_erc1155;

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

auto addressFrom(std::string_view command) -> std::optional<core::Address>
{
    const auto response = exchange(command);
    if (!response) {
        return std::nullopt;
    }
    const auto address = core::Address::fromHex(*response);
    return address ? std::optional<core::Address>{*address} : std::nullopt;
}

template <typename Prepared>
auto execute(const Prepared& prepared, const core::Address& from)
    -> std::optional<std::vector<std::uint8_t>>
{
    if (!prepared) {
        return std::nullopt;
    }
    const auto request = "CALL " + toHex(from.bytes()) + " " +
                         toHex(prepared->target.address.bytes()) + " " + toHex(prepared->calldata);
    const auto response = exchange(request);
    return response ? fromHex(*response) : std::nullopt;
}

template <typename Prepared>
auto send(const Prepared& prepared, const core::Address& from) -> bool
{
    if (!prepared) {
        return false;
    }
    const auto request = "SEND " + toHex(from.bytes()) + " " +
                         toHex(prepared->target.address.bytes()) + " " + toHex(prepared->calldata);
    const auto response = exchange(request);
    return response && *response == "OK";
}

template <typename Prepared>
auto expectRevert(const Prepared& prepared, const core::Address& from) -> bool
{
    if (!prepared) {
        return false;
    }
    const auto request = "REVERT " + toHex(from.bytes()) + " " +
                         toHex(prepared->target.address.bytes()) + " " + toHex(prepared->calldata);
    const auto response = exchange(request);
    return response && *response == "REVERT";
}

template <typename Left, typename Right>
auto sameCall(const Left& left, const Right& right) -> bool
{
    return left && right && left->target.chainId == right->target.chainId &&
           left->target.address == right->target.address && left->calldata == right->calldata;
}

template <typename Prepared, typename Decoder, typename Value>
auto expectDecoded(
    const Prepared& prepared,
    const core::Address& from,
    Decoder decoder,
    const Value& expected) -> bool
{
    const auto bytes = execute(prepared, from);
    if (!bytes) {
        return false;
    }
    const auto decoded = decoder(*bytes);
    return decoded && *decoded == expected;
}

auto uint256(std::string_view quantity) -> std::optional<core::UInt256>
{
    const auto value = core::UInt256::fromQuantity(quantity);
    return value ? std::optional<core::UInt256>{*value} : std::nullopt;
}

auto runErc20(
    const contract::Target& token,
    const core::Address& owner,
    const core::Address& spender,
    const core::Address& recipient) -> int
{
    const auto supply = uint256("0x3e8");
    const auto ten = uint256("0xa");
    const auto twenty = uint256("0x14");
    const auto thirty = uint256("0x1e");
    const auto forty = uint256("0x28");
    const auto nineSeventy = uint256("0x3ca");
    const core::UInt256 zero{};
    if (!supply || !ten || !twenty || !thirty || !forty || !nineSeventy) {
        return 70;
    }

    const auto checkAmount = [&](const auto& call, const auto& expected) {
        return expectDecoded(call, owner, erc20::decodeAmount, expected);
    };
    const auto checkBoth = [&](const auto& call, const auto& generated, const auto& decoder,
                               const auto& generatedDecoder, const auto& expected) {
        if (!sameCall(call, generated)) {
            return false;
        }
        const auto bytes = execute(call, owner);
        if (!bytes) {
            return false;
        }
        const auto result = decoder(*bytes);
        const auto generatedResult = generatedDecoder(*bytes);
        return result && generatedResult && *result == expected && *generatedResult == expected;
    };

    if (!checkBoth(erc20::totalSupply(token), generated20::totalSupply(token),
                   erc20::decodeAmount, generated20::decodeResult_totalSupply, *supply) ||
        !checkBoth(erc20::balanceOf(token, owner), generated20::balanceOf(token, owner),
                   erc20::decodeAmount, generated20::decodeResult_balanceOf, *supply) ||
        !checkBoth(erc20::allowance(token, owner, spender),
                   generated20::allowance(token, owner, spender),
                   erc20::decodeAmount, generated20::decodeResult_allowance, zero)) {
        return 71;
    }
    if (!checkBoth(erc20::name(token), generated20::name(token),
                   erc20::decodeText, generated20::decodeResult_name,
                   std::string{"Base OZ Token"}) ||
        !checkBoth(erc20::symbol(token), generated20::symbol(token),
                   erc20::decodeText, generated20::decodeResult_symbol, std::string{"BOT"})) {
        return 72;
    }
    const auto decimalsCall = erc20::decimals(token);
    const auto decimalsBytes = execute(decimalsCall, owner);
    const auto eighteen = uint256("0x12");
    if (!eighteen || !sameCall(decimalsCall, generated20::decimals(token)) || !decimalsBytes ||
        erc20::decodeDecimals(*decimalsBytes) != std::uint8_t{18} ||
        generated20::decodeResult_decimals(*decimalsBytes) != *eighteen) {
        return 73;
    }

    const auto delegated = erc20::transferFrom(token, owner, recipient, *twenty);
    if (!sameCall(delegated, generated20::transferFrom(token, owner, recipient, *twenty)) ||
        !expectRevert(delegated, spender)) {
        return 74;
    }
    const auto approval = erc20::approve(token, spender, *forty);
    if (!checkBoth(approval, generated20::approve(token, spender, *forty),
                   erc20::decodeSuccess, generated20::decodeResult_approve, true) ||
        !send(approval, owner) ||
        !checkAmount(erc20::allowance(token, owner, spender), *forty)) {
        return 75;
    }
    const auto direct = erc20::transfer(token, recipient, *ten);
    if (!checkBoth(direct, generated20::transfer(token, recipient, *ten),
                   erc20::decodeSuccess, generated20::decodeResult_transfer, true) ||
        !send(direct, owner) || !send(delegated, spender) ||
        !checkAmount(erc20::balanceOf(token, owner), *nineSeventy) ||
        !checkAmount(erc20::balanceOf(token, recipient), *thirty) ||
        !checkAmount(erc20::allowance(token, owner, spender), *twenty)) {
        return 76;
    }
    if (!expectRevert(erc20::transferFrom(token, owner, recipient, *thirty), spender) ||
        !expectRevert(erc20::transfer(token, owner, *supply), recipient) ||
        !send(erc20::approve(token, spender, zero), owner) ||
        !expectRevert(delegated, spender) ||
        !send(erc20::transfer(token, recipient, zero), owner) ||
        !checkAmount(erc20::balanceOf(token, owner), *nineSeventy) ||
        !checkAmount(erc20::balanceOf(token, recipient), *thirty) ||
        !checkAmount(erc20::allowance(token, owner, spender), zero) ||
        !checkAmount(erc20::totalSupply(token), *supply)) {
        return 77;
    }
    return 0;
}

auto runErc721(
    const contract::Target& token,
    const core::Address& owner,
    const core::Address& operatorAddress,
    const core::Address& recipient,
    const core::Address& receiver,
    const core::Address& rejectingReceiver,
    bool openzeppelin) -> int
{
    const auto tokenId = uint256("0x1");
    const auto one = uint256("0x1");
    const auto zero = core::Address::fromHex("0x0000000000000000000000000000000000000000");
    if (!tokenId || !one || !zero) {
        return 10;
    }

    auto balanceCall = erc721::balanceOf(token, owner);
    auto generatedBalanceCall = generated721::balanceOf(token, owner);
    if (!sameCall(balanceCall, generatedBalanceCall) || !expectDecoded(
                                                            balanceCall,
                                                            owner,
                                                            [](const auto& bytes) {
                                                                return erc721::decodeAmount(bytes);
                                                            },
                                                            *one)) {
        return 11;
    }
    const auto balanceBytes = execute(balanceCall, owner);
    const auto generatedBalance =
        balanceBytes
            ? generated721::decodeResult_balanceOf(*balanceBytes)
            : std::expected<core::UInt256, abi::Error>{std::unexpected{abi::Error::Truncated}};
    if (!generatedBalance || *generatedBalance != *one) {
        return 12;
    }

    auto ownerCall = erc721::ownerOf(token, *tokenId);
    auto generatedOwnerCall = generated721::ownerOf(token, *tokenId);
    if (!sameCall(ownerCall, generatedOwnerCall) || !expectDecoded(
                                                        ownerCall,
                                                        owner,
                                                        [](const auto& bytes) {
                                                            return erc721::decodeAddress(bytes);
                                                        },
                                                        owner)) {
        return 13;
    }
    const auto ownerBytes = execute(ownerCall, owner);
    const auto generatedOwner =
        ownerBytes
            ? generated721::decodeResult_ownerOf(*ownerBytes)
            : std::expected<core::Address, abi::Error>{std::unexpected{abi::Error::Truncated}};
    if (!generatedOwner || *generatedOwner != owner) {
        return 14;
    }

    auto approvedCall = erc721::getApproved(token, *tokenId);
    auto generatedApprovedCall = generated721::getApproved(token, *tokenId);
    if (!sameCall(approvedCall, generatedApprovedCall) ||
        !expectDecoded(
            approvedCall,
            owner,
            [](const auto& bytes) {
                return erc721::decodeAddress(bytes);
            },
            *zero)) {
        return 15;
    }

    auto operatorsCall = erc721::isApprovedForAll(token, owner, operatorAddress);
    auto generatedOperatorsCall = generated721::isApprovedForAll(token, owner, operatorAddress);
    if (!sameCall(operatorsCall, generatedOperatorsCall) ||
        !expectDecoded(
            operatorsCall,
            owner,
            [](const auto& bytes) {
                return erc721::decodeSuccess(bytes);
            },
            false)) {
        return 16;
    }

    auto nameCall = erc721::name(token);
    auto generatedNameCall = generated721::name(token);
    if (!sameCall(nameCall, generatedNameCall) || !expectDecoded(
                                                      nameCall,
                                                      owner,
                                                      [](const auto& bytes) {
                                                          return erc721::decodeText(bytes);
                                                      },
                                                      std::string{openzeppelin ? "Base OZ NFT"
                                                                               : "Base SDK Test NFT"})) {
        return 17;
    }
    const auto nameBytes = execute(nameCall, owner);
    const auto generatedName =
        nameBytes ? generated721::decodeResult_name(*nameBytes)
                  : std::expected<std::string, abi::Error>{std::unexpected{abi::Error::Truncated}};
    if (!generatedName || *generatedName != (openzeppelin ? "Base OZ NFT" : "Base SDK Test NFT")) {
        return 18;
    }

    auto symbolCall = erc721::symbol(token);
    if (!expectDecoded(
            symbolCall,
            owner,
            [](const auto& bytes) {
                return erc721::decodeText(bytes);
            },
            std::string{openzeppelin ? "BOZ" : "BST"})) {
        return 19;
    }
    auto uriCall = erc721::tokenUri(token, *tokenId);
    auto generatedUriCall = generated721::tokenURI(token, *tokenId);
    if (!sameCall(uriCall, generatedUriCall) || !expectDecoded(
                                                    uriCall,
                                                    owner,
                                                    [](const auto& bytes) {
                                                        return erc721::decodeText(bytes);
                                                    },
                                                    std::string{openzeppelin ? "ipfs://oz/1" : "ipfs://base/1"})) {
        return 20;
    }

    const std::array interfaceId{
        std::uint8_t{0x80}, std::uint8_t{0xac}, std::uint8_t{0x58}, std::uint8_t{0xcd}};
    auto interfaceCall = erc721::supportsInterface(token, interfaceId);
    if (!expectDecoded(
            interfaceCall,
            owner,
            [](const auto& bytes) {
                return erc721::decodeSuccess(bytes);
            },
            true)) {
        return 21;
    }
    const auto unauthorizedTransfer = erc721::transferFrom(token, owner, recipient, *tokenId);
    if (!expectRevert(unauthorizedTransfer, recipient)) {
        return 33;
    }

    auto approveCall = erc721::approve(token, operatorAddress, *tokenId);
    auto generatedApproveCall = generated721::approve(token, operatorAddress, *tokenId);
    if (!sameCall(approveCall, generatedApproveCall) || !send(approveCall, owner)) {
        return 22;
    }
    approvedCall = erc721::getApproved(token, *tokenId);
    if (!expectDecoded(
            approvedCall,
            owner,
            [](const auto& bytes) {
                return erc721::decodeAddress(bytes);
            },
            operatorAddress)) {
        return 23;
    }

    auto transferCall = erc721::transferFrom(token, owner, recipient, *tokenId);
    auto generatedTransferCall = generated721::transferFrom(token, owner, recipient, *tokenId);
    if (!sameCall(transferCall, generatedTransferCall) || !send(transferCall, operatorAddress)) {
        return 24;
    }
    ownerCall = erc721::ownerOf(token, *tokenId);
    if (!expectDecoded(
            ownerCall,
            recipient,
            [](const auto& bytes) {
                return erc721::decodeAddress(bytes);
            },
            recipient)) {
        return 25;
    }

    auto setOperatorsCall = erc721::setApprovalForAll(token, operatorAddress, true);
    auto generatedSetOperatorsCall = generated721::setApprovalForAll(token, operatorAddress, true);
    if (!sameCall(setOperatorsCall, generatedSetOperatorsCall) ||
        !send(setOperatorsCall, recipient)) {
        return 26;
    }
    operatorsCall = erc721::isApprovedForAll(token, recipient, operatorAddress);
    if (!expectDecoded(
            operatorsCall,
            recipient,
            [](const auto& bytes) {
                return erc721::decodeSuccess(bytes);
            },
            true)) {
        return 27;
    }

    auto safeTransferCall = erc721::safeTransferFrom(token, recipient, owner, *tokenId);
    auto generatedSafeTransferCall =
        generated721::safeTransferFrom_42842e0e(token, recipient, owner, *tokenId);
    if (!sameCall(safeTransferCall, generatedSafeTransferCall) ||
        !send(safeTransferCall, operatorAddress)) {
        return 28;
    }
    ownerCall = erc721::ownerOf(token, *tokenId);
    if (!expectDecoded(
            ownerCall,
            owner,
            [](const auto& bytes) {
                return erc721::decodeAddress(bytes);
            },
            owner)) {
        return 29;
    }

    const std::vector<std::uint8_t> data{0xaa, 0xbb};
    auto safeTransferWithData =
        erc721::safeTransferFrom(token, owner, operatorAddress, *tokenId, data);
    auto generatedSafeTransferWithData =
        generated721::safeTransferFrom_b88d4fde(token, owner, operatorAddress, *tokenId, data);
    if (!sameCall(safeTransferWithData, generatedSafeTransferWithData) ||
        !send(safeTransferWithData, owner)) {
        return 30;
    }
    ownerCall = erc721::ownerOf(token, *tokenId);
    if (!expectDecoded(
            ownerCall,
            operatorAddress,
            [](const auto& bytes) {
                return erc721::decodeAddress(bytes);
            },
            operatorAddress)) {
        return 31;
    }

    auto rejectingSafeTransfer =
        erc721::safeTransferFrom(token, operatorAddress, rejectingReceiver, *tokenId);
    if (!expectRevert(rejectingSafeTransfer, operatorAddress)) {
        return 34;
    }
    ownerCall = erc721::ownerOf(token, *tokenId);
    if (!expectDecoded(
            ownerCall,
            operatorAddress,
            [](const auto& bytes) {
                return erc721::decodeAddress(bytes);
            },
            operatorAddress)) {
        return 35;
    }

    auto receiverSafeTransfer =
        erc721::safeTransferFrom(token, operatorAddress, receiver, *tokenId);
    auto generatedReceiverSafeTransfer =
        generated721::safeTransferFrom_42842e0e(token, operatorAddress, receiver, *tokenId);
    if (!sameCall(receiverSafeTransfer, generatedReceiverSafeTransfer) ||
        !send(receiverSafeTransfer, operatorAddress)) {
        return 36;
    }
    ownerCall = erc721::ownerOf(token, *tokenId);
    if (!expectDecoded(
            ownerCall,
            receiver,
            [](const auto& bytes) {
                return erc721::decodeAddress(bytes);
            },
            receiver)) {
        return 37;
    }

    const auto generatedEmptyResult =
        generated721::decodeResult_transferFrom(std::span<const std::uint8_t>{});
    return generatedEmptyResult ? 0 : 32;
}

auto runErc1155(
    const contract::Target& token,
    const core::Address& owner,
    const core::Address& operatorAddress,
    const core::Address& recipient,
    const core::Address& receiver,
    const core::Address& rejectingReceiver,
    bool openzeppelin) -> int
{
    const auto idOne = uint256("0x1");
    const auto idTwo = uint256("0x2");
    const auto initialOne = uint256("0x64");
    const auto initialTwo = uint256("0xc8");
    const auto ten = uint256("0xa");
    const auto five = uint256("0x5");
    const auto twenty = uint256("0x14");
    const auto ninety = uint256("0x5a");
    const auto oneEighty = uint256("0xb4");
    const auto eightyFive = uint256("0x55");
    if (!idOne || !idTwo || !initialOne || !initialTwo || !ten || !five || !twenty || !ninety ||
        !oneEighty || !eightyFive) {
        return 40;
    }

    auto balanceCall = erc1155::balanceOf(token, owner, *idOne);
    auto generatedBalanceCall = generated1155::balanceOf(token, owner, *idOne);
    if (!sameCall(balanceCall, generatedBalanceCall) || !expectDecoded(
                                                            balanceCall,
                                                            owner,
                                                            [](const auto& bytes) {
                                                                return erc1155::decodeAmount(bytes);
                                                            },
                                                            *initialOne)) {
        return 41;
    }

    const std::vector<core::Address> owners{owner, owner};
    const std::vector<core::UInt256> ids{*idOne, *idTwo};
    auto batchCall = erc1155::balanceOfBatch(token, owners, ids);
    auto generatedBatchCall = generated1155::balanceOfBatch(token, owners, ids);
    const std::vector<core::UInt256> initialBalances{*initialOne, *initialTwo};
    if (!sameCall(batchCall, generatedBatchCall) || !expectDecoded(
                                                        batchCall,
                                                        owner,
                                                        [](const auto& bytes) {
                                                            return erc1155::decodeAmounts(bytes);
                                                        },
                                                        initialBalances)) {
        return 42;
    }
    const auto batchBytes = execute(batchCall, owner);
    const auto generatedBalances = batchBytes
                                       ? generated1155::decodeResult_balanceOfBatch(*batchBytes)
                                       : std::expected<std::vector<core::UInt256>, abi::Error>{
                                             std::unexpected{abi::Error::Truncated}};
    if (!generatedBalances || *generatedBalances != initialBalances) {
        return 43;
    }

    auto uriCall = erc1155::uri(token, *idOne);
    auto generatedUriCall = generated1155::uri(token, *idOne);
    if (!sameCall(uriCall, generatedUriCall) || !expectDecoded(
                                                    uriCall,
                                                    owner,
                                                    [](const auto& bytes) {
                                                        return erc1155::decodeText(bytes);
                                                    },
                                                    std::string{openzeppelin ? "ipfs://oz/{id}.json" : "ipfs://items/{id}.json"})) {
        return 44;
    }

    const std::array interfaceId{
        std::uint8_t{0xd9}, std::uint8_t{0xb6}, std::uint8_t{0x7a}, std::uint8_t{0x26}};
    auto interfaceCall = erc1155::supportsInterface(token, interfaceId);
    if (!expectDecoded(
            interfaceCall,
            owner,
            [](const auto& bytes) {
                return erc1155::decodeSuccess(bytes);
            },
            true)) {
        return 45;
    }

    auto approvalCall = erc1155::isApprovedForAll(token, owner, operatorAddress);
    if (!expectDecoded(
            approvalCall,
            owner,
            [](const auto& bytes) {
                return erc1155::decodeSuccess(bytes);
            },
            false)) {
        return 46;
    }
    const auto unauthorizedTransfer =
        erc1155::safeTransferFrom(token, owner, operatorAddress, *idOne, *ten);
    if (!expectRevert(unauthorizedTransfer, recipient)) {
        return 54;
    }
    const auto thousand = uint256("0x3e8");
    if (!thousand) {
        return 55;
    }
    const auto insufficientTransfer =
        erc1155::safeTransferFrom(token, owner, recipient, *idOne, *thousand);
    if (!expectRevert(insufficientTransfer, owner)) {
        return 56;
    }

    auto setApprovalCall = erc1155::setApprovalForAll(token, operatorAddress, true);
    auto generatedSetApprovalCall = generated1155::setApprovalForAll(token, operatorAddress, true);
    if (!sameCall(setApprovalCall, generatedSetApprovalCall) || !send(setApprovalCall, owner)) {
        return 47;
    }
    approvalCall = erc1155::isApprovedForAll(token, owner, operatorAddress);
    if (!expectDecoded(
            approvalCall,
            owner,
            [](const auto& bytes) {
                return erc1155::decodeSuccess(bytes);
            },
            true)) {
        return 48;
    }

    const std::vector<std::uint8_t> emptyData{};
    auto safeTransferCall =
        erc1155::safeTransferFrom(token, owner, operatorAddress, *idOne, *ten, emptyData);
    auto generatedSafeTransferCall =
        generated1155::safeTransferFrom(token, owner, operatorAddress, *idOne, *ten, emptyData);
    if (!sameCall(safeTransferCall, generatedSafeTransferCall) ||
        !send(safeTransferCall, operatorAddress)) {
        return 49;
    }
    auto ownerBalance = erc1155::balanceOf(token, owner, *idOne);
    auto recipientBalance = erc1155::balanceOf(token, operatorAddress, *idOne);
    if (!expectDecoded(
            ownerBalance,
            owner,
            [](const auto& bytes) {
                return erc1155::decodeAmount(bytes);
            },
            *ninety) ||
        !expectDecoded(
            recipientBalance,
            operatorAddress,
            [](const auto& bytes) {
                return erc1155::decodeAmount(bytes);
            },
            *ten)) {
        return 50;
    }

    const std::vector<core::UInt256> batchIds{*idOne, *idTwo};
    const std::vector<core::UInt256> batchAmounts{*five, *twenty};
    auto batchTransferCall =
        erc1155::safeBatchTransferFrom(token, owner, recipient, batchIds, batchAmounts, emptyData);
    auto generatedBatchTransferCall = generated1155::safeBatchTransferFrom(
        token, owner, recipient, batchIds, batchAmounts, emptyData);
    if (!sameCall(batchTransferCall, generatedBatchTransferCall) ||
        !send(batchTransferCall, operatorAddress)) {
        return 51;
    }

    const std::vector<core::Address> finalOwners{owner, owner, recipient, recipient};
    const std::vector<core::UInt256> finalIds{*idOne, *idTwo, *idOne, *idTwo};
    const std::vector<core::UInt256> finalBalances{*eightyFive, *oneEighty, *five, *twenty};
    auto finalBatch = erc1155::balanceOfBatch(token, finalOwners, finalIds);
    if (!expectDecoded(
            finalBatch,
            owner,
            [](const auto& bytes) {
                return erc1155::decodeAmounts(bytes);
            },
            finalBalances)) {
        return 52;
    }
    const auto oneMore = uint256("0x1");
    const auto receiverFive = uint256("0x5");
    const auto receiverTen = uint256("0xa");
    if (!oneMore || !receiverFive || !receiverTen) {
        return 57;
    }
    const auto rejectingSingle =
        erc1155::safeTransferFrom(token, owner, rejectingReceiver, *idOne, *oneMore);
    if (!expectRevert(rejectingSingle, owner)) {
        return 58;
    }
    const auto rejectingBatch = erc1155::safeBatchTransferFrom(
        token, owner, rejectingReceiver, batchIds, std::vector<core::UInt256>{*oneMore, *oneMore});
    if (!expectRevert(rejectingBatch, owner)) {
        return 59;
    }

    auto receiverSingle = erc1155::safeTransferFrom(token, owner, receiver, *idOne, *receiverFive);
    auto generatedReceiverSingle =
        generated1155::safeTransferFrom(token, owner, receiver, *idOne, *receiverFive, emptyData);
    if (!sameCall(receiverSingle, generatedReceiverSingle) || !send(receiverSingle, owner)) {
        return 60;
    }

    const std::vector<core::UInt256> receiverBatchAmounts{*receiverFive, *receiverTen};
    auto receiverBatch = erc1155::safeBatchTransferFrom(
        token, owner, receiver, batchIds, receiverBatchAmounts, emptyData);
    auto generatedReceiverBatch = generated1155::safeBatchTransferFrom(
        token, owner, receiver, batchIds, receiverBatchAmounts, emptyData);
    if (!sameCall(receiverBatch, generatedReceiverBatch) || !send(receiverBatch, owner)) {
        return 61;
    }

    const std::vector<core::Address> receiverOwners{owner, owner, receiver, receiver};
    const std::vector<core::UInt256> receiverIds{*idOne, *idTwo, *idOne, *idTwo};
    const auto seventyFive = uint256("0x4b");
    const auto oneSeventy = uint256("0xaa");
    if (!seventyFive || !oneSeventy) {
        return 63;
    }
    const std::vector<core::UInt256> receiverBalances{
        *seventyFive, *oneSeventy, *receiverTen, *receiverTen};
    const auto afterReceiverTransfers = erc1155::balanceOfBatch(token, receiverOwners, receiverIds);
    if (!expectDecoded(
            afterReceiverTransfers,
            owner,
            [](const auto& bytes) {
                return erc1155::decodeAmounts(bytes);
            },
            receiverBalances)) {
        return 62;
    }

    const auto generatedEmptyResult =
        generated1155::decodeResult_safeBatchTransferFrom(std::span<const std::uint8_t>{});
    return generatedEmptyResult ? 0 : 53;
}

int run(bool openzeppelin)
{
    const auto chain = uint256("0x7a69");
    const auto owner = addressFrom("ACCOUNT0");
    const auto operatorAddress = addressFrom("ACCOUNT1");
    const auto recipient = addressFrom("ACCOUNT2");
    const auto token20Address = addressFrom("TOKEN20");
    const auto token721Address = addressFrom("TOKEN721");
    const auto token1155Address = addressFrom("TOKEN1155");
    const auto receiver = addressFrom("RECEIVER");
    const auto rejectingReceiver = addressFrom("REJECTING_RECEIVER");
    if (!chain || !owner || !operatorAddress || !recipient || !token20Address || !token721Address ||
        !token1155Address || !receiver || !rejectingReceiver) {
        return 1;
    }
    const contract::Target token20{*chain, *token20Address};
    const auto erc20Result = runErc20(token20, *owner, *operatorAddress, *recipient);
    if (erc20Result != 0) {
        return erc20Result;
    }
    const contract::Target token721{*chain, *token721Address};
    const contract::Target token1155{*chain, *token1155Address};
    const auto erc721Result = runErc721(
        token721, *owner, *operatorAddress, *recipient, *receiver, *rejectingReceiver, openzeppelin);
    return erc721Result == 0
               ? runErc1155(token1155,
                            *owner,
                            *operatorAddress,
                            *recipient,
                            *receiver,
                            *rejectingReceiver,
                            openzeppelin)
               : erc721Result;
}

}

int main(int argc, char** argv)
{
    if (argc != 2) {
        return 2;
    }
    const std::string_view profile{argv[1]};
    if (profile != "minimal" && profile != "openzeppelin") {
        return 2;
    }
    return run(profile == "openzeppelin");
}
