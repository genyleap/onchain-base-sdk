#include <algorithm>
#include <array>
#include <cstdint>
#include <expected>
#include <span>
#include <vector>

import onchain.core;
import onchain.crypto.keccak;
import onchain.base.bridge;
import onchain.evm.events;

namespace {

namespace core = onchain::core;
namespace bridge = onchain::base::bridge;

auto address(std::uint8_t value) -> core::Address
{
    core::Address::Bytes bytes{};
    bytes.fill(value);
    return core::Address{bytes};
}

}

auto main() -> int
{
    constexpr std::array<std::uint8_t, 3> data{0x12, 0x00, 0xab};
    const bridge::Withdrawal fields{core::UInt256::fromDecimal("7").value(),
        address(2), address(3), core::UInt256::fromDecimal("9").value(),
        core::UInt256::fromDecimal("100000").value(), data};
    const onchain::crypto::EthashKeccak provider;
    const auto actual = bridge::hashWithdrawal(fields, provider);
    const auto expected = core::Hash256::fromHex(
        "0x8a89ba2d43106a3597172270f4eb3f3b299ac97d33c73cfe50f753f4974f4332");
    if (!actual || !expected || *actual != *expected) {
        return 1;
    }
    auto changed = fields;
    changed.nonce = core::UInt256::fromDecimal("8").value();
    const auto different = bridge::hashWithdrawal(changed, provider);
    if (!different || *different == *actual) {
        return 2;
    }
    const auto marker = [](std::uint8_t value) {
        core::Hash256::Bytes bytes{};
        bytes.fill(value);
        return core::Hash256{bytes};
    };
    const bridge::OutputRootProof root{marker(0), marker(1), marker(2), marker(3)};
    const auto output = bridge::hashOutputRootV0(root, provider);
    const auto expectedRoot = core::Hash256::fromHex(
        "0xfa846ba062c4f02c422636c114d4c22c219e0d7f9db2db9621eb6f655ac8a51f");
    if (!output || !expectedRoot || *output != *expectedRoot) {
        return 3;
    }

    // Synthetic canonical single-leaf state and storage tries. Independent
    // fixed RLP layout; the existing real Ethereum Keccak provider hashes it.
    const auto hash = [&provider](std::span<const std::uint8_t> bytes) {
        return provider.digest(std::as_bytes(bytes)).value();
    };
    const bridge::PortalRoute route{
        {core::UInt256::fromDecimal("8453").value(), address(4)},
        {core::UInt256::fromDecimal("1").value(), address(5)}};
    std::array<std::uint8_t, 64> mapping{};
    std::ranges::copy(actual->bytes(), mapping.begin());
    const auto storageKey = hash(hash(mapping).bytes());
    std::vector<std::uint8_t> storageLeaf{0xe3, 0xa1, 0x20};
    const auto storageKeyBytes = storageKey.bytes();
    storageLeaf.insert(storageLeaf.end(), storageKeyBytes.begin(), storageKeyBytes.end());
    storageLeaf.push_back(0x01);
    const auto codeHash = marker(6);
    const auto accountLeafFor = [&](const core::Hash256& storageRoot) {
        std::vector<std::uint8_t> leaf{0xf8, 0x6a, 0xa1, 0x20};
        const auto accountKey = hash(route.passer.address.bytes()).bytes();
        leaf.insert(leaf.end(), accountKey.begin(), accountKey.end());
        const std::array<std::uint8_t, 7> header{0xb8, 0x46, 0xf8, 0x44, 0x80, 0x80, 0xa0};
        leaf.insert(leaf.end(), header.begin(), header.end());
        const auto storageBytes = storageRoot.bytes();
        leaf.insert(leaf.end(), storageBytes.begin(), storageBytes.end());
        leaf.push_back(0xa0);
        const auto codeBytes = codeHash.bytes();
        leaf.insert(leaf.end(), codeBytes.begin(), codeBytes.end());
        return leaf;
    };
    const auto storageRoot = hash(storageLeaf);
    const auto accountLeaf = accountLeafFor(storageRoot);
    const bridge::OutputRootProof proofRoot{marker(0), hash(accountLeaf), storageRoot, marker(7)};
    const auto commitment = bridge::hashOutputRootV0(proofRoot, provider).value();
    const std::array accountProof{accountLeaf};
    const std::array storageProof{storageLeaf};
    if (!bridge::verifySentMessageV0(route, *actual, proofRoot, commitment, codeHash,
            accountProof, storageProof, provider)) {
        return 4;
    }
    const auto verify = [&](const core::Hash256& withdrawal,
        const core::Hash256& expectedCode, std::span<const std::vector<std::uint8_t>> storage) {
        return bridge::verifySentMessageV0(route, withdrawal, proofRoot, commitment, expectedCode,
            accountProof, storage, provider);
    };
    auto corrupted = storageProof;
    corrupted.front().back() = 0x02;
    const std::array extra{storageLeaf, storageLeaf};
    if (verify(*different, codeHash, storageProof) ||
        verify(*actual, marker(8), storageProof) ||
        verify(*actual, codeHash, corrupted) ||
        verify(*actual, codeHash, extra) ||
        verify(*actual, codeHash, {}) ||
        bridge::verifySentMessageV0(route, *actual, proofRoot, marker(9), codeHash,
            accountProof, storageProof, provider)) {
        return 5;
    }
    // Even an internally consistent trie must not accept a non-true value.
    const auto changedStorageRoot = hash(corrupted.front());
    const auto changedAccountLeaf = accountLeafFor(changedStorageRoot);
    const bridge::OutputRootProof changedRoot{marker(0), hash(changedAccountLeaf),
        changedStorageRoot, marker(7)};
    const auto changedCommitment = bridge::hashOutputRootV0(changedRoot, provider).value();
    const std::array changedAccountProof{changedAccountLeaf};
    if (bridge::verifySentMessageV0(route, *actual, changedRoot, changedCommitment,
            codeHash, changedAccountProof, corrupted, provider)) {
        return 6;
    }
    // A long extension with an embedded branch and two embedded leaves.
    // The selected path consumes the last two nibbles of the secure key.
    const auto selected = static_cast<std::size_t>(storageKeyBytes.back() >> 4U);
    const auto alternate = (selected + 1U) % 16U;
    const auto leafNibble = static_cast<std::uint8_t>(0x30U | (storageKeyBytes.back() & 0x0fU));
    const std::vector<std::uint8_t> inlineLeaf{0xc2, leafNibble, 0x01};
    std::vector<std::uint8_t> branch{0xd5};
    for (std::size_t index{}; index < 16; ++index) {
        if (index == selected || index == alternate) {
            branch.insert(branch.end(), inlineLeaf.begin(), inlineLeaf.end());
        } else {
            branch.push_back(0x80);
        }
    }
    branch.push_back(0x80);
    std::vector<std::uint8_t> extension{0xf7, 0xa0, 0x00};
    extension.insert(extension.end(), storageKeyBytes.begin(), storageKeyBytes.end() - 1);
    extension.insert(extension.end(), branch.begin(), branch.end());
    const auto embeddedRoot = hash(extension);
    const auto embeddedAccountLeaf = accountLeafFor(embeddedRoot);
    const bridge::OutputRootProof embeddedOutput{marker(0), hash(embeddedAccountLeaf),
        embeddedRoot, marker(7)};
    const auto embeddedCommitment = bridge::hashOutputRootV0(embeddedOutput, provider).value();
    const std::array embeddedAccountProof{embeddedAccountLeaf};
    const std::array inlineProof{extension};
    const std::array expandedProof{extension, branch, inlineLeaf};
    if (!bridge::verifySentMessageV0(route, *actual, embeddedOutput, embeddedCommitment,
            codeHash, embeddedAccountProof, inlineProof, provider) ||
        !bridge::verifySentMessageV0(route, *actual, embeddedOutput, embeddedCommitment,
            codeHash, embeddedAccountProof, expandedProof, provider)) {
        return 7;
    }

    // Hash-linked child after the first nibble; the leaf has an odd path.
    const auto firstNibble = static_cast<std::size_t>(storageKeyBytes.front() >> 4U);
    const auto otherNibble = (firstNibble + 1U) % 16U;
    const auto oddPrefix = static_cast<std::uint8_t>(0x30U | (storageKeyBytes.front() & 0x0fU));
    std::vector<std::uint8_t> linkedLeaf{0xe2, 0xa0, oddPrefix};
    linkedLeaf.insert(linkedLeaf.end(), storageKeyBytes.begin() + 1, storageKeyBytes.end());
    linkedLeaf.push_back(0x01);
    const auto linkedDigest = hash(linkedLeaf).bytes();
    std::vector<std::uint8_t> linkedBranch{0xf8, 0x51};
    for (std::size_t index{}; index < 16; ++index) {
        if (index == firstNibble || index == otherNibble) {
            linkedBranch.push_back(0xa0);
            linkedBranch.insert(linkedBranch.end(), linkedDigest.begin(), linkedDigest.end());
        } else {
            linkedBranch.push_back(0x80);
        }
    }
    linkedBranch.push_back(0x80);
    const auto linkedRoot = hash(linkedBranch);
    const auto linkedAccountLeaf = accountLeafFor(linkedRoot);
    const bridge::OutputRootProof linkedOutput{marker(0), hash(linkedAccountLeaf),
        linkedRoot, marker(7)};
    const auto linkedCommitment = bridge::hashOutputRootV0(linkedOutput, provider).value();
    const std::array linkedAccountProof{linkedAccountLeaf};
    const std::array linkedProof{linkedBranch, linkedLeaf};
    const std::array incompleteProof{linkedBranch};
    if (!bridge::verifySentMessageV0(route, *actual, linkedOutput, linkedCommitment,
            codeHash, linkedAccountProof, linkedProof, provider) ||
        bridge::verifySentMessageV0(route, *actual, linkedOutput, linkedCommitment,
            codeHash, linkedAccountProof, incompleteProof, provider)) {
        return 8;
    }

    // Reference topic independently derived by Foundry cast keccak.
    const auto topic = core::Hash256::fromHex(
        "0x02a52367d10742d8032712c1bb8e0144ff1ec5ffda1ed7d70bb05a2744955054").value();
    const auto addressWord = [](const core::Address& value) {
        core::Hash256::Bytes bytes{};
        std::ranges::copy(value.bytes(), bytes.begin() + 12);
        return core::Hash256{bytes};
    };
    const std::array topics{topic, core::Hash256{fields.nonce.bytes()},
        addressWord(fields.sender), addressWord(fields.target)};
    std::vector<std::uint8_t> eventData(192);
    eventData[31] = 9;
    eventData[61] = 1;
    eventData[62] = 0x86;
    eventData[63] = 0xa0;
    eventData[95] = 128;
    std::ranges::copy(actual->bytes(), eventData.begin() + 96);
    eventData[159] = 3;
    std::ranges::copy(data, eventData.begin() + 160);
    const onchain::evm::events::LogPosition position{
        {route.passer.chainId, 10, marker(10)}, marker(11), 0};
    const auto observed = bridge::decodeMessagePassed(route, position, route.passer.address,
        false, topics, eventData, provider);
    if (!observed || observed->hash != *actual || observed->position != position ||
        observed->nonce != fields.nonce || observed->sender != fields.sender ||
        observed->target != fields.target || observed->value != fields.value ||
        observed->gasLimit != fields.gasLimit || !std::ranges::equal(observed->data, data)) {
        return 9;
    }
    auto badTopics = topics;
    badTopics[2] = marker(2); // Nonzero high address padding.
    auto badData = eventData;
    badData[96] ^= 1U;
    if (bridge::decodeMessagePassed(route, position, route.passer.address,
            true, topics, eventData, provider) ||
        bridge::decodeMessagePassed(route, position, address(9),
            false, topics, eventData, provider) ||
        bridge::decodeMessagePassed(route, position, route.passer.address,
            false, badTopics, eventData, provider) ||
        bridge::decodeMessagePassed(route, position, route.passer.address,
            false, topics, badData, provider)) {
        return 10;
    }
    const bridge::FlagObservation sent{route.passer, position.block, *actual, true};
    bridge::FlagObservation finalized{route.portal,
        {route.portal.chainId, 12, marker(12)}, *actual, false};
    const auto submitter = address(8);
    const bridge::ReadinessObservation ready{route.portal, finalized.block, *actual, submitter};
    if (bridge::reconcileWithdrawal(route, *observed, sent, finalized, submitter, {}, provider)
            != bridge::WithdrawalStatus::Sent ||
        bridge::reconcileWithdrawal(route, *observed, sent, finalized, submitter, ready, provider)
            != bridge::WithdrawalStatus::ReadyAtObservation) {
        return 11;
    }
    finalized.value = true;
    if (bridge::reconcileWithdrawal(route, *observed, sent, finalized, submitter, {}, provider)
            != bridge::WithdrawalStatus::FinalizedFlag ||
        bridge::reconcileWithdrawal(route, *observed, sent, finalized, submitter, ready, provider)) {
        return 12;
    }
    finalized.value = false;
    auto wrongBlock = sent;
    wrongBlock.block.hash = marker(9);
    auto falseSent = sent;
    falseSent.value = false;
    auto wrongReadiness = ready;
    wrongReadiness.block.hash = marker(8);
    auto changedEvent = *observed;
    changedEvent.data.front() ^= 1U;
    if (bridge::reconcileWithdrawal(route, *observed, wrongBlock, finalized, submitter, {}, provider) ||
        bridge::reconcileWithdrawal(route, *observed, falseSent, finalized, submitter, {}, provider) ||
        bridge::reconcileWithdrawal(route, *observed, sent, finalized, submitter, wrongReadiness, provider) ||
        bridge::reconcileWithdrawal(route, *observed, sent, finalized, address(9), ready, provider) ||
        bridge::reconcileWithdrawal(route, changedEvent, sent, finalized, submitter, {}, provider)) {
        return 13;
    }
    return 0;
}
