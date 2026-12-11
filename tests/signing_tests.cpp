#include <algorithm>
#include <array>
#include <cstddef>
#include <expected>
#include <span>
#include <type_traits>
#include <utility>
#include <variant>
#include <vector>

import onchain.core;
import onchain.crypto;
import onchain.evm.transaction;
import onchain.evm.transaction.signing;

namespace {

namespace tx = onchain::evm::transaction;

namespace signing = tx::signing;

namespace crypto = onchain::crypto;

using onchain::core::Address;

using onchain::core::Hash256;

using onchain::core::UInt256;

class RecordingProvider final : public crypto::KeccakProvider {
public:
    explicit RecordingProvider(bool shouldFail) : m_shouldFail{shouldFail}
    {
    }

    [[nodiscard]] auto digest(std::span<const std::byte> bytes) const
        -> std::expected<Hash256, crypto::Error> override
    {
        ++m_calls;
        constexpr std::array<unsigned char, 11> expected{
            0x02, 0xc9, 0x01, 0x80, 0x80, 0x80, 0x01, 0x80, 0x80, 0x80, 0xc0};
        constexpr std::array<unsigned char, 13> withData{
            0x02, 0xcb, 0x01, 0x80, 0x80, 0x80, 0x01, 0x80, 0x80, 0x82, 0xab, 0xcd, 0xc0};
        m_matches = m_calls == 2 && !m_shouldFail
                        ? std::ranges::equal(bytes, std::as_bytes(std::span{withData}))
                        : std::ranges::equal(bytes, std::as_bytes(std::span{expected}));
        if (m_shouldFail) {
            return std::unexpected{crypto::Error::ProviderFailure};
        }
        Hash256::Bytes result{};
        result.back() = 0x42;
        return Hash256{result};
    }

    [[nodiscard]] int calls() const noexcept
    {
        return m_calls;
    }

    [[nodiscard]] bool matches() const noexcept
    {
        return m_matches;
    }

private:
    bool m_shouldFail;
    mutable int m_calls{};
    mutable bool m_matches{};
};

}

int main()
{
    const auto chain = UInt256::fromQuantity("0x1");
    const auto wrongChain = UInt256::fromQuantity("0x2");
    if (!chain || !wrongChain) {
        return 1;
    }

    const tx::Fields fields{.chainId = *chain, .gasLimit = 1};
    const RecordingProvider provider{false};
    const auto result = signing::deriveSigningDigest(*chain, fields, provider);
    Hash256::Bytes expected{};
    expected.back() = 0x42;
    if (!result || result->value != Hash256{expected} || provider.calls() != 1 ||
        !provider.matches()) {
        return 2;
    }

    const auto invalid = signing::deriveSigningDigest(*wrongChain, fields, provider);
    if (invalid || invalid.error() != signing::DigestError{tx::Error::ChainMismatch} ||
        provider.calls() != 1) {
        return 3;
    }

    const RecordingProvider unavailable{true};
    const auto failed = signing::deriveSigningDigest(*chain, fields, unavailable);
    if (failed || failed.error() != signing::DigestError{crypto::Error::ProviderFailure} ||
        unavailable.calls() != 1 || !unavailable.matches()) {
        return 4;
    }
    static_assert(!std::is_default_constructible_v<signing::PreparedTransaction>);
    static_assert(!std::is_copy_assignable_v<signing::PreparedTransaction>);
    static_assert(std::is_nothrow_copy_constructible_v<signing::PreparedTransaction>);

    Address::Bytes signerBytes{};
    signerBytes.back() = 0x42;
    const Address signer{signerBytes};
    std::array<unsigned char, 2> data{0xab, 0xcd};
    auto snapshotFields = fields;
    snapshotFields.calldata = data;
    const auto wire = tx::prepare(*chain, snapshotFields);
    const auto captured =
        signing::PreparedTransaction::capture(*chain, snapshotFields, signer, provider);
    if (!wire || !captured || captured->preimage() != *wire || captured->chainId() != *chain ||
        captured->expectedSigner() != signer ||
        captured->signingDigest().value != Hash256{expected} || provider.calls() != 2 ||
        !provider.matches()) {
        return 5;
    }
    data[0] = 0;
    snapshotFields.chainId = *wrongChain;
    snapshotFields.gasLimit = 0;
    auto exported = captured->preimage();
    exported[0] = 0;
    auto copied = *captured;
    const auto moved = std::move(copied);
    if (captured->preimage() != *wire || copied.preimage() != *wire || moved.preimage() != *wire ||
        copied.signingDigest().value != Hash256{expected}) {
        return 6;
    }
    const auto rejected =
        signing::PreparedTransaction::capture(*wrongChain, fields, signer, provider);
    if (rejected || rejected.error() != signing::DigestError{tx::Error::ChainMismatch} ||
        provider.calls() != 2) {
        return 7;
    }
    const auto providerFailed =
        signing::PreparedTransaction::capture(*chain, fields, signer, unavailable);
    if (providerFailed ||
        providerFailed.error() != signing::DigestError{crypto::Error::ProviderFailure} ||
        unavailable.calls() != 2) {
        return 8;
    }
    return 0;
}
