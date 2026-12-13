module;

#include <expected>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>

export module onchain.base.read_https;

import onchain.base.earn;
import onchain.base.stocks;
import onchain.base.read_http;
import onchain.transport;
import onchain.transport.https;

export namespace onchain::base::read_https {

/**
 * @brief Submit an Earn read to a concrete HTTPS adapter configured for api.base.org:443.
 * @note No caller-declared origin. A mismatch fails before acceptance and without
 * a callback. TLS authentication occurs during the exchange against the adapter's
 * configured trust roots. The caller drives poll and owns adapter lifetime.
 * No redirect, credentials, automatic pagination or financial actions.
 */
[[nodiscard]] auto submit(
    transport::HttpsHttpTransport& adapter,
    earn::ReadRequest plan,
    transport::Options options,
    transport::Clock::time_point now,
    read_http::EarnCompletion completion) -> std::expected<void, read_http::StartFailure>;

/** @brief Same contract for the Coinbase api.coinbase.com:443 identity. */
[[nodiscard]] auto submit(
    transport::HttpsHttpTransport& adapter,
    stocks::ReadRequest plan,
    transport::Options options,
    transport::Clock::time_point now,
    read_http::StocksCompletion completion) -> std::expected<void, read_http::StartFailure>;

/** @brief Create bounded catalog acquisition after checking the configured TLS identity. */
[[nodiscard]] auto catalogSequence(
    transport::HttpsHttpTransport& adapter,
    std::uint16_t pageSize,
    bool includeZeroSupply,
    std::size_t pageBudget,
    transport::Options options)
    -> std::expected<std::unique_ptr<read_http::StocksSequenceSession>, read_http::SequenceFailure>;

/** @brief Same origin binding for corporate action history. */
[[nodiscard]] auto actionSequence(
    transport::HttpsHttpTransport& adapter,
    std::uint16_t pageSize,
    const std::optional<stocks::MetadataPolicy>& policy,
    std::size_t pageBudget,
    transport::Options options)
    -> std::expected<std::unique_ptr<read_http::StocksSequenceSession>, read_http::SequenceFailure>;

/** @brief Origin-bound Stocks asset reference GET, without redirect following. */
[[nodiscard]] auto submit(
    transport::HttpsHttpTransport& adapter,
    stocks::AssetReadRequest plan,
    transport::Options options,
    transport::Clock::time_point now,
    read_http::AssetCompletion completion) -> std::expected<void, read_http::StartFailure>;

/** @brief Enriched discovery bound to the retained api.base.org:443 identity. */
[[nodiscard]] auto submit(
    transport::HttpsHttpTransport& adapter,
    earn::CatalogReadRequest plan,
    transport::Options options,
    transport::Clock::time_point now,
    read_http::CatalogCompletion completion) -> std::expected<void, read_http::StartFailure>;

/** @brief Origin-bound Earn GET with opt-in typed rejection diagnostics. */
[[nodiscard]] auto submitDetailed(
    transport::HttpsHttpTransport& adapter,
    earn::ReadRequest plan,
    transport::Options options,
    transport::Clock::time_point now,
    read_http::DetailedEarnCompletion completion) -> std::expected<void, read_http::StartFailure>;

/** @brief Origin-bound enriched discovery with opt-in typed rejection diagnostics. */
[[nodiscard]] auto submitDetailed(
    transport::HttpsHttpTransport& adapter,
    earn::CatalogReadRequest plan,
    transport::Options options,
    transport::Clock::time_point now,
    read_http::DetailedCatalogCompletion completion)
    -> std::expected<void, read_http::StartFailure>;

/** @brief Origin-bound enriched Earn position read. */
[[nodiscard]] auto submit(
    transport::HttpsHttpTransport& adapter,
    earn::PositionReadRequest plan,
    transport::Options options,
    transport::Clock::time_point now,
    read_http::PositionCompletion completion) -> std::expected<void, read_http::StartFailure>;

/** @brief Origin-bound enriched position read with typed service diagnostics. */
[[nodiscard]] auto submitDetailed(
    transport::HttpsHttpTransport& adapter,
    earn::PositionReadRequest plan,
    transport::Options options,
    transport::Clock::time_point now,
    read_http::DetailedPositionCompletion completion)
    -> std::expected<void, read_http::StartFailure>;

}
