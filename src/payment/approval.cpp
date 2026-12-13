module;

#include <array>
#include <cstdint>
#include <expected>
#include <variant>

module onchain.payment.x402.approval;

import onchain.core;
import onchain.crypto;
import onchain.payment.x402;
import onchain.payment.x402.authorization;
import onchain.payment.x402.digest;

namespace onchain::payment::x402::approval {

namespace {

constexpr core::Hash256 zeroHash{core::Hash256::Bytes{}};

Limits extractLimits(const Policy& policy) noexcept
{
    return {.maximumAmount = policy.authorization.requirement.maximumAmount,
            .maximumTimeoutSeconds = policy.authorization.requirement.maximumTimeoutSeconds,
            .maximumBackdateSeconds = policy.authorization.maximumBackdateSeconds,
            .maximumObservationAgeSeconds = policy.maximumObservationAgeSeconds};
}

auto validate(const authorization::PreparedAuthorization& prepared,
              const Observation& observation, const Policy& policy)
    -> std::expected<void, Failure>
{
    const auto requirement = prepared.requirement();
    const auto fields = prepared.fields();
    const auto checked = authorization::PreparedAuthorization::capture(
        requirement, fields, policy.authorization);
    if (!checked) {
        return std::unexpected{Failure{checked.error()}};
    }
    if (observation.blockHash == zeroHash || observation.domainSeparator == zeroHash ||
        observation.blockUnixSeconds == 0 || policy.maximumObservationAgeSeconds == 0) {
        return std::unexpected{Failure{Error::InvalidObservation}};
    }
    if (observation.chainId != requirement.chainId || observation.asset != requirement.asset ||
        observation.payer != fields.payer || observation.nonce != fields.nonce) {
        return std::unexpected{Failure{Error::ObservationMismatch}};
    }
    if (observation.nonceState != NonceState::Unused) {
        return std::unexpected{Failure{Error::NonceUnavailable}};
    }
    const auto now = policy.authorization.nowUnixSeconds;
    if (observation.blockUnixSeconds > now ||
        observation.blockUnixSeconds <= fields.validAfter ||
        observation.blockUnixSeconds >= fields.validBefore) {
        return std::unexpected{Failure{Error::InvalidBlockTime}};
    }
    if (now - observation.blockUnixSeconds > policy.maximumObservationAgeSeconds) {
        return std::unexpected{Failure{Error::StaleObservation}};
    }
    return {};
}

}

Review::Review(const authorization::PreparedAuthorization& prepared,
               digest::AuthorizationDigest hashes, Observation observation,
               Limits limits, std::uint64_t reviewedAt)
    : m_prepared(prepared), m_hashes(hashes), m_observation(observation), m_limits(limits),
      m_reviewedAt(reviewedAt)
{
}

auto Review::capture(const authorization::PreparedAuthorization& prepared,
                     const Observation& observation, const Policy& policy,
                     const crypto::KeccakProvider& provider) -> std::expected<Review, Failure>
{
    // Preserve the exact values before crossing the external provider boundary.
    const auto snapshot = prepared;
    const auto observed = observation;
    const auto now = policy.authorization.nowUnixSeconds;
    const auto limits = extractLimits(policy);
    if (const auto checked = validate(snapshot, observed, policy); !checked) {
        return std::unexpected{checked.error()};
    }
    const auto hashes = digest::derive(snapshot, provider);
    if (!hashes) {
        return std::unexpected{Failure{hashes.error()}};
    }
    if (hashes->domainSeparator != observed.domainSeparator) {
        return std::unexpected{Failure{Error::DomainMismatch}};
    }
    return Review{snapshot, *hashes, observed, limits, now};
}

auto Review::prepared() const -> authorization::PreparedAuthorization
{
    return m_prepared;
}

auto Review::hashes() const noexcept -> digest::AuthorizationDigest
{
    return m_hashes;
}

Observation Review::observation() const noexcept
{
    return m_observation;
}

Limits Review::limits() const noexcept
{
    return m_limits;
}

ApprovedAuthorization::ApprovedAuthorization(const Review& review, std::uint64_t approvedAt)
    : m_review(review), m_approvedAt(approvedAt)
{
}

auto ApprovedAuthorization::approve(const Review& review, const Observation& current,
                                    const Policy& policy, Decision decision)
    -> std::expected<ApprovedAuthorization, Failure>
{
    if (decision != Decision::Approve) {
        return std::unexpected{Failure{Error::NotApproved}};
    }
    const ApprovedAuthorization candidate{review, policy.authorization.nowUnixSeconds};
    if (const auto checked = candidate.checkCurrent(current, policy); !checked) {
        return std::unexpected{checked.error()};
    }
    return candidate;
}

auto ApprovedAuthorization::checkCurrent(const Observation& current, const Policy& policy) const
    -> std::expected<void, Failure>
{
    const auto now = policy.authorization.nowUnixSeconds;
    if (now < m_review.m_reviewedAt || now < m_approvedAt) {
        return std::unexpected{Failure{Error::ClockRollback}};
    }
    if (current != m_review.m_observation) {
        return std::unexpected{Failure{Error::ObservationChanged}};
    }
    if (extractLimits(policy) != m_review.m_limits) {
        return std::unexpected{Failure{Error::PolicyChanged}};
    }
    return validate(m_review.m_prepared, current, policy);
}

Review ApprovedAuthorization::review() const
{
    return m_review;
}

}
