module;

#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <span>
#include <string_view>

export module onchain.crypto;

import onchain.core;

export namespace onchain::crypto {

/** @brief Recoverable validation or provider failure. */
enum class Error {
    InvalidLength,
    InvalidParity,
    InvalidScalar,
    HighS,
    InvalidPublicKey,
    InvalidInput,
    SizeLimit,
    ProviderUnavailable,
    ProviderFailure,
    InvalidSignature
};

/** @brief Canonical low-S EVM signature with parity 0 or 1. */
class Signature final {
public:
    /** @brief Compact big-endian r followed by s (no parity byte). */
    using Bytes = std::array<std::uint8_t, 64>;

    /**
     * @brief Validate the compact representation, scalar bounds and recovery parity.
     * @note Structural validity alone does not prove signature authenticity.
     */
    [[nodiscard]] static std::expected<Signature, Error> fromCompact(
        std::span<const std::uint8_t> bytes, std::uint8_t parity) noexcept;

    /** @brief Return an owning compact representation. */
    [[nodiscard]] constexpr Bytes bytes() const noexcept
    {
        return m_bytes;
    }

    /** @brief Return the normalized recovery parity, zero or one. */
    [[nodiscard]] constexpr std::uint8_t parity() const noexcept
    {
        return m_parity;
    }

    /** @brief Compare signature bytes and parity. */
    [[nodiscard]] bool operator==(const Signature&) const noexcept = default;

private:
    explicit constexpr Signature(Bytes bytes, std::uint8_t parity) noexcept : m_bytes{bytes}, m_parity{parity}
    {
    }

    Bytes m_bytes;
    std::uint8_t m_parity;
};

/** @brief Uncompressed SEC1 public-key wire representation, not a validated curve point. */
class PublicKey final {
public:
    /** @brief Uncompressed 0x04 prefix followed by x and y coordinates. */
    using Bytes = std::array<std::uint8_t, 65>;

    /**
     * @brief Check uncompressed wire length and prefix only.
     * @note Providers must perform actual curve validation before cryptographic use.
     */
    [[nodiscard]] static std::expected<PublicKey, Error> fromUncompressed(
        std::span<const std::uint8_t> bytes) noexcept;

    /** @brief Return an owning SEC1 byte representation. */
    [[nodiscard]] constexpr Bytes bytes() const noexcept
    {
        return m_bytes;
    }

    /** @brief Compare wire representations. */
    [[nodiscard]] bool operator==(const PublicKey&) const noexcept = default;

private:
    explicit constexpr PublicKey(Bytes bytes) noexcept : m_bytes{bytes}
    {
    }

    Bytes m_bytes;
};

/**
 * @brief Caller-selected Ethereum Keccak-256 implementation boundary.
 * @note Never substitute SHA3-256. No default or fallback provider is supplied.
 * Implementations must honor synchronous borrowing and document concurrency and error behavior.
 */
class KeccakProvider {
public:
    virtual ~KeccakProvider() = default;

    /** @brief Hash borrowed bytes using Ethereum Keccak-256. */
    [[nodiscard]] virtual std::expected<core::Hash256, Error> digest(
        std::span<const std::byte> bytes) const = 0;
};

/**
 * @brief Caller-selected ECDSA public-key recovery boundary, without key custody or signing.
 * @note Implementations must validate points and signature recovery on secp256k1,
 * honor the supplied parity, and document concurrency and error behavior.
 */
class RecoveryProvider {
public:
    virtual ~RecoveryProvider() = default;

    /** @brief Recover a valid uncompressed curve point or report failure. */
    [[nodiscard]] virtual std::expected<PublicKey, Error> recover(
        const core::Hash256& digest, const Signature& signature) const = 0;
};

/** @brief EVM function selector in wire order. */
using Selector = std::array<std::uint8_t, 4>;

/** @brief Maximum caller-supplied canonical signature length. */
inline constexpr std::size_t maximumSignatureTextSize{4096};

/**
 * @brief Hash a caller-supplied canonical ABI signature and take its first four bytes.
 * @note Checks length and printable non-space ASCII only; does not parse or canonicalize types.
 * The provider is explicitly trusted by the caller.
 */
[[nodiscard]] std::expected<Selector, Error> deriveFunctionSelector(
    const KeccakProvider& provider, std::string_view canonicalSignature);

/**
 * @brief Recover and compare the expected key, including recovery parity.
 * @note Provider failures propagate; no independent proof of provider correctness.
 */
[[nodiscard]] std::expected<bool, Error> verifyRecoveredKey(const RecoveryProvider& provider,
    const core::Hash256& digest, const Signature& signature, const PublicKey& expectedKey);

/**
 * @brief Recover a key and derive its EVM address from Keccak of x || y.
 * @note Requires both trusted providers; excludes the SEC1 prefix from the hash.
 */
[[nodiscard]] std::expected<core::Address, Error> recoverAddress(const RecoveryProvider& recovery,
    const KeccakProvider& keccak, const core::Hash256& digest, const Signature& signature);

}
