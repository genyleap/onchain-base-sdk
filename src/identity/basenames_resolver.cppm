module;

#include <cstddef>
#include <cstdint>
#include <expected>
#include <optional>
#include <span>
#include <string>
#include <variant>

export module onchain.identity.basenames.resolver;

import onchain.core;
import onchain.encoding.abi;
import onchain.evm.contract;

export namespace onchain::identity::basenames::resolver {

/** @brief Local validation failures, separate from ABI and call binding errors. */
enum class Error {
    UnsupportedChain,
    ZeroDestination,
    InvalidAddressRecord,
    SizeLimit,
    ZeroAccount
};

/** @brief Typed local, ABI or call assembly failure. */
using Failure = std::variant<Error, encoding::abi::Error, evm::contract::Error>;

/** @brief Owning passive call or preparation failure. */
using PreparedCall = std::expected<evm::contract::Call, Failure>;

/** @brief Local byte cap for an unverified reverse-name candidate. */
inline constexpr std::size_t maximumNameRecordSize{255};

/**
 * @brief Prepare registry resolver(bytes32) on an explicitly selected Base deployment.
 * @note Reject unsupported chain or zero destination; no RPC or deployment verification.
 * Output owns calldata; allocation failures may propagate.
 */
[[nodiscard]] auto getResolver(evm::contract::Target registry, const core::Hash256& node)
    -> PreparedCall;

/**
 * @brief Prepare addr(bytes32,uint256) with the target chain's ENSIP-11 coin type.
 * @note The caller authenticates the resolver destination independently.
 * No fallback to Ethereum's addr(bytes32), no RPC; output owns calldata.
 */
[[nodiscard]] auto getAddress(evm::contract::Target resolver, const core::Hash256& node)
    -> PreparedCall;

/** @brief Prepare name(bytes32) for an explicitly selected resolver and reverse node.
 * @note Same chain and destination checks as getResolver; no identity claim.
 */
[[nodiscard]] auto getName(evm::contract::Target resolver, const core::Hash256& node)
    -> PreparedCall;

/** @brief Prepare ENSIP-19 standalone registrar nameForAddr(address).
 * @note Explicitly selected Base or Base Sepolia registrar; not the native
 * Basenames registry-based ReverseRegistrar. Reject zero account/destination.
 * No implicit discovery, fallback, I/O or identity proof. Output owns calldata.
 */
[[nodiscard]] auto getRegistrarName(evm::contract::Target registrar, const core::Address& account)
    -> PreparedCall;

/** @brief Decode one strict ABI address; zero means no configured resolver.
 * @note Input is borrowed only during the call. Result is not deployment evidence.
 */
[[nodiscard]] auto decodeResolver(std::span<const std::uint8_t> bytes)
    -> std::expected<std::optional<core::Address>, Failure>;

/** @brief Decode strict ABI bytes; empty means absent, nonempty must be a nonzero 20-byte address.
 * @note No claim of record origin, chain correlation or ownership.
 */
[[nodiscard]] auto decodeAddress(std::span<const std::uint8_t> bytes)
    -> std::expected<std::optional<core::Address>, Failure>;

/** @brief Decode one bounded ABI UTF-8 string; empty means absent.
 * @note Returned text is an owning, unverified candidate, not normalized or display-safe.
 * Callers must validate and confirm forward resolution before treating it as primary.
 */
[[nodiscard]] auto decodeName(std::span<const std::uint8_t> bytes)
    -> std::expected<std::optional<std::string>, Failure>;

}
