module;

#include <array>
#include <chrono>
#include <cstdint>
#include <expected>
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
    const auto matches = [&](const Observation& actual,
                             const core::Hash256& node,
                             PreparedCall expected) -> std::expected<void, Failure> {
        if (!expected) {
            return std::unexpected{Failure{expected.error()}};
        }
        if (actual.node != node || actual.block.number != block.number ||
            actual.block.hash != block.hash ||
            actual.call.target.chainId != expected->target.chainId ||
            actual.call.target.address != expected->target.address ||
            actual.call.calldata != expected->calldata) {
            return std::unexpected{Failure{ConfirmationError::ObservationMismatch}};
        }
        return {};
    };
    const auto registryRecord =
        [&](const Observation& actual,
            const core::Hash256& node) -> std::expected<evm::contract::Target, Failure> {
        if (auto matched = matches(actual, node, getResolver(registry, node)); !matched) {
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
    };

    const auto reverseResolver = registryRecord(reverseRegistry, *reverse);
    if (!reverseResolver) {
        return std::unexpected{reverseResolver.error()};
    }
    if (auto matched = matches(reverseName, *reverse, getName(*reverseResolver, *reverse));
        !matched) {
        return std::unexpected{matched.error()};
    }
    const auto* name = std::get_if<NameRecord>(&reverseName.record);
    if (!name) {
        return std::unexpected{Failure{ConfirmationError::ObservationMismatch}};
    }
    if (!name->name || name->name->empty()) {
        return std::unexpected{Failure{ConfirmationError::MissingName}};
    }
    const auto forward = hashForward(*name->name);
    if (!forward) {
        return std::unexpected{Failure{forward.error()}};
    }
    const auto forwardResolver = registryRecord(forwardRegistry, *forward);
    if (!forwardResolver) {
        return std::unexpected{forwardResolver.error()};
    }
    if (auto matched = matches(forwardAddress, *forward, getAddress(*forwardResolver, *forward));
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
    return PrimaryName{account, registry, block, *name->name};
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

}
