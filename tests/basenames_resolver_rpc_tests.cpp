#include <array>
#include <chrono>
#include <cstddef>
#include <span>
#include <cstdint>
#include <expected>
#include <functional>
#include <optional>
#include <stop_token>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

import onchain.core;
import onchain.crypto;
import onchain.identity.basenames;
import onchain.identity.basenames.ensip15;
import onchain.evm.contract;
import onchain.identity.basenames.resolver;
import onchain.identity.basenames.resolver.rpc;
import onchain.rpc.client;
import onchain.rpc.codec;
import onchain.transport;

namespace {

namespace resolver = onchain::identity::basenames::resolver;

namespace rpc = resolver::rpc;

namespace client = onchain::rpc::client;

namespace codec = onchain::rpc::codec;

namespace transport = onchain::transport;

using onchain::core::UInt256;

using onchain::core::Hash256;

auto quantity(std::string_view text) -> UInt256
{
    return UInt256::fromQuantity(text).value();
}

auto hash(std::uint8_t last) -> Hash256
{
    Hash256::Bytes bytes{};
    bytes.back() = last;
    return Hash256{bytes};
}

auto block() -> rpc::Block
{
    return {quantity("0xa"), hash(2)};
}

class ScriptedTransport final : public transport::Transport {
public:
    auto submit(transport::Request request, transport::Completion completion)
        -> std::expected<void, transport::Error> override
    {
        if (pending || !completion) {
            return std::unexpected{transport::Error::Unavailable};
        }
        if (const auto valid = request.check(transport::Clock::now()); !valid) {
            return std::unexpected{valid.error()};
        }
        requests.emplace_back(request.payload());
        pending.emplace(std::move(completion));
        return {};
    }

    bool finish(transport::Result result)
    {
        if (!pending) {
            return false;
        }
        auto completion = std::move(*pending);
        pending.reset();
        completion(std::move(result));
        return true;
    }

    std::vector<std::string> requests;
    std::optional<transport::Completion> pending;
};

auto response(std::uint64_t id, std::string_view value) -> std::string
{
    return R"({"jsonrpc":"2.0","id":")" + std::to_string(id) + R"(","result":)" +
           std::string{value} + "}";
}

auto header(Hash256 value, std::string_view number = "0xa") -> std::string
{
    return R"({"number":")" + std::string{number} + R"(","hash":")" + value.toHex() + R"("})";
}

auto controls(std::stop_token cancellation = {}) -> transport::Options
{
    return {
        .deadline = transport::Clock::now() + std::chrono::seconds{30},
        .cancellation = cancellation};
}

bool pending(const std::expected<std::optional<rpc::Observation>, rpc::ReadFailure>& result)
{
    return result && !*result;
}

bool failed(
    const std::expected<std::optional<rpc::Observation>, rpc::ReadFailure>& result,
    rpc::Error expected)
{
    if (result) {
        return false;
    }
    const auto* error = std::get_if<rpc::Error>(&result.error());
    return error && *error == expected;
}

auto target() -> onchain::evm::contract::Target
{
    return {
        quantity("0x14a34"),
        onchain::core::Address::fromHex("0x0000000000000000000000000000000000000033").value()};
}

int reads()
{
    const std::array methods{
        rpc::Method::RegistryResolver, rpc::Method::ForwardAddress, rpc::Method::ReverseName};
    const std::array<std::string, 3> data{
        "0x" + std::string(62, '0') + "33",
        "0x" + std::string(62, '0') + "20" + std::string(62, '0') + "14" + std::string(38, '0') +
            "33" + std::string(24, '0'),
        "0x" + std::string(62, '0') + "20" + std::string(62, '0') + "01" + "61" +
            std::string(62, '0')};
    for (std::size_t i{}; i < methods.size(); ++i) {
        ScriptedTransport io;
        client::Client endpoint{io};
        auto made =
            rpc::ReadSession::create(endpoint, target(), hash(5), methods[i], block(), controls());
        if (!made) {
            return 1;
        }
        auto& session = **made;
        if (!pending(session.advance()) || !pending(session.advance()) || io.requests.size() != 1 ||
            !io.finish(response(1, R"("0x14a34")")) || !pending(session.advance()) ||
            !io.finish(response(2, "\"" + data[i] + "\"")) || !pending(session.advance()) ||
            !io.finish(response(3, header(hash(2))))) {
            return 2;
        }
        auto result = session.advance();
        if (!result || !*result || (**result).node != hash(5) || (**result).block.hash != hash(2) ||
            (**result).block.number != quantity("0xa") ||
            (**result).call.target.chainId != target().chainId ||
            (**result).call.target.address != target().address || (**result).record.index() != i ||
            session.advance() || session.phase() != rpc::Phase::Complete ||
            io.requests.size() != 3) {
            return 3;
        }
        const auto& record = (**result).record;
        if ((i == 0 && std::get<rpc::RegistryRecord>(record).address != target().address) ||
            (i == 1 && std::get<rpc::AddressRecord>(record).address != target().address) ||
            (i == 2 && std::get<rpc::NameRecord>(record).name != "a")) {
            return 4;
        }
        const std::array<std::string_view, 3> selectors{"0178b8bf", "f1cb7e06", "691f3431"};
        std::string calldata = "0x" + std::string{selectors[i]} + hash(5).toHex().substr(2);
        if (i == 1) {
            calldata += std::string(56, '0') + "80014a34";
        }
        const auto callRequest = codec::encodeRequest(
            {2},
            "eth_call",
            R"([{"to":")" + target().address.toHex() + R"(","data":")" + calldata +
                R"("},{"blockHash":")" + hash(2).toHex() + R"(","requireCanonical":true}])");
        const auto chainRequest = codec::encodeRequest({1}, "eth_chainId", "[]");
        const auto headerRequest =
            codec::encodeRequest({3}, "eth_getBlockByNumber", R"(["0xa",false])");
        if (!callRequest || !chainRequest || !headerRequest ||
            io.requests != std::vector<std::string>{*chainRequest, *callRequest, *headerRequest}) {
            return 5;
        }
    }
    return 0;
}

int failures()
{
    for (int mode{}; mode < 6; ++mode) {
        ScriptedTransport io;
        client::Client endpoint{io};
        auto made = rpc::ReadSession::create(
            endpoint, target(), hash(5), rpc::Method::RegistryResolver, block(), controls());
        if (!made) {
            return 10;
        }
        auto& session = **made;
        if (!pending(session.advance()) || !io.finish(response(
                                               1,
                                               mode == 0   ? R"("0x1")"
                                               : mode == 1 ? "null"
                                                           : R"("0x14a34")"))) {
            return 11;
        }
        auto result = session.advance();
        if (mode == 0 || mode == 1) {
            if (!failed(
                    result,
                    mode == 0 ? rpc::Error::ChainMismatch : rpc::Error::InvalidChainReply) ||
                io.requests.size() != 1) {
                return 12;
            }
        } else {
            if (!pending(result) ||
                !io.finish(
                    mode == 2 ? response(2, R"("0xg0")")
                    : mode == 3
                        ? R"({"jsonrpc":"2.0","id":"2","error":{"code":-32000,"message":"unavailable"}})"
                        : response(2, "\"" + hash(7).toHex() + "\""))) {
                return 13;
            }
            result = session.advance();
            if (mode == 2) {
                if (!failed(result, rpc::Error::InvalidCallReply) || io.requests.size() != 2) {
                    return 14;
                }
            } else if (mode == 3) {
                if (result || !std::get_if<codec::RemoteError>(&result.error()) ||
                    io.requests.size() != 2) {
                    return 15;
                }
            } else {
                if (!pending(result) ||
                    !io.finish(response(3, mode == 4 ? header(hash(9)) : header(hash(2), "0xb")))) {
                    return 16;
                }
                result = session.advance();
                if (!failed(result, rpc::Error::NoncanonicalBlock) || io.requests.size() != 3) {
                    return 17;
                }
            }
        }
        if (session.phase() != rpc::Phase::Failed || session.advance()) {
            return 18;
        }
    }
    ScriptedTransport io;
    client::Client endpoint{io};
    const auto unavailable = rpc::ReadSession::create(
        endpoint, target(), hash(5), static_cast<rpc::Method>(99), block(), controls());
    return !unavailable && io.requests.empty() ? 0 : 19;
}

/** @brief Deterministic test-only provider; not a cryptographic implementation. */
class FixtureHash final : public onchain::crypto::KeccakProvider {
public:
    [[nodiscard]] auto digest(std::span<const std::byte> bytes) const
        -> std::expected<Hash256, onchain::crypto::Error> override
    {
        if (fail) {
            return std::unexpected{onchain::crypto::Error::ProviderFailure};
        }
        std::uint64_t value{14695981039346656037ull};
        for (auto byte : bytes) {
            value ^= std::to_integer<std::uint8_t>(byte);
            value *= 1099511628211ull;
        }
        Hash256::Bytes result{};
        for (std::size_t i{}; i < 8; ++i) {
            result[i] = static_cast<std::uint8_t>(value >> (8 * i));
        }
        return Hash256{result};
    }

    bool fail{};
};

/** @brief Narrow synthetic normalization fixture; not an ENSIP-15 implementation. */
class FixtureNormalizer final : public onchain::identity::basenames::NameNormalizer {
public:
    auto normalize(std::string_view name) const
        -> std::expected<std::string, onchain::crypto::Error> override
    {
        ++calls;
        if (fail) {
            return std::unexpected{onchain::crypto::Error::ProviderUnavailable};
        }
        if (name == "e\xcc\x81.basetest.eth" || name == "\xc3\xa9.basetest.eth") {
            return std::string{"\xc3\xa9.basetest.eth"};
        }
        if (name == "other.basetest.eth") {
            return std::string{name};
        }
        return std::unexpected{onchain::crypto::Error::InvalidInput};
    }

    mutable std::size_t calls{};
    bool fail{};
};

int confirmation(bool extended = false, bool utf8 = false)
{
    namespace names = onchain::identity::basenames;

    FixtureHash provider;
    const auto registry = target();
    const auto account =
        onchain::core::Address::fromHex("0x0000000000000000000000000000000000000044").value();
    const auto reverseTarget = onchain::evm::contract::Target{
        registry.chainId,
        onchain::core::Address::fromHex("0x0000000000000000000000000000000000000055").value()};
    const auto forwardTarget = onchain::evm::contract::Target{
        registry.chainId,
        onchain::core::Address::fromHex("0x0000000000000000000000000000000000000066").value()};
    const auto reverse = names::reverseNode(account, registry.chainId, provider).value();
    FixtureNormalizer normalizer;
    const std::string candidate = utf8       ? "\xc3\xa9.basetest.eth"
                                  : extended ? "_fixture-name.basetest.eth"
                                             : "fixture.basetest.eth";
    const auto forward = (utf8 ? names::nameHashNormalizedUtf8(candidate, normalizer, provider)
                          : extended ? names::nameHashExtendedAscii(candidate, provider)
                                     : names::nameHash(candidate, provider))
                             .value();
    const auto confirm = [&](auto selectedRegistry,
                             const auto& selectedAccount,
                             auto selectedBlock,
                             const auto& reverseRegistry,
                             const auto& reverseName,
                             const auto& forwardRegistry,
                             const auto& forwardAddress,
                             const auto& hashProvider) {
        if (utf8) {
            return rpc::confirmPrimaryNameNormalizedUtf8(
                selectedRegistry,
                selectedAccount,
                selectedBlock,
                reverseRegistry,
                reverseName,
                forwardRegistry,
                forwardAddress,
                normalizer,
                hashProvider);
        }
        const auto ascii =
            extended ? rpc::confirmPrimaryNameExtendedAscii : rpc::confirmPrimaryName;
        return ascii(
            selectedRegistry,
            selectedAccount,
            selectedBlock,
            reverseRegistry,
            reverseName,
            forwardRegistry,
            forwardAddress,
            hashProvider);
    };
    if (reverse == forward) {
        return 30;
    }
    const std::array<rpc::Observation, 4> valid{
        rpc::Observation{
            resolver::getResolver(registry, reverse).value(),
            reverse,
            block(),
            rpc::RegistryRecord{reverseTarget.address}},
        rpc::Observation{
            resolver::getName(reverseTarget, reverse).value(),
            reverse,
            block(),
            rpc::NameRecord{candidate}},
        rpc::Observation{
            resolver::getResolver(registry, forward).value(),
            forward,
            block(),
            rpc::RegistryRecord{forwardTarget.address}},
        rpc::Observation{
            resolver::getAddress(forwardTarget, forward).value(),
            forward,
            block(),
            rpc::AddressRecord{account}}};
    const auto check = [&](const std::array<rpc::Observation, 4>& observations) {
        return confirm(
            registry,
            account,
            block(),
            observations[0],
            observations[1],
            observations[2],
            observations[3],
            provider);
    };
    const auto result = check(valid);
    if (!result || result->account != account || result->registry.address != registry.address ||
        result->registry.chainId != registry.chainId || result->block.hash != block().hash ||
        result->block.number != block().number || result->name != candidate) {
        return 31;
    }
    if (extended) {
        const auto strict = rpc::confirmPrimaryName(
            registry, account, block(), valid[0], valid[1], valid[2], valid[3], provider);
        if (strict ||
            strict.error() != rpc::ConfirmationFailure{onchain::crypto::Error::InvalidInput}) {
            return 40;
        }
        for (const auto invalid :
             {"xn--fixture.basetest.eth", "fixture_.basetest.eth", "_Fixture-name.basetest.eth"}) {
            auto rejected = valid;
            rejected[1].record = rpc::NameRecord{invalid};
            const auto failure = check(rejected);
            if (failure ||
                failure.error() != rpc::ConfirmationFailure{onchain::crypto::Error::InvalidInput}) {
                return 41;
            }
        }
        auto owned = valid;
        const auto observation = check(owned);
        owned[1].record = rpc::NameRecord{};
        if (!observation || observation->name != candidate) {
            return 42;
        }
    }
    if (utf8) {
        for (const auto ascii : {rpc::confirmPrimaryName, rpc::confirmPrimaryNameExtendedAscii}) {
            const auto rejected =
                ascii(registry, account, block(), valid[0], valid[1], valid[2], valid[3], provider);
            if (rejected || rejected.error() !=
                                rpc::ConfirmationFailure{onchain::crypto::Error::InvalidInput}) {
                return 43;
            }
        }
        auto changed = valid;
        changed[1].record = rpc::NameRecord{"e\xcc\x81.basetest.eth"};
        const auto noncanonical = check(changed);
        if (noncanonical || noncanonical.error() !=
                                rpc::ConfirmationFailure{onchain::crypto::Error::InvalidInput}) {
            return 44;
        }
        changed[1].record = rpc::NameRecord{"\xed\xa0\x80.basetest.eth"};
        const auto before = normalizer.calls;
        const auto malformed = check(changed);
        if (malformed ||
            malformed.error() != rpc::ConfirmationFailure{onchain::crypto::Error::InvalidInput} ||
            normalizer.calls != before) {
            return 45;
        }
        normalizer.fail = true;
        const auto failed = check(valid);
        normalizer.fail = false;
        if (failed || failed.error() !=
                          rpc::ConfirmationFailure{onchain::crypto::Error::ProviderUnavailable}) {
            return 46;
        }
        auto owned = valid;
        const auto observation = check(owned);
        owned[1].record = rpc::NameRecord{};
        if (!observation || observation->name != candidate) {
            return 47;
        }
    }
    for (std::size_t i{}; i < valid.size(); ++i) {
        for (int mode{}; mode < 6; ++mode) {
            auto wrong = valid;
            switch (mode) {
            case 0:
                wrong[i].node = hash(99);
                break;
            case 1:
                wrong[i].block.hash = hash(99);
                break;
            case 2:
                wrong[i].block.number = quantity("0xb");
                break;
            case 3:
                wrong[i].call.target.chainId = quantity("0x2105");
                break;
            case 4:
                wrong[i].call.target.address = account;
                break;
            case 5:
                wrong[i].call.calldata.back() ^= 1;
                break;
            }
            const auto rejected = check(wrong);
            if (rejected || rejected.error() != rpc::ConfirmationFailure{
                                                    rpc::ConfirmationError::ObservationMismatch}) {
                return 32;
            }
        }
    }
    for (std::size_t i{}; i < valid.size(); ++i) {
        auto absent = valid;
        if (i == 0 || i == 2) {
            absent[i].record = rpc::RegistryRecord{};
        } else if (i == 1) {
            absent[i].record = rpc::NameRecord{};
        } else {
            absent[i].record = rpc::AddressRecord{};
        }
        const auto missing = check(absent);
        const auto expected = i == 0 || i == 2 ? rpc::ConfirmationError::MissingRegistryRecord
                              : i == 1         ? rpc::ConfirmationError::MissingName
                                               : rpc::ConfirmationError::MissingAddress;
        if (missing || missing.error() != rpc::ConfirmationFailure{expected}) {
            return 33;
        }
        auto wrongKind = valid;
        wrongKind[i].record = i == 1 ? rpc::Record{rpc::AddressRecord{account}}
                                     : rpc::Record{rpc::NameRecord{"fixture.basetest.eth"}};
        const auto rejected = check(wrongKind);
        if (rejected || rejected.error() !=
                            rpc::ConfirmationFailure{rpc::ConfirmationError::ObservationMismatch}) {
            return 34;
        }
    }
    auto wrong = valid;
    wrong[3].record = rpc::AddressRecord{registry.address};
    const auto mismatch = check(wrong);
    if (mismatch ||
        mismatch.error() != rpc::ConfirmationFailure{rpc::ConfirmationError::AddressMismatch}) {
        return 35;
    }
    wrong = valid;
    wrong[1].record = rpc::NameRecord{"other.basetest.eth"};
    if (check(wrong)) {
        return 36;
    }
    wrong[1].record = rpc::NameRecord{"INVALID"};
    const auto badName = check(wrong);
    if (badName ||
        badName.error() != rpc::ConfirmationFailure{onchain::crypto::Error::InvalidInput}) {
        return 37;
    }
    const auto zeroAccount = confirm(
        registry,
        onchain::core::Address{onchain::core::Address::Bytes{}},
        block(),
        valid[0],
        valid[1],
        valid[2],
        valid[3],
        provider);
    const auto zeroBlock = confirm(
        registry,
        account,
        rpc::Block{block().number, Hash256{Hash256::Bytes{}}},
        valid[0],
        valid[1],
        valid[2],
        valid[3],
        provider);
    if (zeroAccount ||
        zeroAccount.error() != rpc::ConfirmationFailure{rpc::ConfirmationError::ZeroAccount} ||
        zeroBlock ||
        zeroBlock.error() != rpc::ConfirmationFailure{rpc::ConfirmationError::InvalidBlock}) {
        return 38;
    }
    provider.fail = true;
    const auto failed = check(valid);
    return !failed && failed.error() ==
                          rpc::ConfirmationFailure{onchain::crypto::Error::ProviderFailure}
               ? 0
               : 39;
}

int primarySession(bool native = false)
{
    namespace names = onchain::identity::basenames;
    using Error = rpc::PrimaryReadError;
    using Phase = rpc::PrimaryReadPhase;
    const auto isConfirmationFailure = [](const auto& result, rpc::ConfirmationFailure expected) {
        const auto* error =
            result ? nullptr : std::get_if<rpc::ConfirmationFailure>(&result.error());
        return error && *error == expected;
    };
    const auto isLocalFailure = [](const auto& result, Error expected) {
        const auto* error = result ? nullptr : std::get_if<Error>(&result.error());
        return error && *error == expected;
    };
    const auto account =
        onchain::core::Address::fromHex("0x0000000000000000000000000000000000000044").value();
    FixtureHash provider;
    FixtureNormalizer fixture;
    const names::ensip15::NativeEnsNormalizer nativeNormalizer;
    const names::NameNormalizer& normalizer =
        native ? static_cast<const names::NameNormalizer&>(nativeNormalizer)
               : static_cast<const names::NameNormalizer&>(fixture);
    const std::array<rpc::PrimaryNameProfile, 3> profiles{
        rpc::AsciiNameProfile::Alphanumeric,
        rpc::AsciiNameProfile::Extended,
        std::cref(normalizer)};
    const std::array<std::string_view, 3> candidates{
        "fixture.basetest.eth", "_fixture-name.basetest.eth", "\xc3\xa9.basetest.eth"};
    const auto word = [](std::size_t value) {
        constexpr std::string_view hex{"0123456789abcdef"};
        std::string result(64, '0');
        result[62] = hex[(value >> 4u) & 15u];
        result[63] = hex[value & 15u];
        return result;
    };
    const auto nameData = [&](std::string_view name) {
        constexpr std::string_view hex{"0123456789abcdef"};
        std::string result = "0x" + word(32) + word(name.size());
        for (const auto character : name) {
            const auto byte = static_cast<unsigned char>(character);
            result.push_back(hex[byte >> 4u]);
            result.push_back(hex[byte & 15u]);
        }
        result.append((32 - name.size() % 32) % 32 * 2, '0');
        return result;
    };
    for (std::size_t mode{}; mode < 8; ++mode) {
        ScriptedTransport io;
        client::Client endpoint{io};
        std::stop_source stop;
        const auto profileIndex = mode < 3 ? mode : (native && mode == 4 ? 2u : 0u);
        auto session = rpc::PrimaryNameSession::create(
            endpoint,
            target(),
            account,
            block(),
            controls(stop.get_token()),
            profiles[profileIndex],
            provider);
        if (!session || !io.requests.empty() || (*session)->phase() != Phase::ReverseRegistry) {
            return 50;
        }
        const auto pendingStep = [&] {
            const auto result = (*session)->advance();
            return result && !*result;
        };
        const auto candidate = mode == 4 ? (native ? std::string_view{"e\xcc\x81.basetest.eth"}
                                                   : std::string_view{"INVALID"})
                                         : candidates[profileIndex];
        const std::array<std::string, 4> records{
            "0x" + std::string(62, '0') + (mode == 3 ? "00" : "55"),
            nameData(candidate),
            "0x" + std::string(62, '0') + "66",
            "0x" + word(32) + word(20) + std::string(38, '0') + (mode == 6 ? "45" : "44") +
                std::string(24, '0')};
        const std::array phases{
            Phase::ReverseRegistry,
            Phase::ReverseName,
            Phase::ForwardRegistry,
            Phase::ForwardAddress};
        std::uint64_t id{1};
        for (std::size_t stage{}; stage < 4; ++stage) {
            if ((*session)->phase() != phases[stage] || !pendingStep() || !pendingStep() ||
                io.requests.size() != id || !io.finish(response(id++, R"("0x14a34")")) ||
                !pendingStep() || !io.finish(response(id++, "\"" + records[stage] + "\"")) ||
                !pendingStep() ||
                !io.finish(response(id++, header(mode == 5 && stage == 3 ? hash(9) : hash(2))))) {
                return 51;
            }
            if (mode == 7 && stage == 0) {
                stop.request_stop();
            }
            const auto result = (*session)->advance();
            if (mode == 3 && stage == 0) {
                if (!isConfirmationFailure(result, rpc::ConfirmationError::MissingRegistryRecord)) {
                    return 52;
                }
            } else if (mode == 4 && stage == 1) {
                if (!isConfirmationFailure(result, onchain::crypto::Error::InvalidInput)) {
                    return 53;
                }
            } else if ((mode == 5 && stage == 3) || (mode == 7 && stage == 0)) {
                if (result) {
                    return 54;
                }
                const auto* error = std::get_if<rpc::ReadFailure>(&result.error());
                if (!error) {
                    return 55;
                }
                const auto* local = std::get_if<rpc::Error>(error);
                const auto* cancelled = std::get_if<client::Failure>(error);
                const auto* cause =
                    cancelled ? std::get_if<transport::Error>(&cancelled->cause) : nullptr;
                if ((mode == 5 && (!local || *local != rpc::Error::NoncanonicalBlock)) ||
                    (mode == 7 && (!cause || *cause != transport::Error::Cancelled))) {
                    return 55;
                }
            } else if (mode == 6 && stage == 3) {
                if (!isConfirmationFailure(result, rpc::ConfirmationError::AddressMismatch)) {
                    return 56;
                }
            } else if (stage == 3) {
                if (!result || !*result || (**result).name != candidate ||
                    (**result).account != account || (**result).block.hash != block().hash ||
                    (*session)->phase() != Phase::Complete) {
                    return 57;
                }
            } else {
                if (!result || *result || (*session)->phase() != phases[stage + 1]) {
                    return 58;
                }
                continue;
            }
            const auto count = io.requests.size();
            const auto terminal = (*session)->advance();
            if (!isLocalFailure(terminal, Error::InvalidState) || io.requests.size() != count ||
                io.pending || (mode >= 3 && (*session)->phase() != Phase::Failed)) {
                return 59;
            }
            break;
        }
        if (mode < 3) {
            const auto reverse = names::reverseNode(account, target().chainId, provider).value();
            const auto forward =
                (mode == 0   ? names::nameHash(candidate, provider)
                 : mode == 1 ? names::nameHashExtendedAscii(candidate, provider)
                             : names::nameHashNormalizedUtf8(candidate, normalizer, provider))
                    .value();
            const std::array nodes{reverse, reverse, forward, forward};
            const std::array<std::string_view, 4> selectors{
                "0178b8bf", "691f3431", "0178b8bf", "f1cb7e06"};
            const std::array destinations{
                target().address.toHex(),
                std::string{"0x0000000000000000000000000000000000000055"},
                target().address.toHex(),
                std::string{"0x0000000000000000000000000000000000000066"}};
            if (io.requests.size() != 12) {
                return 60;
            }
            for (std::size_t i{}; i < 4; ++i) {
                auto data = "0x" + std::string{selectors[i]} + nodes[i].toHex().substr(2);
                if (i == 3) {
                    data += std::string(56, '0') + "80014a34";
                }
                const auto call = codec::encodeRequest(
                    {3 * i + 2},
                    "eth_call",
                    R"([{"to":")" + destinations[i] + R"(","data":")" + data +
                        R"("},{"blockHash":")" + block().hash.toHex() +
                        R"(","requireCanonical":true}])");
                const auto chain = codec::encodeRequest({3 * i + 1}, "eth_chainId", "[]");
                const auto recheck =
                    codec::encodeRequest({3 * i + 3}, "eth_getBlockByNumber", R"(["0xa",false])");
                if (!call || !chain || !recheck || io.requests[3 * i] != *chain ||
                    io.requests[3 * i + 1] != *call || io.requests[3 * i + 2] != *recheck) {
                    return 61;
                }
            }
        }
    }
    ScriptedTransport io;
    client::Client endpoint{io};
    const auto invalid = rpc::PrimaryNameSession::create(
        endpoint,
        target(),
        account,
        block(),
        controls(),
        static_cast<rpc::AsciiNameProfile>(99),
        provider);
    if (!isLocalFailure(invalid, Error::InvalidProfile)) {
        return 62;
    }
    auto abandoned = rpc::PrimaryNameSession::create(
        endpoint, target(), account, block(), controls(), profiles[0], provider);
    if (!abandoned || !(*abandoned)->advance() || io.requests.size() != 1) {
        return 63;
    }
    abandoned->reset();
    return io.finish(response(1, R"("0x14a34")")) && !io.pending && io.requests.size() == 1 ? 0
                                                                                            : 64;
}

int registrarRead()
{
    const auto account =
        onchain::core::Address::fromHex("0x0000000000000000000000000000000000000044").value();
    for (int mode{}; mode < 5; ++mode) {
        ScriptedTransport io;
        client::Client endpoint{io};
        auto made =
            rpc::RegistrarNameSession::create(endpoint, target(), account, block(), controls());
        if (!made || !io.requests.empty()) {
            return 70;
        }
        auto& session = **made;
        const auto pendingRead = [](const auto& step) {
            return step && !*step;
        };
        if (!pendingRead(session.advance()) || !pendingRead(session.advance()) ||
            !io.finish(response(1, R"("0x14a34")")) || !pendingRead(session.advance())) {
            return 71;
        }
        const auto calldata = "0x4ec3bd23" + std::string(24, '0') + account.toHex().substr(2);
        const auto expected = codec::encodeRequest(
            {2},
            "eth_call",
            R"([{"to":")" + target().address.toHex() + R"(","data":")" + calldata +
                R"("},{"blockHash":")" + hash(2).toHex() + R"(","requireCanonical":true}])");
        if (!expected || io.requests.size() != 2 || io.requests[1] != *expected) {
            return 72;
        }
        const auto data = "0x" + std::string(62, '0') + "20" + std::string(62, '0') +
                          (mode == 1 ? "00" : "01" + std::string{"61"} + std::string(62, '0'));
        if (mode == 4) {
            made->reset();
            if (!io.finish(response(2, "\"" + data + "\"")) || io.pending ||
                io.requests.size() != 2) {
                return 73;
            }
            continue;
        }
        if (!io.finish(response(2, mode == 2 ? R"("0x00")" : "\"" + data + "\""))) {
            return 74;
        }
        auto step = session.advance();
        if (mode == 2) {
            if (step || session.phase() != rpc::Phase::Failed || session.advance() ||
                io.requests.size() != 2) {
                return 75;
            }
            continue;
        }
        if (!pendingRead(step) || !io.finish(response(3, header(mode == 3 ? hash(9) : hash(2))))) {
            return 76;
        }
        step = session.advance();
        if (mode == 3) {
            if (step || std::get_if<rpc::Error>(&step.error()) == nullptr ||
                std::get<rpc::Error>(step.error()) != rpc::Error::NoncanonicalBlock ||
                session.phase() != rpc::Phase::Failed || session.advance()) {
                return 77;
            }
            continue;
        }
        if (!step || !*step || (**step).account != account || (**step).block.hash != block().hash ||
            (**step).block.number != block().number ||
            (**step).call.target.address != target().address ||
            (**step).call.target.chainId != target().chainId ||
            (**step).name != (mode == 1 ? std::nullopt : std::optional<std::string>{"a"}) ||
            session.phase() != rpc::Phase::Complete || session.advance() ||
            io.requests.size() != 3) {
            return 78;
        }
    }
    ScriptedTransport io;
    client::Client endpoint{io};
    const onchain::core::Address zero{onchain::core::Address::Bytes{}};
    const auto invalid =
        rpc::RegistrarNameSession::create(endpoint, target(), zero, block(), controls());
    const auto invalidBlock = rpc::RegistrarNameSession::create(
        endpoint, target(), account, {block().number, Hash256{Hash256::Bytes{}}}, controls());
    return !invalid && !invalidBlock && io.requests.empty() ? 0 : 79;
}

int registrarConfirmation()
{
    namespace names = onchain::identity::basenames;
    const auto registry = target();
    const auto account =
        onchain::core::Address::fromHex("0x0000000000000000000000000000000000000044").value();
    const auto registrar = onchain::evm::contract::Target{
        registry.chainId,
        onchain::core::Address::fromHex("0x0000000000000000000000000000000000000055").value()};
    const auto forwardTarget = onchain::evm::contract::Target{
        registry.chainId,
        onchain::core::Address::fromHex("0x0000000000000000000000000000000000000066").value()};
    FixtureHash provider;
    FixtureNormalizer normalizer;
    const std::array<rpc::PrimaryNameProfile, 3> profiles{
        rpc::AsciiNameProfile::Alphanumeric,
        rpc::AsciiNameProfile::Extended,
        std::cref(normalizer)};
    const std::array<std::string, 3> namesToCheck{
        "fixture.basetest.eth", "_fixture-name.basetest.eth", "\xc3\xa9.basetest.eth"};
    for (std::size_t i{}; i < profiles.size(); ++i) {
        const auto& candidate = namesToCheck[i];
        const auto node =
            (i == 0   ? names::nameHash(candidate, provider)
             : i == 1 ? names::nameHashExtendedAscii(candidate, provider)
                      : names::nameHashNormalizedUtf8(candidate, normalizer, provider))
                .value();
        const rpc::RegistrarNameObservation reverse{
            resolver::getRegistrarName(registrar, account).value(), account, block(), candidate};
        const rpc::Observation forwardRegistry{
            resolver::getResolver(registry, node).value(),
            node,
            block(),
            rpc::RegistryRecord{forwardTarget.address}};
        const rpc::Observation forwardAddress{
            resolver::getAddress(forwardTarget, node).value(),
            node,
            block(),
            rpc::AddressRecord{account}};
        const auto confirm = [&](const auto& r, const auto& f, const auto& a) {
            return rpc::confirmRegistrarPrimaryName(
                registrar, registry, account, block(), r, f, a, profiles[i], provider);
        };
        const auto valid = confirm(reverse, forwardRegistry, forwardAddress);
        if (!valid || valid->registrar.address != registrar.address ||
            valid->registrar.chainId != registrar.chainId || valid->primary.account != account ||
            valid->primary.name != candidate ||
            valid->primary.registry.address != registry.address) {
            return 80;
        }
        const auto rejects =
            [&](const auto& r, const auto& f, const auto& a, rpc::ConfirmationError error) {
                const auto result = confirm(r, f, a);
                return !result && result.error() == rpc::ConfirmationFailure{error};
            };
        auto changed = reverse;
        changed.account = registrar.address;
        if (!rejects(
                changed,
                forwardRegistry,
                forwardAddress,
                rpc::ConfirmationError::ObservationMismatch)) {
            return 81;
        }
        changed = reverse;
        changed.call.calldata.back() ^= 1;
        if (!rejects(
                changed,
                forwardRegistry,
                forwardAddress,
                rpc::ConfirmationError::ObservationMismatch)) {
            return 82;
        }
        changed = reverse;
        changed.block.hash = hash(9);
        if (!rejects(
                changed,
                forwardRegistry,
                forwardAddress,
                rpc::ConfirmationError::ObservationMismatch)) {
            return 83;
        }
        changed = reverse;
        changed.name.reset();
        if (!rejects(
                changed, forwardRegistry, forwardAddress, rpc::ConfirmationError::MissingName)) {
            return 84;
        }
        auto wrong = forwardAddress;
        wrong.record = rpc::AddressRecord{registrar.address};
        if (!rejects(reverse, forwardRegistry, wrong, rpc::ConfirmationError::AddressMismatch)) {
            return 85;
        }
        wrong = forwardAddress;
        wrong.block.hash = hash(9);
        if (!rejects(
                reverse, forwardRegistry, wrong, rpc::ConfirmationError::ObservationMismatch)) {
            return 86;
        }
        const auto wrongChain = rpc::confirmRegistrarPrimaryName(
            registrar,
            {quantity("0x2105"), registry.address},
            account,
            block(),
            reverse,
            forwardRegistry,
            forwardAddress,
            profiles[i],
            provider);
        if (wrongChain || wrongChain.error() != rpc::ConfirmationFailure{
                                                    rpc::ConfirmationError::ObservationMismatch}) {
            return 87;
        }
    }
    return 0;
}

int registrarPrimarySession(bool native = false)
{
    namespace names = onchain::identity::basenames;
    using Phase = rpc::PrimaryReadPhase;
    const auto account =
        onchain::core::Address::fromHex("0x0000000000000000000000000000000000000044").value();
    const auto registrar = onchain::evm::contract::Target{
        target().chainId,
        onchain::core::Address::fromHex("0x0000000000000000000000000000000000000055").value()};
    const auto resolverAddress =
        onchain::core::Address::fromHex("0x0000000000000000000000000000000000000066").value();
    FixtureHash provider;
    FixtureNormalizer fixture;
    const names::ensip15::NativeEnsNormalizer nativeNormalizer;
    const names::NameNormalizer& normalizer =
        native ? static_cast<const names::NameNormalizer&>(nativeNormalizer)
               : static_cast<const names::NameNormalizer&>(fixture);
    const std::array<rpc::PrimaryNameProfile, 3> profiles{
        rpc::AsciiNameProfile::Alphanumeric,
        rpc::AsciiNameProfile::Extended,
        std::cref(normalizer)};
    const std::array<std::string_view, 3> candidates{
        "fixture.basetest.eth", "_fixture-name.basetest.eth", "\xc3\xa9.basetest.eth"};
    const auto word = [](std::size_t value) {
        constexpr std::string_view digits{"0123456789abcdef"};
        std::string result(64, '0');
        result[62] = digits[(value >> 4u) & 15u];
        result[63] = digits[value & 15u];
        return result;
    };
    const auto nameData = [&](std::string_view name) {
        constexpr std::string_view digits{"0123456789abcdef"};
        auto result = "0x" + word(32) + word(name.size());
        for (const auto character : name) {
            const auto byte = static_cast<unsigned char>(character);
            result.push_back(digits[byte >> 4u]);
            result.push_back(digits[byte & 15u]);
        }
        result.append((32 - name.size() % 32) % 32 * 2, '0');
        return result;
    };
    const auto confirmationFailure = [](const auto& result, rpc::ConfirmationFailure expected) {
        const auto* error =
            result ? nullptr : std::get_if<rpc::ConfirmationFailure>(&result.error());
        return error && *error == expected;
    };
    const auto localFailure = [](const auto& result, rpc::PrimaryReadError expected) {
        const auto* error = result ? nullptr : std::get_if<rpc::PrimaryReadError>(&result.error());
        return error && *error == expected;
    };
    for (std::size_t mode{}; mode < 10; ++mode) {
        ScriptedTransport io;
        client::Client endpoint{io};
        std::stop_source stop;
        const auto profileIndex = mode < 3 ? mode : (native && mode == 4 ? 2u : 0u);
        auto made = rpc::RegistrarPrimaryNameSession::create(
            endpoint,
            registrar,
            target(),
            account,
            block(),
            controls(stop.get_token()),
            profiles[profileIndex],
            provider);
        if (!made || !io.requests.empty() || (*made)->phase() != Phase::ReverseName) {
            return 110;
        }
        auto& session = **made;
        const auto pendingStep = [&] {
            const auto step = session.advance();
            return step && !*step;
        };
        const auto candidate = mode == 3   ? std::string_view{}
                               : mode == 4 ? (native ? std::string_view{"e\xcc\x81.basetest.eth"}
                                                     : std::string_view{"INVALID"})
                                           : candidates[profileIndex];
        const std::array records{
            nameData(candidate),
            "0x" + std::string(62, '0') + (mode == 5 ? "00" : "66"),
            "0x" + word(32) + word(20) + std::string(38, '0') + (mode == 6 ? "45" : "44") +
                std::string(24, '0')};
        const std::array phases{Phase::ReverseName, Phase::ForwardRegistry, Phase::ForwardAddress};
        std::uint64_t id{1};
        for (std::size_t stage{}; stage < phases.size(); ++stage) {
            if (session.phase() != phases[stage] || !pendingStep() || !pendingStep() ||
                io.requests.size() != id || !io.finish(response(id++, R"("0x14a34")")) ||
                !pendingStep() || !io.finish(response(id++, "\"" + records[stage] + "\"")) ||
                !pendingStep() ||
                !io.finish(response(id++, header(mode == 7 && stage == 2 ? hash(9) : hash(2))))) {
                return 111;
            }
            if (mode == 8 && stage == 1) {
                stop.request_stop();
            }
            provider.fail = mode == 9 && stage == 0;
            const auto step = session.advance();
            provider.fail = false;
            if (mode == 3 && stage == 0) {
                if (!confirmationFailure(step, rpc::ConfirmationError::MissingName)) {
                    return 112;
                }
            } else if (mode == 4 && stage == 0) {
                if (!confirmationFailure(step, onchain::crypto::Error::InvalidInput)) {
                    return 113;
                }
            } else if (mode == 5 && stage == 1) {
                if (!confirmationFailure(step, rpc::ConfirmationError::MissingRegistryRecord)) {
                    return 114;
                }
            } else if (mode == 6 && stage == 2) {
                if (!confirmationFailure(step, rpc::ConfirmationError::AddressMismatch)) {
                    return 115;
                }
            } else if ((mode == 7 && stage == 2) || (mode == 8 && stage == 1)) {
                const auto* failure = step ? nullptr : std::get_if<rpc::ReadFailure>(&step.error());
                const auto* local = failure ? std::get_if<rpc::Error>(failure) : nullptr;
                const auto* cancelled = failure ? std::get_if<client::Failure>(failure) : nullptr;
                const auto* cause =
                    cancelled ? std::get_if<transport::Error>(&cancelled->cause) : nullptr;
                if ((mode == 7 && (!local || *local != rpc::Error::NoncanonicalBlock)) ||
                    (mode == 8 && (!cause || *cause != transport::Error::Cancelled))) {
                    return 116;
                }
            } else if (mode == 9 && stage == 0) {
                if (!confirmationFailure(step, onchain::crypto::Error::ProviderFailure)) {
                    return 117;
                }
            } else if (stage == 2) {
                if (!step || !*step || (**step).primary.name != candidate ||
                    (**step).primary.account != account ||
                    (**step).primary.block.hash != block().hash ||
                    (**step).primary.block.number != block().number ||
                    (**step).registrar.address != registrar.address ||
                    (**step).primary.registry.address != target().address ||
                    session.phase() != Phase::Complete) {
                    return 118;
                }
            } else {
                if (!step || *step || session.phase() != phases[stage + 1]) {
                    return 119;
                }
                continue;
            }
            const auto count = io.requests.size();
            if (!localFailure(session.advance(), rpc::PrimaryReadError::InvalidState) ||
                io.requests.size() != count || io.pending ||
                (mode >= 3 && session.phase() != Phase::Failed)) {
                return 120;
            }
            break;
        }
        if (mode < 3) {
            const auto node =
                (mode == 0   ? names::nameHash(candidate, provider)
                 : mode == 1 ? names::nameHashExtendedAscii(candidate, provider)
                             : names::nameHashNormalizedUtf8(candidate, normalizer, provider))
                    .value();
            const std::array data{
                "0x4ec3bd23" + std::string(24, '0') + account.toHex().substr(2),
                "0x0178b8bf" + node.toHex().substr(2),
                "0xf1cb7e06" + node.toHex().substr(2) + std::string(56, '0') + "80014a34"};
            const std::array destinations{
                registrar.address.toHex(), target().address.toHex(), resolverAddress.toHex()};
            if (io.requests.size() != 9) {
                return 121;
            }
            for (std::size_t i{}; i < data.size(); ++i) {
                const auto call = codec::encodeRequest(
                    {3 * i + 2},
                    "eth_call",
                    R"([{"to":")" + destinations[i] + R"(","data":")" + data[i] +
                        R"("},{"blockHash":")" + block().hash.toHex() +
                        R"(","requireCanonical":true}])");
                const auto chain = codec::encodeRequest({3 * i + 1}, "eth_chainId", "[]");
                const auto recheck =
                    codec::encodeRequest({3 * i + 3}, "eth_getBlockByNumber", R"(["0xa",false])");
                if (!call || !chain || !recheck || io.requests[3 * i] != *chain ||
                    io.requests[3 * i + 1] != *call || io.requests[3 * i + 2] != *recheck) {
                    return 122;
                }
            }
        }
    }
    ScriptedTransport io;
    client::Client endpoint{io};
    const auto invalid = rpc::RegistrarPrimaryNameSession::create(
        endpoint,
        registrar,
        target(),
        account,
        block(),
        controls(),
        static_cast<rpc::AsciiNameProfile>(99),
        provider);
    const auto wrongChain = rpc::RegistrarPrimaryNameSession::create(
        endpoint,
        registrar,
        {quantity("0x2105"), target().address},
        account,
        block(),
        controls(),
        profiles[0],
        provider);
    const auto zeroRegistry = rpc::RegistrarPrimaryNameSession::create(
        endpoint,
        registrar,
        {target().chainId, onchain::core::Address{onchain::core::Address::Bytes{}}},
        account,
        block(),
        controls(),
        profiles[0],
        provider);
    if (!localFailure(invalid, rpc::PrimaryReadError::InvalidProfile) ||
        !confirmationFailure(wrongChain, rpc::ConfirmationError::ObservationMismatch) ||
        !confirmationFailure(zeroRegistry, resolver::Failure{resolver::Error::ZeroDestination}) ||
        !io.requests.empty()) {
        return 123;
    }
    auto abandoned = rpc::RegistrarPrimaryNameSession::create(
        endpoint, registrar, target(), account, block(), controls(), profiles[0], provider);
    if (!abandoned || !(*abandoned)->advance() || io.requests.size() != 1) {
        return 124;
    }
    abandoned->reset();
    return io.finish(response(1, R"("0x14a34")")) && !io.pending && io.requests.size() == 1 ? 0
                                                                                            : 125;
}

int cancellation()
{
    ScriptedTransport io;
    client::Client endpoint{io};
    std::stop_source stop;
    auto made = rpc::ReadSession::create(
        endpoint,
        target(),
        hash(5),
        rpc::Method::RegistryResolver,
        block(),
        controls(stop.get_token()));
    if (!made || !pending((*made)->advance()) || !io.finish(response(1, R"("0x14a34")"))) {
        return 20;
    }
    stop.request_stop();
    const auto result = (*made)->advance();
    if (result || !std::get_if<client::Failure>(&result.error()) || io.requests.size() != 1 ||
        (*made)->phase() != rpc::Phase::Failed) {
        return 21;
    }
    auto abandoned = rpc::ReadSession::create(
        endpoint, target(), hash(5), rpc::Method::RegistryResolver, block(), controls());
    if (!abandoned || !pending((*abandoned)->advance())) {
        return 22;
    }
    abandoned->reset();
    return io.finish(response(2, R"("0x14a34")")) && io.requests.size() == 2 ? 0 : 23;
}

}

int main(int argc, char** argv)
{
    if (argc != 2) {
        return 100;
    }
    const std::string_view test{argv[1]};
    if (test == "reads") {
        return reads();
    }
    if (test == "failures") {
        return failures();
    }
    if (test == "confirmation") {
        return confirmation();
    }
    if (test == "extended-confirmation") {
        return confirmation(true);
    }
    if (test == "utf8-confirmation") {
        return confirmation(false, true);
    }
    if (test == "primary-session") {
        return primarySession();
    }
    if (test == "native-primary-session") {
        return primarySession(true);
    }
    if (test == "native-registrar-primary-session") {
        return registrarPrimarySession(true);
    }
    if (test == "registrar-read") {
        return registrarRead();
    }
    if (test == "registrar-primary-session") {
        return registrarPrimarySession();
    }
    if (test == "registrar-confirmation") {
        return registrarConfirmation();
    }
    if (test == "cancellation") {
        return cancellation();
    }
    return 101;
}
