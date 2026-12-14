#include <array>
#include <cstddef>
#include <expected>
#include <string>
#include <string_view>
#include <utility>

import onchain.crypto;
import onchain.identity.basenames;
import onchain.identity.basenames.ensip15.candidate;

namespace onchain::test::ensip15 {

auto callCount() noexcept -> std::size_t;

auto outstanding() noexcept -> std::size_t;

}

int main()
{
    namespace names = onchain::identity::basenames;
    namespace fixture = onchain::test::ensip15;
    using onchain::crypto::Error;

    const names::ZigEnsNormalizer normalizer;
    if (normalizer.normalize("") != std::expected<std::string, Error>{std::string{}} ||
        normalizer.normalize(std::string_view{"a\0b", 3}) || normalizer.normalize("\xc0\x80") ||
        normalizer.normalize(std::string(256, 'a')) || fixture::callCount() != 0) {
        return 1;
    }
    const std::string source{"Nick.ETH-extra"};
    const auto normalized = normalizer.normalize(std::string_view{source}.substr(0, 8));
    if (!normalized || *normalized != "nick.eth" || fixture::outstanding() != 0 ||
        fixture::callCount() != 1) {
        return 2;
    }
    const auto throughSdk = names::normalizeUtf8Name("Nick.ETH", normalizer);
    if (!throughSdk || *throughSdk != "nick.eth" || fixture::callCount() != 2) {
        return 3;
    }
    const std::array cases{
        std::pair{"mixed", Error::InvalidInput},
        std::pair{"oom", Error::ProviderFailure},
        std::pair{"unknown", Error::ProviderFailure},
        std::pair{"oversize", Error::SizeLimit},
        std::pair{"badutf8", Error::ProviderFailure},
        std::pair{"longlabel", Error::SizeLimit},
        std::pair{"null", Error::ProviderFailure},
        std::pair{"empty", Error::ProviderFailure}};
    for (const auto& [input, expected] : cases) {
        const auto result = normalizer.normalize(input);
        if (result || result.error() != expected || fixture::outstanding() != 0) {
            return 4;
        }
    }
    return fixture::callCount() == 10 && *normalized == "nick.eth" ? 0 : 5;
}
