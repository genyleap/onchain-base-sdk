module;

#include <cstdint>
#include <expected>
#include <string>
#include <string_view>
#include <type_traits>

#include <z_ens_normalize.h>

module onchain.identity.basenames.ensip15.candidate;

namespace onchain::identity::basenames {

namespace {

/** @brief Own exactly one result from the selected C ABI. */
class ResultOwner final {
public:
    explicit ResultOwner(ZensResult value) noexcept : m_value{value}
    {
    }

    ~ResultOwner()
    {
        zens_free(m_value);
    }

    ResultOwner(const ResultOwner&) = delete;
    auto operator=(const ResultOwner&) -> ResultOwner& = delete;

    [[nodiscard]] auto value() const noexcept -> const ZensResult&
    {
        return m_value;
    }

private:
    ZensResult m_value;
};

auto failure(std::int32_t status) noexcept -> crypto::Error
{
    switch (status) {
    case ZENS_ERROR_INVALID_UTF8:
    case ZENS_ERROR_INVALID_LABEL_EXTENSION:
    case ZENS_ERROR_ILLEGAL_MIXTURE:
    case ZENS_ERROR_WHOLE_CONFUSABLE:
    case ZENS_ERROR_LEADING_UNDERSCORE:
    case ZENS_ERROR_FENCED_LEADING:
    case ZENS_ERROR_FENCED_ADJACENT:
    case ZENS_ERROR_FENCED_TRAILING:
    case ZENS_ERROR_DISALLOWED_CHARACTER:
    case ZENS_ERROR_EMPTY_LABEL:
    case ZENS_ERROR_CM_LEADING:
    case ZENS_ERROR_CM_AFTER_EMOJI:
    case ZENS_ERROR_NSM_DUPLICATE:
    case ZENS_ERROR_NSM_EXCESSIVE:
        return crypto::Error::InvalidInput;
    default:
        return crypto::Error::ProviderFailure;
    }
}

/** @brief Private foreign-call implementation used only behind SDK validation. */
class RawNormalizer final : public NameNormalizer {
public:
    [[nodiscard]] auto normalize(std::string_view name) const
        -> std::expected<std::string, crypto::Error> override
    {
        // The outer normalizeUtf8Name rejects malformed/big input and handles
        // the empty root. Never pass zero length (the ABI treats it as strlen).
        if (name.empty() || name.size() > maximumNameSize) {
            return std::unexpected{crypto::Error::InvalidInput};
        }
        static_assert(std::is_same_v<std::uint8_t, unsigned char>);
        const ResultOwner owned{
            zens_normalize(reinterpret_cast<const std::uint8_t*>(name.data()), name.size())};
        const auto& result = owned.value();
        if (result.error_code != ZENS_SUCCESS) {
            if (result.data != nullptr || result.len != 0) {
                return std::unexpected{crypto::Error::ProviderFailure};
            }
            return std::unexpected{failure(result.error_code)};
        }
        if (result.len > maximumNameSize) {
            return std::unexpected{crypto::Error::SizeLimit};
        }
        if (result.len == 0 || result.data == nullptr) {
            return std::unexpected{crypto::Error::ProviderFailure};
        }
        return std::string{reinterpret_cast<const char*>(result.data), result.len};
    }
};

}

auto ZigEnsNormalizer::normalize(std::string_view name) const
    -> std::expected<std::string, crypto::Error>
{
    const RawNormalizer raw;
    return normalizeUtf8Name(name, raw);
}

}
