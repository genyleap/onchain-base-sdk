# P09 — Wallet and platform adapters development exit review

Date: 2026-12-12. Authority: efea260e0e1412bf476f5b90ec66551ec159e6af.
Reviewed base revision: 2a6f31b2ccead94788d01e0bef5d4106968c3fd6 plus the
source-built Qt external signer increment. P09 remains in progress.

| Criterion | Evidence / state |
|---|---|
| Explicit external signer, immutable approval, verified recovered address | ADR-0025; P03 accepted; reused without public API modification |
| Optional Qt signer module | ADR-0070; Linux x86_64 Qt 6.12.1/Clang 23.1.6 installed-SDK source build; normal and ASan/UBSan 12/12 each, exact public fixture and failure cases |
| Core independence | Adapter-only standalone build against default installed SDK prefix, no concrete crypto, RPC, transport or journal discovered; actual P1689 import sets verified; root lexical graph PASS |
| External asynchronous lifecycle | Development candidate PASS: single-use caller-driven AsyncSession, pre/post handoff validation, UUID correlation, terminal cancellation and unknown outcomes, actual Qt event-loop reply delivery, 17 new cases; 29/29 normal and ASan/UBSan including synchronous regressions. No worker or live external wallet integration |
| Optional adapter package export | NOT VERIFIED; source build and build-tree alias only |
| Android | NOT VERIFIED; inspected local Qt installation contains no Android target; no Android SDK/NDK in inspected standard paths |
| iOS | NOT VERIFIED; Linux host, no xcrun in inspected path, no Apple toolchain execution |
| WASM | NOT VERIFIED; Qt 6.12.1 wasm_singlethread kit present, Emscripten executable/SDK not found in inspected paths; no configure/build/runtime evidence |
| Production security | NOT VERIFIED; custody and authorization external, no provider provenance, LeakSanitizer or platform release sign-off implied |

Next: independently package/import the optional Qt module and qualify
available native/mobile/WASM toolchains
without silently falling back or installing unauthorized dependencies. Keep
unsupported profiles explicit; no key custody, production wallet or public
write. P05 executable ERC-8021 interoperability remains blocked independently.
P09 counts 0/1; overall remains 6/12 (50%).
