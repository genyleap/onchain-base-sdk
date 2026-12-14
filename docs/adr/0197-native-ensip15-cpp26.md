# ADR-0197: Replace external ENS normalizer with project-owned C++26

- Date: 2026-12-14
- Base: a09a61793341b611a9132e9e69ffaf26eaf030bf
- Engineering authority: efea260e0e1412bf476f5b90ec66551ec159e6af
- Status: Implemented and functionally qualified on Linux; security/platform review open.

## Owner directive and architecture

All new SDK implementation must be native C++26, without new external library
or language-runtime dependencies. Retire the z-ens-normalize/Zig candidate
and synthetic C ABI fixture (ADR-0159 and 0194 are historical). No alternate
toolchain, foreign code, runtime or dynamic service is necessary. Existing
explicit OpenSSL >= 3.5 and cryptographic provider contracts are not modified.
Do not invent or replace cryptographic primitives to meet this constraint.

Introduce the default-built, separately selectable static BasenamesEnsip15
component and module onchain.identity.basenames.ensip15. It composes the
existing NameNormalizer interface without making lightweight Basenames or
resolver targets depend on the full data tables. SDK bounds remain 255 bytes
per name and 63 per output label. The distinct raw ENS and NFC/NFD functions
are bounded to 128 KiB and are not a substitute for the resolver profile.
They enable exact independent conformance on the installed implementation.
No implicit normalization, network operation, identity/registration or
display-safety proof.

The algorithm implements strict UTF-8, canonical decomposition, stable
combining-class ordering, NFC composition including algorithmic Hangul,
mapping and ignored-character policy, longest emoji-sequence recognition
with optional variation-selector handling, group intersection, whole-script
confusable checks, fenced characters, underscores and nonspacing-mark limits.
All data is immutable. Per-call intermediate storage owns its elements;
maximum input, mapping expansion and recursive depth are bounded by the fixed
reference data and input profile. No global mutable initialization, borrowed
retained views, platform APIs or third-party normalizer. Raw and canonical
routines have different validation semantics from bounded SDK names.

## Data and license

Reference ENSIP-15 v1.11.1, Unicode 17.0.0 / CLDR 47:
https://github.com/adraffy/ens-normalize.js/tree/19daa8507f95d9432fcf1e59c9ac76131630c6da
The reference software is not linked or executed by this implementation.
The generated tables contain derived reference data only. Input pins:

- spec.json SHA-256 4febc8f5d285cbf80d2320fb0c1777ac25e378eb72910c34ec963d0a4e319c84.
- nf.json SHA-256 9a9818b74d3698f97a8920b156cd672cec218b477dc6d5c342e74f4ca16ac225.
- validate/tests.json SHA-256 7b20fb69f190c07f8b59ff30aea4efcdc0fa592667ff1f7a2a1f7122743d089d.
- nf-tests.json SHA-256 bd3bd94a831c2461c045424223b7057975336bfd83394bd455eefa0f0f472479.

Developer-only deterministic Python standard-library script regenerates the
C++ initializer; normal build uses the checked-in data directly (784,676 bytes,
SHA-256 d92aa266ea4f16b4c76879cc3fe7e564c53762cc24ad0b1259079b3e3e3ce610).
Independent regeneration was byte-identical. The textual .inc is private
generated constant data in the owning module implementation, not a public
header architecture. Preserve the upstream MIT notice in the repository and
installed share/OnchainBaseSdk/licenses; no SDK license grant inferred.
The existing Python test tooling only feeds immutable fixture data and compares
outputs, not production normalization or build generation.

## Functional verification

V3, new installed component and graph. Clang 23.1.6 Release standalone
candidate initially built 23/23 and CTest 4/4 (1.55 s),
session dae341cb-928f-4d34-8b4b-2ec924cf5135 exit 0. After moving the same
algorithm and data into the production module, GCC 16.2 neutral Debug
onchain_basenames_ensip15_tests configured, built 31/31 and boundary
CTest 1/1 PASS; subsequent attempted full install from that previously cleaned
tree failed on absent unrelated libonchain_base64.a. Session
69a1ea5f-9594-4698-b496-74ffe8f6c2b2 exit 1 (installation only).

Reused existing GCC 16.2 complete production installation tree
build/p09-gcc16-p08-install. Reconfigured and built affected
onchain_basenames_ensip15 target 14/14, installed to project-local
build/p09-gcc16-ensip15-prefix (new component, module interface, export,
and MIT notice), configured fresh independent
build/p09-gcc16-ensip15-consumer Release against that prefix with approved
local GCC runtime RPATH. Rebuilt installed module interfaces and CLI/boundary
23/23, CTest 4/4 PASS (4.17 s), session cdee067f-54dc-4582-94eb-9059d7db31bd
exit 0. Configure rejects unrelated Qt/Boost/OpenSSL/crypto provider imports
for this component. Other preexisting archives were reused only for package
installation; no fresh full SDK or other component qualification claimed.

Both actual corpus executions: raw ENS 38,613/38,613 (21,466 reference-valid,
17,147 reference-invalid); bounded ENS 38,595/38,595 (20,085 reference-valid,
17,130 reference-invalid, 1,380 size outcomes; 18 raw-size exclusions);
NFD 20,034/20,034 and NFC 20,034/20,034 (40,068 checks). Boundary covers root,
ASCII, accent, emoji, malformed UTF-8, invalid labels and size limits.
No synthetic results or foreign execution. Scoped GCC compiler-scanned
module graph, lexical architecture, deterministic generation and pinned
format/layout PASS. No new external dependency, hosted CI, full sanitizer,
leak-enabled, full source security audit or non-Linux claim.

The external Zig execution/archival provisioning blocker is removed and the
pinned native normalization functional conformance slice is satisfied.
P08 still requires independent resolver/service deployment and authenticated
Verify inputs, plus production integration evidence; P09/P10/P11 remain open.
Overall phase coverage remains 8/12. Do not repeat unrelated tests to
manufacture progress.
