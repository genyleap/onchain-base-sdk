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
#include "support/x402_fixture.hpp"

import onchain.core;
import onchain.payment.x402;
import onchain.payment.x402.json;
import onchain.payment.x402.http;
import onchain.transport;
import onchain.transport.http;
import onchain.transport.https;

namespace {

namespace core = onchain::core;
namespace x402 = onchain::payment::x402;
namespace wire = x402::http;
namespace transport = onchain::transport;
namespace http = transport::http;

using onchain::test::https::Fixture;
using onchain::test::x402::fixture;
using transport::Clock;

auto policy() -> x402::Policy
{
    return {.chainId = *core::UInt256::fromDecimal("84532"),
        .asset = *core::Address::fromHex("0x036CbD53842c5426634e7929541eC2318f3dCF7e"),
        .recipient = *core::Address::fromHex("0x209693Bc6afc0C5328bA36FaF03C514EF312287C"),
        .maximumAmount = *core::UInt256::fromDecimal("10000"),
        .maximumTimeoutSeconds = 60,
        .resource = "https://api.example.com/premium-data",
        .domainName = "USDC",
        .domainVersion = "2"};
}

#include "support/x402_https_receive.hpp"

std::string challenge(std::string_view headers, std::string_view body = "")
{
    return "HTTP/1.1 402 Payment Required\r\n" + std::string{headers} +
           "Content-Length: " + std::to_string(body.size()) + "\r\n\r\n" + std::string{body};
}

std::string requiredHeader()
{
    return "PaYmEnT-ReQuIrEd: " + std::string{fixture} + "\r\n";
}

int valid(const std::filesystem::path& certificate)
{
    for (const auto route : {Route::Numeric, Route::Resolved}) {
        const auto received = receive(challenge(requiredHeader(), "{}"), certificate, route);
        if (!received || !*received || (**received).status() != 402) {
            return 1;
        }
        const auto constraints = policy();
        const auto requirement = wire::decodeRequired(**received, constraints);
        if (!requirement || requirement->chainId != constraints.chainId ||
            requirement->asset != constraints.asset || requirement->recipient != constraints.recipient ||
            requirement->amount.toDecimal() != "10000" || requirement->maxTimeoutSeconds != 60 ||
            requirement->resource != constraints.resource || requirement->domainName != "USDC" ||
            requirement->domainVersion != "2") {
            return 2;
        }
    }
    return 0;
}

int rejected(const std::filesystem::path& certificate)
{
    struct Case final {
        std::string reply;
        wire::Failure failure;
    };

    const std::array cases{Case{challenge(requiredHeader() + "X-Other: value\r\npayment-required: " +
                                          std::string{fixture} + "\r\n"),
                               wire::Error::DuplicatePaymentRequired},
        Case{challenge("", fixture), wire::Error::MissingPaymentRequired},
        Case{"HTTP/1.1 200 OK\r\n" + requiredHeader() + "Content-Length: 0\r\n\r\n",
            wire::Error::UnexpectedStatus}};
    for (const auto& item : cases) {
        const auto received = receive(item.reply, certificate);
        if (!received || !*received) {
            return 3;
        }
        const auto requirement = wire::decodeRequired(**received, policy());
        if (requirement || requirement.error() != item.failure) {
            return 4;
        }
    }
    const auto received = receive(challenge(requiredHeader()), certificate);
    if (!received || !*received) {
        return 5;
    }
    auto constraints = policy();
    constraints.maximumAmount = *core::UInt256::fromDecimal("9999");
    const auto requirement = wire::decodeRequired(**received, constraints);
    return !requirement &&
                   requirement.error() == wire::Failure{x402::json::Failure{x402::Error::AmountExceedsLimit}}
               ? 0
               : 6;
}

int trust(const std::filesystem::path& certificate)
{
    const auto received = receive(challenge(requiredHeader()), certificate, Route::WrongIdentity);
    return received && !*received &&
                   received->error() ==
                       transport::Failure{transport::Error::TlsFailure, transport::Delivery::NotSent}
               ? 0
               : 7;
}

}

int main(int argc, char** argv)
{
    if (argc != 3) {
        return 2;
    }
    const std::string_view name{argv[1]};
    const std::filesystem::path certificate{argv[2]};
    if (name == "valid") {
        return valid(certificate);
    }
    if (name == "rejected") {
        return rejected(certificate);
    }
    if (name == "trust") {
        return trust(certificate);
    }
    return 2;
}
