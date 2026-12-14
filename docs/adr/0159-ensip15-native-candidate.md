# ADR-0159: Explicit ENSIP-15 native candidate and bounded C ABI adapter

- Date: 2026-12-14
- Base: 4f60aae
- Engineering authority: efea260e0e1412bf476f5b90ec66551ec159e6af
- Status: Standalone candidate adapter implemented and ABI-boundary verified. Actual native library build, conformance and adoption blocked by remote execution policy.

## Selection and provenance

ENSIP-15 requires specific normalization, mappings, script/confusable checks and Unicode/emoji data; general NFC or IDNA is not a substitute. Evaluate z-ens-normalize (MIT, Unicode 17.0.0, CLDR 47, C-compatible static library, empty declared Zig package dependency list). It ports go-ens-normalize; upstream reports conformance but this is not our observed evidence. Prefer its length-aware C ABI over introducing a JavaScript runtime into the SDK. Rust/Go alternatives remain candidates, not adopted dependencies.

- Candidate source https://github.com/evmts/z-ens-normalize/tree/96b1c89816bbf41c19a1d4e48d41072805ca2183; observed HEAD and checked-out commit 96b1c89816bbf41c19a1d4e48d41072805ca2183. Git tree and MIT notice inspected; independent source signature not verified.
- Candidate header SHA-256: 82c2ae447848a0b57930586068c9d543c6c2d81f5cbc5e54c1cd3225c7c4029a.
- Embedded spec.bin SHA-256: 6873d345105ad2528ec5928e897a2b7b6f75e93793b221590c18b4abb39548db.
- Embedded nf.bin SHA-256: 3d90e15a8b55b47580098a6a073d3ea94323d33b3a2ebf9d16a20b479a19add5.
- Candidate ENSIP-15 corpus SHA-256: 7b20fb69f190c07f8b59ff30aea4efcdc0fa592667ff1f7a2a1f7122743d089d; NFC/NFD corpus SHA-256: bd3bd94a831c2461c045424223b7057975336bfd83394bd455eefa0f0f472479. ENS corpus metadata: reference 1.11.1, spec hash 4febc8f5d285cbf80d2320fb0c1777ac25e378eb72910c34ec963d0a4e319c84. Separate upstream reference corpus comparison remains open.
- Toolchain candidate Zig 0.15.2 (within upstream supported range). Project-local archive from https://ziglang.org/download/0.15.2/zig-x86_64-linux-0.15.2.tar.xz, 53,733,924 bytes, SHA-256 02aa270f183da276e5b5920b1dac44a63f1a49e55050ebde3aecc9eb82f93239 matched official download index https://ziglang.org/download/index.json. Archive extracted into ignored build directory; signature not independently verified. Direct zig build c-lib was rejected by the remote restricted-mode allowlist before execution. Do not bypass the restriction.

## Adapter decision

Add standalone tests/consumer/basenames-ensip15 qualification component, not the default SDK build or installed package. Expose ZigEnsNormalizer implementing existing NameNormalizer; private raw adapter uses actual pinned header and zens_normalize with nonzero explicit byte length and RAII zens_free. Reuse existing UTF-8 pre/post validation and 255/63 byte budgets; empty root bypasses foreign call; map known semantic rejections to InvalidInput, allocation/unknown failures to ProviderFailure, oversized output to SizeLimit before copying. Assume a conforming trusted native ABI, never release global tables on adapter destruction. No fallback, system provisioning or automatic fetch. No foreign types in exported module interface. Native mode requires explicit archive/header prefix with exact header hash, no automatic substitute. Synthetic ABI mode is explicitly distinct, cannot run conformance corpus; it only validates the adapter boundary. No change to default SDK, dependency manifest or public packaging. Native archive provenance, symbol/link correctness, concurrent runtime, independently sourced corpus, actual normalization semantics, platform and sanitizer evidence are all unresolved.

## Executed evidence

Clang 23.1.6 standalone consumer built against existing installed SDK and actual pinned upstream header; synthetic ABI fixture CTest 1/1 PASS (0.01 s). Native CLI compiled as an object only in ABI mode. Candidate corpus inventory: 38,613 entries excluding metadata; 38,595 bounded inputs (20,085 reference-valid; 17,130 reference-invalid; 1,380 SDK output-size cases), 18 raw-size exclusions, zero unencodable/control-profile cases. No provider executed for this inventory. Session 73eb1a7f-edeb-4f7b-8c31-a17d706e4413 exit 0. Native mode configure probe rejected missing archive as expected. Pinned clang-format 18.1.3/layout five C++ files PASS. No hosted CI, native Zig run, SDK default dependency adoption or full conformance claim.

## Recovery

The source checkout is build/p08-ens-normalize-candidate (exact commit above). Verified archive is build/zig-x86_64-linux-0.15.2.tar.xz; extracted toolchain build/zig-x86_64-linux-0.15.2. When execution is explicitly permitted, build the pinned C library in ReleaseSafe with bounded parallelism and project-local cache, independently compare corpus, execute native upstream and adapter conformance, then qualify optional SDK packaging. Do not run hosted CI or replace the native provider with the synthetic ABI fixture. P08 remains open.
