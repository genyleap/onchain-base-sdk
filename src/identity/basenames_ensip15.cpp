module;

#include <algorithm>
#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <iterator>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

module onchain.identity.basenames.ensip15;

import onchain.crypto;
import onchain.identity.basenames;

namespace onchain::identity::basenames::ensip15 {

namespace {

using Point = std::uint32_t;

using Points = std::vector<Point>;

using Mask = std::array<std::uint64_t, 3>;

using crypto::Error;

constexpr std::size_t maximumRawBytes{128 * 1024};

constexpr Point hangulStart{0xac00};

constexpr Point hangulEnd{0xd7a4};

constexpr Point leadingStart{0x1100};

constexpr Point vowelStart{0x1161};

constexpr Point trailingStart{0x11a7};

struct Range final {
    Point first;
    Point last;
};

struct GroupRange final {
    Point first;
    Point last;
    Mask groups;
};

struct SequenceEntry final {
    Point point;
    std::size_t offset;
    std::size_t count;
};

struct Rank final {
    Point point;
    unsigned value;
};

struct Composition final {
    Point first;
    Point second;
    Point result;
};

struct Whole final {
    Point point;
    Mask alternatives;
};

struct EmojiNode final {
    std::size_t offset;
    std::size_t count;
    bool terminal;
};

struct EmojiEdge final {
    Point point;
    std::size_t next;
};

// Immutable generated data, not a public header or a foreign code dependency.
#include "ensip15_data.inc"

template <typename Entry>
auto findPoint(std::span<const Entry> entries, Point point) -> const Entry*
{
    const auto found = std::ranges::lower_bound(entries, point, {}, &Entry::point);
    return found != entries.end() && found->point == point ? &*found : nullptr;
}

template <typename Entry, std::size_t Size>
auto findRange(const Entry (&entries)[Size], Point point) -> const Entry*
{
    const auto found = std::ranges::lower_bound(entries, point, {}, &Entry::last);
    return found != std::end(entries) && found->first <= point ? &*found : nullptr;
}

auto groupsFor(Point point) -> Mask
{
    const auto* entry = findRange(groupRanges, point);
    return entry ? entry->groups : Mask{};
}

auto intersect(Mask left, const Mask& right) -> Mask
{
    for (std::size_t i{}; i < left.size(); ++i) {
        left[i] &= right[i];
    }
    return left;
}

bool emptyMask(const Mask& mask)
{
    return std::ranges::all_of(mask, [](auto word) {
        return word == 0;
    });
}

bool singleGroup(const Mask& mask)
{
    return std::popcount(mask[0]) + std::popcount(mask[1]) + std::popcount(mask[2]) == 1;
}

auto firstGroup(const Mask& mask) -> Mask
{
    Mask result{};
    for (std::size_t i{}; i < mask.size(); ++i) {
        if (mask[i] != 0) {
            result[i] = std::uint64_t{1} << std::countr_zero(mask[i]);
            break;
        }
    }
    return result;
}

auto decode(std::string_view text) -> std::expected<Points, Error>
{
    if (text.size() > maximumRawBytes) {
        return std::unexpected{Error::SizeLimit};
    }
    Points points;
    points.reserve(text.size());
    std::size_t index{};
    while (index < text.size()) {
        const auto lead = static_cast<unsigned char>(text[index++]);
        if (lead < 0x80u) {
            points.push_back(lead);
            continue;
        }
        Point point{};
        Point minimum{};
        std::size_t count{};
        if (lead >= 0xc2u && lead <= 0xdfu) {
            point = lead & 0x1fu;
            minimum = 0x80u;
            count = 1;
        } else if (lead >= 0xe0u && lead <= 0xefu) {
            point = lead & 0x0fu;
            minimum = 0x800u;
            count = 2;
        } else if (lead >= 0xf0u && lead <= 0xf4u) {
            point = lead & 0x07u;
            minimum = 0x10000u;
            count = 3;
        } else {
            return std::unexpected{Error::InvalidInput};
        }
        if (count > text.size() - index) {
            return std::unexpected{Error::InvalidInput};
        }
        for (std::size_t i{}; i < count; ++i) {
            const auto byte = static_cast<unsigned char>(text[index++]);
            if ((byte & 0xc0u) != 0x80u) {
                return std::unexpected{Error::InvalidInput};
            }
            point = (point << 6u) | (byte & 0x3fu);
        }
        if (point < minimum || point > 0x10ffffu || (point >= 0xd800u && point <= 0xdfffu)) {
            return std::unexpected{Error::InvalidInput};
        }
        points.push_back(point);
    }
    return points;
}

auto encode(std::span<const Point> points) -> std::expected<std::string, Error>
{
    std::string result;
    result.reserve(std::min(points.size(), maximumRawBytes));
    for (auto cp : points) {
        if (cp < 0x80u) {
            result.push_back(static_cast<char>(cp));
        } else if (cp < 0x800u) {
            result.push_back(static_cast<char>(0xc0u | (cp >> 6u)));
            result.push_back(static_cast<char>(0x80u | (cp & 0x3fu)));
        } else if (cp < 0x10000u) {
            result.push_back(static_cast<char>(0xe0u | (cp >> 12u)));
            result.push_back(static_cast<char>(0x80u | ((cp >> 6u) & 0x3fu)));
            result.push_back(static_cast<char>(0x80u | (cp & 0x3fu)));
        } else {
            result.push_back(static_cast<char>(0xf0u | (cp >> 18u)));
            result.push_back(static_cast<char>(0x80u | ((cp >> 12u) & 0x3fu)));
            result.push_back(static_cast<char>(0x80u | ((cp >> 6u) & 0x3fu)));
            result.push_back(static_cast<char>(0x80u | (cp & 0x3fu)));
        }
        if (result.size() > maximumRawBytes) {
            return std::unexpected{Error::SizeLimit};
        }
    }
    return result;
}

unsigned rank(Point cp)
{
    const auto* entry = findPoint(std::span<const Rank>{ranks}, cp);
    return entry ? entry->value : 0;
}

void appendDecomposed(Point cp, Points& output)
{
    if (cp >= hangulStart && cp < hangulEnd) {
        const auto index = cp - hangulStart;
        output.push_back(leadingStart + index / 588);
        output.push_back(vowelStart + (index % 588) / 28);
        if (index % 28 != 0) {
            output.push_back(trailingStart + index % 28);
        }
        return;
    }
    const auto* entry = findPoint(std::span<const SequenceEntry>{decompositions}, cp);
    if (!entry) {
        output.push_back(cp);
        return;
    }
    for (auto child : std::span{decompositionsValues}.subspan(entry->offset, entry->count)) {
        appendDecomposed(child, output);
    }
}

auto decompose(std::span<const Point> input) -> Points
{
    Points output;
    output.reserve(input.size());
    for (auto cp : input) {
        appendDecomposed(cp, output);
    }
    // Stable ordering only within runs of nonzero combining class.
    auto first = output.begin();
    while (first != output.end()) {
        if (rank(*first) == 0) {
            ++first;
        }
        const auto last = std::find_if(first, output.end(), [](auto cp) {
            return rank(cp) == 0;
        });
        if (last - first > 1) {
            std::stable_sort(first, last, [](auto a, auto b) {
                return rank(a) < rank(b);
            });
        }
        first = last;
    }
    return output;
}

auto composePair(Point a, Point b) -> std::optional<Point>
{
    if (a >= leadingStart && a < leadingStart + 19 && b >= vowelStart && b < vowelStart + 21) {
        return hangulStart + (a - leadingStart) * 588 + (b - vowelStart) * 28;
    }
    if (a >= hangulStart && a < hangulEnd && (a - hangulStart) % 28 == 0 && b > trailingStart &&
        b < trailingStart + 28) {
        return a + b - trailingStart;
    }
    const auto key = std::pair{a, b};
    const auto found = std::ranges::lower_bound(compositions, key, {}, [](const Composition& item) {
        return std::pair{item.first, item.second};
    });
    if (found != std::end(compositions) && found->first == a && found->second == b) {
        return found->result;
    }
    return std::nullopt;
}

auto compose(std::span<const Point> input) -> Points
{
    auto decomposed = decompose(input);
    Points output;
    output.reserve(decomposed.size());
    std::optional<std::size_t> starter;
    unsigned previousRank{};
    for (auto cp : decomposed) {
        const auto cc = rank(cp);
        if (starter && (previousRank == 0 || previousRank < cc)) {
            if (const auto combined = composePair(output[*starter], cp)) {
                output[*starter] = *combined;
                continue;
            }
        }
        if (cc == 0) {
            starter = output.size();
        }
        output.push_back(cp);
        previousRank = cc;
    }
    return output;
}

std::size_t emojiLength(std::span<const Point> input)
{
    std::size_t node{};
    std::size_t longest{};
    for (std::size_t i{}; i < input.size(); ++i) {
        const auto& current = emojiNodes[node];
        const auto children = std::span{emojiEdges}.subspan(current.offset, current.count);
        const auto* edge = findPoint(std::span<const EmojiEdge>{children}, input[i]);
        if (!edge) {
            break;
        }
        node = edge->next;
        if (emojiNodes[node].terminal) {
            longest = i + 1;
        }
    }
    return longest;
}

bool validNonspacing(std::span<const Point> input)
{
    const auto points = decompose(input);
    for (std::size_t i{}; i < points.size();) {
        if (!findRange(nonspacingRanges, points[i])) {
            ++i;
            continue;
        }
        std::array<Point, maximumNonspacing> marks{};
        std::size_t count{};
        while (i < points.size() && findRange(nonspacingRanges, points[i])) {
            const auto used = std::span{marks}.first(count);
            if (count == marks.size() || std::ranges::find(used, points[i]) != used.end()) {
                return false;
            }
            marks[count++] = points[i++];
        }
    }
    return true;
}

bool validWhole(std::span<const Point> input)
{
    std::optional<Mask> candidates;
    Mask shared{~std::uint64_t{}, ~std::uint64_t{}, ~std::uint64_t{}};
    for (auto cp : input) {
        const auto* entry = findPoint(std::span<const Whole>{wholeMasks}, cp);
        if (entry) {
            candidates =
                candidates ? intersect(*candidates, entry->alternatives) : entry->alternatives;
            if (emptyMask(*candidates)) {
                return true;
            }
        } else {
            const auto groups = groupsFor(cp);
            if (singleGroup(groups)) {
                return true;
            }
            shared = intersect(shared, groups);
        }
    }
    return !candidates || emptyMask(intersect(*candidates, shared));
}

auto normalizeLabel(std::span<const Point> input) -> std::expected<Points, Error>
{
    Points normalized;
    Points text;
    Points pending;
    bool hasEmoji{};
    const auto flush = [&] {
        if (pending.empty()) {
            return true;
        }
        auto cps = compose(pending);
        if (cps.empty() || findRange(markRanges, cps.front())) {
            return false;
        }
        text.insert(text.end(), cps.begin(), cps.end());
        normalized.insert(normalized.end(), cps.begin(), cps.end());
        pending.clear();
        return true;
    };
    for (std::size_t i{}; i < input.size();) {
        const auto length = emojiLength(input.subspan(i));
        if (length != 0) {
            if (!flush()) {
                return std::unexpected{Error::InvalidInput};
            }
            for (auto cp : input.subspan(i, length)) {
                if (cp != 0xfe0fu) {
                    normalized.push_back(cp);
                }
            }
            i += length;
            hasEmoji = true;
            continue;
        }
        const auto cp = input[i++];
        if (findRange(validRanges, cp)) {
            pending.push_back(cp);
        } else if (const auto* mapping = findPoint(std::span<const SequenceEntry>{mappings}, cp)) {
            const auto mapped = std::span{mappingsValues}.subspan(mapping->offset, mapping->count);
            pending.insert(pending.end(), mapped.begin(), mapped.end());
        } else if (!findRange(ignoredRanges, cp)) {
            return std::unexpected{Error::InvalidInput};
        }
    }
    if (!flush() || normalized.empty()) {
        return std::unexpected{Error::InvalidInput};
    }
    bool leadingUnderscores{true};
    for (auto cp : normalized) {
        if (cp == 0x5fu && !leadingUnderscores) {
            return std::unexpected{Error::InvalidInput};
        }
        if (cp != 0x5fu) {
            leadingUnderscores = false;
        }
    }
    if (!hasEmoji && std::ranges::all_of(normalized, [](auto cp) {
            return cp < 0x80u;
        })) {
        if (normalized.size() >= 4 && normalized[2] == 0x2du && normalized[3] == 0x2du) {
            return std::unexpected{Error::InvalidInput};
        }
        return normalized;
    }
    if (text.empty()) {
        return normalized;
    }
    bool previousFenced{true};
    for (auto cp : normalized) {
        const bool fenced = findRange(fencedRanges, cp) != nullptr;
        if (fenced && previousFenced) {
            return std::unexpected{Error::InvalidInput};
        }
        previousFenced = fenced;
    }
    if (previousFenced) {
        return std::unexpected{Error::InvalidInput};
    }
    Mask groups = groupsFor(text.front());
    for (auto cp : text) {
        groups = intersect(groups, groupsFor(cp));
        if (emptyMask(groups)) {
            return std::unexpected{Error::InvalidInput};
        }
    }
    if ((!emptyMask(intersect(firstGroup(groups), checkedMarks)) && !validNonspacing(text)) ||
        !validWhole(text)) {
        return std::unexpected{Error::InvalidInput};
    }
    return normalized;
}

class RawNormalizer final : public NameNormalizer {
public:
    [[nodiscard]] auto normalize(std::string_view name) const
        -> std::expected<std::string, Error> override
    {
        return normalizeRawEns(name);
    }
};

}

auto normalizeCanonical(std::string_view text, bool composed) -> std::expected<std::string, Error>
{
    const auto points = decode(text);
    if (!points) {
        return std::unexpected{points.error()};
    }
    return encode(composed ? compose(*points) : decompose(*points));
}

auto normalizeRawEns(std::string_view name) -> std::expected<std::string, Error>
{
    const auto points = decode(name);
    if (!points) {
        return std::unexpected{points.error()};
    }
    if (points->empty()) {
        return std::string{};
    }
    Points normalized;
    auto remaining = std::span<const Point>{*points};
    while (true) {
        const auto stop = std::ranges::find(remaining, Point{0x2e});
        const auto count = static_cast<std::size_t>(stop - remaining.begin());
        const auto label = normalizeLabel(remaining.first(count));
        if (!label) {
            return std::unexpected{label.error()};
        }
        normalized.insert(normalized.end(), label->begin(), label->end());
        if (stop == remaining.end()) {
            return encode(normalized);
        }
        normalized.push_back(0x2e);
        remaining = remaining.subspan(count + 1);
    }
}

auto NativeEnsNormalizer::normalize(std::string_view name) const
    -> std::expected<std::string, crypto::Error>
{
    const RawNormalizer raw;
    return normalizeUtf8Name(name, raw);
}

}
