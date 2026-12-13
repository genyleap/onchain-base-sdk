# ADR-0121: Exact Base Earn vault details and metrics

- Date: 2026-12-13
- Status: Implemented; live API and onchain provenance remain open.
- Base: 8db385f3775f68e5c2da238751c08161215ec5a4.

## Decision

Official Base Earn List Vaults and Get Vault documentation reviewed 2026-12-13:
- https://docs.base.org/sdks/base-earn/api-reference/list-vaults
- https://docs.base.org/sdks/base-earn/api-reference/get-vault

Add decodeVault(status, body, VaultPolicy) as an additive passive projection. Require the independently selected ID, provider, vault address, asset/share addresses and both token decimal counts to match. Reuse existing strict discovery decoder and preserve the existing catalog ABI and behavior. A reported detail is not an authenticated observation or approved deployment.

Model four optional APY windows, exact signed 32-bit integer basis points, and checked base-plus-reward equality using a wider integer. Preserve optional UTC timestamps using the restricted whole-second Gregorian calendar profile. Retain USD TVL decimal strings without floating point or exponent conversion, bounded to 79 characters. Underlying TVL, share price, total assets and supply are canonical unsigned decimal UInt256 values; no scaling or unit conversion. Share price uses asset atomic units per whole share; total supply uses share atomic units. Missing fields remain unknown. Reject malformed present values and reject Morpho-only supply/asset totals on Upshift. Ignore unprojected incentive and fee information. This is a restricted local schema, not the full service schema. Catalog metrics remain unprojected in this additive increment.

No current yield assertion, recommendation, network dispatch, signer, transaction preparation or external dependency. Caller owns request/response association, freshness, service trust and independent onchain verification.

## Evidence

Synthetic tests cover owned values, zero versus missing, negative and zero APY, sum and overflow checks, timestamp calendar/format, exact decimal strings, UInt256 overflow, wrong identity and provider-specific totals. Clang 23 RPC+Keccak full build/CTest 190/190, actual architecture and installation, installed Earn consumer 6/6 PASS, session 661583ad-cf82-4c25-82de-07c8f4bbb39d exit 0. Pinned formatter/layout passed. See VERIFICATION.md for final evidence.

Targeted ASan/UBSan 6/6 PASS, session 07e19f85-61cc-4a3b-bb5c-1ca4f442d099 exit 0; leak detection disabled. Lexical architecture and diff checks passed.
