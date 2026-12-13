// Test-only scripted crypto and scope fixture; included after local aliases.
class Keccak final : public crypto::KeccakProvider {
public:
    auto digest(std::span<const std::byte>) const
        -> std::expected<core::Hash256, crypto::Error> override
    {
        constexpr std::array values{fixtureChecksum, fixtureDigest, fixturePublicHash};
        if (m_calls >= values.size()) {
            return std::unexpected{crypto::Error::ProviderFailure};
        }
        return *core::Hash256::fromHex(values[m_calls++]);
    }

private:
    mutable std::size_t m_calls{};
};

class Recovery final : public crypto::RecoveryProvider {
public:
    auto recover(const core::Hash256& digest, const crypto::Signature& signature) const
        -> std::expected<crypto::PublicKey, crypto::Error> override
    {
        if (digest != *core::Hash256::fromHex(fixtureDigest) ||
            signature.bytes() != fixtureBytes<64>(fixtureCompact) ||
            signature.parity() != fixtureParity) {
            return std::unexpected{crypto::Error::InvalidSignature};
        }
        return crypto::PublicKey::fromUncompressed(fixtureBytes<65>(fixturePublicKey));
    }
};

auto hash(std::uint8_t value) -> core::Hash256
{
    core::Hash256::Bytes bytes{};
    bytes.fill(value);
    return core::Hash256{bytes};
}

const challenge::Scope expectedScope{hash(1), hash(2)};
