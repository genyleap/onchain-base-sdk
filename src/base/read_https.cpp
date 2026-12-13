module;

#include <expected>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <utility>

module onchain.base.read_https;

import onchain.base.earn;
import onchain.base.stocks;
import onchain.base.read_http;
import onchain.transport;
import onchain.transport.https;

namespace onchain::base::read_https {

auto submit(
    transport::HttpsHttpTransport& adapter,
    earn::ReadRequest plan,
    transport::Options options,
    transport::Clock::time_point now,
    read_http::EarnCompletion completion) -> std::expected<void, read_http::StartFailure>
{
    if (!adapter.matchesOrigin("api.base.org", 443)) {
        return std::unexpected{read_http::StartFailure{read_http::Error::OriginMismatch}};
    }
    return read_http::submit(
        adapter, earn::ReadRequest::origin, std::move(plan), options, now, std::move(completion));
}

auto submit(
    transport::HttpsHttpTransport& adapter,
    stocks::ReadRequest plan,
    transport::Options options,
    transport::Clock::time_point now,
    read_http::StocksCompletion completion) -> std::expected<void, read_http::StartFailure>
{
    if (!adapter.matchesOrigin("api.coinbase.com", 443)) {
        return std::unexpected{read_http::StartFailure{read_http::Error::OriginMismatch}};
    }
    return read_http::submit(
        adapter, stocks::ReadRequest::origin, std::move(plan), options, now, std::move(completion));
}

auto catalogSequence(
    transport::HttpsHttpTransport& adapter,
    std::uint16_t pageSize,
    bool includeZeroSupply,
    std::size_t pageBudget,
    transport::Options options)
    -> std::expected<std::unique_ptr<read_http::StocksSequenceSession>, read_http::SequenceFailure>
{
    if (!adapter.matchesOrigin("api.coinbase.com", 443)) {
        return std::unexpected{
            read_http::SequenceFailure{read_http::StartFailure{read_http::Error::OriginMismatch}}};
    }
    return read_http::StocksSequenceSession::catalog(
        adapter, stocks::ReadRequest::origin, pageSize, includeZeroSupply, pageBudget, options);
}

auto actionSequence(
    transport::HttpsHttpTransport& adapter,
    std::uint16_t pageSize,
    const std::optional<stocks::MetadataPolicy>& policy,
    std::size_t pageBudget,
    transport::Options options)
    -> std::expected<std::unique_ptr<read_http::StocksSequenceSession>, read_http::SequenceFailure>
{
    if (!adapter.matchesOrigin("api.coinbase.com", 443)) {
        return std::unexpected{
            read_http::SequenceFailure{read_http::StartFailure{read_http::Error::OriginMismatch}}};
    }
    return read_http::StocksSequenceSession::actions(
        adapter, stocks::ReadRequest::origin, pageSize, policy, pageBudget, options);
}

auto submit(
    transport::HttpsHttpTransport& adapter,
    stocks::AssetReadRequest plan,
    transport::Options options,
    transport::Clock::time_point now,
    read_http::AssetCompletion completion) -> std::expected<void, read_http::StartFailure>
{
    if (!adapter.matchesOrigin("api.coinbase.com", 443)) {
        return std::unexpected{read_http::StartFailure{read_http::Error::OriginMismatch}};
    }
    return read_http::submit(
        adapter,
        stocks::AssetReadRequest::origin,
        std::move(plan),
        options,
        now,
        std::move(completion));
}

auto submit(
    transport::HttpsHttpTransport& adapter,
    earn::CatalogReadRequest plan,
    transport::Options options,
    transport::Clock::time_point now,
    read_http::CatalogCompletion completion) -> std::expected<void, read_http::StartFailure>
{
    if (!adapter.matchesOrigin("api.base.org", 443)) {
        return std::unexpected{read_http::StartFailure{read_http::Error::OriginMismatch}};
    }
    return read_http::submit(
        adapter, earn::CatalogReadRequest::origin, plan, options, now, std::move(completion));
}

auto submitDetailed(
    transport::HttpsHttpTransport& adapter,
    earn::ReadRequest plan,
    transport::Options options,
    transport::Clock::time_point now,
    read_http::DetailedEarnCompletion completion) -> std::expected<void, read_http::StartFailure>
{
    if (!adapter.matchesOrigin("api.base.org", 443)) {
        return std::unexpected{read_http::StartFailure{read_http::Error::OriginMismatch}};
    }
    return read_http::submitDetailed(
        adapter, earn::ReadRequest::origin, std::move(plan), options, now, std::move(completion));
}

auto submitDetailed(
    transport::HttpsHttpTransport& adapter,
    earn::CatalogReadRequest plan,
    transport::Options options,
    transport::Clock::time_point now,
    read_http::DetailedCatalogCompletion completion) -> std::expected<void, read_http::StartFailure>
{
    if (!adapter.matchesOrigin("api.base.org", 443)) {
        return std::unexpected{read_http::StartFailure{read_http::Error::OriginMismatch}};
    }
    return read_http::submitDetailed(
        adapter, earn::CatalogReadRequest::origin, plan, options, now, std::move(completion));
}

auto submit(
    transport::HttpsHttpTransport& adapter,
    earn::PositionReadRequest plan,
    transport::Options options,
    transport::Clock::time_point now,
    read_http::PositionCompletion completion) -> std::expected<void, read_http::StartFailure>
{
    if (!adapter.matchesOrigin("api.base.org", 443)) {
        return std::unexpected{read_http::StartFailure{read_http::Error::OriginMismatch}};
    }
    return read_http::submit(
        adapter,
        earn::PositionReadRequest::origin,
        std::move(plan),
        options,
        now,
        std::move(completion));
}

auto submitDetailed(
    transport::HttpsHttpTransport& adapter,
    earn::PositionReadRequest plan,
    transport::Options options,
    transport::Clock::time_point now,
    read_http::DetailedPositionCompletion completion)
    -> std::expected<void, read_http::StartFailure>
{
    if (!adapter.matchesOrigin("api.base.org", 443)) {
        return std::unexpected{read_http::StartFailure{read_http::Error::OriginMismatch}};
    }
    return read_http::submitDetailed(
        adapter,
        earn::PositionReadRequest::origin,
        std::move(plan),
        options,
        now,
        std::move(completion));
}

}
