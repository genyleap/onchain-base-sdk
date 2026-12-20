module;

#include <expected>
#include <secp256k1.h>
#include <secp256k1_recovery.h>

module onchain.crypto.secp256k1;

namespace onchain::crypto {

namespace {

void ensureSelfTest()
{
    static const bool passed = [] {
        secp256k1_selftest();
        return true;
    }();
    static_cast<void>(passed);
}

}

auto Secp256k1Recovery::recover(
    const core::Hash256& digest, const Signature& signature) const -> std::expected<PublicKey, Error>
{
    ensureSelfTest();

    const auto compact = signature.bytes();
    const auto hash = digest.bytes();
    const auto* context = secp256k1_context_static;

    secp256k1_ecdsa_recoverable_signature recoverable{};
    if (secp256k1_ecdsa_recoverable_signature_parse_compact(
            context, &recoverable, compact.data(), signature.parity()) != 1) {
        return std::unexpected{Error::InvalidSignature};
    }

    secp256k1_pubkey key{};
    if (secp256k1_ecdsa_recover(context, &key, &recoverable, hash.data()) != 1) {
        return std::unexpected{Error::InvalidSignature};
    }

    secp256k1_ecdsa_signature ordinary{};
    if (secp256k1_ecdsa_recoverable_signature_convert(context, &ordinary, &recoverable) != 1 ||
        secp256k1_ecdsa_verify(context, &ordinary, hash.data(), &key) != 1) {
        return std::unexpected{Error::InvalidSignature};
    }

    PublicKey::Bytes serialized{};
    auto size = serialized.size();
    if (secp256k1_ec_pubkey_serialize(context, serialized.data(), &size, &key, SECP256K1_EC_UNCOMPRESSED) !=
            1 ||
        size != serialized.size()) {
        return std::unexpected{Error::ProviderFailure};
    }
    return PublicKey::fromUncompressed(serialized);
}

}
