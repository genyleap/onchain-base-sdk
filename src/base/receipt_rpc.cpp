module;

#include <array>
#include <charconv>
#include <cstdint>
#include <expected>
#include <system_error>
#include <optional>
#include <string>
#include <string_view>

module onchain.base.receipt.rpc;

import onchain.core;
import onchain.rpc.codec;

namespace onchain::base::receipt::rpc {

auto decodeFees(const core::UInt256& chain, const core::Hash256& expectedTransaction,
    const onchain::rpc::codec::Success& result)
    -> std::expected<std::optional<FeeObservation>, Failure>
{
    if (chain != core::UInt256::fromQuantity("0x2105").value() &&
        chain != core::UInt256::fromQuantity("0x14a34").value()) {
        return std::unexpected{Failure{Error::UnsupportedChain}};
    }
    const core::Hash256 zero{core::Hash256::Bytes{}};
    if (expectedTransaction == zero) {
        return std::unexpected{Failure{Error::InvalidIdentity}};
    }
    if (result.json == "null") {
        return std::nullopt;
    }
    constexpr std::array<std::string_view, 8> keys{
        "transactionHash", "blockHash", "blockNumber", "type", "gasUsed",
        "effectiveGasPrice", "l1Fee", "status"};
    const auto values = onchain::rpc::codec::projectStrings(result, keys);
    if (!values) {
        return std::unexpected{Failure{values.error()}};
    }
    const auto transaction = core::Hash256::fromHex((*values)[0]);
    const auto block = core::Hash256::fromHex((*values)[1]);
    if (!transaction || !block || *transaction == zero || *block == zero) {
        return std::unexpected{Failure{Error::InvalidIdentity}};
    }
    if (*transaction != expectedTransaction) {
        return std::unexpected{Failure{Error::TransactionMismatch}};
    }
    const auto height = core::UInt256::fromQuantity((*values)[2]);
    const auto type = core::UInt256::fromQuantity((*values)[3]);
    const auto gas = core::UInt256::fromQuantity((*values)[4]);
    const auto price = core::UInt256::fromQuantity((*values)[5]);
    const auto l1 = core::UInt256::fromQuantity((*values)[6]);
    if (!height || !type || !gas || !price || !l1) {
        return std::unexpected{Failure{Error::InvalidQuantity}};
    }
    if (*type != core::UInt256::fromQuantity("0x2").value()) {
        return std::unexpected{Failure{Error::UnsupportedType}};
    }
    const auto status = core::UInt256::fromQuantity((*values)[7]);
    if (!status || (*status != core::UInt256{} &&
                    *status != core::UInt256::fromQuantity("0x1").value())) {
        return std::unexpected{Failure{Error::InvalidStatus}};
    }
    return FeeObservation{chain, *transaction, *block, *height, *gas, *price, *l1,
                          *status != core::UInt256{}};
}

auto decodeFeesWithOperatorParameters(const core::UInt256& chain,
    const core::Hash256& expectedTransaction, const onchain::rpc::codec::Success& result)
    -> std::expected<std::optional<ExtendedFeeObservation>, Failure>
{
    const auto fees = decodeFees(chain, expectedTransaction, result);
    if (!fees) {
        return std::unexpected{fees.error()};
    }
    if (!*fees) {
        return std::nullopt;
    }
    constexpr std::array<std::string_view, 2> keys{
        "operatorFeeScalar", "operatorFeeConstant"};
    const auto values = onchain::rpc::codec::projectOptionalStrings(result, keys);
    if (!values) {
        return std::unexpected{Failure{values.error()}};
    }
    const auto& scalarText = (*values)[0];
    const auto& constantText = (*values)[1];
    if (scalarText.has_value() != constantText.has_value()) {
        return std::unexpected{Failure{Error::IncompleteOperatorParameters}};
    }
    if (!scalarText) {
        return ExtendedFeeObservation{.fees = **fees};
    }
    if (!core::UInt256::fromQuantity(*scalarText) ||
        !core::UInt256::fromQuantity(*constantText)) {
        return std::unexpected{Failure{Error::InvalidQuantity}};
    }
    OperatorParameters parameters{};
    const auto* scalarEnd = scalarText->data() + scalarText->size();
    const auto [scalarPtr, scalarError] =
        std::from_chars(scalarText->data() + 2, scalarEnd, parameters.scalar, 16);
    const auto* constantEnd = constantText->data() + constantText->size();
    const auto [constantPtr, constantError] =
        std::from_chars(constantText->data() + 2, constantEnd, parameters.constant, 16);
    if (scalarError != std::errc{} || constantError != std::errc{} ||
        scalarPtr != scalarEnd || constantPtr != constantEnd) {
        return std::unexpected{Failure{Error::InvalidQuantity}};
    }
    return ExtendedFeeObservation{.fees = **fees, .operatorParameters = parameters};
}

}
