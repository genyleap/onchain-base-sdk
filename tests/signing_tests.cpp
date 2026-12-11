#include <algorithm>
#include <array>
#include <cstddef>
#include <expected>
#include <span>
#include <variant>

import onchain.core;
import onchain.crypto;
import onchain.evm.transaction;
import onchain.evm.transaction.signing;

namespace {

namespace tx = onchain::evm::transaction;

namespace signing = tx::signing;

namespace crypto = onchain::crypto;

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
        m_matches = std::ranges::equal(bytes, std::as_bytes(std::span{expected}));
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
    return 0;
}
