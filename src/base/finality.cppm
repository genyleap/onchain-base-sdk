module;

#include <expected>
#include <optional>

export module onchain.base.finality;

import onchain.core;
import onchain.evm.events;

export namespace onchain::base::finality {

using evm::events::BlockPosition;

/** @brief Caller-attested coherent provider view, not a consensus proof. */
struct Heads final {
    BlockPosition unsafe;
    BlockPosition safe;
    BlockPosition finalized;
};

enum class Status {
    Unknown,
    Noncanonical,
    Unsafe,
    Safe,
    Finalized
};

enum class Error {
    UnsupportedChain,
    ChainMismatch,
    InvalidIdentity,
    InconsistentHeads,
    InconsistentCanonical
};

/**
 * @brief Classify a candidate relative to one attested coherent head view.
 * @param canonicalAtHeight Optional canonical block identity at the candidate height,
 * from the same view. Required for non-head historical blocks; absence is not
 * evidence of a fork. Exact head identities can establish membership directly.
 * @note Heights alone never establish membership. The caller must attest that
 * heads share a canonical ancestry and observations are coherent; this function
 * checks only local identity/order consistency. No time heuristic, Flashblocks
 * preconfirmation, withdrawal settlement or independent L1 finality proof.
 */
[[nodiscard]] auto classify(
    const Heads& heads, const BlockPosition& candidate,
    const std::optional<BlockPosition>& canonicalAtHeight = std::nullopt) noexcept
    -> std::expected<Status, Error>;

}
