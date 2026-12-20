// Test-only fixture; included after the consumer's module imports and aliases.
// Public synthetic fixture: independently calculated EIP-712 digest and
// disposable offline ECDSA test signature. Expired Unix time, fictional token
// and recipient. No private key retained, signer invoked, or network access.
constexpr crypto::Signature::Bytes compact{0xd6, 0xe2, 0x5b, 0x5a, 0x43, 0x76, 0x7b, 0x3a, 0x10, 0xe3, 0x51, 0x74, 0x85, 0x7d, 0x1e, 0x14, 0x8d, 0xf2,
    0xeb, 0xa4, 0x02, 0xbc, 0x58, 0x0b, 0xa1, 0x47, 0x02, 0xc6, 0x1f, 0xbe, 0xea, 0x55, 0x09, 0xa0, 0x8b, 0x2e, 0xd3, 0x1f, 0x95, 0x85, 0xf8, 0x26,
    0x9b, 0x09, 0xe0, 0x1d, 0x93, 0x41, 0x68, 0x75, 0x6e, 0xc6, 0x6b, 0xb8, 0xaa, 0xb4, 0xf5, 0xb6, 0x70, 0x4e, 0x45, 0x22, 0x43, 0xa9};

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
