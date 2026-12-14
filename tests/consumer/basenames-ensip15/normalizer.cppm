module;

#include <expected>
#include <string>
#include <string_view>

export module onchain.identity.basenames.ensip15.candidate;

import onchain.crypto;
import onchain.identity.basenames;

export namespace onchain::identity::basenames {

/**
 * @brief Experimental adapter for the pinned z-ens-normalize C ABI.
 * @note This is a standalone qualification component, not a default SDK
 * provider. Applies existing SDK UTF-8 and byte budgets around the foreign
 * call. Input is borrowed synchronously; returned bytes are copied and owned.
 * The pinned library owns its process-wide tables; do not deinitialize it
 * concurrently or while results are alive. No I/O, fallback or identity proof.
 * Native provider conformance and concurrent execution require qualification.
 */
class ZigEnsNormalizer final : public NameNormalizer {
public:
    [[nodiscard]] auto normalize(std::string_view name) const
        -> std::expected<std::string, crypto::Error> override;
};

}
