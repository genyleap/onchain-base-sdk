// Test-only fixture; included after the consumer's module imports and aliases.
// Public synthetic fixture: independently calculated EIP-712 digest and
// disposable offline ECDSA test signature. Expired Unix time, fictional token
// and recipient. No private key retained, signer invoked, or network access.
// clang-format off: preserve byte-table rows.
constexpr crypto::Signature::Bytes compact {
    0xD6, 0xE2, 0x5B, 0x5A, 0x43, 0x76, 0x7B, 0x3A,
    0x10, 0xE3, 0x51, 0x74, 0x85, 0x7D, 0x1E, 0x14,
    0x8D, 0xF2, 0xEB, 0xA4, 0x02, 0xBC, 0x58, 0x0B,
    0xA1, 0x47, 0x02, 0xC6, 0x1F, 0xBE, 0xEA, 0x55,
    0x09, 0xA0, 0x8B, 0x2E, 0xD3, 0x1F, 0x95, 0x85,
    0xF8, 0x26, 0x9B, 0x09, 0xE0, 0x1D, 0x93, 0x41,
    0x68, 0x75, 0x6E, 0xC6, 0x6B, 0xB8, 0xAA, 0xB4,
    0xF5, 0xB6, 0x70, 0x4E, 0x45, 0x22, 0x43, 0xA9,
};
// clang-format on

approval::Policy policy()
{
    return {
        .authorization = {.requirement = {.chainId = *core::UInt256::fromDecimal("84532"),
                              .asset = *core::Address::fromHex("0x0000000000000000000000000000000000000011"),
                              .recipient =
                                  *core::Address::fromHex("0x0000000000000000000000000000000000000022"),
                              .maximumAmount = *core::UInt256::fromDecimal("10000"),
                              .maximumTimeoutSeconds = 60,
                              .resource = "https://example.invalid/test",
                              .domainName = "Fixture Token",
                              .domainVersion = "1"},
            .expectedPayer = *core::Address::fromHex("0xc681fe3625bd62461e1140977ef9e0030920af1a"),
            .nowUnixSeconds = 1000,
            .maximumBackdateSeconds = 40},
        .maximumObservationAgeSeconds = 10};
}

approval::Observation observation(const approval::Policy& constraints)
{
    return {.chainId = constraints.authorization.requirement.chainId,
        .blockNumber = 42,
        .blockHash =
            *core::Hash256::fromHex("0x0000000000000000000000000000000000000000000000000000000000000002"),
        .blockUnixSeconds = 998,
        .asset = constraints.authorization.requirement.asset,
        .payer = constraints.authorization.expectedPayer,
        .nonce = *core::Hash256::fromHex("0x0000000000000000000000000000000000000000000000000000000000000001"),
        .domainSeparator =
            *core::Hash256::fromHex("0xbaad5974b639d841acde14362d8fc69838e59541debe3d6c10f3191198fe3098"),
        .nonceState = approval::NonceState::Unused};
}

std::expected<approval::Review, approval::Failure> reviewed(const approval::Policy& constraints,
    const approval::Observation& observed, const crypto::KeccakProvider& keccak, const core::UInt256& amount)
{
    const auto& r = constraints.authorization.requirement;
    const auto prepared = auth::PreparedAuthorization::capture({.chainId = r.chainId,
                                                                   .asset = r.asset,
                                                                   .recipient = r.recipient,
                                                                   .amount = amount,
                                                                   .maxTimeoutSeconds = r.maximumTimeoutSeconds,
                                                                   .resource = std::string{r.resource},
                                                                   .domainName = std::string{r.domainName},
                                                                   .domainVersion = std::string{r.domainVersion}},
        {.payer = constraints.authorization.expectedPayer, .nonce = observed.nonce, .validAfter = 970, .validBefore = 1060},
        constraints.authorization);
    if (!prepared) {
        return std::unexpected{approval::Failure{prepared.error()}};
    }
    return approval::Review::capture(*prepared, observed, constraints, keccak);
}
