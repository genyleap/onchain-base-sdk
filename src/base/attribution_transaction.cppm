module;

#include <cstdint>
#include <expected>
#include <span>
#include <variant>
#include <vector>

export module onchain.base.attribution.transaction;

import onchain.core;
import onchain.base.attribution;
import onchain.evm.transaction;

export namespace onchain::base::attribution::transaction {

/** @brief Caller attestation of target compatibility, not authorization to send. */
enum class TrailingDataPolicy {
    Unverified,
    AcceptsTrailingData
};

enum class Error {
    UnsupportedChain,
    TargetCompatibilityRequired,
    CreationUnsupported,
    ExistingMarker,
    SizeLimit
};

using Value = std::variant<Attribution, StructuredAttribution>;
using Failure = std::variant<Error, attribution::Error, evm::transaction::Error>;

/** @brief Owning attributed calldata and canonical unsigned type-2 preimage. */
struct Prepared final {
    std::vector<std::uint8_t> calldata;
    evm::transaction::Preimage preimage;
};

/** @brief Explicitly append one attribution suffix before unsigned preparation.
 * @note Base Mainnet/Sepolia only. Caller attests target accepts trailing data.
 * Reject contract creation and any existing trailing ERC-8021 marker, even
 * malformed or unsupported. No gas inference, hashing, signing, or submission.
 * Inputs unchanged; no borrowed references retained.
 */
[[nodiscard]] auto prepare(
    const core::UInt256& expectedChain, const evm::transaction::Fields& fields,
    const Value& value, TrailingDataPolicy policy) -> std::expected<Prepared, Failure>;

}
