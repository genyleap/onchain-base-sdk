#include <expected>
#include <string>
#include <string_view>

import onchain.crypto;
import onchain.identity.basenames;
import onchain.identity.basenames.ensip15;

int main()
{
    namespace names = onchain::identity::basenames;
    using onchain::crypto::Error;
    const names::ensip15::NativeEnsNormalizer normalizer;
    const auto root = normalizer.normalize("");
    const auto ascii = normalizer.normalize("EXAMPLE.BASE.ETH");
    const auto accent = normalizer.normalize("e\xcc\x81");
    const auto emoji = normalizer.normalize("\xe2\x9d\xa4\xef\xb8\x8f");
    if (!root || !root->empty() || !ascii || *ascii != "example.base.eth" || !accent ||
        *accent != "\xc3\xa9" || !emoji || *emoji != "\xe2\x9d\xa4") {
        return 1;
    }
    for (const auto invalid :
         {std::string_view{"\xc0\x80"},
          std::string_view{"\xed\xa0\x80"},
          std::string_view{"\xf4\x90\x80\x80"},
          std::string_view{"a\0b", 3},
          std::string_view{"a..b"},
          std::string_view{"a_b"},
          std::string_view{"xn--abc"}}) {
        const auto result = normalizer.normalize(invalid);
        if (result || result.error() != Error::InvalidInput) {
            return 2;
        }
    }
    for (const auto& oversized : {std::string(64, 'a'), std::string(256, 'a')}) {
        const auto result = normalizer.normalize(oversized);
        if (result || result.error() != Error::SizeLimit) {
            return 3;
        }
    }
    return 0;
}
