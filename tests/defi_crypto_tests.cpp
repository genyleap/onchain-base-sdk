#include <algorithm>
#include <array>
#include <cstdint>
#include <expected>
#include <span>
#include <string_view>
#include <variant>

import onchain.core;
import onchain.crypto;
import onchain.crypto.keccak;
import onchain.crypto.secp256k1;
import onchain.evm.contract;
import onchain.evm.contract.defi;

namespace {

namespace core = onchain::core;
namespace crypto = onchain::crypto;
namespace contract = onchain::evm::contract;
namespace v4 = contract::defi::uniswap_v4;

// Offline public test vectors only, with synthetic addresses and no network.
// The independent oracle uses Keccak and the known secp256k1 generator point
// (public fixture scalar and ephemeral scalar both 1, low-S normalized).
// Never use these deliberately public fixture signatures for real accounts.
struct Vector final {
    std::string_view digest;
    std::string_view s;
    std::uint8_t parity;
    std::array<std::uint8_t, 4> selector;
};

constexpr std::array vectors{
    Vector{"0x5ede12eb07dcbf1eb12feeeb4bfff2915ed37850a2b4746c1f13e7930bef5759",
        "0x27638695fe468534f92fae7ee5790266593f67badec602f646cbf59ead4ed250", 1, {0x2b, 0x67, 0xb5, 0x70}},
    Vector{"0x296456d136d549d76ce3b50af31bcceda49eb6698b71bf94f59a1f49675dc7d4",
        "0x5cdd42afcf4dfa7c3d7be85f3e5d280a137429a1f608b7cd7045bde851e061d5", 1, {0x2a, 0x2d, 0x80, 0xd1}},
    Vector{"0x3df201b398a318980b4658cf9c9417d1ba7dfbd4835a079096f433fc6eef3e07",
        "0x484f97cd6d802bbb9f19449a94e4dd25fd94e436fe206fd1ceeba9354a4eeba2", 1, {0x30, 0xf2, 0x8b, 0x7a}},
    Vector{"0xcdea5d14f8d935d8a8eddd53d028232b215cdb51c0be54a6d344c7f0a742d84e",
        "0x47a8c393f2b5f184fe8e3fe99eaf2e336949fb463f43dd446d64eabeee04aea5", 0, {0xed, 0xd9, 0x44, 0x4b}},
    Vector{"0x133ac3ff18c9d4b51dad665712ba9dddc593fd65cf405dcf2c348919b210d85d",
        "0x7306d581ed596f9e8cb237131ebe5719f27ee2a5b23a199339ab5418072d514c", 1, {0x13, 0x7c, 0x29, 0xfe}},
    Vector{"0x8d5bc3374c301a4cd1f5c47430d98aeef74d0702bca9478127bbf851cd8380d4",
        "0x071a29b6460cd5f927962709ff6095f73f3a26f73b2ed01ec1dc1b201445572b", 0, {0xfe, 0x8e, 0xc1, 0xa7}}
};

auto hash(std::string_view hex) -> core::Hash256
{
    return core::Hash256::fromHex(hex).value();
}

auto address(std::uint8_t marker) -> core::Address
{
    core::Address::Bytes bytes{};
    bytes.fill(marker);
    return core::Address{bytes};
}

auto number(std::string_view value) -> core::UInt256
{
    return core::UInt256::fromDecimal(value).value();
}

auto signature(const Vector& fixture, bool alternate = false) -> crypto::Signature
{
    const auto r = hash("0x79be667ef9dcbbac55a06295ce870b07029bfcdb2dce28d959f2815b16f81798").bytes();
    const auto s = hash(fixture.s).bytes();
    crypto::Signature::Bytes compact{};
    const auto next = std::ranges::copy(r, compact.begin()).out;
    std::ranges::copy(s, next);
    const auto parity = static_cast<std::uint8_t>(fixture.parity ^ (alternate ? 1u : 0u));
    return crypto::Signature::fromCompact(compact, parity).value();
}

auto callMatches(const contract::Call& call, const contract::Target& target,
    const Vector& fixture) -> bool
{
    return call.target.chainId == target.chainId && call.target.address == target.address &&
        call.calldata.size() >= fixture.selector.size() &&
        std::ranges::equal(std::span{call.calldata}.first(fixture.selector.size()), fixture.selector);
}

auto callMatches(const v4::SignatureTransferCall& call, const contract::Target& target,
    const Vector& fixture, const core::Address& owner) -> bool
{
    return call.requiredSender == owner && callMatches(call.call, target, fixture);
}

auto run() -> int
{
    const crypto::EthashKeccak keccak{};
    const crypto::Secp256k1Recovery recovery{};
    const auto owner = core::Address::fromHex("0x7e5f4552091a69125d5dfcb7b8c2659029395bdf").value();
    const contract::Target target{number("8453"), address(9)};
    const contract::Target spender{target.chainId, address(8)};
    const contract::Target direct{target.chainId, owner};
    const auto domain = hash("0xe86abf6abccba6682969b90cc56a53b23e82552b0b2212804211c62798467366");
    const auto block = hash("0x1111111111111111111111111111111111111111111111111111111111111111");
    const std::array permits{
        v4::PermitTerms{target, spender, owner, address(1), number("100"), 1200, 7, 1100},
        v4::PermitTerms{target, spender, owner, address(2), number("200"), 1300, 9, 1100}};
    const std::array allowances{
        v4::PermitObservation{target, owner, address(1), address(8), block, 99, 1000,
            domain, {number("5"), 1020, 7}},
        v4::PermitObservation{target, owner, address(2), address(8), block, 99, 1000,
            domain, {number("6"), 1030, 9}}};
    const auto nonce = number("511");
    const std::array transfers{
        v4::SignatureTransferTerms{target, direct, owner, address(1), address(6),
            number("100"), nonce, 1100},
        v4::SignatureTransferTerms{target, direct, owner, address(2), address(7),
            number("200"), nonce, 1100}};
    const v4::SignatureTransferObservation observed{target, owner, nonce, block, 99, 1000,
        domain, number("1")};
    const auto verify = [&](const auto& review, const auto& observation, const Vector& fixture) {
        if (!review || review->hashes().domainSeparator != domain ||
            review->hashes().digest != hash(fixture.digest)) {
            return false;
        }
        const auto signedValue = signature(fixture);
        const auto recovered = crypto::recoverAddress(recovery, keccak, review->hashes().digest,
            signedValue);
        if (!recovered || *recovered != owner) {
            return false;
        }
        const auto prepared = review->prepare(observation, 1001, v4::PermitDecision::Approve,
            signedValue, keccak, recovery);
        const auto wrong = review->prepare(observation, 1001, v4::PermitDecision::Approve,
            signature(fixture, true), keccak, recovery);
        if (!prepared || wrong ||
            review->prepare(observation, 1001, v4::PermitDecision::Reject,
                signedValue, keccak, recovery)) {
            return false;
        }
        if constexpr (requires { prepared->requiredSender; }) {
            return callMatches(*prepared, target, fixture, owner);
        } else {
            return callMatches(*prepared, target, fixture);
        }
    };
    const auto single = v4::PermitReview::capture(permits[0], allowances[0], 1000, keccak);
    if (!verify(single, allowances[0], vectors[0])) {
        return 1;
    }
    const auto batch = v4::PermitBatchReview::capture(permits, allowances, 1000, keccak);
    if (!verify(batch, allowances, vectors[1])) {
        return 2;
    }
    const auto transfer = v4::SignatureTransferReview::capture(transfers[0], observed, 1000, keccak);
    if (!verify(transfer, observed, vectors[2])) {
        return 3;
    }
    const auto batchTransfer = v4::SignatureTransferBatchReview::capture(transfers, observed, 1000, keccak);
    if (!verify(batchTransfer, observed, vectors[3])) {
        return 4;
    }
    const auto witness = v4::SignatureTransferReview::captureWitness(transfers[0], observed, 1000, keccak);
    if (!verify(witness, observed, vectors[4])) {
        return 5;
    }
    const auto batchWitness = v4::SignatureTransferBatchReview::captureWitness(transfers, observed, 1000, keccak);
    if (!verify(batchWitness, observed, vectors[5])) {
        return 6;
    }
    auto changed = transfers[0];
    changed.recipient = address(5);
    const auto changedWitness = v4::SignatureTransferReview::captureWitness(changed, observed, 1000, keccak);
    if (!changedWitness || changedWitness->hashes().digest == witness->hashes().digest ||
        changedWitness->prepare(observed, 1001, v4::PermitDecision::Approve,
            signature(vectors[4]), keccak, recovery)) {
        return 7;
    }
    const std::array reversed{transfers[1], transfers[0]};
    const auto changedBatch = v4::SignatureTransferBatchReview::captureWitness(reversed, observed, 1000, keccak);
    if (!changedBatch || changedBatch->hashes().digest == batchWitness->hashes().digest ||
        changedBatch->prepare(observed, 1001, v4::PermitDecision::Approve,
            signature(vectors[5]), keccak, recovery)) {
        return 8;
    }
    auto consumed = observed;
    consumed.bitmap = v4::splitTransferNonce(nonce).mask;
    if (batchWitness->prepare(consumed, 1001, v4::PermitDecision::Approve,
            signature(vectors[5]), keccak, recovery)) {
        return 9;
    }
    return 0;
}

}

auto main() -> int
{
    return run();
}
