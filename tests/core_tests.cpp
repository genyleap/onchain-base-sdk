#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <string>
#include <string_view>
#include <type_traits>

import onchain.core;

namespace {

using onchain::core::Address;

using onchain::core::ArithmeticError;

using onchain::core::DecimalError;

using onchain::core::Hash256;

using onchain::core::HexError;

using onchain::core::UInt256;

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

bool testDecimal()
{
    constexpr std::string_view maximum{
        "115792089237316195423570985008687907853269984665640564039457584007913129639935"};
    constexpr std::string_view overflow{
        "115792089237316195423570985008687907853269984665640564039457584007913129639936"};
    const auto full = UInt256::fromDecimal(maximum);
    const auto zero = UInt256::fromDecimal("0");
    const auto amount = UInt256::fromDecimal("1000001");
    const auto expected = UInt256::fromQuantity("0xf4241");
    if (!full || full->toQuantity() != "0x" + std::string(64, 'f') ||
        full->toDecimal() != maximum || !zero || zero->toDecimal() != "0" ||
        !amount || !expected || *amount != *expected || amount->toDecimal() != "1000001") {
        return false;
    }
    for (const auto text : {"-1", "+1", "1.0", "1e2", " 1", "1 ", "0x1", "1a"}) {
        const auto result = UInt256::fromDecimal(text);
        if (result) {
            return false;
        }
    }
    for (unsigned byte{0}; byte <= 255; ++byte) {
        UInt256::Bytes bytes{};
        bytes.back() = static_cast<std::uint8_t>(byte);
        const auto value = UInt256{bytes};
        const auto roundTrip = UInt256::fromDecimal(value.toDecimal());
        if (!roundTrip || *roundTrip != value || value.toDecimal() != std::to_string(byte)) {
            return false;
        }
    }
    for (std::size_t index{0}; index < UInt256::Bytes{}.size(); ++index) {
        UInt256::Bytes bytes{};
        bytes[index] = 0xff;
        const auto value = UInt256{bytes};
        const auto roundTrip = UInt256::fromDecimal(value.toDecimal());
        if (!roundTrip || *roundTrip != value) {
            return false;
        }
    }
    return hasError(UInt256::fromDecimal(""), DecimalError::InvalidLength) &&
           hasError(UInt256::fromDecimal("00"), DecimalError::NonCanonical) &&
           hasError(UInt256::fromDecimal("12a"), DecimalError::InvalidDigit) &&
           hasError(UInt256::fromDecimal(std::string_view{"1\0", 2}), DecimalError::InvalidDigit) &&
           hasError(UInt256::fromDecimal(overflow), DecimalError::Overflow) &&
           hasError(UInt256::fromDecimal(std::string(79, '1')), DecimalError::Overflow);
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
    if (name == "decimal") {
        return testDecimal() ? 0 : 1;
    }
    if (name == "arithmetic") {
        return testArithmetic() ? 0 : 1;
    }
    return 2;
}
