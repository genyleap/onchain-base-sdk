#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <optional>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

import onchain.core;
import onchain.base.attribution;
import onchain.base.attribution.transaction;
import onchain.evm.transaction;

namespace {

namespace attr = onchain::base::attribution;
namespace integration = attr::transaction;
namespace tx = onchain::evm::transaction;
using onchain::core::UInt256;
using onchain::core::Address;
using integration::TrailingDataPolicy;

constexpr auto accept = TrailingDataPolicy::AcceptsTrailingData;

auto hex(std::string_view text) -> attr::Bytes
{
    attr::Bytes result;
    for (std::size_t i{}; i < text.size(); i += 2) {
        result.push_back(static_cast<std::uint8_t>(std::stoi(std::string{text.substr(i, 2)}, nullptr, 16)));
    }
    return result;
}

auto fields() -> tx::Fields
{
    return {.chainId = UInt256::fromQuantity("0x14a34").value(),
        .maxPriorityFeePerGas = UInt256::fromQuantity("0x1").value(),
        .maxFeePerGas = UInt256::fromQuantity("0x2").value(),
        .gasLimit = 50000,
        .destination = Address::fromHex("0x1111111111111111111111111111111111111111").value()};
}

template <class E>
bool fails(const std::expected<integration::Prepared, integration::Failure>& result, E expected)
{
    if (result) {
        return false;
    }
    const auto* error = std::get_if<E>(&result.error());
    return error && *error == expected;
}

int vectors()
{
    constexpr std::string_view marker{"80218021802180218021802180218021"};
    auto input = hex("deadbeef");
    auto transaction = fields();
    transaction.calldata = input;
    attr::StructuredAttribution structured;
    structured.application = "baseapp";
    const std::array<integration::Value, 3> values{attr::Attribution{{"baseapp"}, {}},
        attr::Attribution{
            {"baseapp"}, attr::Registry{UInt256::fromQuantity("0x2105").value(),
                             Address::fromHex("0xcccccccccccccccccccccccccccccccccccccccc").value()}},
        structured};
    const std::array suffixes{"626173656170700700" + std::string{marker},
        "cccccccccccccccccccccccccccccccccccccccc210502626173656170700701" + std::string{marker},
        "a161616762617365617070000b02" + std::string{marker}};
    const std::array<std::string_view, 3> wires{
        "02f83f83014a3480010282c350941111111111111111111111111111111111111111809ddeadbeef62617365617070070080218021802180218021802180218021c0",
        "02f85683014a3480010282c35094111111111111111111111111111111111111111180b4deadbeefcccccccccccccccccccccccccccccccccccccccc21050262617365617070070180218021802180218021802180218021c0",
        "02f84483014a3480010282c35094111111111111111111111111111111111111111180a2deadbeefa161616762617365617070000b0280218021802180218021802180218021c0"};
    for (std::size_t i{}; i < values.size(); ++i) {
        const auto prepared = integration::prepare(transaction.chainId, transaction, values[i], accept);
        if (!prepared || prepared->preimage != hex(wires[i]) ||
            prepared->calldata != hex("deadbeef" + suffixes[i]) || input != hex("deadbeef")) {
            return 1;
        }
        if (i == 2) {
            const auto decoded = attr::decodeStructured(prepared->calldata);
            if (!decoded || !*decoded || (**decoded).suffixOffset != input.size() ||
                (**decoded).attribution != structured) {
                return 2;
            }
        } else {
            const auto decoded = attr::decode(prepared->calldata);
            if (!decoded || !*decoded || (**decoded).suffixOffset != input.size() ||
                (**decoded).attribution != std::get<attr::Attribution>(values[i])) {
                return 3;
            }
        }
        auto replay = transaction;
        replay.calldata = prepared->calldata;
        if (tx::prepare(transaction.chainId, replay) != prepared->preimage ||
            !fails(integration::prepare(transaction.chainId, replay, values[i], accept),
                integration::Error::ExistingMarker)) {
            return 4;
        }
    }
    return 0;
}

int invalid()
{
    auto transaction = fields();
    const integration::Value value = attr::Attribution{{"x"}, {}};
    const auto chain = transaction.chainId;
    if (!fails(integration::prepare(chain, transaction, value, TrailingDataPolicy::Unverified),
            integration::Error::TargetCompatibilityRequired) ||
        !fails(integration::prepare(UInt256::fromQuantity("0x1").value(), transaction, value, accept),
            integration::Error::UnsupportedChain) ||
        !fails(integration::prepare(UInt256::fromQuantity("0x2105").value(), transaction, value, accept),
            tx::Error::ChainMismatch)) {
        return 5;
    }
    transaction.destination.reset();
    if (!fails(integration::prepare(chain, transaction, value, accept),
            integration::Error::CreationUnsupported)) {
        return 6;
    }
    transaction = fields();
    const auto malformed = hex("ff80218021802180218021802180218021");
    transaction.calldata = malformed;
    if (!fails(integration::prepare(chain, transaction, value, accept), integration::Error::ExistingMarker)) {
        return 7;
    }
    transaction.calldata = {};
    transaction.gasLimit = 0;
    if (!fails(integration::prepare(chain, transaction, value, accept), tx::Error::InvalidGasLimit)) {
        return 8;
    }
    transaction = fields();
    return fails(integration::prepare(chain, transaction, attr::Attribution{{""}, {}}, accept),
               attr::Error::InvalidCode)
               ? 0
               : 9;
}

int ownership()
{
    auto transaction = fields();
    const integration::Value value = attr::Attribution{{"x"}, {}};
    constexpr std::size_t suffixSize{19};
    attr::Bytes input(tx::maximumCalldataSize - suffixSize, 0x42);
    transaction.calldata = input;
    const auto chain = transaction.chainId;
    const auto prepared = integration::prepare(chain, transaction, value, accept);
    if (!prepared || prepared->calldata.size() != tx::maximumCalldataSize) {
        return 10;
    }
    const auto original = prepared->preimage;
    input.front() = 0xff;
    if (prepared->calldata.front() != 0x42 || prepared->preimage != original) {
        return 11;
    }
    input.push_back(0);
    transaction.calldata = input;
    if (!fails(integration::prepare(chain, transaction, value, accept), integration::Error::SizeLimit)) {
        return 12;
    }
    transaction = fields();
    transaction.chainId = UInt256::fromQuantity("0x2105").value();
    const auto mainnet = integration::prepare(transaction.chainId, transaction, value, accept);
    return mainnet && mainnet->calldata == attr::encode(std::get<attr::Attribution>(value)).value() ? 0 : 13;
}

}

int main(int argc, char** argv)
{
    if (argc != 2) {
        return 100;
    }
    const std::string_view test{argv[1]};
    if (test == "vectors") {
        return vectors();
    }
    if (test == "invalid") {
        return invalid();
    }
    if (test == "ownership") {
        return ownership();
    }
    return 101;
}
