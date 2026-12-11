#include <expected>
#include <string>
#include <string_view>
#include <type_traits>

import genyleap.onchain.core;

namespace {

using genyleap::onchain::core::Address;

using genyleap::onchain::core::ArithmeticError;

using genyleap::onchain::core::Hash256;

using genyleap::onchain::core::HexError;

using genyleap::onchain::core::UInt256;

static_assert(!std::is_convertible_v<Hash256, UInt256>);
static_assert(!std::is_convertible_v<Address, Hash256>);

template <typename T, typename E>
bool hasError(const std::expected<T, E>& result, E error)
{
    return !result && result.error() == error;
}

bool testAddress()
{
    const auto address = Address::fromHex("0x00000000000000000000000000000000000000Ab");
    return address && address->toHex() == "0x00000000000000000000000000000000000000ab" &&
           address->bytes().back() == 0xabu &&
           hasError(Address::fromHex(""), HexError::MissingPrefix) &&
           hasError(Address::fromHex("0x01"), HexError::InvalidLength) &&
           hasError(
               Address::fromHex("0x00000000000000000000000000000000000000gg"),
               HexError::InvalidDigit) &&
           hasError(
               Address::fromHex("0x00000000000000000000000000000000000000ab0"),
               HexError::InvalidLength);
}

bool testHash()
{
    const std::string maximum = "0x" + std::string(64, 'f');
    const auto hash = Hash256::fromHex(maximum);
    return hash && hash->toHex() == maximum &&
           hasError(Hash256::fromHex("0x"), HexError::InvalidLength) &&
           hasError(Hash256::fromHex("0x" + std::string(63, '0') + "x"), HexError::InvalidDigit);
}

bool testQuantity()
{
    const std::string maximum = "0x" + std::string(64, 'f');
    const auto value = UInt256::fromQuantity(maximum);
    const auto zero = UInt256::fromQuantity("0x0");
    const auto odd = UInt256::fromQuantity("0xAbC");
    return value && value->toQuantity() == maximum && zero && zero->toQuantity() == "0x0" && odd &&
           odd->toQuantity() == "0xabc" &&
           hasError(UInt256::fromQuantity("0x00"), HexError::NonCanonical) &&
           hasError(UInt256::fromQuantity("0x"), HexError::InvalidLength) &&
           hasError(UInt256::fromQuantity("1"), HexError::MissingPrefix) &&
           hasError(UInt256::fromQuantity("0xg"), HexError::InvalidDigit) &&
           hasError(UInt256::fromQuantity("0x1" + std::string(64, '0')), HexError::Overflow);
}

bool testArithmetic()
{
    const auto one = UInt256::fromQuantity("0x1");
    const auto maximum = UInt256::fromQuantity("0x" + std::string(64, 'f'));
    const auto byte = UInt256::fromQuantity("0xff");
    if (!one || !maximum || !byte) {
        return false;
    }

    const UInt256 zero{};
    const auto carry = byte->checkedAdd(*one);
    if (!carry || carry->toQuantity() != "0x100") {
        return false;
    }
    const auto borrow = carry->checkedSubtract(*one);
    const auto equal = maximum->checkedSubtract(*maximum);
    return borrow && *borrow == *byte && equal && *equal == zero &&
           hasError(maximum->checkedAdd(*one), ArithmeticError::Overflow) &&
           hasError(zero.checkedSubtract(*one), ArithmeticError::Underflow);
}

}

int main(int argc, char** argv)
{
    if (argc != 2) {
        return 2;
    }
    const std::string_view name{argv[1]};
    if (name == "address") {
        return testAddress() ? 0 : 1;
    }
    if (name == "hash") {
        return testHash() ? 0 : 1;
    }
    if (name == "quantity") {
        return testQuantity() ? 0 : 1;
    }
    if (name == "arithmetic") {
        return testArithmetic() ? 0 : 1;
    }
    return 2;
}
