module;

#include <cstddef>
#include <expected>
#include <string>
#include <string_view>

export module onchain.identity.basenames;

import onchain.core;
import onchain.crypto;

export namespace onchain::identity::basenames {

/** @brief SDK-local byte limit for the restricted ASCII name profile. */
inline constexpr std::size_t maximumNameSize{255};

/** @brief SDK-local byte limit for one ASCII label. */
inline constexpr std::size_t maximumLabelSize{63};

/**
 * @brief Explicitly lowercase the restricted ASCII alphanumeric name profile.
 * @note ASCII A-Z map to a-z; digits and dots are unchanged. Empty input is
 * the root. All other bytes, empty labels and excess length are rejected.
 * No trimming, Unicode mapping, punycode conversion or full ENSIP-15 claim.
 * Returns an owning canonical name; allocation failures may propagate.
 */
[[nodiscard]] auto normalizeAsciiName(std::string_view name)
    -> std::expected<std::string, crypto::Error>;

/**
 * @brief Derive an ENS namehash for a restricted canonical ASCII name.
 * @note Empty input denotes the root node. Nonempty labels contain only lowercase
 * ASCII letters and digits, separated by single dots. No normalization is
 * attempted; this is not full ENSIP-15 validation. Reject malformed input or
 * exceeded limits before calling the trusted provider. Provider errors propagate.
 * Input is borrowed synchronously; output owns its bytes. No I/O, registration,
 * or resolution; concurrency and exceptional failures depend on the provider.
 */
[[nodiscard]] auto nameHash(std::string_view name, const crypto::KeccakProvider& provider)
    -> std::expected<core::Hash256, crypto::Error>;

/**
 * @brief Normalize an opt-in ASCII subset with hyphens, dollars and leading underscores.
 * @note Same byte limits and root semantics as normalizeAsciiName. Reject a
 * label with two hyphens in positions three and four or an underscore after
 * any other character. Only ASCII letters, digits, hyphens, dollars, leading
 * underscores and dot separators are supported. Not full ENSIP-15 or a
 * registration policy. Returns owned text; allocation failures may propagate.
 */
[[nodiscard]] auto normalizeExtendedAsciiName(std::string_view name)
    -> std::expected<std::string, crypto::Error>;

/**
 * @brief Hash a canonical name in the opt-in extended ASCII profile.
 * @note Does not normalize input; rejects uppercase or invalid labels before
 * invoking the provider. Same lifetime and failure contract as nameHash.
 */
[[nodiscard]] auto nameHashExtendedAscii(
    std::string_view name,
    const crypto::KeccakProvider& provider) -> std::expected<core::Hash256, crypto::Error>;

/**
 * @brief Caller-selected ENS name normalization boundary, without a default implementation.
 * @note Implementations must validate and normalize according to the selected
 * ENSIP-15 revision and document conformance, Unicode data, concurrency and
 * exceptions. Input is borrowed synchronously; result owns UTF-8 bytes.
 * The SDK trusts the selected implementation for normalization semantics.
 */
class NameNormalizer {
public:
    virtual ~NameNormalizer() = default;

    [[nodiscard]] virtual auto normalize(std::string_view name) const
        -> std::expected<std::string, crypto::Error> = 0;
};

/**
 * @brief Explicitly normalize a bounded UTF-8 name using the caller's provider.
 * @note Empty input denotes the root, without invoking the provider. Other
 * inputs must be well-formed UTF-8 without C0/C1 controls or DEL, at most
 * maximumNameSize bytes. Output must be nonempty with nonempty dot-separated
 * labels within the existing byte limits. Reject malformed provider output.
 * Provider semantics, resource use and exceptions remain its responsibility.
 * A separate BasenamesEnsip15 component supplies native normalization.
 * This wrapper itself does not establish registration or display safety.
 */
[[nodiscard]] auto normalizeUtf8Name(std::string_view name, const NameNormalizer& normalizer)
    -> std::expected<std::string, crypto::Error>;

/**
 * @brief Hash only the exact canonical UTF-8 name accepted by the normalizer.
 * @note Normalization must reproduce input byte-for-byte before hashing.
 * No silent transformation, fallback or authentication. Both providers are
 * explicitly trusted; errors propagate. Input is borrowed synchronously.
 */
[[nodiscard]] auto nameHashNormalizedUtf8(
    std::string_view name,
    const NameNormalizer& normalizer,
    const crypto::KeccakProvider& provider) -> std::expected<core::Hash256, crypto::Error>;

/** @brief Map the two supported Base chain IDs to ENSIP-11 coin types; reject other chains. */
[[nodiscard]] auto coinType(const core::UInt256& chainId)
    -> std::expected<core::UInt256, crypto::Error>;

/**
 * @brief Derive the ENSIP-19 Base-specific reverse node for an exact address.
 * @note Only Base 8453 and Base Sepolia 84532 are accepted. No claim of a
 * registered record or authenticated identity. Provider errors propagate;
 * serialization of the address may allocate. No network operation.
 */
[[nodiscard]] auto reverseNode(
    const core::Address& account,
    const core::UInt256& chainId,
    const crypto::KeccakProvider& provider) -> std::expected<core::Hash256, crypto::Error>;

}
