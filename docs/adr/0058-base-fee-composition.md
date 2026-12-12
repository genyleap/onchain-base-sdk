# ADR-0058: Exact Base fee composition

- Status: Accepted for functional development increment
- Date: 2026-12-12
- Scope: P05 passive fee arithmetic

## Decision

Introduce `onchain.base.fees` / `OnchainBaseSdk::BaseFees` as a portable C++26 module under `src/base`, depending only on Core. Compose gas units multiplied by price per gas, plus explicitly supplied L1 data and operator fees, into an exact wei breakdown. The operator fee is an explicit input, including zero when appropriate; no chain upgrade inference or default fee policy is implied.

Multiply two UInt256 values using bounded base-256 schoolbook multiplication in a 64-limb scratch array, with exact carry propagation and overflow rejection before narrowing to 256 bits. Checked additions distinguish total overflow from execution fee overflow. No floating point, external dependency, implicit network I/O, transaction authorization, or claim of an upper bound.

## References and scope

- https://www.base.org/payments (Base execution and L1 security fees)
- https://specs.optimism.io/protocol/isthmus/predeploys.html (operator fee oracle)
- https://specs.optimism.io/protocol/isthmus/exec-engine.html (operator fee semantics)

Caller-provided values must be appropriate to the relevant chain, fork and block. Later increments will prepare versioned oracle calls and validate read-only observations; this increment is not a live estimation API and does not infer actual fees from receipt data.

## Verification

Server Linux Clang 23 baseline 47/47, installed independent consumer 22/22, ASan/UBSan SDK 47/47 (detect_leaks=0), lexical/actual/negative architecture checks and install passed. Golden arithmetic, zero, maximum, product overflow, addition overflow, and full-width carry vectors are covered. No new native desktop or independent formatting qualification.
