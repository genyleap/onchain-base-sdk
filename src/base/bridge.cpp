module;

#include <algorithm>
#include <array>
#include <cstdint>
#include <expected>
#include <span>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

module onchain.base.bridge;

import onchain.core;
import onchain.crypto;
import onchain.encoding.abi;
import onchain.encoding.abi.aggregate;
import onchain.encoding.rlp;
import onchain.evm.contract;
import onchain.evm.events;

namespace onchain::base::bridge {

namespace {

namespace abi = encoding::abi;
namespace contract = evm::contract;
using Selector = std::array<std::uint8_t, 4>;

constexpr core::Address zeroAddress{core::Address::Bytes{}};
constexpr core::Hash256 zeroHash{core::Hash256::Bytes{}};
constexpr Selector ethSelector{0xe1, 0x10, 0x13, 0xdd};
constexpr Selector tokenSelector{0x54, 0x0a, 0xbf, 0x73};
constexpr Selector sentSelector{0x82, 0xe3, 0x70, 0x2d};
constexpr Selector finalizedSelector{0xa1, 0x42, 0x38, 0xe7};

auto number(std::uint32_t value) noexcept -> core::UInt256
{
    core::UInt256::Bytes bytes{};
    bytes[28] = static_cast<std::uint8_t>(value >> 24);
    bytes[29] = static_cast<std::uint8_t>(value >> 16);
    bytes[30] = static_cast<std::uint8_t>(value >> 8);
    bytes[31] = static_cast<std::uint8_t>(value);
    return core::UInt256{bytes};
}

constexpr std::uint32_t ethereum = 1;
constexpr std::uint32_t baseMainnet = 8453;
constexpr std::uint32_t sepolia = 11155111;
constexpr std::uint32_t baseSepolia = 84532;

auto paired(const Route& route) -> bool
{
    const auto local = route.local.chainId;
    const auto remote = route.remote.chainId;
    return (local == number(ethereum) && remote == number(baseMainnet)) ||
        (local == number(baseMainnet) && remote == number(ethereum)) ||
        (local == number(sepolia) && remote == number(baseSepolia)) ||
        (local == number(baseSepolia) && remote == number(sepolia));
}

auto validate(const Route& route, const core::Address& recipient,
    const core::UInt256& amount, std::uint32_t minimumGas,
    std::span<const std::uint8_t> extraData) -> std::expected<void, Failure>
{
    if (!paired(route)) {
        return std::unexpected{Failure{Error::UnsupportedRoute}};
    }
    if (route.local.address == zeroAddress || route.remote.address == zeroAddress ||
        recipient == zeroAddress || recipient == route.remote.address) {
        return std::unexpected{Failure{Error::InvalidIdentity}};
    }
    if (amount == core::UInt256{} || minimumGas == 0) {
        return std::unexpected{Failure{Error::InvalidAmount}};
    }
    if (extraData.size() > maximumExtraData) {
        return std::unexpected{Failure{Error::SizeLimit}};
    }
    return {};
}

auto prepare(contract::Target target, const Selector& selector,
    std::span<const abi::Value> values) -> std::expected<contract::Call, Failure>
{
    const auto parameters = abi::encode(values);
    if (!parameters) {
        return std::unexpected{Failure{parameters.error()}};
    }
    auto call = contract::bindCall(target, selector, *parameters);
    if (!call) {
        return std::unexpected{Failure{call.error()}};
    }
    return std::move(*call);
}

auto flagCall(contract::Target target, const core::Hash256& hash,
    const Selector& selector, bool l2) -> std::expected<contract::Call, Failure>
{
    const bool supported = l2
        ? target.chainId == number(baseMainnet) || target.chainId == number(baseSepolia)
        : target.chainId == number(ethereum) || target.chainId == number(sepolia);
    if (!supported) {
        return std::unexpected{Failure{Error::UnsupportedRoute}};
    }
    if (target.address == zeroAddress || hash == zeroHash) {
        return std::unexpected{Failure{Error::InvalidIdentity}};
    }
    const std::array values{abi::Value{hash.bytes()}};
    return prepare(target, selector, values);
}

}

auto bridgeETHTo(const Route& route, const core::Address& recipient,
    const core::UInt256& amount, std::uint32_t minimumGas,
    std::span<const std::uint8_t> extraData) -> std::expected<Transfer, Failure>
{
    const auto checked = validate(route, recipient, amount, minimumGas, extraData);
    if (!checked) {
        return std::unexpected{checked.error()};
    }
    const std::array values{abi::Value{recipient}, abi::Value{number(minimumGas)},
        abi::Value{abi::Bytes{extraData.begin(), extraData.end()}}};
    auto call = prepare(route.local, ethSelector, values);
    if (!call) {
        return std::unexpected{call.error()};
    }
    return Transfer{std::move(*call), route.remote, amount};
}

auto bridgeERC20To(const Route& route, const TokenPair& tokens,
    const core::Address& recipient, const core::UInt256& amount, std::uint32_t minimumGas,
    std::span<const std::uint8_t> extraData) -> std::expected<Transfer, Failure>
{
    const auto checked = validate(route, recipient, amount, minimumGas, extraData);
    if (!checked) {
        return std::unexpected{checked.error()};
    }
    if (tokens.local == zeroAddress || tokens.remote == zeroAddress) {
        return std::unexpected{Failure{Error::InvalidIdentity}};
    }
    const std::array values{abi::Value{tokens.local}, abi::Value{tokens.remote},
        abi::Value{recipient}, abi::Value{amount}, abi::Value{number(minimumGas)},
        abi::Value{abi::Bytes{extraData.begin(), extraData.end()}}};
    auto call = prepare(route.local, tokenSelector, values);
    if (!call) {
        return std::unexpected{call.error()};
    }
    return Transfer{std::move(*call), route.remote, {}};
}

auto hashWithdrawal(const Withdrawal& withdrawal, const crypto::KeccakProvider& provider)
    -> std::expected<core::Hash256, Failure>
{
    if (withdrawal.data.size() > maximumWithdrawalData) {
        return std::unexpected{Failure{Error::SizeLimit}};
    }
    const std::array values{abi::Value{withdrawal.nonce}, abi::Value{withdrawal.sender},
        abi::Value{withdrawal.target}, abi::Value{withdrawal.value}, abi::Value{withdrawal.gasLimit},
        abi::Value{abi::Bytes{withdrawal.data.begin(), withdrawal.data.end()}}};
    const auto encoded = abi::encode(values);
    if (!encoded) {
        return std::unexpected{Failure{encoded.error()}};
    }
    const auto hash = provider.digest(std::as_bytes(std::span{*encoded}));
    if (!hash) {
        return std::unexpected{Failure{hash.error()}};
    }
    return *hash;
}

auto sentMessages(contract::Target passer, const core::Hash256& hash)
    -> std::expected<contract::Call, Failure>
{
    return flagCall(passer, hash, sentSelector, true);
}

auto finalizedWithdrawals(contract::Target portal, const core::Hash256& hash)
    -> std::expected<contract::Call, Failure>
{
    return flagCall(portal, hash, finalizedSelector, false);
}

auto decodeFlag(std::span<const std::uint8_t> result) -> std::expected<bool, abi::Error>
{
    constexpr std::array types{abi::Type::Bool};
    const auto decoded = abi::decode(types, result);
    if (!decoded) {
        return std::unexpected{decoded.error()};
    }
    return std::get<bool>(decoded->front());
}

namespace {

namespace aggregate = abi::aggregate;

auto portalRouteValid(const PortalRoute& route) -> bool
{
    return paired({route.passer, route.portal}) &&
        (route.passer.chainId == number(baseMainnet) || route.passer.chainId == number(baseSepolia)) &&
        route.passer.address != zeroAddress && route.portal.address != zeroAddress;
}

auto checkIdentity(const PortalRoute& route, const Withdrawal& withdrawal,
    const core::Hash256& expected, const crypto::KeccakProvider& provider)
    -> std::expected<void, Failure>
{
    if (!portalRouteValid(route)) {
        return std::unexpected{Failure{Error::UnsupportedRoute}};
    }
    if (expected == zeroHash || withdrawal.target == route.portal.address) {
        return std::unexpected{Failure{Error::InvalidIdentity}};
    }
    const auto hash = hashWithdrawal(withdrawal, provider);
    if (!hash) {
        return std::unexpected{hash.error()};
    }
    if (*hash != expected) {
        return std::unexpected{Failure{Error::HashMismatch}};
    }
    return {};
}

auto scalar(abi::ScalarKind kind, std::uint16_t width = 0) -> aggregate::Schema
{
    return {.kind = aggregate::Kind::Scalar, .scalar = {kind, width}};
}

auto tuple(std::vector<aggregate::Schema> children) -> aggregate::Schema
{
    return {.kind = aggregate::Kind::Tuple, .children = std::move(children)};
}

auto withdrawalSchema() -> aggregate::Schema
{
    return tuple({scalar(abi::ScalarKind::Unsigned, 256), scalar(abi::ScalarKind::Address),
        scalar(abi::ScalarKind::Address), scalar(abi::ScalarKind::Unsigned, 256),
        scalar(abi::ScalarKind::Unsigned, 256), scalar(abi::ScalarKind::DynamicBytes)});
}

auto withdrawalNode(const Withdrawal& withdrawal) -> aggregate::Node
{
    return {aggregate::Node::Children{
        {abi::ScalarValue{withdrawal.nonce}}, {abi::ScalarValue{withdrawal.sender}},
        {abi::ScalarValue{withdrawal.target}}, {abi::ScalarValue{withdrawal.value}},
        {abi::ScalarValue{withdrawal.gasLimit}},
        {abi::ScalarValue{abi::Bytes{withdrawal.data.begin(), withdrawal.data.end()}}}}};
}

auto hashNode(const core::Hash256& hash) -> aggregate::Node
{
    const auto bytes = hash.bytes();
    return {abi::ScalarValue{abi::Bytes{bytes.begin(), bytes.end()}}};
}

auto aggregateCall(contract::Target target, const Selector& selector,
    const aggregate::Schema& schema, const aggregate::Node& node)
    -> std::expected<contract::Call, Failure>
{
    const auto encoded = aggregate::encode(schema, node);
    if (!encoded) {
        return std::unexpected{Failure{encoded.error()}};
    }
    auto call = contract::bindCall(target, selector, *encoded);
    if (!call) {
        return std::unexpected{Failure{call.error()}};
    }
    return std::move(*call);
}

}

auto decodeMessagePassed(const PortalRoute& route,
    const evm::events::LogPosition& position, const core::Address& emitter,
    bool removed, std::span<const core::Hash256> topics,
    std::span<const std::uint8_t> data, const crypto::KeccakProvider& provider)
    -> std::expected<ObservedWithdrawal, Failure>
{
    if (!portalRouteValid(route)) {
        return std::unexpected{Failure{Error::UnsupportedRoute}};
    }
    if (removed || emitter != route.passer.address ||
        position.block.chainId != route.passer.chainId ||
        position.block.hash == zeroHash || position.transactionHash == zeroHash ||
        topics.size() != 4) {
        return std::unexpected{Failure{Error::InvalidObservation}};
    }
    // Four ABI head words plus a dynamic length word and bounded data.
    if (data.size() > maximumWithdrawalData + 5 * 32) {
        return std::unexpected{Failure{Error::SizeLimit}};
    }
    constexpr std::string_view signature{
        "MessagePassed(uint256,address,address,uint256,uint256,bytes,bytes32)"};
    const auto eventHash = provider.digest(std::as_bytes(std::span{signature.data(), signature.size()}));
    if (!eventHash) {
        return std::unexpected{Failure{eventHash.error()}};
    }
    if (topics.front() != *eventHash) {
        return std::unexpected{Failure{Error::InvalidObservation}};
    }
    const auto topicAddress = [](const core::Hash256& topic) -> std::expected<core::Address, Failure> {
        const auto word = topic.bytes();
        if (!std::ranges::all_of(std::span{word}.first<12>(),
                [](std::uint8_t byte) { return byte == 0; })) {
            return std::unexpected{Failure{Error::InvalidObservation}};
        }
        core::Address::Bytes address{};
        std::ranges::copy(std::span{word}.last<20>(), address.begin());
        return core::Address{address};
    };
    const auto sender = topicAddress(topics[2]);
    const auto target = topicAddress(topics[3]);
    if (!sender || !target) {
        return std::unexpected{Failure{Error::InvalidObservation}};
    }
    constexpr std::array types{abi::Type::UInt256, abi::Type::UInt256,
        abi::Type::DynamicBytes, abi::Type::Bytes32};
    auto decoded = abi::decode(types, data);
    if (!decoded) {
        return std::unexpected{Failure{decoded.error()}};
    }
    auto payload = std::get<abi::Bytes>(std::move((*decoded)[2]));
    if (payload.size() > maximumWithdrawalData) {
        return std::unexpected{Failure{Error::SizeLimit}};
    }
    const core::Hash256 expected{std::get<abi::Word>((*decoded)[3])};
    const Withdrawal fields{core::UInt256{topics[1].bytes()}, *sender, *target,
        std::get<core::UInt256>((*decoded)[0]), std::get<core::UInt256>((*decoded)[1]), payload};
    const auto computed = hashWithdrawal(fields, provider);
    if (!computed) {
        return std::unexpected{computed.error()};
    }
    if (expected == zeroHash || *computed != expected) {
        return std::unexpected{Failure{Error::HashMismatch}};
    }
    return ObservedWithdrawal{route.passer, position, expected, fields.nonce,
        fields.sender, fields.target, fields.value, fields.gasLimit, std::move(payload)};
}

auto reconcileWithdrawal(const PortalRoute& route,
    const ObservedWithdrawal& withdrawal, const FlagObservation& sent,
    const FlagObservation& finalized, const core::Address& expectedProofSubmitter,
    const std::optional<ReadinessObservation>& readiness,
    const crypto::KeccakProvider& provider) -> std::expected<WithdrawalStatus, Failure>
{
    if (!portalRouteValid(route)) {
        return std::unexpected{Failure{Error::UnsupportedRoute}};
    }
    const auto matches = [](const contract::Target& actual, const contract::Target& expected) {
        return actual.chainId == expected.chainId && actual.address == expected.address;
    };
    const auto validBlock = [](const evm::events::BlockPosition& block,
        const contract::Target& target) {
        return block.chainId == target.chainId && block.hash != zeroHash;
    };
    if (!matches(withdrawal.passer, route.passer) ||
        !validBlock(withdrawal.position.block, route.passer) ||
        withdrawal.position.transactionHash == zeroHash || withdrawal.hash == zeroHash ||
        !matches(sent.contract, route.passer) || !validBlock(sent.block, route.passer) ||
        !matches(finalized.contract, route.portal) || !validBlock(finalized.block, route.portal) ||
        sent.withdrawalHash != withdrawal.hash || finalized.withdrawalHash != withdrawal.hash ||
        sent.block.number < withdrawal.position.block.number ||
        (sent.block.number == withdrawal.position.block.number &&
            sent.block.hash != withdrawal.position.block.hash)) {
        return std::unexpected{Failure{Error::ObservationMismatch}};
    }
    const Withdrawal fields{withdrawal.nonce, withdrawal.sender, withdrawal.target,
        withdrawal.value, withdrawal.gasLimit, withdrawal.data};
    const auto computed = hashWithdrawal(fields, provider);
    if (!computed) {
        return std::unexpected{computed.error()};
    }
    if (*computed != withdrawal.hash) {
        return std::unexpected{Failure{Error::HashMismatch}};
    }
    // A retained canonical source log and an absent sent flag contradict
    // one another; do not translate that contradiction to permission to retry.
    if (!sent.value) {
        return std::unexpected{Failure{Error::ObservationMismatch}};
    }
    if (readiness && (!matches(readiness->portal, route.portal) ||
            readiness->block != finalized.block || readiness->withdrawalHash != withdrawal.hash ||
            expectedProofSubmitter == zeroAddress || readiness->proofSubmitter != expectedProofSubmitter ||
            finalized.value)) {
        return std::unexpected{Failure{Error::ObservationMismatch}};
    }
    if (finalized.value) {
        return WithdrawalStatus::FinalizedFlag;
    }
    return readiness ? WithdrawalStatus::ReadyAtObservation : WithdrawalStatus::Sent;
}

auto hashOutputRootV0(const OutputRootProof& proof, const crypto::KeccakProvider& provider)
    -> std::expected<core::Hash256, Failure>
{
    if (proof.version != zeroHash) {
        return std::unexpected{Failure{Error::UnsupportedOutputVersion}};
    }
    const std::array values{abi::Value{proof.version.bytes()}, abi::Value{proof.stateRoot.bytes()},
        abi::Value{proof.messagePasserStorageRoot.bytes()}, abi::Value{proof.latestBlockHash.bytes()}};
    const auto encoded = abi::encode(values);
    if (!encoded) {
        return std::unexpected{Failure{encoded.error()}};
    }
    const auto digest = provider.digest(std::as_bytes(std::span{*encoded}));
    if (!digest) {
        return std::unexpected{Failure{digest.error()}};
    }
    return *digest;
}

namespace {

namespace rlp = encoding::rlp;

auto proofDigest(std::span<const std::uint8_t> data, const crypto::KeccakProvider& provider)
    -> std::expected<core::Hash256, Failure>
{
    const auto digest = provider.digest(std::as_bytes(data));
    if (!digest) {
        return std::unexpected{Failure{digest.error()}};
    }
    return *digest;
}

auto boundProof(std::span<const std::vector<std::uint8_t>> nodes, std::size_t& remaining)
    -> std::expected<void, Failure>
{
    if (nodes.empty()) {
        return std::unexpected{Failure{Error::EmptyProof}};
    }
    if (nodes.size() > maximumProofNodes) {
        return std::unexpected{Failure{Error::SizeLimit}};
    }
    for (const auto& node : nodes) {
        if (node.empty()) {
            return std::unexpected{Failure{Error::EmptyProof}};
        }
        if (node.size() > remaining) {
            return std::unexpected{Failure{Error::SizeLimit}};
        }
        remaining -= node.size();
    }
    return {};
}

// Fixed-length secure trie inclusion only. Every step consumes a key nibble
// or terminates; every supplied proof node must be consumed. Embedded nodes
// may be represented inline alone or repeated verbatim in the ordered proof.
auto trieValue(const core::Hash256& root, const core::Hash256& key,
    std::span<const std::vector<std::uint8_t>> proof, const crypto::KeccakProvider& provider)
    -> std::expected<rlp::Bytes, Failure>
{
    const auto rootDigest = proofDigest(proof.front(), provider);
    if (!rootDigest) {
        return std::unexpected{rootDigest.error()};
    }
    if (*rootDigest != root) {
        return std::unexpected{Failure{Error::ProofMismatch}};
    }
    const auto bytes = key.bytes();
    std::array<std::uint8_t, 64> path{};
    for (std::size_t i{}; i < bytes.size(); ++i) {
        path[2 * i] = static_cast<std::uint8_t>(bytes[i] >> 4U);
        path[2 * i + 1] = static_cast<std::uint8_t>(bytes[i] & 0x0fU);
    }
    std::size_t consumed = 1;
    std::size_t offset{};
    auto current = proof.front();

    const auto descend = [&](const rlp::Bytes& child) -> std::expected<rlp::Bytes, Failure> {
        const auto reference = rlp::decodeBytes(child);
        if (reference) {
            if (reference->size() != core::Hash256::Bytes{}.size() ||
                consumed == proof.size() || proof[consumed].size() < 32) {
                return std::unexpected{Failure{Error::InvalidProof}};
            }
            const auto actual = proofDigest(proof[consumed], provider);
            if (!actual) {
                return std::unexpected{actual.error()};
            }
            if (!std::ranges::equal(actual->bytes(), *reference)) {
                return std::unexpected{Failure{Error::ProofMismatch}};
            }
            return proof[consumed++];
        }
        if (child.size() >= 32 || !rlp::decodeList(child)) {
            return std::unexpected{Failure{Error::InvalidProof}};
        }
        if (consumed < proof.size() && proof[consumed] == child) {
            ++consumed;
        }
        return child;
    };

    while (true) {
        const auto children = rlp::decodeList(current);
        if (!children) {
            return std::unexpected{Failure{Error::InvalidProof}};
        }
        if (children->size() == 17) {
            // Secure trie keys are exactly 64 nibbles; no branch terminal
            // value can represent a shorter key in this profile.
            const auto terminal = rlp::decodeBytes(children->back());
            if (!terminal || !terminal->empty() || offset == path.size()) {
                return std::unexpected{Failure{Error::InvalidProof}};
            }
            auto next = descend((*children)[path[offset++]]);
            if (!next) {
                return std::unexpected{next.error()};
            }
            current = std::move(*next);
            continue;
        }
        if (children->size() != 2) {
            return std::unexpected{Failure{Error::InvalidProof}};
        }
        const auto compact = rlp::decodeBytes(children->front());
        if (!compact || compact->empty()) {
            return std::unexpected{Failure{Error::InvalidProof}};
        }
        const auto flags = static_cast<std::uint8_t>(compact->front() >> 4U);
        const bool odd = (flags & 1U) != 0;
        const bool leaf = (flags & 2U) != 0;
        if (flags > 3 || (!odd && (compact->front() & 0x0fU) != 0) ||
            compact->size() > 33) {
            return std::unexpected{Failure{Error::InvalidProof}};
        }
        const std::size_t length = 2 * (compact->size() - 1) + (odd ? 1U : 0U);
        if (length > path.size() - offset || (!leaf && length == 0)) {
            return std::unexpected{Failure{Error::InvalidProof}};
        }
        const std::size_t start = odd ? 1 : 2;
        for (std::size_t i{}; i < length; ++i) {
            const auto index = start + i;
            const auto byte = (*compact)[index / 2];
            const auto nibble = index % 2 == 0 ? byte >> 4U : byte & 0x0fU;
            if (nibble != path[offset + i]) {
                return std::unexpected{Failure{Error::ProofMismatch}};
            }
        }
        offset += length;
        if (leaf) {
            if (offset != path.size() || consumed != proof.size()) {
                return std::unexpected{Failure{Error::ProofMismatch}};
            }
            auto value = rlp::decodeBytes(children->back());
            if (!value || value->empty()) {
                return std::unexpected{Failure{Error::InvalidProof}};
            }
            return std::move(*value);
        }
        if (offset == path.size()) {
            return std::unexpected{Failure{Error::InvalidProof}};
        }
        auto next = descend(children->back());
        if (!next) {
            return std::unexpected{next.error()};
        }
        current = std::move(*next);
    }
}

}

auto verifySentMessageV0(const PortalRoute& route, const core::Hash256& withdrawalHash,
    const OutputRootProof& outputRoot, const core::Hash256& expectedOutputRoot,
    const core::Hash256& expectedCodeHash,
    std::span<const std::vector<std::uint8_t>> accountProof,
    std::span<const std::vector<std::uint8_t>> storageProof,
    const crypto::KeccakProvider& provider) -> std::expected<void, Failure>
{
    if (!portalRouteValid(route)) {
        return std::unexpected{Failure{Error::UnsupportedRoute}};
    }
    if (withdrawalHash == zeroHash || expectedOutputRoot == zeroHash ||
        expectedCodeHash == zeroHash || outputRoot.stateRoot == zeroHash ||
        outputRoot.messagePasserStorageRoot == zeroHash || outputRoot.latestBlockHash == zeroHash) {
        return std::unexpected{Failure{Error::InvalidIdentity}};
    }
    std::size_t remaining = maximumProofBytes;
    for (const auto proof : {accountProof, storageProof}) {
        if (const auto checked = boundProof(proof, remaining); !checked) {
            return checked;
        }
    }
    const auto commitment = hashOutputRootV0(outputRoot, provider);
    if (!commitment) {
        return std::unexpected{commitment.error()};
    }
    if (*commitment != expectedOutputRoot) {
        return std::unexpected{Failure{Error::HashMismatch}};
    }
    const auto accountKey = proofDigest(route.passer.address.bytes(), provider);
    if (!accountKey) {
        return std::unexpected{accountKey.error()};
    }
    const auto account = trieValue(outputRoot.stateRoot, *accountKey, accountProof, provider);
    if (!account) {
        return std::unexpected{account.error()};
    }
    const auto fields = rlp::decodeList(*account);
    if (!fields || fields->size() != 4 ||
        !rlp::decodeUnsigned((*fields)[0]) || !rlp::decodeUnsigned((*fields)[1])) {
        return std::unexpected{Failure{Error::InvalidProof}};
    }
    const auto storageRoot = rlp::decodeBytes((*fields)[2]);
    const auto codeHash = rlp::decodeBytes((*fields)[3]);
    if (!storageRoot || !codeHash || storageRoot->size() != 32 || codeHash->size() != 32) {
        return std::unexpected{Failure{Error::InvalidProof}};
    }
    if (!std::ranges::equal(*storageRoot, outputRoot.messagePasserStorageRoot.bytes()) ||
        !std::ranges::equal(*codeHash, expectedCodeHash.bytes())) {
        return std::unexpected{Failure{Error::ProofMismatch}};
    }
    // The authenticated message passer profile uses sentMessages at slot zero.
    std::array<std::uint8_t, 64> mappingInput{};
    std::ranges::copy(withdrawalHash.bytes(), mappingInput.begin());
    const auto slot = proofDigest(mappingInput, provider);
    if (!slot) {
        return std::unexpected{slot.error()};
    }
    const auto storageKey = proofDigest(slot->bytes(), provider);
    if (!storageKey) {
        return std::unexpected{storageKey.error()};
    }
    const auto stored = trieValue(outputRoot.messagePasserStorageRoot, *storageKey, storageProof, provider);
    if (!stored) {
        return std::unexpected{stored.error()};
    }
    // Canonical RLP representation of the nonzero boolean storage value.
    if (*stored != rlp::Bytes{1}) {
        return std::unexpected{Failure{Error::ProofMismatch}};
    }
    return {};
}

auto proveWithdrawalV180(const PortalRoute& route, const Withdrawal& withdrawal,
    const core::Hash256& expectedWithdrawalHash, const core::UInt256& disputeGameIndex,
    const OutputRootProof& outputRoot, const core::Hash256& expectedOutputRoot,
    std::span<const std::vector<std::uint8_t>> proofNodes,
    const crypto::KeccakProvider& provider) -> std::expected<contract::Call, Failure>
{
    if (proofNodes.empty()) {
        return std::unexpected{Failure{Error::EmptyProof}};
    }
    if (proofNodes.size() > maximumProofNodes) {
        return std::unexpected{Failure{Error::SizeLimit}};
    }
    std::size_t remaining = maximumProofBytes;
    for (const auto& node : proofNodes) {
        if (node.empty()) {
            return std::unexpected{Failure{Error::EmptyProof}};
        }
        if (node.size() > remaining) {
            return std::unexpected{Failure{Error::SizeLimit}};
        }
        remaining -= node.size();
    }
    const auto checked = checkIdentity(route, withdrawal, expectedWithdrawalHash, provider);
    if (!checked) {
        return std::unexpected{checked.error()};
    }
    const auto root = hashOutputRootV0(outputRoot, provider);
    if (!root) {
        return std::unexpected{root.error()};
    }
    if (expectedOutputRoot == zeroHash || *root != expectedOutputRoot) {
        return std::unexpected{Failure{Error::HashMismatch}};
    }
    const auto word = scalar(abi::ScalarKind::FixedBytes, 32);
    const auto schema = tuple({withdrawalSchema(), scalar(abi::ScalarKind::Unsigned, 256),
        tuple({word, word, word, word}),
        {.kind = aggregate::Kind::DynamicArray, .children = {scalar(abi::ScalarKind::DynamicBytes)}}});
    aggregate::Node::Children nodes;
    nodes.reserve(proofNodes.size());
    for (const auto& node : proofNodes) {
        nodes.push_back({abi::ScalarValue{abi::Bytes{node.begin(), node.end()}}});
    }
    const aggregate::Node value{aggregate::Node::Children{withdrawalNode(withdrawal),
        {abi::ScalarValue{disputeGameIndex}},
        {aggregate::Node::Children{hashNode(outputRoot.version), hashNode(outputRoot.stateRoot),
            hashNode(outputRoot.messagePasserStorageRoot), hashNode(outputRoot.latestBlockHash)}},
        {std::move(nodes)}}};
    return aggregateCall(route.portal, {0x48, 0x70, 0x49, 0x6f}, schema, value);
}

auto finalizeWithdrawalV180(const PortalRoute& route, const Withdrawal& withdrawal,
    const core::Hash256& expectedWithdrawalHash, const core::Address& proofSubmitter,
    const crypto::KeccakProvider& provider) -> std::expected<contract::Call, Failure>
{
    if (proofSubmitter == zeroAddress) {
        return std::unexpected{Failure{Error::InvalidIdentity}};
    }
    const auto checked = checkIdentity(route, withdrawal, expectedWithdrawalHash, provider);
    if (!checked) {
        return std::unexpected{checked.error()};
    }
    const auto schema = tuple({withdrawalSchema(), scalar(abi::ScalarKind::Address)});
    const aggregate::Node value{aggregate::Node::Children{
        withdrawalNode(withdrawal), {abi::ScalarValue{proofSubmitter}}}};
    return aggregateCall(route.portal, {0x43, 0xca, 0x1c, 0x50}, schema, value);
}

auto checkWithdrawalV180(const PortalRoute& route, const core::Hash256& hash,
    const core::Address& proofSubmitter) -> std::expected<contract::Call, Failure>
{
    if (!portalRouteValid(route)) {
        return std::unexpected{Failure{Error::UnsupportedRoute}};
    }
    if (hash == zeroHash || proofSubmitter == zeroAddress) {
        return std::unexpected{Failure{Error::InvalidIdentity}};
    }
    const std::array values{abi::Value{hash.bytes()}, abi::Value{proofSubmitter}};
    return prepare(route.portal, {0x71, 0xc1, 0x56, 0x6e}, values);
}

}
