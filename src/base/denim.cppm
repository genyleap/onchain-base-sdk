module;

#include <cstdint>
#include <expected>
#include <optional>
#include <string>
#include <string_view>
#include <variant>

export module onchain.base.denim;

import onchain.core;
import onchain.evm.events;
import onchain.evm.events.rpc;
import onchain.rpc.codec;

export namespace onchain::base::denim {

/** @brief Provider-observed canonical block header; not consensus or finality proof. */
struct TimedHeader final {
    evm::events::BlockHeader header;
    std::uint64_t timestampSeconds;
    std::optional<std::uint64_t> timestampMilliseconds;
};

enum class Error {
    UnsupportedChain,
    InvalidIdentity,
    InvalidTimestamp,
    MissingMilliseconds,
    NonAdjacent,
    InvalidCadence
};

using Failure = std::variant<Error, evm::events::rpc::Failure, onchain::rpc::codec::Error>;

/** @brief Decode standard block/newHeads result with optional Denim timestampMs.
 * @note No inference of milliseconds from block height or whole seconds.
 * Caller authenticates the endpoint, chain and request/notification correlation.
 */
[[nodiscard]] auto decodeHeader(const core::UInt256& chain,
    const onchain::rpc::codec::Success& result) -> std::expected<TimedHeader, Failure>;

/** @brief Validate an adjacent post-Denim pair, including exact 200ms progression.
 * @note Both timestamps must be independently observed. Not a consensus proof;
 * caller establishes activation and canonical membership. Use existing BlockCursor
 * for duplicate/gap/fork detection and recovery.
 */
[[nodiscard]] auto validateAdjacent(const TimedHeader& parent, const TimedHeader& child)
    noexcept -> std::expected<void, Error>;

/** @brief Passive canonical read/subscription plan, not a network operation. */
struct Request final {
    std::string_view method;
    std::string params;
};

[[nodiscard]] auto subscribeHeads() -> Request;
[[nodiscard]] auto latestBlock() -> Request;
[[nodiscard]] auto blockByHash(const core::Hash256& hash) -> std::expected<Request, Error>;

}
