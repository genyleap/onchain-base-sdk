#include <array>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <filesystem>
#include <iostream>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <thread>
#include <utility>
#include <variant>
#include <vector>

#include "../../support/wss_fixture.hpp"

import onchain.core;
import onchain.base.denim;
import onchain.evm.events;
import onchain.evm.events.rpc;
import onchain.rpc.client;
import onchain.rpc.codec;
import onchain.transport;
import onchain.transport.websocket;

namespace {

namespace core = onchain::core;
namespace denim = onchain::base::denim;
namespace events = onchain::evm::events;
namespace read = onchain::evm::events::rpc;
namespace rpc = onchain::rpc::client;
namespace codec = onchain::rpc::codec;
namespace transport = onchain::transport;

using onchain::test::wss::Fixture;
using transport::Clock;

auto hash(std::uint8_t value) noexcept -> core::Hash256
{
    core::Hash256::Bytes bytes{};
    bytes.back() = value;
    return core::Hash256{bytes};
}

auto chain() noexcept -> core::UInt256
{
    core::UInt256::Bytes bytes{};
    bytes.back() = 1;
    return core::UInt256{bytes};
}

auto header(std::uint64_t height, std::uint8_t value, std::uint8_t parent) -> events::BlockHeader
{
    return {{chain(), height, hash(value)}, hash(parent)};
}

auto quantity(std::uint64_t value) -> std::string
{
    core::UInt256::Bytes bytes{};
    for (std::size_t index = bytes.size(); index > bytes.size() - 8;) {
        --index;
        bytes[index] = static_cast<std::uint8_t>(value & 0xffU);
        value >>= 8U;
    }
    return core::UInt256{bytes}.toQuantity();
}

auto headerJson(const events::BlockHeader& block) -> std::string
{
    return "{\"number\":\"" + quantity(block.position.number) + "\",\"hash\":\"" +
           block.position.hash.toHex() + "\",\"parentHash\":\"" + block.parentHash.toHex() + "\"}";
}

auto logJson(const events::BlockHeader& block, std::uint8_t transaction) -> std::string
{
    return "[{\"blockNumber\":\"" + quantity(block.position.number) + "\",\"blockHash\":\"" +
           block.position.hash.toHex() + "\",\"transactionHash\":\"" + hash(transaction).toHex() +
           "\",\"logIndex\":\"0x0\",\"removed\":false}]";
}

auto response(unsigned id, std::string_view value) -> std::string
{
    return "{\"jsonrpc\":\"2.0\",\"id\":\"" + std::to_string(id) +
           "\",\"result\":" + std::string{value} + "}";
}

auto notification(std::string_view id, const events::BlockHeader& block) -> std::string
{
    return "{\"jsonrpc\":\"2.0\",\"method\":\"eth_subscription\",\"params\":{\"subscription\":\"" +
           std::string{id} + "\",\"result\":" + headerJson(block) + "}}";
}

auto endpoint(const Fixture& server) -> transport::WssEndpoint
{
    return {
        .address = "127.0.0.1",
        .hostname = "localhost",
        .target = "/rpc",
        .port = server.port(),
        .caFile = server.certificate.string()};
}

auto options() -> transport::Options
{
    return {.deadline = Clock::now() + std::chrono::seconds{5}};
}

bool pump(Fixture& server, transport::WssSession& session)
{
    const auto end = Clock::now() + std::chrono::seconds{6};
    while (Clock::now() < end) {
        session.poll();
        server.poll();
        if (!session.busy()) {
            return true;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds{1});
    }
    session.abort();
    return false;
}

// Callback storage outlives the session; every operation is drained before reuse.
class Subscription final {
public:
    explicit Subscription(Fixture& server) : m_server{server}
    {
        if (auto session = transport::WssSession::create(endpoint(server));
            session && server.good) {
            m_session = std::move(*session);
        }
    }

    bool start()
    {
        if (!m_session ||
            !m_session->connect(
                options(),
                [this](transport::SessionStatus status) noexcept {
                    m_status.emplace(std::move(status));
                }) ||
            !pump(m_server, *m_session) || !m_status || !*m_status) {
            return false;
        }
        const auto request = m_codec.subscribe(R"(["newHeads"])");
        m_status.reset();
        return request &&
               m_session->send(
                   request->wire,
                   options(),
                   [this](transport::SessionStatus status) noexcept {
                       m_status.emplace(std::move(status));
                   }) &&
               pump(m_server, *m_session) && m_status && *m_status && receive() &&
               m_codec.phase() == codec::SubscriptionPhase::Active &&
               m_server.received ==
                   R"({"jsonrpc":"2.0","id":"1","method":"eth_subscribe","params":["newHeads"]})";
    }

    bool receive()
    {
        m_received.reset();
        if (!m_session ||
            !m_session->receive(
                options(),
                [this](transport::Result result) noexcept {
                    m_received.emplace(std::move(result));
                }) ||
            !pump(m_server, *m_session) || !m_received || !*m_received ||
            !m_codec.receive(**m_received)) {
            m_codec.abandon();
            if (m_session) {
                m_session->abort();
            }
            return false;
        }
        return true;
    }

    auto pop() -> std::optional<codec::SubscriptionNotification>
    {
        return m_codec.pop();
    }

    bool failed() const
    {
        return m_session && m_session->state() == transport::SessionState::Failed &&
               m_codec.phase() == codec::SubscriptionPhase::Failed;
    }

    bool transportFailed() const
    {
        return m_received && !*m_received;
    }

private:
    Fixture& m_server;
    std::optional<transport::SessionStatus> m_status{};
    std::optional<transport::Result> m_received{};
    codec::SubscriptionSession m_codec;
    std::unique_ptr<transport::WssSession> m_session;
};

// Each read-only RPC uses the actual one-shot WssTransport. The test-only
// multiplexer selects a fresh scripted peer for each of the four requests.
class ReadPeers final : public transport::Transport {
public:
    ReadPeers(
        const std::filesystem::path& path,
        const events::BlockHeader& block,
        std::string logs,
        const events::BlockHeader& rechecked)
    {
        const auto blockHash = block.position.hash.toHex();
        const std::array methods{
            std::string{"eth_chainId"},
            std::string{"eth_getBlockByHash"},
            std::string{"eth_getLogs"},
            std::string{"eth_getBlockByNumber"}};
        const std::array params{
            std::string{"[]"},
            "[\"" + blockHash + "\",false]",
            "[{\"blockHash\":\"" + blockHash + "\"}]",
            "[\"" + quantity(block.position.number) + "\",false]"};
        const std::array replies{
            std::string{R"("0x1")"}, headerJson(block), std::move(logs), headerJson(rechecked)};
        for (std::size_t index{}; index < m_peers.size(); ++index) {
            auto certificate = path;
            certificate += "-" + std::to_string(index) + ".pem";
            const auto id = static_cast<unsigned>(index + 1);
            m_peers[index] = std::make_unique<Peer>(
                response(id, replies[index]),
                certificate,
                "{\"jsonrpc\":\"2.0\",\"id\":\"" + std::to_string(id) + "\",\"method\":\"" +
                    methods[index] + "\",\"params\":" + params[index] + "}");
        }
    }

    auto submit(transport::Request request, transport::Completion completion)
        -> std::expected<void, transport::Error> override
    {
        if (m_next >= m_peers.size() || !idle() || request.payload() != m_peers[m_next]->wire) {
            return std::unexpected{transport::Error::Unavailable};
        }
        auto result = m_peers[m_next]->backend->submit(std::move(request), std::move(completion));
        if (result) {
            ++m_next;
        }
        return result;
    }

    void poll()
    {
        if (m_next != 0) {
            auto& peer = *m_peers[m_next - 1];
            peer.backend->poll();
            peer.server.poll();
        }
    }

    bool idle() const
    {
        return m_next == 0 || m_peers[m_next - 1]->backend->idle();
    }

    void cancel()
    {
        if (!idle()) {
            m_peers[m_next - 1]->backend->cancel();
        }
    }

    bool verified() const
    {
        if (m_next != m_peers.size() || !idle()) {
            return false;
        }
        for (const auto& peer : m_peers) {
            if (!peer->server.read || !peer->server.receivedText || peer->server.messages != 1 ||
                peer->server.received != peer->wire) {
                return false;
            }
        }
        return true;
    }

private:
    struct Peer final {
        Fixture server;
        std::string wire;
        std::unique_ptr<transport::WssTransport> backend;

        Peer(std::string reply, const std::filesystem::path& path, std::string request)
            : server{std::move(reply), path}, wire{std::move(request)}
        {
            auto created = transport::WssTransport::create(endpoint(server));
            if (!server.good || !created) {
                throw std::runtime_error{"Read peer setup failed"};
            }
            backend = std::move(*created);
        }
    };

    std::array<std::unique_ptr<Peer>, 4> m_peers{};
    std::size_t m_next{};
};

auto readBlock(
    const std::filesystem::path& path,
    const events::BlockHeader& block,
    std::string logs,
    const events::BlockHeader& rechecked) -> std::expected<read::BlockBatch, read::ReadFailure>
{
    ReadPeers peers{path, block, std::move(logs), rechecked};
    rpc::Client client{peers};
    read::BlockReadSession session{
        client,
        chain(),
        block.position.hash,
        {.deadline = Clock::now() + std::chrono::seconds{15}}};
    const auto end = Clock::now() + std::chrono::seconds{16};
    while (Clock::now() < end) {
        peers.poll();
        if (peers.idle()) {
            auto result = session.advance();
            if (!result) {
                if (!peers.verified()) {
                    return std::unexpected{read::ReadFailure{read::ReadError::InvalidState}};
                }
                return std::unexpected{std::move(result.error())};
            }
            if (*result) {
                if (!peers.verified() || session.phase() != read::ReadPhase::Complete) {
                    return std::unexpected{read::ReadFailure{read::ReadError::InvalidState}};
                }
                return std::move(**result);
            }
        }
        std::this_thread::sleep_for(std::chrono::milliseconds{1});
    }
    peers.cancel();
    return std::unexpected{read::ReadFailure{read::ReadError::InvalidState}};
}

auto suffix(const std::filesystem::path& base, std::string_view tail) -> std::filesystem::path
{
    auto path = base;
    path += std::string{tail};
    return path;
}

int timedReconnect(const std::filesystem::path& base)
{
    const auto baseChain = core::UInt256::fromQuantity("0x14a34").value();
    const denim::TimedHeader anchor{{{baseChain, 32, hash(1)}, hash(9)}, 42, 42800};
    const denim::TimedHeader old{{{baseChain, 33, hash(2)}, hash(1)}, 43, 43000};
    const denim::TimedHeader middle{{{baseChain, 34, hash(3)}, hash(2)}, 43, 43200};
    const denim::TimedHeader latest{{{baseChain, 35, hash(4)}, hash(3)}, 43, 43400};
    const auto notice = [](std::string_view id, const denim::TimedHeader& timed) {
        auto payload = headerJson(timed.header);
        payload.pop_back();
        payload += ",\"timestamp\":\"" + quantity(timed.timestampSeconds) +
            "\",\"timestampMs\":\"" + quantity(*timed.timestampMilliseconds) + "\"}";
        return "{\"jsonrpc\":\"2.0\",\"method\":\"eth_subscription\",\"params\":{\"subscription\":\"" +
            std::string{id} + "\",\"result\":" + payload + "}}";
    };
    auto cursor = denim::TimedCursor::start(anchor);
    if (!cursor) {
        return 30;
    }
    {
        Fixture server{"", suffix(base, "-denim-old.pem"), false, true, false,
            {{response(1, R"("old")"), notice("old", old)}}};
        Subscription lost{server};
        if (!lost.start() || !lost.receive()) {
            return 31;
        }
        const auto observed = lost.pop();
        if (!observed || cursor->observe(observed->result) != events::Observation::Advanced ||
            cursor->tip().timestampMilliseconds != old.timestampMilliseconds) {
            return 32;
        }
        boost::system::error_code error{};
        server.stream.next_layer().next_layer().close(error);
        if (error || lost.receive() || !lost.transportFailed() || !lost.failed()) {
            return 33;
        }
        cursor->interrupt();
    }
    Fixture server{"", suffix(base, "-denim-fresh.pem"), false, true, false,
        {{response(1, R"("new")"), notice("new", latest), notice("old", old)}}};
    Subscription fresh{server};
    if (!fresh.start() || !fresh.receive()) {
        return 34;
    }
    const auto observed = fresh.pop();
    if (!observed || cursor->observe(observed->result) ||
        cursor->tip().header != old.header) {
        return 35;
    }
    // These are independently supplied fixture observations, not a second
    // network read. The live HTTPS fixture separately exercises hash backfill.
    if (cursor->rewind(anchor.header.position) != std::size_t{1} ||
        cursor->observe(old) != events::Observation::Advanced ||
        cursor->observe(middle) != events::Observation::Advanced ||
        cursor->observe(observed->result) != events::Observation::Advanced ||
        cursor->tip().timestampMilliseconds != latest.timestampMilliseconds ||
        cursor->observe(latest) != events::Observation::Duplicate) {
        return 36;
    }
    if (fresh.receive() || !fresh.failed() || fresh.transportFailed()) {
        return 37;
    }
    cursor->interrupt();
    return cursor->failure() && cursor->tip().header == latest.header ? 0 : 38;
}

int reconnect(std::string_view test, const std::filesystem::path& base)
{
    const auto anchor = header(1, 1, 0);
    const auto old = header(2, 2, 1);
    const auto replacement = test == "gap" ? old : header(2, 3, 1);
    const auto latest = header(3, 4, test == "gap" ? 2 : 3);
    auto cursor = events::BlockLogCursor::start(anchor, {});
    if (!cursor) {
        return 10;
    }
    const auto oldBatch = readBlock(suffix(base, "-old-read"), old, logJson(old, 11), old);
    if (!oldBatch ||
        cursor->observe(oldBatch->header, oldBatch->logs) != events::Observation::Advanced) {
        return 11;
    }
    {
        Fixture server{
            "",
            suffix(base, "-old.pem"),
            false,
            true,
            false,
            {{response(1, R"("old")"), notification("old", old)}}};
        Subscription lost{server};
        if (!lost.start() || !lost.receive()) {
            return 12;
        }
        const auto hint = lost.pop();
        if (!hint || read::decodeHeader(chain(), hint->result) != old) {
            return 13;
        }
        // Abrupt peer TCP disconnect, not merely a codec invalidation.
        boost::system::error_code error{};
        server.stream.next_layer().next_layer().close(error);
        if (error || lost.receive() || !lost.transportFailed() || !lost.failed()) {
            return 14;
        }
        cursor->interrupt();
        if (lost.pop() || lost.start() || cursor->tip() != old) {
            return 15;
        }
    }

    Fixture server{
        "",
        suffix(base, "-fresh.pem"),
        false,
        true,
        false,
        {{response(1, R"("new")"), notification("new", latest), notification("old", old)}}};
    Subscription fresh{server};
    if (!fresh.start() || !fresh.receive()) {
        return 16;
    }
    const auto hint = fresh.pop();
    if (!hint || read::decodeHeader(chain(), hint->result) != latest ||
        cursor->observe(latest, {}) || cursor->tip() != old) {
        return 17;
    }

    // Resolve the replacement block and latest batch through independent read-only
    // TLS RPC connections. The subscription hint never authorizes advancement.
    const auto candidate = readBlock(
        suffix(base, "-replacement-read"),
        replacement,
        logJson(replacement, test == "gap" ? 11 : 12),
        test == "changed-header" ? old : replacement);
    if (test == "changed-header") {
        const auto* cause = candidate ? nullptr : std::get_if<read::ReadError>(&candidate.error());
        return cause && *cause == read::ReadError::NoncanonicalBlock && cursor->tip() == old &&
                       cursor->failure() == events::CursorError::RecoveryRequired
                   ? 0
                   : 18;
    }
    const auto anchorBatch = readBlock(suffix(base, "-anchor-read"), anchor, "[]", anchor);
    const auto latestBatch = readBlock(suffix(base, "-latest-read"), latest, "[]", latest);
    if (!candidate || !anchorBatch || !latestBatch) {
        return 19;
    }
    const std::array path{candidate->header, anchorBatch->header};
    const auto plan = cursor->planRecovery(latestBatch->header.position.number, path);
    const auto discarded = test == "gap" ? std::size_t{0} : std::size_t{1};
    if (!plan || plan->discardedBlocks != discarded ||
        cursor->rewind(plan->ancestor) != discarded ||
        cursor->observe(candidate->header, candidate->logs) !=
            (test == "gap" ? events::Observation::Duplicate : events::Observation::Advanced) ||
        cursor->observe(latestBatch->header, latestBatch->logs) != events::Observation::Advanced ||
        cursor->observe(candidate->header, candidate->logs) != events::Observation::Duplicate ||
        cursor->tip() != latestBatch->header || cursor->failure()) {
        return 20;
    }
    // A stale old-connection notification must invalidate the fresh connection.
    if (fresh.receive() || !fresh.failed() || fresh.transportFailed()) {
        return 21;
    }
    cursor->interrupt();
    return cursor->tip() == latest && cursor->failure() == events::CursorError::RecoveryRequired
               ? 0
               : 22;
}

// Explicitly opted-in, read-only public Sepolia interoperability check.
int liveDenim(transport::WssEndpoint endpoint)
{
    std::optional<transport::SessionStatus> status;
    std::optional<transport::Result> received;
    auto created = transport::WssSession::create(std::move(endpoint));
    if (!created) {
        return 40;
    }
    auto& session = **created;
    const auto limit = Clock::now() + std::chrono::seconds{45};
    const auto controls = [&] {
        const auto step = Clock::now() + std::chrono::seconds{5};
        return transport::Options{.deadline = step < limit ? step : limit};
    };
    const auto drain = [&] {
        while (session.busy() && Clock::now() < limit) {
            session.poll();
            std::this_thread::sleep_for(std::chrono::milliseconds{1});
        }
        if (session.busy()) {
            session.abort();
            return false;
        }
        return true;
    };
    const auto completed = [&status](transport::SessionStatus result) noexcept {
        status.emplace(std::move(result));
    };
    const auto send = [&](std::string_view wire) {
        status.reset();
        return session.send(wire, controls(), completed) && drain() && status && *status;
    };
    const auto receive = [&] {
        received.reset();
        return session.receive(controls(), [&received](transport::Result result) noexcept {
            received.emplace(std::move(result));
        }) && drain() && received && *received;
    };
    if (!session.connect(controls(), completed) || !drain() || !status || !*status) {
        return 41;
    }
    const auto chainRequest = codec::encodeRequest({10000}, "eth_chainId");
    if (!chainRequest || !send(*chainRequest) || !receive()) {
        return 42;
    }
    const auto chainReply = codec::decodeResponse({10000}, **received);
    const auto* chainResult = chainReply ? std::get_if<codec::Success>(&*chainReply) : nullptr;
    const auto sepolia = core::UInt256::fromQuantity("0x14a34").value();
    if (!chainResult || chainResult->json != "\"0x14a34\"") {
        return 43;
    }
    codec::SubscriptionSession subscription;
    const auto heads = denim::subscribeHeads();
    const auto request = subscription.subscribe(heads.params);
    if (!request || !send(request->wire) || !receive() ||
        !subscription.receive(**received) ||
        subscription.phase() != codec::SubscriptionPhase::Active) {
        return 44;
    }
    const auto nextHeader = [&]() -> std::optional<denim::TimedHeader> {
        if (!receive() || !subscription.receive(**received)) {
            return std::nullopt;
        }
        const auto notice = subscription.pop();
        if (!notice) {
            return std::nullopt;
        }
        const auto header = denim::decodeHeader(sepolia, notice->result);
        return header ? std::optional{*header} : std::nullopt;
    };
    const auto first = nextHeader();
    if (!first) {
        return 45;
    }
    auto cursor = denim::TimedCursor::start(*first);
    if (!cursor) {
        return 46;
    }
    constexpr std::size_t count{100};
    for (std::size_t index{1}; index < count; ++index) {
        const auto observed = nextHeader();
        if (!observed || cursor->observe(*observed) != events::Observation::Advanced) {
            std::cerr << "Denim stream stopped at " << index << " accepted headers\n";
            return 47;
        }
    }
    const auto tip = cursor->tip();
    std::cout << "Denim chain 84532, " << count << " contiguous headers: "
              << first->header.position.number << ".." << tip.header.position.number
              << ", " << (count - 1) << " verified 200ms adjacencies\n";
    subscription.abandon();
    session.abort();
    return 0;
}

}

int main(int argc, char** argv)
{
    if (argc == 5 && std::string_view{argv[1]} == "live-denim") {
        try {
            return liveDenim({.address = argv[2], .hostname = argv[3], .target = "/",
                .port = 443, .caFile = argv[4]});
        } catch (const std::exception&) {
            return 48;
        }
    }
    if (argc != 3) {
        return 1;
    }
    const std::string_view test{argv[1]};
    if (test != "gap" && test != "reorg" && test != "changed-header" && test != "denim") {
        return 2;
    }
    try {
        return test == "denim" ? timedReconnect(argv[2]) : reconnect(test, argv[2]);
    } catch (const std::exception&) {
        return 3;
    }
}
