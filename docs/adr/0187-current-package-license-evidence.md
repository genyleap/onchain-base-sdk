# ADR-0187: Current installed package and distribution-license evidence

- Date: 2026-12-14
- Base: 3189d2fe2548b6e8f7d468bffae2bd171c567fd7
- Engineering authority: efea260e0e1412bf476f5b90ec66551ec159e6af
- Status: Current development package inventory and schema verification passed; distribution licensing not approved.

## Decision

Refresh the ADR-0175/0176/0177 evidence for the actual GCC 16.2 Debug
RPC/HTTPS installation refreshed during ADR-0186. This profile has
Keccak, Secp256k1 and WSS disabled. Do not reuse the older Clang BOM
as if it described this package. Use the exact installation manifest,
recompute file and declared CMake-link inventory, project the incomplete
CycloneDX 1.6 BOM and validate against the already provisioned pinned
official schemas. No new build, dependency or repeated functional test.

Review the observable licensing inputs independently from the BOM.
REQUIREMENTS.md proposes Apache-2.0 for the SDK but explicitly says the
distribution license is not published. No root SDK LICENSE, COPYING or
NOTICE is tracked. The tracked OpenZeppelin fixture license is not an
SDK license grant. Do not assign a license, copy a third-party license
as the SDK's own, or declare the repository redistributable. A documented
owner-approved license grant and redistribution scope are mandatory
before release. This is an engineering evidence review, not legal
clearance.

## Observed package evidence

GCC project-local prefix and matching install manifest from ADR-0186:
181 regular files, 43,857,098 bytes, 54 SDK exported targets, five
direct external link requirements. File-set and retained-inventory
recomputation passed. SHA-256 of the inventory:
`3777a7b755dd7b7706b73f3a0a258883bed2e4b3cc12d5fef738f80fbbb60484`.

Incomplete CycloneDX 1.6 BOM generation and pinned 1.6.2 JSON schema
validation passed. BOM SHA-256:
`bcbd6d647f4b050ad27333d73b5671a61f8d7af3cf6b4cda4a2aa97fa4c28fa0`.
Generated evidence is retained in ignored project-local build output,
not committed or signed. The observed package was built at 03510f8;
3189d2f changed only the consumer and documentation.

| Direct CMake link | Observed version label | Licensing evidence and open scope |
|---|---|---|
| Boost::headers | 1.83.0 | CMake package directory; distribution copyright metadata includes BSL-1.0 and multiple other file-specific licenses; precise header/object attribution open |
| Boost::json | 1.83.0 | CMake package directory; same distribution copyright document; binary/source correspondence and exact applicable notices open |
| OpenSSL::Crypto | 3.0.13 | CMake cache and header agree; distribution document lists Apache-2.0 and additional component-specific license entries; not the 3.5.10 release candidate |
| OpenSSL::SSL | 3.0.13 | Same OpenSSL metadata and unresolved exact component scope |
| Threads::Threads | Unresolved | Platform CMake requirement; no standalone library identity or license inferred |

Read the existing host copyright documents, without installing packages
or modifying system files. Record their raw byte identities:

| Observed document | Bytes | SHA-256 |
|---|---:|---|
| /usr/share/doc/libboost-json1.83-dev/copyright | 2175464 | 87ff229c71d391f951383b2246ba630c849e2024ea42a2ac9113dc9646f1e667 |
| /usr/share/doc/libssl-dev/copyright | 2543 | 6a7da622fe0637a334d2a8fc470852d2ffb77d9a2b2f930f854e32a41ad6ef35 |

These are local metadata documents, not authenticated package ownership,
complete license expressions, source-to-binary proof, or a determination
of redistribution obligations. The Boost document covers numerous file
groups and license labels; do not collapse them into one blanket license.
OpenSSL's document includes Apache-2.0 and Artistic/GPL-1+ entries;
do not infer that each applies to the linked binaries. Package ownership
query using dpkg-query was denied before execution by the restricted
environment. No attempt to bypass it. Leak-enabled local qualification
remains blocked by the previously documented ptrace/seccomp restriction;
no repeat probe or new LeakSanitizer pass claimed.

## Release prerequisites

1. Owner approval of SDK license and copyright/redistribution scope.
2. Identify exact shipped files, resolved dependency versions, runtime
   and toolchain redistribution scope for each supported profile/platform.
3. Correlate source and binary provenance with independently trusted
   records; review exact applicable licenses, notices and any source
   availability obligations. Include the fixture/license scope only if
   shipped. Do not infer obligations solely from a CMake target name.
4. Complete transitive SBOM and vulnerability/security review, then
   package the approved license and required notices and verify their
   presence in a clean release installation. Retain signed release
   evidence only after separate publication approval.

P10 and P11 remain open. No hosted CI, no production code, no dependency
installation, no license grant or release publication.
