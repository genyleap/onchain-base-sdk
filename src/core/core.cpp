module;

#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <string>
#include <string_view>

module onchain.core;

namespace onchain::core {

namespace {

constexpr std::string_view hexDigits{"0123456789abcdef"};

[[nodiscard]] constexpr auto decodeNibble(char digit) noexcept
    -> std::expected<std::uint8_t, HexError>
{
    if (digit >= '0' && digit <= '9') {
        return static_cast<std::uint8_t>(digit - '0');
    }
    if (digit >= 'a' && digit <= 'f') {
        return static_cast<std::uint8_t>(digit - 'a' + 10);
    }
    if (digit >= 'A' && digit <= 'F') {
        return static_cast<std::uint8_t>(digit - 'A' + 10);
    }
    return std::unexpected{HexError::InvalidDigit};
}

template <std::size_t Size>
[[nodiscard]] auto decodeFixed(std::string_view text) noexcept
    -> std::expected<std::array<std::uint8_t, Size>, HexError>
{
    if (!text.starts_with("0x")) {
        return std::unexpected{HexError::MissingPrefix};
    }
    if (text.size() != 2 + Size * 2) {
        return std::unexpected{HexError::InvalidLength};
    }
    std::array<std::uint8_t, Size> result{};
    for (std::size_t index{0}; index < Size; ++index) {
        const auto high = decodeNibble(text[2 + index * 2]);
        const auto low = decodeNibble(text[3 + index * 2]);
        if (!high || !low) {
            return std::unexpected{HexError::InvalidDigit};
        }
        result[index] = static_cast<std::uint8_t>(*high * 16 + *low);
    }
    return result;
}

template <std::size_t Size>
[[nodiscard]] std::string encodeFixed(const std::array<std::uint8_t, Size>& bytes)
{
    std::string text{"0x"};
    text.reserve(2 + Size * 2);
    for (const auto byte : bytes) {
        text.push_back(hexDigits[byte >> 4]);
        text.push_back(hexDigits[byte & 0x0f]);
    }
    return text;
}

}

auto Address::fromHex(std::string_view text) noexcept -> std::expected<Address, HexError>
{
    const auto decoded = decodeFixed<20>(text);
    if (!decoded) {
        return std::unexpected{decoded.error()};
    }
    return Address{*decoded};
}

std::string Address::toHex() const
{
    return encodeFixed(m_bytes);
}

auto Hash256::fromHex(std::string_view text) noexcept -> std::expected<Hash256, HexError>
{
    const auto decoded = decodeFixed<32>(text);
    if (!decoded) {
        return std::unexpected{decoded.error()};
    }
    return Hash256{*decoded};
}

std::string Hash256::toHex() const
{
    return encodeFixed(m_bytes);
}

auto UInt256::fromQuantity(std::string_view text) noexcept -> std::expected<UInt256, HexError>
{
    if (!text.starts_with("0x")) {
        return std::unexpected{HexError::MissingPrefix};
    }
    text.remove_prefix(2);
    if (text.empty()) {
        return std::unexpected{HexError::InvalidLength};
    }
    if (text.size() > 64) {
        return std::unexpected{HexError::Overflow};
    }
    if (text.size() > 1 && text.front() == '0') {
        return std::unexpected{HexError::NonCanonical};
    }

    Bytes result{};
    for (std::size_t offset{0}; offset < text.size(); ++offset) {
        const auto nibble = decodeNibble(text[text.size() - 1 - offset]);
        if (!nibble) {
            return std::unexpected{nibble.error()};
        }
        const auto index = result.size() - 1 - offset / 2;
        const auto shift = (offset % 2) * 4;
        result[index] = static_cast<std::uint8_t>(result[index] | (*nibble << shift));
    }
    return UInt256{result};
}

std::string UInt256::toQuantity() const
{
    auto text = encodeFixed(m_bytes);
    const auto firstNonzero = text.find_first_not_of('0', 2);
    if (firstNonzero == std::string::npos) {
        return "0x0";
    }
    text.erase(2, firstNonzero - 2);
    return text;
}

auto UInt256::fromDecimal(std::string_view text) noexcept -> std::expected<UInt256, DecimalError>
{
    if (text.empty()) {
        return std::unexpected{DecimalError::InvalidLength};
    }
    if (text.size() > 78) {
        return std::unexpected{DecimalError::Overflow};
    }
    if (text.size() > 1 && text.front() == '0') {
        return std::unexpected{DecimalError::NonCanonical};
    }

    Bytes result{};
    for (const char digit : text) {
        if (digit < '0' || digit > '9') {
            return std::unexpected{DecimalError::InvalidDigit};
        }
        auto carry = static_cast<unsigned>(digit - '0');
        for (auto it = result.rbegin(); it != result.rend(); ++it) {
            // The largest intermediate is 255 * 10 + 9.
            const unsigned product = static_cast<unsigned>(*it) * 10u + carry;
            *it = static_cast<std::uint8_t>(product & 0xffu);
            carry = product >> 8;
        }
        if (carry != 0) {
            return std::unexpected{DecimalError::Overflow};
        }
    }
    return UInt256{result};
}

std::string UInt256::toDecimal() const
{
    auto remaining = m_bytes;
    std::array<char, 78> digits{};
    auto position = digits.size();
    bool hasQuotient{};
    do {
        unsigned remainder{};
        hasQuotient = false;
        for (auto& byte : remaining) {
            // The largest intermediate is 9 * 256 + 255.
            const unsigned dividend = remainder * 256u + static_cast<unsigned>(byte);
            byte = static_cast<std::uint8_t>(dividend / 10u);
            remainder = dividend % 10u;
            hasQuotient = hasQuotient || byte != 0;
        }
        digits[--position] = static_cast<char>('0' + remainder);
    } while (hasQuotient);
    return std::string{digits.data() + position, digits.size() - position};
}

auto UInt256::checkedAdd(const UInt256& other) const noexcept
    -> std::expected<UInt256, ArithmeticError>
{
    Bytes result{};
    unsigned carry{0};
    for (std::size_t offset{0}; offset < result.size(); ++offset) {
        const auto index = result.size() - 1 - offset;
        const unsigned sum = static_cast<unsigned>(m_bytes[index]) +
                             static_cast<unsigned>(other.m_bytes[index]) + carry;
        result[index] = static_cast<std::uint8_t>(sum & 0xffu);
        carry = sum >> 8;
    }
    if (carry != 0) {
        return std::unexpected{ArithmeticError::Overflow};
    }
    return UInt256{result};
}

auto UInt256::checkedSubtract(const UInt256& other) const noexcept
    -> std::expected<UInt256, ArithmeticError>
{
    Bytes result{};
    unsigned borrow{0};
    for (std::size_t offset{0}; offset < result.size(); ++offset) {
        const auto index = result.size() - 1 - offset;
        const auto left = static_cast<unsigned>(m_bytes[index]);
        const auto right = static_cast<unsigned>(other.m_bytes[index]) + borrow;
        if (left < right) {
            result[index] = static_cast<std::uint8_t>(left + 256u - right);
            borrow = 1;
        } else {
            result[index] = static_cast<std::uint8_t>(left - right);
            borrow = 0;
        }
    }
    if (borrow != 0) {
        return std::unexpected{ArithmeticError::Underflow};
    }
    return UInt256{result};
}

}
