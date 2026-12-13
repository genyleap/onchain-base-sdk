# ADR-0152: Caller-driven primary-name acquisition session

- Date: 2026-12-13
- Base: 07e9aeb
- Engineering authority: efea260e0e1412bf476f5b90ec66551ec159e6af
- Status: Implemented and locally verified; installed Clang and targeted ASan/UBSan pass. Independent installed restricted-ASCII EVM and ordinary GCC 16.2 tests pass. Live deployment, installed GCC and concrete ENSIP-15 qualification remain open.

## Decision

Compose four existing ReadSession instances sequentially in PrimaryNameSession. Explicitly select restricted ASCII, extended ASCII or a borrowed NameNormalizer. Borrow the client exclusively and providers for the session lifetime; serialize callback delivery and advance; drain accepted I/O after destruction. All reads use the same absolute deadline, cancellation token and block identity. Each child checks chain, EIP-1898 call and block height/hash; the final correlation rechecks all observation relationships. At most twelve requests. No implicit normalization, retries, fallback, signing, submission or independent identity/deployment proof. Preserve structured read and confirmation failures separately; terminal state on failure or exception. Provider must be deterministic during the session. No new module or dependency edge.

## Normalizer candidate review

ENSIP-15 reference (https://docs.ens.domains/ensip/15/) and https://github.com/adraffy/ens-normalize.js describe a dedicated normalization algorithm and corpus. Native candidates https://github.com/evmts/z-ens-normalize (Zig, C ABI) and https://github.com/sevenzing/ens-normalize-rs (Rust) are potential optional integrations, not qualified dependencies. Upstream claims alone do not establish SDK conformance. A native candidate needs immutable source/data pins, license/notice and dependency review, approved toolchain, independent corpus and SDK byte-budget adaptation, ownership/error/lifetime and sanitizer/platform evidence. No candidate was fetched, built or adopted; no host provisioning or JavaScript runtime requirement. Full concrete ENSIP-15 remains open.

## Verification

V3 additive API. Scripted transport tests cover all three profiles, exact twelve request bodies, record absence, invalid name, changed final block, mismatched address, cancellation, terminal behavior, invalid profile and drain after destruction. See VERIFICATION.md for observed results. Independent EVM integration of the composed restricted-ASCII session now passes. Live resolver and concrete normalization remain open.
