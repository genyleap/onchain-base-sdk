module;

#include <cstddef>
#include <cstdint>
#include <expected>
#include <span>
#include <variant>

export module onchain.base.gas_price_oracle;

import onchain.core;
import onchain.encoding.abi;
import onchain.evm.contract;

export namespace onchain::base::gas_price_oracle {

/** @brief Explicit observed method availability, not an inferred activation schedule. */
enum class Profile {
    Bedrock,
    Fjord,
    Isthmus
};

enum class Error {
    UnsupportedChain,
    UnsupportedProfile,
    MethodUnavailable,
    EmptyTransaction,
    SizeLimit
};

using Failure = std::variant<Error, evm::contract::Error, encoding::abi::Error>;
using PreparedCall = std::expected<evm::contract::Call, Failure>;

/** @brief Local unsigned wire input budget, not a protocol transaction size limit. */
inline constexpr std::size_t maximumUnsignedSize{128 * 1024};

/** @brief Estimate L1 fee from caller-supplied unsigned serialized transaction bytes.
 * @note Does not validate serialization or infer the chain/fork from bytes.
 */
[[nodiscard]] auto getL1Fee(
    const core::UInt256& chainId,
    Profile profile,
    std::span<const std::uint8_t> unsignedTransaction) -> PreparedCall;

/** @brief Fjord+ size-based L1 estimate; not a guaranteed upper bound. */
[[nodiscard]] auto getL1FeeUpperBound(
    const core::UInt256& chainId, Profile profile, const core::UInt256& unsignedSize)
    -> PreparedCall;

/** @brief Isthmus+ operator fee observation for caller-selected gas units. */
[[nodiscard]] auto getOperatorFee(
    const core::UInt256& chainId, Profile profile, const core::UInt256& gas)
    -> PreparedCall;

/** @brief Decode exactly one canonical uint256 fee in wei. */
[[nodiscard]] auto decodeFee(std::span<const std::uint8_t> bytes)
    -> std::expected<core::UInt256, encoding::abi::Error>;

}
