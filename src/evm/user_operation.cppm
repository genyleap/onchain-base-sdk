module;

#include <array>
#include <cstdint>
#include <expected>
#include <optional>
#include <span>
#include <variant>
#include <vector>

export module onchain.evm.account.operation;

import onchain.core;
import onchain.crypto;

export namespace onchain::evm::account::operation {

/** @brief Packed EntryPoint operation failures, before any signing or I/O. */
enum class Error {
    InvalidIdentity,
    GasWidth,
    FeeOrder,
    SizeLimit,
    DelegationMismatch,
    InvalidPaymasterSignature
};

/** @brief Exact 128-bit pair in big-endian high/low order. */
using GasPair = std::array<std::uint8_t, 32>;

/** @brief Pack two unsigned quantities; reject either value above 128 bits. */
[[nodiscard]] auto packGasPair(const core::UInt256& high, const core::UInt256& low)
    -> std::expected<GasPair, Error>;

/** @brief Build v0.7 initCode from explicit factory and borrowed factory calldata. */
[[nodiscard]] auto packFactory(const core::Address& factory, std::span<const std::uint8_t> data)
    -> std::expected<std::vector<std::uint8_t>, Error>;

/** @brief Build v0.7 paymasterAndData; no sponsorship or deployment proof is implied. */
[[nodiscard]] auto packPaymaster(
    const core::Address& paymaster,
    const core::UInt256& verificationGas,
    const core::UInt256& postOpGas,
    std::span<const std::uint8_t> data) -> std::expected<std::vector<std::uint8_t>, Error>;

/** @brief Borrowed unsigned EntryPoint v0.7 operation fields for synchronous hashing. */
struct UnsignedV07 final {
    core::Address sender;
    core::UInt256 nonce;
    std::span<const std::uint8_t> initCode;
    std::span<const std::uint8_t> callData;
    core::UInt256 verificationGasLimit;
    core::UInt256 callGasLimit;
    core::UInt256 preVerificationGas;
    core::UInt256 maxPriorityFeePerGas;
    core::UInt256 maxFeePerGas;
    std::span<const std::uint8_t> paymasterAndData;
};

/** @brief Shared packed fields for v0.7, v0.8 and v0.9; preserves the original ABI. */
using PackedOperation = UnsignedV07;

/** @brief Distinguish local field rejection from caller-selected hash-provider failure. */
using Failure = std::variant<Error, crypto::Error>;

/**
 * @brief Compute the EntryPoint v0.7 userOpHash, excluding the account signature.
 * @note Chain and EntryPoint must be independently selected by the caller.
 * Dynamic inputs are borrowed only during the call and individually bounded
 * to 128 KiB. This is not simulation, account verification, signing authority,
 * sponsorship approval, or support for v0.8/v0.9 typed-data hashing.
 */
[[nodiscard]] auto hashV07(
    const UnsignedV07& operation,
    const core::Address& entryPoint,
    const core::UInt256& chainId,
    const crypto::KeccakProvider& provider) -> std::expected<core::Hash256, Failure>;

/**
 * @brief Build canonical 20-byte EIP-7702 marker followed by optional initialization data.
 * @note Does not create, sign, or verify an EIP-7702 authorization.
 */
[[nodiscard]] auto packDelegatedInitCode(std::span<const std::uint8_t> data)
    -> std::expected<std::vector<std::uint8_t>, Error>;

/**
 * @brief Compute EntryPoint v0.8 EIP-712 userOpHash.
 * @param delegate Independently authenticated current or authorized delegate address
 * when the canonical EIP-7702 initCode marker is present; otherwise absent.
 * @note Nonempty initCode must have at least 20 bytes. No chain/delegate lookup,
 * authorization or signing is performed. All paymaster bytes are committed.
 */
[[nodiscard]] auto hashV08(
    const PackedOperation& operation,
    const core::Address& entryPoint,
    const core::UInt256& chainId,
    const std::optional<core::Address>& delegate,
    const crypto::KeccakProvider& provider) -> std::expected<core::Hash256, Failure>;

/**
 * @brief Compute EntryPoint v0.9 EIP-712 userOpHash.
 * @note The same delegation contract as v0.8 applies. A recognized nonempty
 * paymaster signature suffix commits its magic but not signature bytes or length.
 * Reject malformed suffix lengths before calling the provider. No sponsor
 * signature verification, sponsorship approval or dispatch.
 */
[[nodiscard]] auto hashV09(
    const PackedOperation& operation,
    const core::Address& entryPoint,
    const core::UInt256& chainId,
    const std::optional<core::Address>& delegate,
    const crypto::KeccakProvider& provider) -> std::expected<core::Hash256, Failure>;

}
