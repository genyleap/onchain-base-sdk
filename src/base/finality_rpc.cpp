module;

#include <array>
#include <charconv>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <variant>

module onchain.base.finality.rpc;

import onchain.core;
import onchain.evm.events;
import onchain.evm.events.rpc;
import onchain.base.finality;
import onchain.rpc.client;
import onchain.rpc.codec;
import onchain.transport;

namespace onchain::base::finality::rpc {

namespace {

namespace client = onchain::rpc::client;
namespace codec = onchain::rpc::codec;
namespace events = evm::events;

auto heightParams(std::uint64_t number) -> std::string
{
    std::array<char, 16> digits{};
    const auto converted = std::to_chars(digits.data(), digits.data() + digits.size(), number, 16);
    std::string params{"[\"0x"};
    params.append(digits.data(), converted.ptr);
    params += "\",false]";
    return params;
}

bool consistent(const events::BlockHeader& older, const events::BlockHeader& newer) noexcept
{
    if (older.position.number == newer.position.number) {
        return older == newer;
    }
    if (older.position.number > newer.position.number) {
        return false;
    }
    return newer.position.number - older.position.number != 1 ||
           newer.parentHash == older.position.hash;
}

}

ReadSession::ReadSession(client::Client& client, BlockPosition candidate,
                         transport::Options options) noexcept
    : m_client{client}, m_candidate{candidate}, m_options{options}
{
}

auto ReadSession::dispatch(std::string_view method, std::string_view params, Phase next) -> Result
{
    m_phase = Phase::Failed;
    auto pending = std::make_shared<Pending>();
    static_assert(std::is_nothrow_move_constructible_v<client::Result>);
    const auto accepted =
        m_client.submit(method, params, m_options, [pending](client::Result result) noexcept {
            pending->result.emplace(std::move(result));
        });
    if (!accepted) {
        return std::unexpected{Failure{accepted.error()}};
    }
    m_pending = std::move(pending);
    m_phase = next;
    return std::nullopt;
}

auto ReadSession::recheck() -> Result
{
    return dispatch("eth_getBlockByNumber", heightParams(m_heads[m_recheck]->position.number),
                    Phase::RecheckPending);
}

auto ReadSession::finish() -> Result
{
    const Heads heads{m_heads[2]->position, m_heads[1]->position, m_heads[0]->position};
    const auto canonical = m_canonical ? std::optional{m_canonical->position} : std::nullopt;
    const auto status = classify(heads, m_candidate, canonical);
    if (!status) {
        return std::unexpected{Failure{status.error()}};
    }
    m_phase = Phase::Complete;
    return Observation{heads, m_candidate, canonical, *status};
}

auto ReadSession::advance() -> Result
{
    if (m_phase == Phase::Ready) {
        const Heads local{m_candidate, m_candidate, m_candidate};
        if (const auto valid = classify(local, m_candidate); !valid) {
            m_phase = Phase::Failed;
            return std::unexpected{Failure{valid.error()}};
        }
        return dispatch("eth_chainId", "[]", Phase::ChainPending);
    }
    if (m_phase == Phase::Complete || m_phase == Phase::Failed) {
        return std::unexpected{Failure{Error::InvalidState}};
    }
    if (!m_pending->result) {
        return std::nullopt;
    }
    const auto previous = std::exchange(m_phase, Phase::Failed);
    auto result = std::move(*m_pending->result);
    m_pending.reset();
    if (!result) {
        return std::unexpected{Failure{std::move(result.error())}};
    }
    const auto stop = m_options.cancellation.stop_requested()
                          ? std::optional{transport::Error::Cancelled}
                          : transport::Clock::now() >= m_options.deadline
                                ? std::optional{transport::Error::DeadlineExceeded}
                                : std::nullopt;
    if (stop) {
        return std::unexpected{Failure{client::Failure{
            .cause = *stop, .delivery = transport::Delivery::ReplyReceived}}};
    }
    if (auto* remote = std::get_if<codec::RemoteError>(&*result)) {
        return std::unexpected{Failure{std::move(*remote)}};
    }
    const auto& success = std::get<codec::Success>(*result);
    if (previous == Phase::ChainPending) {
        const std::string_view json{success.json};
        if (json.size() < 2 || json.front() != '"' || json.back() != '"') {
            return std::unexpected{Failure{Error::InvalidChainReply}};
        }
        const auto chain = core::UInt256::fromQuantity(json.substr(1, json.size() - 2));
        if (!chain) {
            return std::unexpected{Failure{Error::InvalidChainReply}};
        }
        if (*chain != m_candidate.chainId) {
            return std::unexpected{Failure{Error::ChainMismatch}};
        }
        return dispatch("eth_getBlockByNumber", R"(["finalized",false])", Phase::FinalizedPending);
    }
    const auto header = events::rpc::decodeHeader(m_candidate.chainId, success);
    if (!header) {
        return std::unexpected{Failure{header.error()}};
    }
    switch (previous) {
    case Phase::FinalizedPending:
        m_heads[0] = *header;
        return dispatch("eth_getBlockByNumber", R"(["safe",false])", Phase::SafePending);
    case Phase::SafePending:
        m_heads[1] = *header;
        return dispatch("eth_getBlockByNumber", R"(["latest",false])", Phase::UnsafePending);
    case Phase::UnsafePending: {
        m_heads[2] = *header;
        const Heads heads{m_heads[2]->position, m_heads[1]->position, m_heads[0]->position};
        if (const auto valid = classify(heads, m_candidate); !valid) {
            return std::unexpected{Failure{valid.error()}};
        }
        if (!consistent(*m_heads[0], *m_heads[1]) || !consistent(*m_heads[1], *m_heads[2])) {
            return std::unexpected{Failure{Error::InconsistentAncestry}};
        }
        bool atHead = false;
        for (const auto& head : m_heads) {
            atHead = atHead || head->position.number == m_candidate.number;
        }
        if (!atHead && m_candidate.number < heads.unsafe.number) {
            return dispatch("eth_getBlockByNumber", heightParams(m_candidate.number),
                            Phase::CandidatePending);
        }
        return recheck();
    }
    case Phase::CandidatePending:
        if (header->position.number != m_candidate.number) {
            return std::unexpected{Failure{finality::Error::InconsistentCanonical}};
        }
        m_canonical = *header;
        // Check adjacent links whenever both observations are available.
        for (const auto& head : m_heads) {
            const bool ordered = header->position.number <= head->position.number
                                     ? consistent(*header, *head)
                                     : consistent(*head, *header);
            if (!ordered) {
                return std::unexpected{Failure{Error::InconsistentAncestry}};
            }
        }
        return recheck();
    case Phase::RecheckPending: {
        if (*header != *m_heads[m_recheck]) {
            return std::unexpected{Failure{Error::ChangedHead}};
        }
        if (++m_recheck < m_heads.size()) {
            return recheck();
        }
        if (m_canonical) {
            return dispatch("eth_getBlockByNumber", heightParams(m_candidate.number),
                            Phase::CandidateRecheckPending);
        }
        return finish();
    }
    case Phase::CandidateRecheckPending:
        if (*header != *m_canonical) {
            return std::unexpected{Failure{Error::ChangedCandidate}};
        }
        return finish();
    default:
        return std::unexpected{Failure{Error::InvalidState}};
    }
}

auto ReadSession::phase() const noexcept -> Phase
{
    return m_phase;
}

}
