module;

#include <cstddef>
#include <cstdint>
#include <expected>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <vector>
#include <string_view>
#include <variant>

export module onchain.base.read_http;

import onchain.base.earn;
import onchain.base.stocks;
import onchain.transport;
import onchain.transport.http;

export namespace onchain::base::read_http {

enum class Error {
    OriginMismatch,
    InvalidContentType,
    DecodeUnavailable
};

using StartFailure = std::variant<Error, transport::Error>;

/** @brief Preserve the final HTTP status independently of the decoder failure. */
template <typename Failure>
struct ServiceFailure final {
    std::uint16_t status;
    Failure failure;
};

using EarnFailure = std::variant<transport::Failure, ServiceFailure<earn::Failure>, Error>;

using StocksFailure = std::variant<transport::Failure, ServiceFailure<stocks::Failure>, Error>;

using EarnResult = std::expected<earn::ReadResult, EarnFailure>;

using StocksResult = std::expected<stocks::ReadResult, StocksFailure>;

/** @brief Bound ignored asset-response bodies independently of JSON reads. */
inline constexpr std::size_t maximumAssetReplySize{16 * 1024};

using AssetFailure = std::variant<transport::Failure, ServiceFailure<stocks::AssetError>, Error>;

using AssetResult = std::expected<stocks::AssetObservation, AssetFailure>;

using AssetCompletion = std::move_only_function<void(AssetResult) noexcept>;

using CatalogResult = std::expected<earn::CatalogObservation, EarnFailure>;

using CatalogCompletion = std::move_only_function<void(CatalogResult) noexcept>;

using EarnCompletion = std::move_only_function<void(EarnResult) noexcept>;

using StocksCompletion = std::move_only_function<void(StocksResult) noexcept>;

/** @brief Bounded sequence lifecycle and cross-page validation failures. */
enum class SequenceError {
    InvalidState,
    PageLimit,
    UnexpectedPage,
    RepeatedCursor,
    DuplicateRecord
};

using SequenceFailure = std::variant<SequenceError, StartFailure, StocksFailure, stocks::Failure>;

using SequenceObservation = std::variant<stocks::CatalogSequence, stocks::CorporateActionSequence>;

using SequenceResult = std::expected<std::optional<SequenceObservation>, SequenceFailure>;

enum class SequencePhase {
    Ready,
    Pending,
    Complete,
    Failed
};

/**
 * @brief Caller-driven Stocks catalog or corporate-action pagination.
 * @note Construct only from an initial validated plan; retain filters and an
 * absolute deadline across pages. Each advance dispatches or consumes one
 * page, never both. Stop at an absent/empty cursor or the selected page budget;
 * preserve the last cursor. Reject repeated cursors and duplicate identities.
 * Borrow the adapter exclusively, serialize advances and callbacks, drain
 * accepted I/O after destruction. No retry, redirect, credentials, financial
 * effect, or snapshot/completeness guarantee. Caller authenticates origin.
 * Allocation exceptions may propagate; a failed advance is terminal.
 */
class StocksSequenceSession final {
public:
    [[nodiscard]] static auto catalog(
        transport::http::Transport& adapter,
        std::string_view configuredOrigin,
        std::uint16_t pageSize,
        bool includeZeroSupply,
        std::size_t pageBudget,
        transport::Options options)
        -> std::expected<std::unique_ptr<StocksSequenceSession>, SequenceFailure>;

    [[nodiscard]] static auto actions(
        transport::http::Transport& adapter,
        std::string_view configuredOrigin,
        std::uint16_t pageSize,
        const std::optional<stocks::MetadataPolicy>& policy,
        std::size_t pageBudget,
        transport::Options options)
        -> std::expected<std::unique_ptr<StocksSequenceSession>, SequenceFailure>;

    StocksSequenceSession(const StocksSequenceSession&) = delete;
    auto operator=(const StocksSequenceSession&) -> StocksSequenceSession& = delete;

    /** @brief Empty optional means pending or ready for the next explicit advance. */
    [[nodiscard]] auto advance(transport::Clock::time_point now) -> SequenceResult;
    [[nodiscard]] auto phase() const noexcept -> SequencePhase;

private:
    struct Pending final {
        std::optional<StocksResult> result;
    };

    StocksSequenceSession(
        transport::http::Transport& adapter,
        stocks::ReadRequest plan,
        SequenceObservation observation,
        std::size_t pageBudget,
        transport::Options options);

    transport::http::Transport& m_adapter;
    stocks::ReadRequest m_plan;
    SequenceObservation m_observation;
    std::size_t m_budget;
    transport::Options m_options;
    std::vector<std::string> m_cursors;
    std::shared_ptr<Pending> m_pending;
    SequencePhase m_phase{SequencePhase::Ready};
};

/**
 * @brief Opt-in Earn failure channel with typed service diagnostics.
 * @note Non-200 JSON rejections retain owned untrusted metadata; an invalid
 * envelope retains the HTTP status and decoder failure, and invalid media
 * retains the status and bridge error. No retry or authorization is implied.
 */
using DetailedEarnFailure = std::variant<
    transport::Failure,
    ServiceFailure<earn::Failure>,
    earn::ServiceError,
    ServiceFailure<Error>,
    Error>;

using DetailedEarnResult = std::expected<earn::ReadResult, DetailedEarnFailure>;

using DetailedCatalogResult = std::expected<earn::CatalogObservation, DetailedEarnFailure>;

using DetailedEarnCompletion = std::move_only_function<void(DetailedEarnResult) noexcept>;

using DetailedCatalogCompletion = std::move_only_function<void(DetailedCatalogResult) noexcept>;

using PositionResult = std::expected<earn::PositionReadResult, EarnFailure>;

using PositionCompletion = std::move_only_function<void(PositionResult) noexcept>;

using DetailedPositionResult = std::expected<earn::PositionReadResult, DetailedEarnFailure>;

using DetailedPositionCompletion = std::move_only_function<void(DetailedPositionResult) noexcept>;

/**
 * @brief Submit one owning read plan to a caller-configured fixed-origin adapter.
 * @note configuredOrigin is the caller's declaration of adapter configuration,
 * not proof of authentication. The adapter must authenticate that exact origin,
 * preserve request/reply association and obey the HTTP transport contract.
 * No credentials, retries, redirects, logging or implicit next-page requests.
 * Reply limit is capped to the decoder bound. HTTP 200 requires a single JSON
 * Content-Type (optionally UTF-8 charset). Non-200 goes to the service decoder.
 * Start failure means not accepted and no callback. Accepted calls deliver
 * exactly one terminal result, possibly inline. Keep adapter and any external
 * callback state alive until completion. Allocation may throw before acceptance.
 */
[[nodiscard]] auto submit(
    transport::http::Transport& adapter,
    std::string_view configuredOrigin,
    earn::ReadRequest plan,
    transport::Options options,
    transport::Clock::time_point now,
    EarnCompletion completion) -> std::expected<void, StartFailure>;

/** @brief Same lifetime and origin contract for Stocks reads. */
[[nodiscard]] auto submit(
    transport::http::Transport& adapter,
    std::string_view configuredOrigin,
    stocks::ReadRequest plan,
    transport::Options options,
    transport::Clock::time_point now,
    StocksCompletion completion) -> std::expected<void, StartFailure>;

/**
 * @brief Submit one asset reference GET; preserve Location field multiplicity.
 * @note Same ownership, origin and completion contract as JSON reads. Cap the
 * body to maximumAssetReplySize, ignore its contents and do not follow Location.
 * A reported reference is untrusted and not a downloaded or authenticated file.
 */
[[nodiscard]] auto submit(
    transport::http::Transport& adapter,
    std::string_view configuredOrigin,
    stocks::AssetReadRequest plan,
    transport::Options options,
    transport::Clock::time_point now,
    AssetCompletion completion) -> std::expected<void, StartFailure>;

/** @brief Enriched discovery with the same bounded JSON and completion contract. */
[[nodiscard]] auto submit(
    transport::http::Transport& adapter,
    std::string_view configuredOrigin,
    earn::CatalogReadRequest plan,
    transport::Options options,
    transport::Clock::time_point now,
    CatalogCompletion completion) -> std::expected<void, StartFailure>;

/**
 * @brief Same owning GET contract as submit, with opt-in typed Earn rejections.
 * @note Non-200 replies also require the restricted JSON media type for parsing.
 * No raw error body is retained; redact returned diagnostics before logging.
 * Existing submit overloads and their failure variants are unchanged.
 */
[[nodiscard]] auto submitDetailed(
    transport::http::Transport& adapter,
    std::string_view configuredOrigin,
    earn::ReadRequest plan,
    transport::Options options,
    transport::Clock::time_point now,
    DetailedEarnCompletion completion) -> std::expected<void, StartFailure>;

/** @brief Enriched Earn discovery with the same opt-in rejection contract. */
[[nodiscard]] auto submitDetailed(
    transport::http::Transport& adapter,
    std::string_view configuredOrigin,
    earn::CatalogReadRequest plan,
    transport::Options options,
    transport::Clock::time_point now,
    DetailedCatalogCompletion completion) -> std::expected<void, StartFailure>;

/** @brief Enriched position observation with the existing owning GET contract. */
[[nodiscard]] auto submit(
    transport::http::Transport& adapter,
    std::string_view configuredOrigin,
    earn::PositionReadRequest plan,
    transport::Options options,
    transport::Clock::time_point now,
    PositionCompletion completion) -> std::expected<void, StartFailure>;

/** @brief Enriched position observation with opt-in typed service rejections. */
[[nodiscard]] auto submitDetailed(
    transport::http::Transport& adapter,
    std::string_view configuredOrigin,
    earn::PositionReadRequest plan,
    transport::Options options,
    transport::Clock::time_point now,
    DetailedPositionCompletion completion) -> std::expected<void, StartFailure>;

}
