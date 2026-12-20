#include <array>
#include <chrono>
#include <cstddef>
#include <expected>
#include <filesystem>
#include <optional>
#include <string>
#include <string_view>
#include <thread>
#include <utility>
#include <variant>

#include "support/https_fixture.hpp"

import onchain.core;
import onchain.crypto;
import onchain.crypto.keccak;
import onchain.crypto.secp256k1;
import onchain.encoding.base64;
import onchain.payment.x402;
import onchain.payment.x402.authorization;
import onchain.payment.x402.digest;
import onchain.payment.x402.approval;
import onchain.payment.x402.verification;
import onchain.payment.x402.json;
import onchain.payment.x402.http;
import onchain.payment.x402.settlement;
import onchain.evm.events;
import onchain.base.finality;
import onchain.rpc.codec;
import onchain.transport;
import onchain.transport.http;
import onchain.transport.https;

namespace {

namespace core = onchain::core;
namespace crypto = onchain::crypto;
namespace x402 = onchain::payment::x402;
namespace auth = x402::authorization;
namespace approval = x402::approval;
namespace verification = x402::verification;
namespace wire = x402::http;
namespace settlement = x402::settlement;
namespace finality = onchain::base::finality;
namespace events = onchain::evm::events;
namespace codec = onchain::rpc::codec;
namespace base64 = onchain::encoding::base64;
namespace transport = onchain::transport;
namespace http = transport::http;

using onchain::test::https::Fixture;
using transport::Clock;

#include "support/x402_crypto_fixture.hpp"
#include "support/x402_https_receive.hpp"

constexpr std::string_view reportJson{
    R"({"success":true,"transaction":"0x0404040404040404040404040404040404040404040404040404040404040404","network":"eip155:84532","payer":"0xc681fe3625bd62461e1140977ef9e0030920af1a","amount":"10000"})"};
constexpr std::string_view receiptJson{
    R"({"transactionHash":"0x0404040404040404040404040404040404040404040404040404040404040404","blockHash":"0x0303030303030303030303030303030303030303030303030303030303030303","blockNumber":"0x2b","status":"0x1","logs":[{"address":"0x0000000000000000000000000000000000000011","transactionHash":"0x0404040404040404040404040404040404040404040404040404040404040404","blockHash":"0x0303030303030303030303030303030303030303030303030303030303030303","blockNumber":"0x2b","removed":false,"logIndex":"0x0","topics":["0x98de503528ee59b575ef0c0a2576a82497bfc029a5685b209e9ec333479b10a5","0x000000000000000000000000c681fe3625bd62461e1140977ef9e0030920af1a","0x0000000000000000000000000000000000000000000000000000000000000001"],"data":"0x"},{"address":"0x0000000000000000000000000000000000000011","transactionHash":"0x0404040404040404040404040404040404040404040404040404040404040404","blockHash":"0x0303030303030303030303030303030303030303030303030303030303030303","blockNumber":"0x2b","removed":false,"logIndex":"0x1","topics":["0xddf252ad1be2c89b69c2b068fc378daa952ba7f163c4a11628f55a4df523b3ef","0x000000000000000000000000c681fe3625bd62461e1140977ef9e0030920af1a","0x0000000000000000000000000000000000000000000000000000000000000022"],"data":"0x0000000000000000000000000000000000000000000000000000000000002710"}]})"};
constexpr std::string_view blockJson{
    R"({"hash":"0x0303030303030303030303030303030303030303030303030303030303030303","number":"0x2b","timestamp":"0x3e9"})"};

std::string response(std::string_view body, std::string_view headers = {})
{
    return "HTTP/1.1 200 OK\r\n" + std::string{headers} + "Content-Length: " + std::to_string(body.size()) +
           "\r\n\r\n" + std::string{body};
}

std::string envelope(std::string_view id, std::string_view value)
{
    return std::string{R"({"jsonrpc":"2.0","id":")"} + std::string{id} + R"(","result":)" +
           std::string{value} + "}";
}

int run(std::string_view scenario, const std::filesystem::path& certificate)
{
    const crypto::EthashKeccak keccak{};
    const crypto::Secp256k1Recovery recovery{};
    const auto constraints = policy();
    const auto observed = observation(constraints);
    const auto review =
        reviewed(constraints, observed, keccak, constraints.authorization.requirement.maximumAmount);
    if (!review) {
        return 1;
    }
    const auto approved =
        approval::ApprovedAuthorization::approve(*review, observed, constraints, approval::Decision::Approve);
    const auto signature = crypto::Signature::fromCompact(compact, 0);
    if (!approved || !signature) {
        return 2;
    }
    const auto verified = verification::VerifiedAuthorization::verify(
        *approved, observed, constraints, *signature, keccak, recovery);
    const auto encoded = base64::encode(reportJson);
    if (!verified || !encoded) {
        return 3;
    }
    // Scripted read-only loopback responses. No signed request is transmitted.
    const auto reply = receive(response("{}", "PaYmEnT-ReSpOnSe: " + *encoded + "\r\n"), certificate);
    if (!reply || !*reply) {
        return 4;
    }
    const auto& requirement = constraints.authorization.requirement;
    const auto reported = wire::decodeResponse(**reply, {.chainId = requirement.chainId,
                                                            .payer = constraints.authorization.expectedPayer,
                                                            .amount = requirement.maximumAmount});
    if (!reported || !reported->report.transaction) {
        return 5;
    }
    const auto receiptReply = receive(response(envelope("11", receiptJson)), certificate);
    const auto blockReply =
        receive(response(envelope(scenario == "correlation" ? "99" : "12", blockJson)), certificate);
    if (!receiptReply || !*receiptReply || !blockReply || !*blockReply) {
        return 6;
    }
    const auto receipt = codec::decodeResponse({11}, (**receiptReply).body());
    const auto header = codec::decodeResponse({12}, (**blockReply).body());
    if (scenario == "correlation") {
        return !header && header.error() == codec::Error::CorrelationMismatch ? 0 : 7;
    }
    if (!receipt || !header || !std::holds_alternative<codec::Success>(*receipt) ||
        !std::holds_alternative<codec::Success>(*header)) {
        return 8;
    }
    const auto decoded = settlement::decodeReceipt(std::get<codec::Success>(*receipt).json,
        std::get<codec::Success>(*header).json, requirement.chainId, *reported->report.transaction,
        requirement.asset);
    if (!decoded || !*decoded) {
        return 9;
    }
    const auto block = (**decoded).block;
    finality::Heads heads{
        {requirement.chainId, 46,
            *core::Hash256::fromHex("0x0606060606060606060606060606060606060606060606060606060606060606")},
        {requirement.chainId, 45,
            *core::Hash256::fromHex("0x0505050505050505050505050505050505050505050505050505050505050505")},
        block};
    auto canonical = block;
    if (scenario == "fork") {
        heads.finalized = {requirement.chainId, 42, observed.blockHash};
        canonical.hash =
            *core::Hash256::fromHex("0x0909090909090909090909090909090909090909090909090909090909090909");
    }
    const auto result =
        settlement::reconcile(*verified, reported->report, (**decoded).view(), heads, canonical);
    if (!result || result->evidence != settlement::EvidenceStatus::Matched ||
        result->transaction != reported->report.transaction || result->block != block) {
        return 10;
    }
    return result->finality ==
                   (scenario == "fork" ? finality::Status::Noncanonical : finality::Status::Finalized)
               ? 0
               : 11;
}

}

int main(int argc, char** argv)
{
    return argc == 3 ? run(argv[1], std::filesystem::path{argv[2]}) : 2;
}
