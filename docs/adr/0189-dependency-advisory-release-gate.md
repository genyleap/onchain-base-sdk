# ADR-0189: Current dependency advisory disposition and release prerequisites

- Date: 2026-12-14
- Base: 1087ee060c82bdb6a6bc7588a72262d11362d7bf
- Engineering authority: efea260e0e1412bf476f5b90ec66551ec159e6af
- Status: Initial direct-provider advisory review recorded; patch status and release qualification unresolved.

## Observed development environment

The server reports Ubuntu 24.04.5 LTS (noble), with 3.5 GiB free at the
start of the review. The Remote Operations configured SSH profiles list
is empty. No alternative authorized platform was available through that
interface. Earlier restrictions on native Zig, GPG, package-ownership
queries, and LeakSanitizer remain unresolved; no bypass or repeat probe.

The observed GCC RPC/HTTPS package in ADR-0187 uses Boost 1.83.0 and
OpenSSL 3.0.13 public version labels. These are insufficient to establish
the distribution security-update revision or identify the libraries
actually loaded by an independent consumer. The distro may backport
security fixes without changing the upstream version label.

## Advisory disposition

Reviewed official vendor and upstream notices on 2026-12-14. This is a
bounded direct-provider review, not a comprehensive vulnerability scan,
exploit validation, or determination of runtime applicability.

| Scope | Public evidence | Required disposition |
|---|---|---|
| Ubuntu noble OpenSSL | USN-9466-1 (2026-12-03) lists 3.0.13-0ubuntu3.18 for libssl-dev and libssl3t64 | Verify exact installed distribution revisions, binary correspondence and current applicable patches before release; present status unknown |
| Ubuntu noble Boost.JSON | USN-9346-1 (2026-12-01), CVE-2026-136911, lists 1.83.0-2.1ubuntu3.3 for libboost-json1.83.0 | Verify exact installed distribution revision and applicable header/library fixes; present status unknown |
| OpenSSL upstream candidate | 3.5.10 released 2026-12-01 as a security update | Retain existing candidate pin; independently verify source and build/runtime evidence |
| Full Boost upstream candidate | Official latest 1.93.0 release, with JSON and Asio fixes among others | Record observed tags only, not a selected or verified replacement; qualify full dependency graph, patches, build and consumers |
| libsecp256k1 | Upstream repository advisory page displayed no published advisories | Not proof of absence; independent trusted-key provenance, scope-specific security review and current runtime evidence still required |
| ethash | Upstream repository security page displayed no published advisories | Not proof of absence; same independent provenance and scope-specific review remain required |

Sources:
- https://ubuntu.com/security/notices/USN-9466-1
- https://ubuntu.com/security/notices/USN-9346-1
- https://www.openssl-library.org/news/openssl-3.5-notes/index.html
- https://www.boost.org/releases/latest/ (observed version 1.93.0 on 2026-12-14)
- https://github.com/bitcoin-core/secp256k1/security/advisories
- https://github.com/chfast/ethash/security

Read-only project source inspection identified the direct Boost.JSON
SAX parser in src/encoding/json.cpp and JSON string serialization in
src/rpc/codec.cpp, and OpenSSL-backed HTTPS/WSS transport in
src/transport. No explicit project use of Boost monotonic_resource was
found. This is not evidence that the linked dependency or its internal
paths are unaffected. Existing bounded parsers and TLS controls remain
unchanged and do not waive provider patch requirements.

The official Boost 1.93.0 tags were independently observed with
git ls-remote: boostorg/boost 7b29ce9925907d4aa7c464f17207b49dd1c02d76
and boostorg/json 053d6ae58d5d593fa4fb9ab3194bb08b88d6a09a.
The former 1.92.0 observation is retained in dependency history.
No source checkout, binary download, package update, new dependency,
build or production approval is inferred from this observation.

## Next admissible acceptance actions

- P08: supply an independently trusted compatible ENSIP-15 native
  archive from the pinned source and an authorized service fixture for
  Verify, then execute the corresponding installed conformance and
  service gates. Public reference-only evidence cannot substitute.
- P09: provide supported platform toolchains and execution environments;
  no configured SSH profile presently supplies another OS.
- P10: authorized administrator provides exact package revision and
  binary-to-package evidence for the actual SDK/runtime profile, or a
  qualified project-local patched dependency set. Independently approved
  public signing keys are still needed for the two crypto candidates.
  Complete advisory coverage including transitive dependencies, supported
  platform runtime scope, LeakSanitizer, security review and performance
  acceptance before claiming the exit. Advisory fixed revisions must
  be rechecked at release time; these are not universal minimum versions.
- P11: retain owner license decision and clean V4 release acceptance
  prerequisites; no release publication authorized.

This is a V0 evidence/metadata increment. No C++ behavior, selected
dependency pin, release scope or accepted phase count changes. No
unrelated build or functional test repeated.
