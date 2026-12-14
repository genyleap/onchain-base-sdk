#include <algorithm>
#include <array>
#include <chrono>
#include <cstddef>
#include <cstdlib>
#include <expected>
#include <print>
#include <string>
#include <string_view>
#include <thread>

import onchain.identity.basenames.ensip15;

namespace {

namespace ens = onchain::identity::basenames::ensip15;

using Clock = std::chrono::steady_clock;

constexpr std::size_t samples{15};

constexpr std::size_t iterations{2000};

struct Fixture final {
    std::string_view input;
    std::string_view expected;
};

constexpr std::array fixtures{
    Fixture{"EXAMPLE.BASE.ETH", "example.base.eth"},
    Fixture{"e\xcc\x81.base.eth", "\xc3\xa9.base.eth"},
    Fixture{"\xe7\x8c\xab.base.eth", "\xe7\x8c\xab.base.eth"},
    Fixture{"\xf0\x9f\x98\x80.base.eth", "\xf0\x9f\x98\x80.base.eth"},
    Fixture{"\xe2\x9d\xa4\xef\xb8\x8f.eth", "\xe2\x9d\xa4.eth"},
};

void require(bool condition)
{
    if (!condition) {
        std::abort();
    }
}

void checkOne(const ens::NativeEnsNormalizer& normalizer, const Fixture& fixture)
{
    const auto result = normalizer.normalize(fixture.input);
    require(result && *result == fixture.expected);
}

void batch(const ens::NativeEnsNormalizer& normalizer)
{
    for (std::size_t i{}; i < iterations; ++i) {
        for (const auto& fixture : fixtures) {
            checkOne(normalizer, fixture);
        }
    }
}

void measure(std::size_t workers)
{
    const ens::NativeEnsNormalizer normalizer;
    std::array<double, samples> timings{};
    for (std::size_t sample{}; sample < samples + 2; ++sample) {
        const auto start = Clock::now();
        if (workers == 1) {
            batch(normalizer);
        } else {
            std::jthread second{[&normalizer] {
                batch(normalizer);
            }};
            batch(normalizer);
            second.join();
        }
        const auto elapsed = Clock::now() - start;
        if (sample >= 2) {
            timings[sample - 2] = std::chrono::duration<double, std::nano>{elapsed}.count() /
                                  static_cast<double>(workers * iterations * fixtures.size());
        }
    }
    std::ranges::sort(timings);
    std::println(
        "workers={}, operations_per_batch={}, min/median/max_ns={:.1f}/{:.1f}/{:.1f}",
        workers,
        workers * iterations * fixtures.size(),
        timings.front(),
        timings[samples / 2],
        timings.back());
}

}

int main()
{
    const ens::NativeEnsNormalizer normalizer;
    const auto start = Clock::now();
    checkOne(normalizer, fixtures.front());
    std::println(
        "first_call_ns={:.1f}",
        std::chrono::duration<double, std::nano>{Clock::now() - start}.count());
    measure(1);
    measure(2);
}
