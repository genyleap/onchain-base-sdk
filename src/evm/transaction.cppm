module;

#include <cstddef>
#include <cstdint>
#include <expected>
#include <optional>
#include <span>
#include <vector>

export module onchain.evm.transaction;

import onchain.core;

export namespace onchain::evm::transaction {

/** @brief Maximum calldata bytes accepted by the initial offline preparation policy. */
inline constexpr std::size_t maximumCalldataSize{64 * 1024};

/** @brief Recoverable unsigned preparation failure. */
enum class Error {
    InvalidChain,
    ChainMismatch,
    InvalidGasLimit,
    InvalidFeeOrder,
    SizeLimit,
    EncodingFailure
};

/**
 * @brief Explicit unsigned EIP-1559 fields for the empty-access-list profile.
 * @note Calldata is borrowed until prepare returns. An absent destination denotes
 * contract creation, not the zero address. No chain, fee or nonce is inferred.
 */
struct Fields final {
    core::UInt256 chainId{};
    std::uint64_t nonce{};
    core::UInt256 maxPriorityFeePerGas{};
    core::UInt256 maxFeePerGas{};
    std::uint64_t gasLimit{};
    std::optional<core::Address> destination{};
    core::UInt256 value{};
    std::span<const std::uint8_t> calldata{};
};

/** @brief Owning unsigned type-2 signing preimage bytes; not a signed transaction. */
using Preimage = std::vector<std::uint8_t>;

/**
 * @brief Validate explicit fields and construct the canonical unsigned type-2 preimage.
 * @param expectedChainId Caller-selected expected chain, not independent network evidence.
 * @param fields Borrowed for this call only; no retained references or views.
 * @return Owning bytes or a typed validation/encoding failure.
 * @note Only an empty access list is supported. Does not hash, sign, submit, estimate
 * fees, validate intrinsic gas, or prove network state. Allocation failure may throw.
 */
[[nodiscard]] auto prepare(
    const core::UInt256& expectedChainId, const Fields& fields) -> std::expected<Preimage, Error>;

}
