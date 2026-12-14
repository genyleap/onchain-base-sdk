#include <algorithm>
#include <cstdint>
#include <cstddef>
#include <new>
#include <string_view>

#include <z_ens_normalize.h>

namespace {

std::size_t calls{};

std::size_t allocations{};

auto bytes(std::string_view value) -> ZensResult
{
    auto* data = new (std::nothrow) std::uint8_t[value.size()];
    if (!data) {
        return {nullptr, 0, ZENS_ERROR_OUT_OF_MEMORY};
    }
    std::ranges::copy(value, data);
    ++allocations;
    return {data, value.size(), ZENS_SUCCESS};
}

}

extern "C" ZensResult zens_normalize(const std::uint8_t* input, std::size_t size)
{
    ++calls;
    if (!input || size == 0) {
        return {nullptr, 0, ZENS_ERROR_UNKNOWN};
    }
    const std::string_view name{reinterpret_cast<const char*>(input), size};
    if (name == "Nick.ETH" || name == "nick.eth") {
        return bytes("nick.eth");
    }
    if (name == "oom") {
        return {nullptr, 0, ZENS_ERROR_OUT_OF_MEMORY};
    }
    if (name == "unknown") {
        return {nullptr, 0, 42};
    }
    if (name == "oversize") {
        constexpr char output[256]{};
        return bytes({output, sizeof(output)});
    }
    if (name == "badutf8") {
        return bytes("\xff");
    }
    if (name == "longlabel") {
        return bytes("aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa");
    }
    if (name == "null") {
        return {nullptr, 4, ZENS_SUCCESS};
    }
    if (name == "empty") {
        return {nullptr, 0, ZENS_SUCCESS};
    }
    return {nullptr, 0, ZENS_ERROR_ILLEGAL_MIXTURE};
}

extern "C" void zens_free(ZensResult result)
{
    if (result.data) {
        delete[] result.data;
        --allocations;
    }
}

namespace onchain::test::ensip15 {

auto callCount() noexcept -> std::size_t
{
    return calls;
}

auto outstanding() noexcept -> std::size_t
{
    return allocations;
}

}
