#include <array>
#include <cstdint>
#include <expected>
#include <optional>
#include <string>
#include <string_view>
#include <variant>

import onchain.core;
import onchain.rpc.codec;
import onchain.base.receipt.rpc;

namespace {

namespace receipt = onchain::base::receipt::rpc;
namespace codec = onchain::rpc::codec;
using onchain::core::Hash256;
using onchain::core::UInt256;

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

auto json(std::string_view type = "0x2", std::string_view l1 = "0x1a0",
          std::string_view status = "0x1", Hash256 transaction = hash(1)) -> std::string
{
    return R"({"transactionHash":")" + transaction.toHex() +
        R"(","blockHash":")" + hash(2).toHex() +
        R"(","blockNumber":"0xa","type":")" + std::string{type} +
        R"(","gasUsed":"0x5208","effectiveGasPrice":"0x3b9aca00","l1Fee":")" +
        std::string{l1} + R"(","status":")" + std::string{status} + R"(","logs":[]})";
}

template<class E>
bool fails(const std::expected<std::optional<receipt::FeeObservation>, receipt::Failure>& result,
           E error)
{
    if (result) {
        return false;
    }
    const auto* found = std::get_if<E>(&result.error());
    return found && *found == error;
}

int values()
{
    for (const auto chain : {quantity("0x2105"), quantity("0x14a34")}) {
        const auto value = receipt::decodeFees(chain, hash(1), {json()});
        if (!value || !*value) {
            return 1;
        }
        const auto& fee = **value;
        if (fee.chainId != chain || fee.transactionHash != hash(1) || fee.blockHash != hash(2) ||
            fee.blockNumber != quantity("0xa") || fee.gasUsed != quantity("0x5208") ||
            fee.effectiveGasPrice != quantity("0x3b9aca00") || fee.l1Fee != quantity("0x1a0") ||
            !fee.succeeded) {
            return 2;
        }
        const auto reverted = receipt::decodeFees(chain, hash(1), {json("0x2", "0x0", "0x0")});
        const auto absent = receipt::decodeFees(chain, hash(1), {"null"});
        if (!reverted || !*reverted || (**reverted).succeeded || (**reverted).l1Fee != UInt256{} ||
            !absent || *absent) {
            return 3;
        }
    }
    return 0;
}

int invalid()
{
    const auto chain = quantity("0x14a34");
    if (!fails(receipt::decodeFees(quantity("0x1"), hash(1), {json()}), receipt::Error::UnsupportedChain) ||
        !fails(receipt::decodeFees(chain, hash(0), {"null"}), receipt::Error::InvalidIdentity) ||
        !fails(receipt::decodeFees(chain, hash(9), {json()}), receipt::Error::TransactionMismatch) ||
        !fails(receipt::decodeFees(chain, hash(1), {json("0x7e")}), receipt::Error::UnsupportedType) ||
        !fails(receipt::decodeFees(chain, hash(1), {json("0x2", "0x01")}), receipt::Error::InvalidQuantity) ||
        !fails(receipt::decodeFees(chain, hash(1), {json("0x2", "0x0", "0x2")}), receipt::Error::InvalidStatus)) {
        return 4;
    }
    auto missing = json();
    const auto start = missing.find(R"("l1Fee":)");
    missing.erase(start, missing.find(',', start) - start + 1);
    auto duplicate = json();
    duplicate.insert(1, R"("l1Fee":"0x0",)");
    if (!fails(receipt::decodeFees(chain, hash(1), {missing}), codec::Error::InvalidResult) ||
        !fails(receipt::decodeFees(chain, hash(1), {duplicate}), codec::Error::DuplicateKey) ||
        !fails(receipt::decodeFees(chain, hash(1), {"[]"}), codec::Error::InvalidResult)) {
        return 5;
    }
    return 0;
}

}

int main(int argc, char** argv)
{
    if (argc != 2) {
        return 100;
    }
    const std::string_view test{argv[1]};
    if (test == "values") {
        return values();
    }
    if (test == "invalid") {
        return invalid();
    }
    return 101;
}
