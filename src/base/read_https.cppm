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
[[nodiscard]] std::expected<void, read_http::StartFailure> submit(transport::HttpsHttpTransport& adapter,
    earn::ReadRequest plan, transport::Options options, transport::Clock::time_point now,
    read_http::EarnCompletion completion);

/** @brief Same contract for the Coinbase api.coinbase.com:443 identity. */
[[nodiscard]] std::expected<void, read_http::StartFailure> submit(transport::HttpsHttpTransport& adapter,
    stocks::ReadRequest plan, transport::Options options, transport::Clock::time_point now,
    read_http::StocksCompletion completion);

/** @brief Create bounded catalog acquisition after checking the configured TLS identity. */
[[nodiscard]] auto catalogSequence(transport::HttpsHttpTransport& adapter, std::uint16_t pageSize,
    bool includeZeroSupply, std::size_t pageBudget, transport::Options options)
    -> std::expected<std::unique_ptr<read_http::StocksSequenceSession>, read_http::SequenceFailure>;

/** @brief Same origin binding for corporate action history. */
[[nodiscard]] auto actionSequence(transport::HttpsHttpTransport& adapter, std::uint16_t pageSize,
    const std::optional<stocks::MetadataPolicy>& policy, std::size_t pageBudget, transport::Options options)
    -> std::expected<std::unique_ptr<read_http::StocksSequenceSession>, read_http::SequenceFailure>;

/** @brief Origin-bound Stocks asset reference GET, without redirect following. */
[[nodiscard]] std::expected<void, read_http::StartFailure> submit(transport::HttpsHttpTransport& adapter,
    stocks::AssetReadRequest plan, transport::Options options, transport::Clock::time_point now,
    read_http::AssetCompletion completion);

/** @brief Enriched discovery bound to the retained api.base.org:443 identity. */
[[nodiscard]] std::expected<void, read_http::StartFailure> submit(transport::HttpsHttpTransport& adapter,
    earn::CatalogReadRequest plan, transport::Options options, transport::Clock::time_point now,
    read_http::CatalogCompletion completion);

/** @brief Origin-bound Earn GET with opt-in typed rejection diagnostics. */
[[nodiscard]] std::expected<void, read_http::StartFailure> submitDetailed(
    transport::HttpsHttpTransport& adapter, earn::ReadRequest plan, transport::Options options,
    transport::Clock::time_point now, read_http::DetailedEarnCompletion completion);

/** @brief Origin-bound enriched discovery with opt-in typed rejection diagnostics. */
[[nodiscard]] std::expected<void, read_http::StartFailure> submitDetailed(
    transport::HttpsHttpTransport& adapter, earn::CatalogReadRequest plan, transport::Options options,
    transport::Clock::time_point now, read_http::DetailedCatalogCompletion completion);

/** @brief Origin-bound enriched Earn position read. */
[[nodiscard]] std::expected<void, read_http::StartFailure> submit(transport::HttpsHttpTransport& adapter,
    earn::PositionReadRequest plan, transport::Options options, transport::Clock::time_point now,
    read_http::PositionCompletion completion);

/** @brief Origin-bound enriched position read with typed service diagnostics. */
[[nodiscard]] std::expected<void, read_http::StartFailure> submitDetailed(
    transport::HttpsHttpTransport& adapter, earn::PositionReadRequest plan, transport::Options options,
    transport::Clock::time_point now, read_http::DetailedPositionCompletion completion);

}
