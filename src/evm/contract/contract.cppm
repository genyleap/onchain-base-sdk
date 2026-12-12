module;

#include <array>
#include <cstdint>
#include <expected>
#include <span>
#include <vector>

export module onchain.evm.contract;

import onchain.core;

export namespace onchain::evm::contract {

/** @brief Caller-selected chain and contract address; not proof of deployed code. */
struct Target final {
    core::UInt256 chainId;
    core::Address address;
};

/** @brief Owning passive call description, without signing or dispatch authority. */
struct Call final {
    Target target;
    std::vector<std::uint8_t> calldata;
};

/** @brief Local call assembly failure, distinct from ABI schema errors. */
enum class Error {
    InvalidChain,
    InvalidAlignment,
    SizeLimit
};

/**
 * @brief Prefix a selector to already encoded ABI tuple bytes and bind the destination.
 * @note Reject zero chain, non-word-aligned data and data exceeding the ABI tuple limit.
 * The caller must encode and validate the schema separately; this does not verify that
 * the selector or parameters belong to the contract. Input is borrowed only during
 * the call; output owns its bytes. Allocation failures may propagate. Transaction
 * preparation and transport enforce their own limits independently.
 */
[[nodiscard]] auto bindCall(
    Target target,
    const std::array<std::uint8_t, 4>& selector,
    std::span<const std::uint8_t> parameters) -> std::expected<Call, Error>;

}
