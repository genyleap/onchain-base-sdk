# ADR-0009 — Experimental secp256k1 recovery component

Status: candidate integration accepted; production provider qualification pending.
Date: 2026-12-11.
Authority: ai-for-modern-cpp efea260e0e1412bf476f5b90ec66551ec159e6af.

Use the locally built exact 0.8.0 libsecp256k1 test candidate from ADR-0004; the source tag signature is not independently verified. Keep it disabled by default and explicitly experimental. No default provider registry or automatic fetching/installing. Require an explicit installation prefix and exact CMake config version, with the resolved config directory within that prefix. This is a package selection check, not a proof of provenance of arbitrary consumer-provided binaries. Keep provider headers in the implementation unit and public interfaces in the owning module; no third-party handles or secret inputs exposed.

Implement public recovery only using the static read-only context after a thread-safe once-only upstream self-test (upstream documents a fatal abort on self-test failure). Parse validated compact r/s/parity, recover point, convert and verify signature against that point, serialize uncompressed SEC1 representation. Fail closed on provider failure; recovery from a changed digest or parity may produce another valid key, so callers must compare to trusted identity. No signing or custody. Existing crypto/core API unchanged. SYN-013: owning crypto namespace and meaningful test aliases; native C symbols remain their owning global names.

Install optional exports separately as OnchainBaseSdk::Secp256k1Recovery, imported only when Secp256k1 component is requested with an explicit provider prefix. A standard consumer of even the enabled installation does not resolve libsecp256k1. Architecture profile secp256k1 requires its target/module evidence; default profile rejects enabled targets. Lexical check covers both sets of sources. The external prebuilt release C library is not sanitizer-instrumented by the SDK's ASan/UBSan option. Candidate verification is not a supply-chain/security approval or release authorization.

Reference: https://github.com/bitcoin-core/secp256k1/tree/v0.8.0
