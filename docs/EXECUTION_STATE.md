# Execution checkpoint

Mission: approved onchain-base-sdk P00–P11.
Authority: efea260e0e1412bf476f5b90ec66551ec159e6af (local and remote reconciled).
Current phase: P01 in progress. Accepted packages: P00 (1/12, 8.3%).
Delivery: owner authorizes each verified coherent stage commit/push to origin/main. No force-push, deployment or real-money transactions. Reconcile local and remote HEAD on resume.
Evidence: docs/VERIFICATION.md, docs/NAMESPACE_AUDIT.md, ADR-0002 through ADR-0009, docs/DEPENDENCIES.md and dependencies.json.
Active process: none.
Accepted increments: core, RLP, ABI elementary and aggregate, crypto contracts, experimental actual libsecp256k1 recovery component. Baseline 19/19; experimental profile ordinary and SDK-instrumented ASan/UBSan 20/20 (leak detection off), installed default and opt-in consumers passed, profile/architecture negatives passed. Candidate only; no production cryptographic approval. SDK sanitizer does not instrument prebuilt external library.
Crypto candidate: exact libsecp256k1 0.8.0 built project-local; upstream 129/129, pinned SDK probe and real adapter vectors PASS. Local tag signature verification missing trusted key, gpg denied. OpenSSL 3.5.10 source pin remains candidate, build blocked by restricted perl/make; host 3.0.13 Keccak UNQUALIFIED.
Next action: assess a maintained CMake-buildable Keccak candidate (e.g. standalone ethash::keccak used by evmone) without replacing OpenSSL for future TLS; independently verify provenance, build/test actual Keccak and end-to-end selector/address vectors. Keep experimental providers opt-in pending review. No SHA3 substitution, no policy bypass or implicit system dependency change. P01 incomplete; external review, cross-platform, fuzz and LeakSanitizer remain unverified.
