module;

#include <array>
#include <chrono>
#include <cstdint>
#include <expected>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <type_traits>
#include <vector>
#include <span>
#include <utility>
#include <variant>

module onchain.identity.basenames.resolver.rpc;

import onchain.core;
import onchain.crypto;
import onchain.identity.basenames;
import onchain.evm.contract;
import onchain.identity.basenames.resolver;
import onchain.rpc.client;
import onchain.rpc.codec;
import onchain.transport;

namespace onchain::identity::basenames::resolver::rpc {

namespace {

namespace client = onchain::rpc::client;

namespace codec = onchain::rpc::codec;

auto stringResult(std::string_view json) -> std::optional<std::string_view>
{
    if (json.size() < 2 || json.front() != '"' || json.back() != '"') {
        return std::nullopt;
    }
    return json.substr(1, json.size() - 2);
}

auto decodeData(std::string_view text) -> std::optional<std::vector<std::uint8_t>>
{
    constexpr std::string_view digits{"0123456789abcdef"};
    constexpr std::size_t maximumBytes = 64 + ((maximumNameRecordSize + 31) / 32) * 32;
    if (!text.starts_with("0x") || text.size() > 2 + 2 * maximumBytes || text.size() % 2 != 0) {
        return std::nullopt;
    }
    text.remove_prefix(2);
    std::vector<std::uint8_t> bytes;
    bytes.reserve(text.size() / 2);
    for (std::size_t index{}; index < text.size(); index += 2) {
        const auto high = digits.find(text[index]);
        const auto low = digits.find(text[index + 1]);
        if (high == std::string_view::npos || low == std::string_view::npos) {
            return std::nullopt;
        }
        bytes.push_back(static_cast<std::uint8_t>(high * 16 + low));
    }
    return bytes;
}

auto callParams(const evm::contract::Call& call, const Block& block) -> std::string
{
    constexpr std::string_view digits{"0123456789abcdef"};
    std::string params = R"([{"to":")" + call.target.address.toHex() + R"(","data":"0x)";
    for (const auto byte : call.calldata) {
        params.push_back(digits[byte >> 4u]);
        params.push_back(digits[byte & 0x0fu]);
    }
    params += R"("},{"blockHash":")" + block.hash.toHex() + R"(","requireCanonical":true}])";
    return params;
}

auto matchesObservation(
    const Observation& actual,
    const core::Hash256& node,
    const Block& block,
    PreparedCall expected) -> std::expected<void, ConfirmationFailure>
{
    using Failure = ConfirmationFailure;
    if (!expected) {
        return std::unexpected{Failure{expected.error()}};
    }
    if (actual.node != node || actual.block.number != block.number ||
        actual.block.hash != block.hash || actual.call.target.chainId != expected->target.chainId ||
        actual.call.target.address != expected->target.address ||
        actual.call.calldata != expected->calldata) {
        return std::unexpected{Failure{ConfirmationError::ObservationMismatch}};
    }
    return {};
}

auto registryRecord(
    evm::contract::Target registry,
    const Observation& actual,
    const core::Hash256& node,
    const Block& block) -> std::expected<evm::contract::Target, ConfirmationFailure>
{
    using Failure = ConfirmationFailure;
    if (auto matched = matchesObservation(actual, node, block, getResolver(registry, node));
        !matched) {
        return std::unexpected{matched.error()};
    }
    const auto* record = std::get_if<RegistryRecord>(&actual.record);
    if (!record) {
        return std::unexpected{Failure{ConfirmationError::ObservationMismatch}};
    }
    if (!record->address || *record->address == core::Address{core::Address::Bytes{}}) {
        return std::unexpected{Failure{ConfirmationError::MissingRegistryRecord}};
    }
    return evm::contract::Target{registry.chainId, *record->address};
}

template <typename ForwardHash>
auto correlateForwardName(
    evm::contract::Target registry,
    const core::Address& account,
    Block block,
    std::string_view name,
    const Observation& forwardRegistry,
    const Observation& forwardAddress,
    ForwardHash hashForward) -> std::expected<PrimaryName, ConfirmationFailure>
{
    using Failure = ConfirmationFailure;
    if (name.empty()) {
        return std::unexpected{Failure{ConfirmationError::MissingName}};
    }
    const auto forward = hashForward(name);
    if (!forward) {
        return std::unexpected{Failure{forward.error()}};
    }
    const auto forwardResolver = registryRecord(registry, forwardRegistry, *forward, block);
    if (!forwardResolver) {
        return std::unexpected{forwardResolver.error()};
    }
    if (auto matched = matchesObservation(
            forwardAddress, *forward, block, getAddress(*forwardResolver, *forward));
        !matched) {
        return std::unexpected{matched.error()};
    }
    const auto* address = std::get_if<AddressRecord>(&forwardAddress.record);
    if (!address) {
        return std::unexpected{Failure{ConfirmationError::ObservationMismatch}};
    }
    if (!address->address) {
        return std::unexpected{Failure{ConfirmationError::MissingAddress}};
    }
    if (*address->address != account) {
        return std::unexpected{Failure{ConfirmationError::AddressMismatch}};
    }
    return PrimaryName{account, registry, block, std::string{name}};
}

template <typename ForwardHash>
auto correlatePrimaryName(
    evm::contract::Target registry,
    const core::Address& account,
    Block block,
    const Observation& reverseRegistry,
    const Observation& reverseName,
    const Observation& forwardRegistry,
    const Observation& forwardAddress,
    const crypto::KeccakProvider& provider,
    ForwardHash hashForward) -> std::expected<PrimaryName, ConfirmationFailure>
{
    using Failure = ConfirmationFailure;
    if (account == core::Address{core::Address::Bytes{}}) {
        return std::unexpected{Failure{ConfirmationError::ZeroAccount}};
    }
    if (block.hash == core::Hash256{core::Hash256::Bytes{}}) {
        return std::unexpected{Failure{ConfirmationError::InvalidBlock}};
    }
    const auto reverse = basenames::reverseNode(account, registry.chainId, provider);
    if (!reverse) {
        return std::unexpected{Failure{reverse.error()}};
    }
    const auto reverseResolver = registryRecord(registry, reverseRegistry, *reverse, block);
    if (!reverseResolver) {
        return std::unexpected{reverseResolver.error()};
    }
    if (auto matched =
            matchesObservation(reverseName, *reverse, block, getName(*reverseResolver, *reverse));
        !matched) {
        return std::unexpected{matched.error()};
    }
    const auto* name = std::get_if<NameRecord>(&reverseName.record);
    if (!name) {
        return std::unexpected{Failure{ConfirmationError::ObservationMismatch}};
    }
    if (!name->name) {
        return std::unexpected{Failure{ConfirmationError::MissingName}};
    }
    return correlateForwardName(
        registry, account, block, *name->name, forwardRegistry, forwardAddress, hashForward);
}

}

auto confirmPrimaryName(
    evm::contract::Target registry,
    const core::Address& account,
    Block block,
    const Observation& reverseRegistry,
    const Observation& reverseName,
    const Observation& forwardRegistry,
    const Observation& forwardAddress,
    const crypto::KeccakProvider& provider) -> std::expected<PrimaryName, ConfirmationFailure>
{
    return correlatePrimaryName(
        registry,
        account,
        block,
        reverseRegistry,
        reverseName,
        forwardRegistry,
        forwardAddress,
        provider,
        [&provider](std::string_view name) {
            return basenames::nameHash(name, provider);
        });
}

auto confirmPrimaryNameExtendedAscii(
    evm::contract::Target registry,
    const core::Address& account,
    Block block,
    const Observation& reverseRegistry,
    const Observation& reverseName,
    const Observation& forwardRegistry,
    const Observation& forwardAddress,
    const crypto::KeccakProvider& provider) -> std::expected<PrimaryName, ConfirmationFailure>
{
    return correlatePrimaryName(
        registry,
        account,
        block,
        reverseRegistry,
        reverseName,
        forwardRegistry,
        forwardAddress,
        provider,
        [&provider](std::string_view name) {
            return basenames::nameHashExtendedAscii(name, provider);
        });
}

auto confirmPrimaryNameNormalizedUtf8(
    evm::contract::Target registry,
    const core::Address& account,
    Block block,
    const Observation& reverseRegistry,
    const Observation& reverseName,
    const Observation& forwardRegistry,
    const Observation& forwardAddress,
    const basenames::NameNormalizer& normalizer,
    const crypto::KeccakProvider& provider) -> std::expected<PrimaryName, ConfirmationFailure>
{
    return correlatePrimaryName(
        registry,
        account,
        block,
        reverseRegistry,
        reverseName,
        forwardRegistry,
        forwardAddress,
        provider,
        [&normalizer, &provider](std::string_view name) {
            return basenames::nameHashNormalizedUtf8(name, normalizer, provider);
        });
}

ReadSession::ReadSession(
    client::Client& client,
    evm::contract::Call call,
    core::Hash256 node,
    Method method,
    Block block,
    transport::Options options) noexcept
    : m_client{client}, m_call{std::move(call)}, m_node{node}, m_method{method}, m_block{block},
      m_options(options)
{
}

auto ReadSession::create(
    client::Client& client,
    evm::contract::Target target,
    const core::Hash256& node,
    Method method,
    Block block,
    transport::Options options) -> std::expected<std::unique_ptr<ReadSession>, ReadFailure>
{
    if (block.hash == core::Hash256{core::Hash256::Bytes{}}) {
        return std::unexpected{ReadFailure{Error::InvalidBlock}};
    }
    const auto prepare = [&]() -> std::expected<evm::contract::Call, ReadFailure> {
        const auto convert =
            [](PreparedCall call) -> std::expected<evm::contract::Call, ReadFailure> {
            if (!call) {
                return std::unexpected{ReadFailure{call.error()}};
            }
            return std::move(*call);
        };
        switch (method) {
        case Method::RegistryResolver:
            return convert(getResolver(target, node));
        case Method::ForwardAddress:
            return convert(getAddress(target, node));
        case Method::ReverseName:
            return convert(getName(target, node));
        }
        return std::unexpected{ReadFailure{Error::InvalidMethod}};
    };
    auto call = prepare();
    if (!call) {
        return std::unexpected{call.error()};
    }
    return std::unique_ptr<ReadSession>{
        new ReadSession{client, std::move(*call), node, method, block, options}};
}

auto ReadSession::dispatch(std::string_view method, std::string_view params, Phase next)
    -> std::expected<std::optional<Observation>, ReadFailure>
{
    m_phase = Phase::Failed;
    auto pending = std::make_shared<Pending>();
    static_assert(std::is_nothrow_move_constructible_v<client::Result>);
    const auto accepted =
        m_client.submit(method, params, m_options, [pending](client::Result result) noexcept {
            pending->result.emplace(std::move(result));
        });
    if (!accepted) {
        return std::unexpected{ReadFailure{accepted.error()}};
    }
    m_pending = std::move(pending);
    m_phase = next;
    return std::nullopt;
}

auto ReadSession::advance() -> std::expected<std::optional<Observation>, ReadFailure>
{
    if (m_phase == Phase::Ready) {
        return dispatch("eth_chainId", "[]", Phase::ChainPending);
    }
    if (m_phase == Phase::Complete || m_phase == Phase::Failed) {
        return std::unexpected{ReadFailure{Error::InvalidState}};
    }
    if (!m_pending->result) {
        return std::nullopt;
    }
    const auto previous = std::exchange(m_phase, Phase::Failed);
    auto result = std::move(*m_pending->result);
    m_pending.reset();
    if (!result) {
        return std::unexpected{ReadFailure{std::move(result.error())}};
    }
    const auto stop = m_options.cancellation.stop_requested()
                          ? std::optional{transport::Error::Cancelled}
                      : transport::Clock::now() >= m_options.deadline
                          ? std::optional{transport::Error::DeadlineExceeded}
                          : std::nullopt;
    if (stop) {
        return std::unexpected{ReadFailure{
            client::Failure{.cause = *stop, .delivery = transport::Delivery::ReplyReceived}}};
    }
    if (auto* remote = std::get_if<codec::RemoteError>(&*result)) {
        return std::unexpected{ReadFailure{std::move(*remote)}};
    }
    const auto& success = std::get<codec::Success>(*result);
    switch (previous) {
    case Phase::ChainPending: {
        const auto text = stringResult(success.json);
        if (!text) {
            return std::unexpected{ReadFailure{Error::InvalidChainReply}};
        }
        const auto chain = core::UInt256::fromQuantity(*text);
        if (!chain) {
            return std::unexpected{ReadFailure{Error::InvalidChainReply}};
        }
        if (*chain != m_call.target.chainId) {
            return std::unexpected{ReadFailure{Error::ChainMismatch}};
        }
        return dispatch("eth_call", callParams(m_call, m_block), Phase::CallPending);
    }
    case Phase::CallPending: {
        const auto text = stringResult(success.json);
        if (!text) {
            return std::unexpected{ReadFailure{Error::InvalidCallReply}};
        }
        const auto bytes = decodeData(*text);
        if (!bytes) {
            return std::unexpected{ReadFailure{Error::InvalidCallReply}};
        }
        switch (m_method) {
        case Method::RegistryResolver: {
            auto record = decodeResolver(*bytes);
            if (!record) {
                return std::unexpected{ReadFailure{record.error()}};
            }
            m_record = RegistryRecord{*record};
            break;
        }
        case Method::ForwardAddress: {
            auto record = decodeAddress(*bytes);
            if (!record) {
                return std::unexpected{ReadFailure{record.error()}};
            }
            m_record = AddressRecord{*record};
            break;
        }
        case Method::ReverseName: {
            auto record = decodeName(*bytes);
            if (!record) {
                return std::unexpected{ReadFailure{record.error()}};
            }
            m_record = NameRecord{std::move(*record)};
            break;
        }
        }
        return dispatch(
            "eth_getBlockByNumber",
            "[\"" + m_block.number.toQuantity() + "\",false]",
            Phase::HeaderPending);
    }
    case Phase::HeaderPending: {
        constexpr std::array fields{std::string_view{"number"}, std::string_view{"hash"}};
        const auto projected = codec::projectStrings(success, fields);
        if (!projected) {
            return std::unexpected{ReadFailure{projected.error()}};
        }
        const auto number = core::UInt256::fromQuantity((*projected)[0]);
        const auto hash = core::Hash256::fromHex((*projected)[1]);
        if (!number || !hash) {
            return std::unexpected{ReadFailure{Error::InvalidHeader}};
        }
        if (*number != m_block.number || *hash != m_block.hash) {
            return std::unexpected{ReadFailure{Error::NoncanonicalBlock}};
        }
        m_phase = Phase::Complete;
        return Observation{std::move(m_call), m_node, m_block, std::move(m_record)};
    }
    default:
        return std::unexpected{ReadFailure{Error::InvalidState}};
    }
}

auto ReadSession::phase() const noexcept -> Phase
{
    return m_phase;
}

RegistrarNameSession::RegistrarNameSession(
    core::Address account,
    std::unique_ptr<ReadSession> read) noexcept
    : m_account{account}, m_read(std::move(read))
{
}

auto RegistrarNameSession::create(
    client::Client& client,
    evm::contract::Target registrar,
    const core::Address& account,
    Block block,
    transport::Options options) -> std::expected<std::unique_ptr<RegistrarNameSession>, ReadFailure>
{
    if (block.hash == core::Hash256{core::Hash256::Bytes{}}) {
        return std::unexpected{ReadFailure{Error::InvalidBlock}};
    }
    auto call = getRegistrarName(registrar, account);
    if (!call) {
        return std::unexpected{ReadFailure{call.error()}};
    }
    // Reuse the existing string decoding and chain/block checks. The internal
    // node placeholder is never exposed: this method is account-keyed.
    auto read = std::unique_ptr<ReadSession>{new ReadSession{
        client,
        std::move(*call),
        core::Hash256{core::Hash256::Bytes{}},
        Method::ReverseName,
        block,
        options}};
    return std::unique_ptr<RegistrarNameSession>{
        new RegistrarNameSession{account, std::move(read)}};
}

auto RegistrarNameSession::advance()
    -> std::expected<std::optional<RegistrarNameObservation>, ReadFailure>
{
    auto step = m_read->advance();
    if (!step) {
        return std::unexpected{std::move(step.error())};
    }
    if (!*step) {
        return std::nullopt;
    }
    auto& observation = **step;
    return RegistrarNameObservation{
        std::move(observation.call),
        m_account,
        observation.block,
        std::move(std::get<NameRecord>(observation.record).name)};
}

auto RegistrarNameSession::phase() const noexcept -> Phase
{
    return m_read->phase();
}

namespace {

auto hashForwardName(
    std::string_view name,
    const PrimaryNameProfile& profile,
    const crypto::KeccakProvider& provider) -> std::expected<core::Hash256, crypto::Error>
{
    if (const auto* ascii = std::get_if<AsciiNameProfile>(&profile)) {
        switch (*ascii) {
        case AsciiNameProfile::Alphanumeric:
            return basenames::nameHash(name, provider);
        case AsciiNameProfile::Extended:
            return basenames::nameHashExtendedAscii(name, provider);
        }
        return std::unexpected{crypto::Error::InvalidInput};
    }
    const auto* normalizer =
        std::get_if<std::reference_wrapper<const basenames::NameNormalizer>>(&profile);
    if (!normalizer) {
        return std::unexpected{crypto::Error::InvalidInput};
    }
    return basenames::nameHashNormalizedUtf8(name, normalizer->get(), provider);
}

}

auto confirmRegistrarPrimaryName(
    evm::contract::Target registrar,
    evm::contract::Target registry,
    const core::Address& account,
    Block block,
    const RegistrarNameObservation& reverse,
    const Observation& forwardRegistry,
    const Observation& forwardAddress,
    const PrimaryNameProfile& profile,
    const crypto::KeccakProvider& provider)
    -> std::expected<RegistrarPrimaryName, ConfirmationFailure>
{
    using Failure = ConfirmationFailure;
    if (account == core::Address{core::Address::Bytes{}}) {
        return std::unexpected{Failure{ConfirmationError::ZeroAccount}};
    }
    if (block.hash == core::Hash256{core::Hash256::Bytes{}}) {
        return std::unexpected{Failure{ConfirmationError::InvalidBlock}};
    }
    const auto expected = getRegistrarName(registrar, account);
    if (!expected) {
        return std::unexpected{Failure{expected.error()}};
    }
    if (registry.chainId != registrar.chainId || reverse.account != account ||
        reverse.block.number != block.number || reverse.block.hash != block.hash ||
        reverse.call.target.chainId != expected->target.chainId ||
        reverse.call.target.address != expected->target.address ||
        reverse.call.calldata != expected->calldata) {
        return std::unexpected{Failure{ConfirmationError::ObservationMismatch}};
    }
    if (!reverse.name || reverse.name->empty()) {
        return std::unexpected{Failure{ConfirmationError::MissingName}};
    }
    auto primary = correlateForwardName(
        registry,
        account,
        block,
        *reverse.name,
        forwardRegistry,
        forwardAddress,
        [&](std::string_view name) {
            return hashForwardName(name, profile, provider);
        });
    if (!primary) {
        return std::unexpected{std::move(primary.error())};
    }
    return RegistrarPrimaryName{registrar, std::move(*primary)};
}

PrimaryNameSession::PrimaryNameSession(
    client::Client& client,
    evm::contract::Target registry,
    core::Address account,
    Block block,
    transport::Options options,
    PrimaryNameProfile profile,
    const crypto::KeccakProvider& provider,
    std::unique_ptr<ReadSession> read)
    : m_client{client}, m_registry{registry}, m_account{account}, m_block{block},
      m_options{options}, m_profile{profile}, m_provider{provider}, m_read(std::move(read))
{
    m_observations.reserve(4);
}

auto PrimaryNameSession::create(
    client::Client& client,
    evm::contract::Target registry,
    const core::Address& account,
    Block block,
    transport::Options options,
    PrimaryNameProfile profile,
    const crypto::KeccakProvider& provider)
    -> std::expected<std::unique_ptr<PrimaryNameSession>, PrimaryReadFailure>
{
    if (const auto* ascii = std::get_if<AsciiNameProfile>(&profile);
        profile.valueless_by_exception() || (ascii && *ascii != AsciiNameProfile::Alphanumeric &&
                                             *ascii != AsciiNameProfile::Extended)) {
        return std::unexpected{PrimaryReadFailure{PrimaryReadError::InvalidProfile}};
    }
    if (account == core::Address{core::Address::Bytes{}}) {
        return std::unexpected{
            PrimaryReadFailure{ConfirmationFailure{ConfirmationError::ZeroAccount}}};
    }
    if (block.hash == core::Hash256{core::Hash256::Bytes{}}) {
        return std::unexpected{
            PrimaryReadFailure{ConfirmationFailure{ConfirmationError::InvalidBlock}}};
    }
    const auto reverse = basenames::reverseNode(account, registry.chainId, provider);
    if (!reverse) {
        return std::unexpected{PrimaryReadFailure{ConfirmationFailure{reverse.error()}}};
    }
    auto read =
        ReadSession::create(client, registry, *reverse, Method::RegistryResolver, block, options);
    if (!read) {
        return std::unexpected{PrimaryReadFailure{std::move(read.error())}};
    }
    return std::unique_ptr<PrimaryNameSession>{new PrimaryNameSession{
        client, registry, account, block, options, profile, provider, std::move(*read)}};
}

auto PrimaryNameSession::advance() -> std::expected<std::optional<PrimaryName>, PrimaryReadFailure>
{
    if (m_phase == PrimaryReadPhase::Complete || m_phase == PrimaryReadPhase::Failed) {
        return std::unexpected{PrimaryReadFailure{PrimaryReadError::InvalidState}};
    }
    const auto previous = std::exchange(m_phase, PrimaryReadPhase::Failed);
    auto step = m_read->advance();
    if (!step) {
        return std::unexpected{PrimaryReadFailure{std::move(step.error())}};
    }
    if (!*step) {
        m_phase = previous;
        return std::nullopt;
    }
    m_observations.push_back(std::move(**step));
    m_read.reset();
    const auto& observation = m_observations.back();
    const auto prepare = [&](evm::contract::Target target,
                             const core::Hash256& node,
                             Method method,
                             PrimaryReadPhase phase)
        -> std::expected<std::optional<PrimaryName>, PrimaryReadFailure> {
        auto next = ReadSession::create(m_client, target, node, method, m_block, m_options);
        if (!next) {
            return std::unexpected{PrimaryReadFailure{std::move(next.error())}};
        }
        m_read = std::move(*next);
        m_phase = phase;
        return std::nullopt;
    };
    const auto reject = [](ConfirmationError error) {
        return std::unexpected{PrimaryReadFailure{ConfirmationFailure{error}}};
    };
    switch (previous) {
    case PrimaryReadPhase::ReverseRegistry:
    case PrimaryReadPhase::ForwardRegistry: {
        const auto* record = std::get_if<RegistryRecord>(&observation.record);
        if (!record) {
            return reject(ConfirmationError::ObservationMismatch);
        }
        if (!record->address) {
            return reject(ConfirmationError::MissingRegistryRecord);
        }
        const evm::contract::Target destination{m_registry.chainId, *record->address};
        const bool reverse = previous == PrimaryReadPhase::ReverseRegistry;
        return prepare(
            destination,
            observation.node,
            reverse ? Method::ReverseName : Method::ForwardAddress,
            reverse ? PrimaryReadPhase::ReverseName : PrimaryReadPhase::ForwardAddress);
    }
    case PrimaryReadPhase::ReverseName: {
        const auto* record = std::get_if<NameRecord>(&observation.record);
        if (!record) {
            return reject(ConfirmationError::ObservationMismatch);
        }
        if (!record->name || record->name->empty()) {
            return reject(ConfirmationError::MissingName);
        }
        const auto forward = hashForwardName(*record->name, m_profile, m_provider);
        if (!forward) {
            return std::unexpected{PrimaryReadFailure{ConfirmationFailure{forward.error()}}};
        }
        return prepare(
            m_registry, *forward, Method::RegistryResolver, PrimaryReadPhase::ForwardRegistry);
    }
    case PrimaryReadPhase::ForwardAddress: {
        // Only this transition follows all four successful child sessions.
        auto confirmed = correlatePrimaryName(
            m_registry,
            m_account,
            m_block,
            m_observations[0],
            m_observations[1],
            m_observations[2],
            m_observations[3],
            m_provider,
            [&](std::string_view name) {
                return hashForwardName(name, m_profile, m_provider);
            });
        if (!confirmed) {
            return std::unexpected{PrimaryReadFailure{std::move(confirmed.error())}};
        }
        m_phase = PrimaryReadPhase::Complete;
        return std::move(*confirmed);
    }
    default:
        return std::unexpected{PrimaryReadFailure{PrimaryReadError::InvalidState}};
    }
}

auto PrimaryNameSession::phase() const noexcept -> PrimaryReadPhase
{
    return m_phase;
}

RegistrarPrimaryNameSession::RegistrarPrimaryNameSession(
    client::Client& client,
    evm::contract::Target registrar,
    evm::contract::Target registry,
    core::Address account,
    Block block,
    transport::Options options,
    PrimaryNameProfile profile,
    const crypto::KeccakProvider& provider,
    std::unique_ptr<RegistrarNameSession> read) noexcept
    : m_client{client}, m_registrar{registrar}, m_registry{registry}, m_account{account},
      m_block{block}, m_options{options}, m_profile{profile}, m_provider{provider},
      m_reverseRead(std::move(read))
{
}

auto RegistrarPrimaryNameSession::create(
    client::Client& client,
    evm::contract::Target registrar,
    evm::contract::Target registry,
    const core::Address& account,
    Block block,
    transport::Options options,
    PrimaryNameProfile profile,
    const crypto::KeccakProvider& provider)
    -> std::expected<std::unique_ptr<RegistrarPrimaryNameSession>, PrimaryReadFailure>
{
    if (const auto* ascii = std::get_if<AsciiNameProfile>(&profile);
        profile.valueless_by_exception() || (ascii && *ascii != AsciiNameProfile::Alphanumeric &&
                                             *ascii != AsciiNameProfile::Extended)) {
        return std::unexpected{PrimaryReadFailure{PrimaryReadError::InvalidProfile}};
    }
    if (account == core::Address{core::Address::Bytes{}}) {
        return std::unexpected{
            PrimaryReadFailure{ConfirmationFailure{ConfirmationError::ZeroAccount}}};
    }
    if (block.hash == core::Hash256{core::Hash256::Bytes{}}) {
        return std::unexpected{
            PrimaryReadFailure{ConfirmationFailure{ConfirmationError::InvalidBlock}}};
    }
    if (registry.chainId != registrar.chainId) {
        return std::unexpected{
            PrimaryReadFailure{ConfirmationFailure{ConfirmationError::ObservationMismatch}}};
    }
    if (registry.address == core::Address{core::Address::Bytes{}}) {
        return std::unexpected{PrimaryReadFailure{
            ConfirmationFailure{resolver::Failure{resolver::Error::ZeroDestination}}}};
    }
    auto read = RegistrarNameSession::create(client, registrar, account, block, options);
    if (!read) {
        return std::unexpected{PrimaryReadFailure{std::move(read.error())}};
    }
    return std::unique_ptr<RegistrarPrimaryNameSession>{new RegistrarPrimaryNameSession{
        client, registrar, registry, account, block, options, profile, provider, std::move(*read)}};
}

auto RegistrarPrimaryNameSession::advance()
    -> std::expected<std::optional<RegistrarPrimaryName>, PrimaryReadFailure>
{
    if (m_phase == PrimaryReadPhase::Complete || m_phase == PrimaryReadPhase::Failed) {
        return std::unexpected{PrimaryReadFailure{PrimaryReadError::InvalidState}};
    }
    const auto previous = std::exchange(m_phase, PrimaryReadPhase::Failed);
    const auto reject = [](ConfirmationError error) {
        return std::unexpected{PrimaryReadFailure{ConfirmationFailure{error}}};
    };
    const auto prepare = [&](evm::contract::Target destination,
                             const core::Hash256& node,
                             Method method,
                             PrimaryReadPhase nextPhase)
        -> std::expected<std::optional<RegistrarPrimaryName>, PrimaryReadFailure> {
        auto next = ReadSession::create(m_client, destination, node, method, m_block, m_options);
        if (!next) {
            return std::unexpected{PrimaryReadFailure{std::move(next.error())}};
        }
        m_forwardRead = std::move(*next);
        m_phase = nextPhase;
        return std::nullopt;
    };
    if (previous == PrimaryReadPhase::ReverseName) {
        auto step = m_reverseRead->advance();
        if (!step) {
            return std::unexpected{PrimaryReadFailure{std::move(step.error())}};
        }
        if (!*step) {
            m_phase = previous;
            return std::nullopt;
        }
        m_reverse.emplace(std::move(**step));
        m_reverseRead.reset();
        if (!m_reverse->name || m_reverse->name->empty()) {
            return reject(ConfirmationError::MissingName);
        }
        const auto node = hashForwardName(*m_reverse->name, m_profile, m_provider);
        if (!node) {
            return std::unexpected{PrimaryReadFailure{ConfirmationFailure{node.error()}}};
        }
        return prepare(
            m_registry, *node, Method::RegistryResolver, PrimaryReadPhase::ForwardRegistry);
    }
    auto step = m_forwardRead->advance();
    if (!step) {
        return std::unexpected{PrimaryReadFailure{std::move(step.error())}};
    }
    if (!*step) {
        m_phase = previous;
        return std::nullopt;
    }
    m_forwardRead.reset();
    if (previous == PrimaryReadPhase::ForwardRegistry) {
        m_forwardRegistry.emplace(std::move(**step));
        const auto* record = std::get_if<RegistryRecord>(&m_forwardRegistry->record);
        if (!record) {
            return reject(ConfirmationError::ObservationMismatch);
        }
        if (!record->address) {
            return reject(ConfirmationError::MissingRegistryRecord);
        }
        return prepare(
            {m_registry.chainId, *record->address},
            m_forwardRegistry->node,
            Method::ForwardAddress,
            PrimaryReadPhase::ForwardAddress);
    }
    if (previous != PrimaryReadPhase::ForwardAddress || !m_reverse || !m_forwardRegistry) {
        return std::unexpected{PrimaryReadFailure{PrimaryReadError::InvalidState}};
    }
    auto confirmed = confirmRegistrarPrimaryName(
        m_registrar,
        m_registry,
        m_account,
        m_block,
        *m_reverse,
        *m_forwardRegistry,
        **step,
        m_profile,
        m_provider);
    if (!confirmed) {
        return std::unexpected{PrimaryReadFailure{std::move(confirmed.error())}};
    }
    m_phase = PrimaryReadPhase::Complete;
    return std::move(*confirmed);
}

auto RegistrarPrimaryNameSession::phase() const noexcept -> PrimaryReadPhase
{
    return m_phase;
}

}
