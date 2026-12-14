# ADR-0195: Provider probe result isolation

- Date: 2026-12-14
- Base: 852aa9c4f748da375c6a0e5c7469db85e7525bb6
- Engineering authority: efea260e0e1412bf476f5b90ec66551ec159e6af
- Status: Standalone diagnostic correction verified locally.

CMake check_cxx_source_runs normally caches the result. A previous success
must not be reported for an unavailable provider or a different configuration.
Clear the two execution-result cache entries before discovery, require an exact
successful run marker, and leave cross-compilation without a runtime runner
explicitly unqualified. Continue requiring OpenSSL >= 3.5. No SDK target,
provider selection, production code or public interface changes.

Server verification (Clang 23.1.6, CMake 4.5.1):

- Existing probe tree, disabled OpenSSL discovery with preseeded positive
  OpenSSL result and FAILED_TO_RUN secp result: configure passed, OpenSSL
  UNQUALIFIED, host secp vector check actually reran and passed.
- Same tree, discovery restored with explicit installed OpenSSL 3.5.9 and
  pinned local secp256k1 0.8.0 prefix: configure passed and both vector checks
  actually executed and passed.
- Fresh Generic cross-configuration without an emulator, preseeded positive
  results for both providers: configure passed, both UNQUALIFIED; no provider
  execution and no target-platform qualification.

These three configuration scenarios are diagnostic evidence only. No full SDK
build, unrelated suite, release, hosted CI, independent provider provenance,
leak-enabled or non-Linux qualification. Phase acceptance unchanged.
