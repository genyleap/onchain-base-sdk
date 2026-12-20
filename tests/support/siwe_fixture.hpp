// Test-only expired synthetic message; no private key is retained.
// Include after module imports and local aliases.

constexpr std::string_view fixtureAddress{"0xEF5efa8a961E92B458C2Efb46D166aFae365C6F8"};
constexpr std::string_view fixtureLowerAddress{"0xef5efa8a961e92b458c2efb46d166afae365c6f8"};
constexpr std::string_view fixture{"example.invalid wants you to sign in with your Ethereum account:\n"
                                   "0xEF5efa8a961E92B458C2Efb46D166aFae365C6F8\n\n\n"
                                   "URI: https://example.invalid/login\n"
                                   "Version: 1\n"
                                   "Chain ID: 84532\n"
                                   "Nonce: Fixture123\n"
                                   "Issued At: 2024-02-29T00:00:00Z\n"
                                   "Expiration Time: 2024-02-29T00:05:00Z"};
constexpr std::string_view fixtureDigest{"0x06f88d63538c8f906d75ab8de9478161cd7e32ab92b175041a84dfa350098552"};
constexpr std::string_view fixtureChecksum{
    "0x9a9100b1203d59d3afdff279394c11b511c6d287a1e98eee804d812d6070c3d2"};
constexpr std::string_view fixturePublicHash{
    "0x8211ff68b1492a6915e239bbef5efa8a961e92b458c2efb46d166afae365c6f8"};
constexpr std::string_view fixturePublicKey{
    "04937f5fbd821f5ee173c1f022d61a811d74b717bbd080a95b293323e4de0f54ed"
    "26fcee3b3491e493c7df36ac04634702a0f9d3478fbfc36718b78e73d4dee02c"};
constexpr std::string_view fixtureCompact{"560c692a942b428ca264a8f35e62e8319f485300d857b0093bdae429117e35123a"
                                          "6dbb1180ba7bad40bc86fa4085db6c2ef14706fe8a4d8e538895641c99c37d"};
constexpr std::uint8_t fixtureParity{1};
static_assert(fixture.size() == 259);
static_assert(fixtureCompact.size() == 128);
static_assert(fixturePublicKey.size() == 130);

template <std::size_t Size>
auto fixtureBytes(std::string_view text) -> std::array<std::uint8_t, Size>
{
    // All callers pass fixed test literals of exactly 2 * Size hex digits.
    std::array<std::uint8_t, Size> result{};
    const auto nibble = [](char value) {
        return value <= '9' ? value - '0' : value - 'a' + 10;
    };
    for (std::size_t index{}; index < result.size(); ++index) {
        result[index] = static_cast<std::uint8_t>(nibble(text[index * 2]) * 16 + nibble(text[index * 2 + 1]));
    }
    return result;
}

auto policy() -> siwe::Policy
{
    return {.account = *core::Address::fromHex(fixtureAddress),
        .chainId = *core::UInt256::fromDecimal("84532"),
        .domain = "example.invalid",
        .uri = "https://example.invalid/login",
        .nonce = "Fixture123",
        .now = time::sys_days{time::year{2024} / 2 / 29} + time::minutes{1},
        .maximumLifetime = time::minutes{5}};
}

[[maybe_unused]] std::string changed(std::string_view before, std::string_view after)
{
    std::string result{fixture};
    const auto position = result.find(before);
    if (position != std::string::npos) {
        result.replace(position, before.size(), after);
    }
    return result;
}
