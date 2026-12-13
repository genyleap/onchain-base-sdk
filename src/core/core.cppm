module;

#include <array>
#include <cstdint>
#include <expected>
#include <string>
#include <string_view>

export module onchain.core;

export namespace onchain::core {

/** @brief Recoverable failures from bounded hexadecimal parsing. */
enum class HexError {
    MissingPrefix,
    InvalidLength,
    InvalidDigit,
    NonCanonical,
    Overflow
};

/** @brief An exact EVM address, without an implicit checksum claim. */
class Address final {
public:
    /** @brief Owning 20-byte wire representation in display order. */
    using Bytes = std::array<std::uint8_t, 20>;

    /** @brief Construct from exact bytes; all bit patterns are valid addresses. */
    explicit constexpr Address(Bytes bytes) noexcept : m_bytes{bytes}
    {
    }

    /**
     * @brief Parse 0x-prefixed, exactly 40-digit hexadecimal data.
     * @param text Borrowed only during this call.
     * @return Owning address or typed parse error; accepts mixed-case digits.
     * @note Does not validate ERC-55 checksums.
     */
    [[nodiscard]] static auto fromHex(std::string_view text) noexcept
        -> std::expected<Address, HexError>;

    /** @brief Return an owning copy of the bytes. */
    [[nodiscard]] constexpr Bytes bytes() const noexcept
    {
        return m_bytes;
    }

    /** @brief Serialize as lowercase, fixed-width, 0x-prefixed data. */
    [[nodiscard]] std::string toHex() const;

    /** @brief Compare address bytes. */
    [[nodiscard]] bool operator==(const Address&) const noexcept = default;

private:
    Bytes m_bytes;
};

/** @brief A generic exact 256-bit hash value, not a transaction-specific identifier. */
class Hash256 final {
public:
    /** @brief Owning 32-byte wire representation in display order. */
    using Bytes = std::array<std::uint8_t, 32>;

    /** @brief Construct from exact bytes. */
    explicit constexpr Hash256(Bytes bytes) noexcept : m_bytes{bytes}
    {
    }

    /**
     * @brief Parse 0x-prefixed, exactly 64-digit hexadecimal data.
     * @param text Borrowed only during this call.
     * @return Owning hash or typed parse error.
     */
    [[nodiscard]] static auto fromHex(std::string_view text) noexcept
        -> std::expected<Hash256, HexError>;

    /** @brief Return an owning copy of the bytes. */
    [[nodiscard]] constexpr Bytes bytes() const noexcept
    {
        return m_bytes;
    }

    /** @brief Serialize as lowercase, fixed-width, 0x-prefixed data. */
    [[nodiscard]] std::string toHex() const;

    /** @brief Compare hash bytes. */
    [[nodiscard]] bool operator==(const Hash256&) const noexcept = default;

private:
    Bytes m_bytes;
};

/** @brief Recoverable failures from canonical decimal integer parsing. */
enum class DecimalError {
    InvalidLength,
    InvalidDigit,
    NonCanonical,
    Overflow
};

/** @brief Failure from exact unsigned 256-bit arithmetic. */
enum class ArithmeticError {
    Overflow,
    Underflow
};

/** @brief Unsigned exact 256-bit integer, stored as big-endian bytes. */
class UInt256 final {
public:
    /** @brief Owning big-endian 32-byte representation. */
    using Bytes = std::array<std::uint8_t, 32>;

    /** @brief Construct numeric zero. */
    constexpr UInt256() noexcept = default;

    /** @brief Construct from exact big-endian bytes. */
    explicit constexpr UInt256(Bytes bytes) noexcept : m_bytes{bytes}
    {
    }

    /**
     * @brief Parse a canonical RPC quantity (0x0 or 1–64 non-padded hex digits).
     * @param text Borrowed only during this call.
     * @return Exact value or typed error, including overflow.
     */
    [[nodiscard]] static auto fromQuantity(std::string_view text) noexcept
        -> std::expected<UInt256, HexError>;

    /**
     * @brief Parse a canonical unsigned decimal integer in raw units.
     * @note Accepts zero or 1–78 ASCII digits without leading zeros.
     * Rejects signs, fractions, exponents and values above 2^256 - 1.
     * Input is borrowed only during this call; no allocation or rounding.
     */
    [[nodiscard]] static auto fromDecimal(std::string_view text) noexcept
        -> std::expected<UInt256, DecimalError>;

    /** @brief Serialize as an owning canonical decimal integer in raw units. */
    [[nodiscard]] std::string toDecimal() const;

    /** @brief Return an owning big-endian byte copy. */
    [[nodiscard]] constexpr Bytes bytes() const noexcept
    {
        return m_bytes;
    }

    /** @brief Serialize a minimal lowercase RPC quantity; zero is 0x0. */
    [[nodiscard]] std::string toQuantity() const;

    /** @brief Add exactly or return overflow; operands remain unchanged. */
    [[nodiscard]] auto checkedAdd(const UInt256& other) const noexcept
        -> std::expected<UInt256, ArithmeticError>;

    /** @brief Subtract exactly or return underflow; operands remain unchanged. */
    [[nodiscard]] auto checkedSubtract(const UInt256& other) const noexcept
        -> std::expected<UInt256, ArithmeticError>;

    /** @brief Compare exact numeric values. */
    [[nodiscard]] bool operator==(const UInt256&) const noexcept = default;

private:
    Bytes m_bytes{};
};

}
