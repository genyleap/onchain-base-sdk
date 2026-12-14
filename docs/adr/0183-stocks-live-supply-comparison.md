# ADR-0183: Installed public Stocks supply comparison

- Date: 2026-12-14
- Base: 32dad70
- Engineering authority: efea260e0e1412bf476f5b90ec66551ec159e6af
- Status: GCC 16.2 installed RPC/HTTPS profile and standalone consumer PASS 5/5; public AAPLc comparison equal at provider-reported finalized block 70246282.

## Decision

Extend the standalone StocksRpc consumer with a separately opt-in HTTPS
integration. Keep the provider-neutral package check before importing Https.
Use a fixed AAPLc Base mainnet address and eight decimals, selected before any
API or RPC response, from the published Base assets list and separately
published Aave assessment:

- https://brand.base.org/assets
- https://governance.aave.com/t/tokenized-apple-inc-shares-aaplc-on-aave-base-assessments/25936/2
- https://docs.base.org/sdks/tokenized-stocks/api-reference/get-token-total-supply

Reviewed 2026-12-14. B20 is a native token implementation with an ERC-20
interface; the address/precision references are not independent consensus or
source-code provenance. The documented supply response is a normalized
JSON number of type double. Preserve the exact returned numeric lexeme
and do not silently round a fractional atomic value or infer precision
lost by the service. Do not apply the stock multiplier.

Use one public bounded GET at api.coinbase.com, explicit JSON media
validation, a provider-reported finalized Base block at mainnet.base.org,
and the installed five-read StocksRpc comparison session. One shared
45-second deadline, system TLS trust, fixed identity and expected
precision, no credentials, wallets, signing, trading, retries or fallback.
Report exact atomic amounts and equality/difference if representable.
A common API block anchor is not available, so equality is not proof of
synchronized accuracy and difference is not necessarily a service defect.

## Qualification

The existing Clang production tree lacked unrelated installed archives.
Reuse the existing GCC 16.2 production build with HTTPS explicitly enabled
and the project-local GCC runtime selected for the independent consumer.
Do not overlay a new CMake export onto a mixture of old/missing Clang
archives. No system installation or hosted CI. Record actual completion
and failure evidence separately; do not infer acceptance from a build
started or a test registered.

## Executed evidence

Existing GCC 16.2 Debug -g0 production build (BUILD_TESTING=OFF, RPC/HTTPS
on, other optional providers off) reconfigured, built and installed to the
existing project-local prefix. Session 729f3672-c394-4624-b22d-95db9b4f0087
exit 0, 289.730 s. Fresh standalone GCC 16.2 StocksRpc consumer configured
with explicit GCC runtime RPATH and approved host Boost/HTTPS prefixes;
56/56 build steps, CTest 5/5 (1.29 s), including the live test 1/1 (1.26 s).
Session 485161a1-3a19-478e-926d-d4d0aa9bd199 exit 0 (48.589 s).

Actual one public HTTPS GET and seven read-only RPC calls. Base mainnet
chain 8453, provider-reported finalized block 70246282, hash
0x7ba24dffb3a853832b2c60e0529d101c57e6abecde0653446b54d0bbbc955194,
precision 8, API reportedAtomic 731151641460, chainAtomic 731151641460,
comparison equal. No shared API block identity or independent consensus
proof. Pinned formatter/layout and diff check passed. No production source
change, fresh sanitizer, full SDK regression, independent B20 implementation
provenance, non-Linux or comprehensive manual authority audit claimed.
