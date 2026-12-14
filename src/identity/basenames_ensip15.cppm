module;

#include <expected>
#include <string>
#include <string_view>

export module onchain.identity.basenames.ensip15;

import onchain.crypto;
import onchain.identity.basenames;

export namespace onchain::identity::basenames::ensip15 {

/**
 * @brief Native C++26 ENSIP-15 qualification implementation.
 * @note Unicode 17.0.0 / ENS reference 1.11.1. Uses immutable compiled tables
 * and no foreign library. The SDK byte profile remains enforced; input is
 * borrowed synchronously, result owns its bytes. No registration or identity
 * proof. Conformance is specific to the pinned reference revision.
 */
class NativeEnsNormalizer final : public NameNormalizer {
public:
    [[nodiscard]] auto normalize(std::string_view name) const
        -> std::expected<std::string, crypto::Error> override;
};

/** @brief Raw ENS reference-profile normalization with a 128 KiB input/output limit.
 * @note Unlike NativeEnsNormalizer, this does not enforce the SDK name/label
 * byte profile. Use the bounded class for resolver/namehash integration.
 * Returns owned bytes or typed errors; allocation exceptions may propagate.
 */
[[nodiscard]] auto normalizeRawEns(std::string_view name)
    -> std::expected<std::string, crypto::Error>;

/** @brief Unicode 17 canonical NFC (compose=true) or NFD with a 128 KiB limit.
 * @note No ENS policy checks. Input borrowed synchronously; result owns bytes.
 * Intended for independent Unicode conformance; allocation exceptions may propagate.
 */
[[nodiscard]] auto normalizeCanonical(std::string_view text, bool compose)
    -> std::expected<std::string, crypto::Error>;

}
