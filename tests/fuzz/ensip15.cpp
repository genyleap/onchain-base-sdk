#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <expected>
#include <string>
#include <string_view>

import onchain.identity.basenames;
import onchain.identity.basenames.ensip15;

namespace {

namespace names = onchain::identity::basenames;

namespace ens = names::ensip15;

void require(bool condition)
{
    if (!condition) {
        std::abort();
    }
}

void checkCanonical(std::string_view input)
{
    const auto nfc = ens::normalizeCanonical(input, true);
    const auto nfd = ens::normalizeCanonical(input, false);
    require(nfc.has_value() == nfd.has_value());
    if (nfc && nfd) {
        require(ens::normalizeCanonical(*nfc, true) == nfc);
        require(ens::normalizeCanonical(*nfd, false) == nfd);
        require(ens::normalizeCanonical(*nfc, false) == nfd);
        require(ens::normalizeCanonical(*nfd, true) == nfc);
    }
}

void checkName(std::string_view input)
{
    const auto raw = ens::normalizeRawEns(input);
    if (raw) {
        require(ens::normalizeRawEns(*raw) == raw);
    }
    const ens::NativeEnsNormalizer normalizer;
    const auto bounded = normalizer.normalize(input);
    if (bounded) {
        require(raw && *raw == *bounded);
        require(input.size() <= names::maximumNameSize);
        require(bounded->size() <= names::maximumNameSize);
        require(normalizer.normalize(*bounded) == bounded);
        auto rest = std::string_view{*bounded};
        while (!rest.empty()) {
            const auto dot = rest.find('.');
            const auto label = rest.substr(0, dot);
            require(!label.empty() && label.size() <= names::maximumLabelSize);
            if (dot == std::string_view::npos) {
                break;
            }
            rest.remove_prefix(dot + 1);
            require(!rest.empty());
        }
    }
}

}

extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size)
{
    if (size > 4096) {
        return 0;
    }
    const auto input = size == 0 ? std::string_view{}
                                 : std::string_view{reinterpret_cast<const char*>(data), size};
    checkCanonical(input);
    checkName(input);
    return 0;
}
