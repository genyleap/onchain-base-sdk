module;

#include <cstddef>
#include <expected>
#include <span>

export module onchain.crypto.keccak;

import onchain.core;
import onchain.crypto;

export namespace onchain::crypto {

/** @brief Initial resource limit for the experimental one-shot Keccak adapter. */
inline constexpr std::size_t maximumKeccakInputSize{1024 * 1024};

/**
 * @brief Experimental Ethereum Keccak-256 adapter using ethash::keccak 1.1.0.
 * @note Stateless synchronous calls; no SHA3 fallback. Source signature and external
 * security qualification remain pending. Inputs larger than the resource limit are rejected.
 */
class EthashKeccak final : public KeccakProvider {
public:
    /** @brief Hash borrowed bytes with Ethereum Keccak-256. */
    [[nodiscard]] auto digest(
        std::span<const std::byte> bytes) const -> std::expected<core::Hash256, Error> override;
};

}
