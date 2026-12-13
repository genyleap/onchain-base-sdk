# ADR-0112: Explicit restricted ASCII normalization and deployment reference

- Date: 2026-12-13
- Status: Implemented; live deployment and full ENSIP-15 qualification remain open.
- Base: 1e8e5786029ce50fbba1b25b5a245c211533fdcc.

## Decision

Add normalizeAsciiName to the existing Basenames module. It is an explicit, bounded, owning conversion of ASCII A-Z to a-z followed by the existing strict label validator. It leaves digits, lowercase letters and separators unchanged; the root is empty. Reject all other bytes, empty labels, and excess size; do not trim whitespace or decode punycode. The existing nameHash and primary confirmation remain strict and do not silently normalize. No new dependency or production transport behavior.

ENSIP-15 (https://docs.ens.domains/ensip/15/) defines materially broader normalization, Unicode groups, mappings and label validation. This intentionally restricted ASCII alphanumeric profile is not an ENSIP-15 implementation, and even some otherwise valid ASCII names are excluded. Full Unicode support needs a separately qualified implementation and conformance corpus.

## Published deployment reference (not runtime qualification)

Base's pinned README (https://github.com/base/basenames/blob/1809bbc998672880aaa27488eb38321af8552874/README.md) lists the following addresses. Preserve as reviewable reference data, not hardcoded trust anchors:

| Chain | Registry | Upgradeable L2 Resolver proxy |
|---|---|---|
| 8453 | 0xb94704422c2a1e396835a571837aa5ae53285a95 | 0x426fA03fB86E510d0Dd9F70335Cf102a98b10875 |
| 84532 | 0x1493b2567056c2181630115660963E13A8E32735 | 0x85C87e548091f204C2d0350b39ce1874f02197c6 |

The README is not proof of deployed bytecode, upgrade state or canonical block identity. Resolver addresses are discovered through an explicitly selected registry, not implicitly substituted with a published proxy. No live RPC calls or deployed-code checks in this increment. Deployment verification remains an independent release gate.

## Verification plan

Test all 256 single-byte inputs, idempotence, mixed-case conversion, malformed labels, limits and preservation of strict nameHash behavior; regress existing real Keccak and same-block isolated EVM integration. Record executed evidence in VERIFICATION.md. Full manual authority audit remains open.

## Executed evidence

Clang 23 RPC+Keccak 174/174 and installed EVM consumer 1/1; GCC 16.2 neutral 109/109 and installed consumer 5/5; targeted ASan/UBSan 5/5 with leak detection disabled. Both actual architecture gates passed. Sessions 6728ece3-aaa2-4a24-ae10-6d21971725a8 and 0476545c-0878-4d91-9d46-18e3c2ae2800 exited zero. Full normalization and live deployment remain unverified.
