module;

#include <algorithm>
#include <array>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <variant>
#include <vector>

module onchain.evm.transaction.rpc;

import onchain.core;
import onchain.encoding.rlp;
import onchain.evm.transaction;
import onchain.evm.transaction.signing;
import onchain.rpc.client;
import onchain.rpc.codec;
import onchain.transport;

namespace onchain::evm::transaction::rpc {

namespace {

namespace rlp = onchain::encoding::rlp;
namespace client = onchain::rpc::client;
namespace codec = onchain::rpc::codec;

auto quantity(const rlp::Bytes& encoded) -> std::expected<core::UInt256, Error>
{
    const auto decoded = rlp::decodeUnsigned(encoded);
    if (!decoded || decoded->size() > core::UInt256::Bytes{}.size()) {
        return std::unexpected{Error::InvalidPreimage};
    }
    core::UInt256::Bytes bytes{};
    std::copy(decoded->rbegin(), decoded->rend(), bytes.rbegin());
    return core::UInt256{bytes};
}

auto hexData(std::span<const std::uint8_t> bytes) -> std::string
{
    constexpr std::string_view digits{"0123456789abcdef"};
    std::string result{"0x"};
    result.reserve(2 + bytes.size() * 2);
    for (const auto byte : bytes) {
        result.push_back(digits[byte >> 4U]);
        result.push_back(digits[byte & 0x0fU]);
    }
    return result;
}

auto callParams(
    const signing::PreparedTransaction& prepared,
    const signing::BlockObservation& block) -> std::expected<std::string, Error>
{
    if (prepared.chainId() != block.chainId) {
        return std::unexpected{Error::ChainMismatch};
    }
    const auto preimage = prepared.preimage();
    if (preimage.size() < 2 || preimage.front() != 0x02) {
        return std::unexpected{Error::InvalidPreimage};
    }
    const auto items = rlp::decodeList(std::span{preimage}.subspan(1));
    if (!items || items->size() != 9 || (*items)[8] != rlp::Bytes{0xc0}) {
        return std::unexpected{Error::InvalidPreimage};
    }
    const auto chain = quantity((*items)[0]);
    const auto nonce = quantity((*items)[1]);
    const auto priority = quantity((*items)[2]);
    const auto fee = quantity((*items)[3]);
    const auto gas = quantity((*items)[4]);
    const auto destination = rlp::decodeBytes((*items)[5]);
    const auto value = quantity((*items)[6]);
    const auto data = rlp::decodeBytes((*items)[7]);
    if (!chain || !nonce || !priority || !fee || !gas || !destination || !value || !data ||
        *chain != prepared.chainId() || (!destination->empty() && destination->size() != 20) ||
        data->size() > transaction::maximumCalldataSize) {
        return std::unexpected{Error::InvalidPreimage};
    }

    std::string params{R"([{"type":"0x2","chainId":")"};
    params += chain->toQuantity();
    params += R"(","from":")";
    params += prepared.expectedSigner().toHex();
    params += R"(","nonce":")";
    params += nonce->toQuantity();
    params += R"(","maxPriorityFeePerGas":")";
    params += priority->toQuantity();
    params += R"(","maxFeePerGas":")";
    params += fee->toQuantity();
    params += R"(","gas":")";
    params += gas->toQuantity();
    params += R"(","to":)";
    if (destination->empty()) {
        params += "null";
    } else {
        params += '"' + hexData(*destination) + '"';
    }
    params += R"(,"value":")";
    params += value->toQuantity();
    params += R"(","input":")";
    params += hexData(*data);
    params += R"(","accessList":[]},{"blockHash":")";
    params += block.hash.toHex();
    params += R"(","requireCanonical":true}])";
    return params;
}

auto stringResult(std::string_view json) -> std::optional<std::string_view>
{
    if (json.size() < 2 || json.front() != '"' || json.back() != '"') {
        return std::nullopt;
    }
    return json.substr(1, json.size() - 2);
}

auto nibble(char digit) noexcept -> std::optional<std::uint8_t>
{
    if (digit >= '0' && digit <= '9') {
        return static_cast<std::uint8_t>(digit - '0');
    }
    if (digit >= 'a' && digit <= 'f') {
        return static_cast<std::uint8_t>(digit - 'a' + 10);
    }
    return std::nullopt;
}

auto decodeOutput(std::string_view json) -> std::expected<std::vector<std::uint8_t>, Error>
{
    const auto text = stringResult(json);
    if (!text || !text->starts_with("0x") || text->size() % 2 != 0 ||
        (text->size() - 2) / 2 > maximumReturnDataSize) {
        return std::unexpected{Error::InvalidCallReply};
    }
    std::vector<std::uint8_t> result;
    result.reserve((text->size() - 2) / 2);
    for (std::size_t i = 2; i < text->size(); i += 2) {
        const auto high = nibble((*text)[i]);
        const auto low = nibble((*text)[i + 1]);
        if (!high || !low) {
            return std::unexpected{Error::InvalidCallReply};
        }
        result.push_back(static_cast<std::uint8_t>((*high << 4U) | *low));
    }
    return result;
}

}

SimulationSession::SimulationSession(
    client::Client& client,
    const signing::PreparedTransaction& prepared,
    const signing::BlockObservation& block,
    transport::Options options,
    std::string params) noexcept
    : m_client{client}, m_prepared{prepared}, m_block{block}, m_options{options},
      m_params{std::move(params)}
{
}

auto SimulationSession::create(
    client::Client& client,
    const signing::PreparedTransaction& prepared,
    const signing::BlockObservation& block,
    transport::Options options) -> std::expected<std::unique_ptr<SimulationSession>, Error>
{
    auto params = callParams(prepared, block);
    if (!params) {
        return std::unexpected{params.error()};
    }
    // Private constructor: transfer the allocation directly into its RAII owner.
    return std::unique_ptr<SimulationSession>{
        new SimulationSession{client, prepared, block, options, std::move(*params)}};
}

auto SimulationSession::dispatch(std::string_view method, std::string_view params, State next)
    -> std::expected<void, Failure>
{
    m_state = State::Failed;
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
    m_state = next;
    return {};
}

auto SimulationSession::advance() -> std::expected<std::optional<SimulationResult>, Failure>
{
    if (m_state == State::Ready) {
        if (const auto sent = dispatch("eth_chainId", "[]", State::ChainPending); !sent) {
            return std::unexpected{sent.error()};
        }
        return std::nullopt;
    }
    if (m_state != State::ChainPending && m_state != State::CallPending) {
        return std::unexpected{Failure{Error::InvalidState}};
    }
    if (!m_pending->result) {
        return std::nullopt;
    }
    const auto phase = std::exchange(m_state, State::Failed);
    auto result = std::move(*m_pending->result);
    m_pending.reset();
    if (!result) {
        return std::unexpected{Failure{std::move(result.error())}};
    }
    if (auto* remote = std::get_if<codec::RemoteError>(&*result)) {
        return std::unexpected{Failure{std::move(*remote)}};
    }
    const auto& json = std::get<codec::Success>(*result).json;
    if (phase == State::ChainPending) {
        const auto text = stringResult(json);
        if (!text) {
            return std::unexpected{Failure{Error::InvalidChainReply}};
        }
        const auto chain = core::UInt256::fromQuantity(*text);
        if (!chain) {
            return std::unexpected{Failure{Error::InvalidChainReply}};
        }
        if (*chain != m_prepared.chainId()) {
            return std::unexpected{Failure{Error::ChainMismatch}};
        }
        if (const auto sent = dispatch("eth_call", m_params, State::CallPending); !sent) {
            return std::unexpected{sent.error()};
        }
        return std::nullopt;
    }
    const auto controlFailure = [this]() -> std::optional<transport::Error> {
        if (m_options.cancellation.stop_requested()) {
            return transport::Error::Cancelled;
        }
        if (transport::Clock::now() >= m_options.deadline) {
            return transport::Error::DeadlineExceeded;
        }
        return std::nullopt;
    };
    const auto replyFailure = [](transport::Error cause) {
        return std::unexpected{Failure{
            client::Failure{.cause = cause, .delivery = transport::Delivery::ReplyReceived}}};
    };
    if (const auto stopped = controlFailure()) {
        return replyFailure(*stopped);
    }
    auto output = decodeOutput(json);
    if (!output) {
        return std::unexpected{Failure{output.error()}};
    }
    if (const auto stopped = controlFailure()) {
        return replyFailure(*stopped);
    }
    const auto evidence = signing::SimulationEvidence::record(
        m_prepared, m_block, signing::SimulationOutcome::Succeeded);
    if (!evidence) {
        return std::unexpected{Failure{evidence.error()}};
    }
    m_state = State::Complete;
    return SimulationResult{.evidence = *evidence, .output = std::move(*output)};
}

auto SimulationSession::state() const noexcept -> State
{
    return m_state;
}

SubmissionSession::SubmissionSession(
    client::Client& client,
    signing::SubmissionTracker& tracker,
    transport::Options options) noexcept
    : m_client{client}, m_tracker{tracker}, m_options{options}
{
}

SubmissionSession::~SubmissionSession() noexcept
{
    if (m_phase == SubmissionPhase::ChainPending) {
        static_cast<void>(settle(signing::NotSent{}));
    } else if (m_phase == SubmissionPhase::SubmissionPending) {
        static_cast<void>(settle(signing::UnknownDelivery{}));
    }
}

auto SubmissionSession::dispatch(std::string_view method, std::string_view params)
    -> std::expected<void, client::Failure>
{
    auto pending = std::make_shared<Pending>();
    static_assert(std::is_nothrow_move_constructible_v<client::Result>);
    const auto accepted =
        m_client.submit(method, params, m_options, [pending](client::Result result) noexcept {
            pending->result.emplace(std::move(result));
        });
    if (!accepted) {
        return std::unexpected{accepted.error()};
    }
    m_pending = std::move(pending);
    return {};
}

auto SubmissionSession::settle(const signing::SubmissionEvidence& evidence) noexcept
    -> std::expected<void, signing::SubmissionError>
{
    m_phase = SubmissionPhase::Failed;
    m_pending.reset();
    return m_tracker.recordDelivery(evidence);
}

auto SubmissionSession::fail(
    SubmissionRpcFailure failure,
    const signing::SubmissionEvidence& evidence) -> Result
{
    if (const auto recorded = settle(evidence); !recorded) {
        return std::unexpected{SubmissionRpcFailure{recorded.error()}};
    }
    return std::unexpected{std::move(failure)};
}

auto SubmissionSession::advance(
    const signing::BlockObservation& current,
    signing::SubmissionDecision decision) -> Result
{
    if (m_phase == SubmissionPhase::Ready) {
        const auto reserved = m_tracker.begin(current, decision);
        if (!reserved) {
            m_phase = SubmissionPhase::Failed;
            return std::visit(
                [](auto error) -> Result {
                    return std::unexpected{SubmissionRpcFailure{error}};
                },
                reserved.error());
        }
        m_phase = SubmissionPhase::ChainPending;
        try {
            if (const auto sent = dispatch("eth_chainId", "[]"); !sent) {
                return fail(SubmissionRpcFailure{sent.error()}, signing::NotSent{});
            }
        } catch (...) {
            // Client and Transport permit exceptions only before acceptance.
            static_cast<void>(settle(signing::NotSent{}));
            throw;
        }
        return std::nullopt;
    }
    if (m_phase != SubmissionPhase::ChainPending && m_phase != SubmissionPhase::SubmissionPending) {
        return std::unexpected{SubmissionRpcFailure{SubmissionRpcError::InvalidState}};
    }
    if (!m_pending->result) {
        return std::nullopt;
    }

    const bool chainPhase = m_phase == SubmissionPhase::ChainPending;
    auto result = std::move(*m_pending->result);
    m_pending.reset();
    if (!result) {
        const auto failure = result.error();
        const signing::SubmissionEvidence delivery =
            chainPhase || failure.delivery == transport::Delivery::NotSent
                ? signing::SubmissionEvidence{signing::NotSent{}}
                : signing::SubmissionEvidence{signing::UnknownDelivery{}};
        return fail(SubmissionRpcFailure{failure}, delivery);
    }
    if (auto* remote = std::get_if<codec::RemoteError>(&*result)) {
        const signing::SubmissionEvidence delivery =
            chainPhase ? signing::SubmissionEvidence{signing::NotSent{}}
                       : signing::SubmissionEvidence{signing::UnknownDelivery{}};
        return fail(SubmissionRpcFailure{std::move(*remote)}, delivery);
    }
    const auto text = stringResult(std::get<codec::Success>(*result).json);
    if (chainPhase) {
        if (!text) {
            return fail(
                SubmissionRpcFailure{SubmissionRpcError::InvalidChainReply}, signing::NotSent{});
        }
        const auto chain = core::UInt256::fromQuantity(*text);
        if (!chain) {
            return fail(
                SubmissionRpcFailure{SubmissionRpcError::InvalidChainReply}, signing::NotSent{});
        }
        const auto transaction = m_tracker.transaction();
        const auto approval = transaction.verifiedSignature().approval();
        if (*chain != approval.prepared().chainId()) {
            return fail(
                SubmissionRpcFailure{SubmissionRpcError::ChainMismatch}, signing::NotSent{});
        }
        if (decision != signing::SubmissionDecision::Authorize) {
            return fail(
                SubmissionRpcFailure{signing::SubmissionError::NotAuthorized}, signing::NotSent{});
        }
        if (const auto checked = approval.checkCurrent(current); !checked) {
            return fail(SubmissionRpcFailure{checked.error()}, signing::NotSent{});
        }
        m_phase = SubmissionPhase::SubmissionPending;
        try {
            const auto wire = transaction.wire();
            const auto params = "[\"" + hexData(wire) + "\"]";
            if (const auto sent = dispatch("eth_sendRawTransaction", params); !sent) {
                return fail(SubmissionRpcFailure{sent.error()}, signing::NotSent{});
            }
        } catch (...) {
            static_cast<void>(settle(signing::NotSent{}));
            throw;
        }
        return std::nullopt;
    }

    if (!text) {
        return fail(
            SubmissionRpcFailure{SubmissionRpcError::InvalidAcknowledgement},
            signing::UnknownDelivery{});
    }
    const auto hash = core::Hash256::fromHex(*text);
    if (!hash) {
        return fail(
            SubmissionRpcFailure{SubmissionRpcError::InvalidAcknowledgement},
            signing::UnknownDelivery{});
    }
    const signing::TransactionHash acknowledgement{.value = *hash};
    if (const auto recorded = settle(signing::Acknowledged{acknowledgement}); !recorded) {
        return std::unexpected{SubmissionRpcFailure{recorded.error()}};
    }
    m_phase = SubmissionPhase::Complete;
    return acknowledgement;
}

auto SubmissionSession::phase() const noexcept -> SubmissionPhase
{
    return m_phase;
}

JournaledSubmissionSession::JournaledSubmissionSession(
    client::Client& client,
    signing::SubmissionTracker& tracker,
    signing::AttemptJournal& journal,
    transport::Options options) noexcept
    : m_tracker{tracker}, m_journal{journal}, m_options{options},
      m_session{client, tracker, options}
{
}

auto JournaledSubmissionSession::advance(
    signing::BlockObservation current,
    signing::SubmissionDecision decision) -> Result
{
    const auto failure = [](SubmissionRpcFailure error) -> Result {
        return std::unexpected{JournaledSubmissionFailure{std::move(error)}};
    };
    if (m_failed) {
        return failure(SubmissionRpcFailure{SubmissionRpcError::InvalidState});
    }
    if (!m_reserved) {
        m_failed = true;
        if (m_tracker.state() != signing::SubmissionState::Ready) {
            return failure(SubmissionRpcFailure{signing::SubmissionError::InvalidState});
        }
        if (decision != signing::SubmissionDecision::Authorize) {
            return failure(SubmissionRpcFailure{signing::SubmissionError::NotAuthorized});
        }
        const auto transaction = m_tracker.transaction();
        if (const auto checked = transaction.verifiedSignature().approval().checkCurrent(current);
            !checked) {
            return failure(SubmissionRpcFailure{checked.error()});
        }
        const auto control = [this]() -> std::optional<transport::Error> {
            if (m_options.cancellation.stop_requested()) {
                return transport::Error::Cancelled;
            }
            if (transport::Clock::now() >= m_options.deadline) {
                return transport::Error::DeadlineExceeded;
            }
            return std::nullopt;
        }();
        if (control) {
            return failure(SubmissionRpcFailure{
                client::Failure{.cause = *control, .delivery = transport::Delivery::NotSent}});
        }
        const auto record = signing::RecoveryRecord::capture(transaction);
        const auto reserved = m_journal.reserve(record);
        if (!reserved) {
            return std::unexpected{JournaledSubmissionFailure{reserved.error()}};
        }
        m_reserved = true;
        m_failed = false;
    }
    auto result = m_session.advance(current, decision);
    if (!result) {
        return failure(std::move(result.error()));
    }
    return *result;
}

auto JournaledSubmissionSession::phase() const noexcept -> SubmissionPhase
{
    return m_failed ? SubmissionPhase::Failed : m_session.phase();
}

namespace {

auto quantity64(std::string_view text) -> std::optional<std::uint64_t>
{
    const auto value = core::UInt256::fromQuantity(text);
    if (!value) {
        return std::nullopt;
    }
    const auto bytes = value->bytes();
    if (std::ranges::any_of(std::span{bytes}.first<24>(), [](auto byte) {
            return byte != 0;
        })) {
        return std::nullopt;
    }
    std::uint64_t result{};
    for (const auto byte : std::span{bytes}.last<8>()) {
        result = (result << 8U) | byte;
    }
    return result;
}

auto blockParams(const signing::BlockObservation& block) -> std::string
{
    return "[\"0x" + [&block] {
        constexpr std::string_view digits{"0123456789abcdef"};
        std::string result;
        auto number = block.number;
        do {
            result.push_back(digits[number & 0xfU]);
            number >>= 4U;
        } while (number != 0);
        std::ranges::reverse(result);
        return result;
    }() + "\",false]";
}

auto observedBlock(const codec::Success& reply, const core::UInt256& chain)
    -> std::expected<signing::BlockObservation, ObservationFailure>
{
    constexpr std::array<std::string_view, 2> keys{"number", "hash"};
    const auto fields = codec::projectStrings(reply, keys);
    if (!fields) {
        return std::unexpected{ObservationFailure{fields.error()}};
    }
    const auto height = quantity64((*fields)[0]);
    const auto hash = core::Hash256::fromHex((*fields)[1]);
    if (!height || !hash) {
        return std::unexpected{ObservationFailure{ObservationError::InvalidBlockReply}};
    }
    return signing::BlockObservation{.chainId = chain, .number = *height, .hash = *hash};
}

auto observedReceipt(const codec::Success& reply, const signing::RecoveryIdentity& identity)
    -> std::expected<std::optional<signing::ReceiptObservation>, ObservationFailure>
{
    if (reply.json == "null") {
        return std::nullopt;
    }
    constexpr std::array<std::string_view, 5> keys{
        "transactionHash", "from", "blockNumber", "blockHash", "status"};
    const auto fields = codec::projectStrings(reply, keys);
    if (!fields) {
        return std::unexpected{ObservationFailure{fields.error()}};
    }
    const auto hash = core::Hash256::fromHex((*fields)[0]);
    const auto sender = core::Address::fromHex((*fields)[1]);
    const auto height = quantity64((*fields)[2]);
    const auto blockHash = core::Hash256::fromHex((*fields)[3]);
    const auto status = (*fields)[4];
    if (!hash || !sender || !height || !blockHash || (status != "0x0" && status != "0x1")) {
        return std::unexpected{ObservationFailure{ObservationError::InvalidReceipt}};
    }
    if (*hash != identity.hash.value) {
        return std::unexpected{ObservationFailure{ObservationError::HashMismatch}};
    }
    if (*sender != identity.sender) {
        return std::unexpected{ObservationFailure{ObservationError::SenderMismatch}};
    }
    return signing::ReceiptObservation{
        .hash = identity.hash,
        .block = {.chainId = identity.chainId, .number = *height, .hash = *blockHash},
        .outcome = status == "0x1" ? signing::ReceiptOutcome::Succeeded
                                   : signing::ReceiptOutcome::Reverted};
}

}

ReconciliationSession::ReconciliationSession(
    client::Client& client,
    const signing::SignedTransaction& transaction,
    const signing::BlockObservation& nonceBlock,
    transport::Options options) noexcept
    : m_client{client}, m_transaction{transaction}, m_nonceBlock{nonceBlock}, m_options{options}
{
}

namespace {

template <typename Pending>
auto dispatchObservation(
    client::Client& client,
    const transport::Options& options,
    ObservationPhase& currentPhase,
    std::shared_ptr<Pending>& storage,
    std::string_view method,
    std::string_view params,
    ObservationPhase phase) -> std::expected<void, ObservationFailure>
{
    currentPhase = ObservationPhase::Failed;
    auto pending = std::make_shared<Pending>();
    static_assert(std::is_nothrow_move_constructible_v<client::Result>);
    const auto accepted =
        client.submit(method, params, options, [pending](client::Result result) noexcept {
            pending->result.emplace(std::move(result));
        });
    if (!accepted) {
        return std::unexpected{ObservationFailure{accepted.error()}};
    }
    storage = std::move(pending);
    currentPhase = phase;
    return {};
}

template <typename Pending, typename Dispatch>
auto advanceObservation(
    const signing::RecoveryIdentity& identity,
    const signing::BlockObservation& nonceBlock,
    const transport::Options& options,
    std::optional<signing::ReceiptObservation>& receipt,
    ObservationPhase& currentPhase,
    std::shared_ptr<Pending>& pending,
    Dispatch&& dispatch)
    -> std::expected<std::optional<ReconciliationObservation>, ObservationFailure>
{
    if (currentPhase == ObservationPhase::Ready) {
        if (nonceBlock.chainId != identity.chainId) {
            currentPhase = ObservationPhase::Failed;
            return std::unexpected{ObservationFailure{ObservationError::ChainMismatch}};
        }
        if (const auto sent = dispatch("eth_chainId", "[]", ObservationPhase::ChainPending);
            !sent) {
            return std::unexpected{sent.error()};
        }
        return std::nullopt;
    }
    if (currentPhase == ObservationPhase::Complete || currentPhase == ObservationPhase::Failed) {
        return std::unexpected{ObservationFailure{ObservationError::InvalidState}};
    }
    if (!pending->result) {
        return std::nullopt;
    }
    const auto phase = std::exchange(currentPhase, ObservationPhase::Failed);
    auto result = std::move(*pending->result);
    pending.reset();
    if (!result) {
        return std::unexpected{ObservationFailure{std::move(result.error())}};
    }
    if (auto* remote = std::get_if<codec::RemoteError>(&*result)) {
        return std::unexpected{ObservationFailure{std::move(*remote)}};
    }
    const auto& reply = std::get<codec::Success>(*result);
    const auto next = [&dispatch](
                          std::string_view method, std::string_view params, ObservationPhase stage)
        -> std::expected<std::optional<ReconciliationObservation>, ObservationFailure> {
        if (const auto sent = dispatch(method, params, stage); !sent) {
            return std::unexpected{sent.error()};
        }
        return std::nullopt;
    };
    if (phase == ObservationPhase::ChainPending) {
        const auto text = stringResult(reply.json);
        if (!text) {
            return std::unexpected{ObservationFailure{ObservationError::InvalidChainReply}};
        }
        const auto chain = core::UInt256::fromQuantity(*text);
        if (!chain) {
            return std::unexpected{ObservationFailure{ObservationError::InvalidChainReply}};
        }
        if (*chain != identity.chainId) {
            return std::unexpected{ObservationFailure{ObservationError::ChainMismatch}};
        }
        return next(
            "eth_getTransactionReceipt",
            "[\"" + identity.hash.value.toHex() + "\"]",
            ObservationPhase::ReceiptPending);
    }
    if (phase == ObservationPhase::ReceiptPending) {
        const auto observed = observedReceipt(reply, identity);
        if (!observed) {
            return std::unexpected{observed.error()};
        }
        receipt = *observed;
        if (receipt) {
            return next(
                "eth_getBlockByNumber",
                blockParams(receipt->block),
                ObservationPhase::ReceiptBlockPending);
        }
        return next(
            "eth_getBlockByNumber", blockParams(nonceBlock), ObservationPhase::NonceBlockPending);
    }
    if (phase == ObservationPhase::ReceiptBlockPending ||
        phase == ObservationPhase::NonceBlockPending) {
        const auto block = observedBlock(reply, identity.chainId);
        if (!block) {
            return std::unexpected{block.error()};
        }
        if (phase == ObservationPhase::ReceiptBlockPending) {
            if (*block != receipt->block) {
                return std::unexpected{ObservationFailure{ObservationError::NoncanonicalReceipt}};
            }
            return next(
                "eth_getBlockByNumber",
                blockParams(nonceBlock),
                ObservationPhase::NonceBlockPending);
        }
        if (*block != nonceBlock) {
            return std::unexpected{ObservationFailure{ObservationError::InvalidBlockReply}};
        }
        const auto params = "[\"" + identity.sender.toHex() + R"(",{"blockHash":")" +
                            nonceBlock.hash.toHex() + R"(","requireCanonical":true}])";
        return next("eth_getTransactionCount", params, ObservationPhase::NoncePending);
    }
    const auto text = stringResult(reply.json);
    const auto nonce = text ? quantity64(*text) : std::nullopt;
    if (!nonce) {
        return std::unexpected{ObservationFailure{ObservationError::InvalidNonce}};
    }
    const auto control = [&options]() -> std::optional<transport::Error> {
        if (options.cancellation.stop_requested()) {
            return transport::Error::Cancelled;
        }
        if (transport::Clock::now() >= options.deadline) {
            return transport::Error::DeadlineExceeded;
        }
        return std::nullopt;
    }();
    if (control) {
        return std::unexpected{ObservationFailure{
            client::Failure{.cause = *control, .delivery = transport::Delivery::ReplyReceived}}};
    }
    currentPhase = ObservationPhase::Complete;
    return ReconciliationObservation{
        .hash = identity.hash,
        .sender = identity.sender,
        .transactionNonce = identity.nonce,
        .receipt = receipt,
        .nonceBlock = nonceBlock,
        .accountNonce = *nonce};
}

}

auto ReconciliationSession::dispatch(
    std::string_view method,
    std::string_view params,
    ObservationPhase phase) -> std::expected<void, ObservationFailure>
{
    return dispatchObservation(m_client, m_options, m_phase, m_pending, method, params, phase);
}

auto ReconciliationSession::advance()
    -> std::expected<std::optional<ReconciliationObservation>, ObservationFailure>
{
    return advanceObservation(
        signing::RecoveryRecord::capture(m_transaction).identity(),
        m_nonceBlock,
        m_options,
        m_receipt,
        m_phase,
        m_pending,
        [this](std::string_view method, std::string_view params, ObservationPhase phase) {
            return dispatch(method, params, phase);
        });
}

RecoveryObservationSession::RecoveryObservationSession(
    client::Client& client,
    const signing::RecoveryRecord& record,
    const signing::BlockObservation& nonceBlock,
    transport::Options options) noexcept
    : m_client{client}, m_identity{record.identity()}, m_nonceBlock{nonceBlock}, m_options{options}
{
}

auto RecoveryObservationSession::dispatch(
    std::string_view method,
    std::string_view params,
    ObservationPhase phase) -> std::expected<void, ObservationFailure>
{
    return dispatchObservation(m_client, m_options, m_phase, m_pending, method, params, phase);
}

auto RecoveryObservationSession::advance()
    -> std::expected<std::optional<ReconciliationObservation>, ObservationFailure>
{
    return advanceObservation(
        m_identity,
        m_nonceBlock,
        m_options,
        m_receipt,
        m_phase,
        m_pending,
        [this](std::string_view method, std::string_view params, ObservationPhase phase) {
            return dispatch(method, params, phase);
        });
}

auto RecoveryObservationSession::phase() const noexcept -> ObservationPhase
{
    return m_phase;
}

auto applyReconciliation(
    signing::SubmissionTracker& tracker,
    const ReconciliationObservation& observation,
    const std::optional<signing::BlockObservation>& replacement) noexcept
    -> std::expected<ReconciliationAssessment, ReconciliationFailure>
{
    const auto transaction = tracker.transaction();
    const auto prepared = transaction.verifiedSignature().approval().prepared();
    if (observation.hash.value != transaction.hash().value) {
        return std::unexpected{ReconciliationFailure{ObservationError::HashMismatch}};
    }
    if (observation.sender != prepared.expectedSigner()) {
        return std::unexpected{ReconciliationFailure{ObservationError::SenderMismatch}};
    }
    if (observation.transactionNonce != transaction.nonce()) {
        return std::unexpected{ReconciliationFailure{ObservationError::NonceMismatch}};
    }
    if (observation.nonceBlock.chainId != prepared.chainId()) {
        return std::unexpected{ReconciliationFailure{ObservationError::ChainMismatch}};
    }
    if (const auto applied = tracker.reconcile(observation.receipt, replacement); !applied) {
        return std::unexpected{ReconciliationFailure{applied.error()}};
    }
    const auto relation = observation.accountNonce < observation.transactionNonce
                              ? NonceRelation::BelowTransaction
                          : observation.accountNonce == observation.transactionNonce
                              ? NonceRelation::EqualToTransaction
                              : NonceRelation::AboveTransaction;
    return ReconciliationAssessment{.state = tracker.state(), .nonceRelation = relation};
}

auto ReconciliationSession::phase() const noexcept -> ObservationPhase
{
    return m_phase;
}

}
