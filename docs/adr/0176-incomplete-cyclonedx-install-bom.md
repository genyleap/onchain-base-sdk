# ADR-0176: Incomplete CycloneDX installed-package BOM

- Date: 2026-12-14
- Base: e32b4f5
- Engineering authority: efea260e0e1412bf476f5b90ec66551ec159e6af
- Status: Development projection verified; official schema validation and full supply-chain qualification open.

## Decision

Add scripts/install_sbom.py, a standard-library-only Python tool reusing
ADR-0175. Recompute the dedicated installation inventory and require exact
agreement with separately retained inventory bytes before building a
CycloneDX 1.6 JSON projection. Derive the SDK version from its installed
CMake version file. Include SDK exported CMake target components and
installed file components with exact relative paths and SHA-256 hashes.
Use deterministic, distinct component identifiers and direct declared
target dependency edges, not inferred dynamic or transitive dependencies.

The operator supplies an explicit JSON object keyed by every observed
external CMake link name. Each value has a version string or null and
a nonempty observation description. Require exact key coverage and
reject duplicate JSON keys, malformed labels and unrelated entries.
Treat these values as supplied observations, not independently authenticated
versions. Threads may have no version. Do not invent a package URL, source
signature, license, vulnerability status, transitive graph or binary hash
for an unresolved external link. Use incomplete composition metadata;
omit unknown external dependency edges rather than reporting them empty.
Create output exclusively outside the installation prefix or compare
exact retained BOM bytes. Do not distribute the resulting development BOM
as a signed release artifact.

Reference format: https://cyclonedx.org/docs/1.6/json/ and
https://cyclonedx.org/use-cases/compositions-dependencies/.
No new production dependency, C++ source, module graph, hosted CI or release.
The official external JSON schema was not executed in this increment;
local contract checks and byte-for-byte reproduction do not establish full
schema compliance, source/binary correspondence or complete SBOM coverage.

## Reproduction

```sh
python3 tests/test_install_sbom.py -v
python3 scripts/install_sbom.py PREFIX INSTALL_MANIFEST INVENTORY OBSERVATIONS --output BOM
python3 scripts/install_sbom.py PREFIX INSTALL_MANIFEST INVENTORY OBSERVATIONS --check BOM
```

Example observation input shape (synthetic; the real file must cover
exactly the external links observed in the associated inventory):

```json
{
  "Threads::Threads": {
    "version": null,
    "observation": "Platform link requirement; version not resolved"
  }
}
```

## Observed development evidence

Existing Clang 23 RPC/Keccak/HTTPS Debug installation, retained ADR-0175
inventory and exact external link observations: Boost headers and JSON
1.83.0 (installed CMake version), OpenSSL Crypto and SSL 3.0.13 (configured
version and host header, not the 3.5.10 candidate pin), ethash::keccak
1.1.0 (project-local installed package version), Threads unresolved.
Nine standalone deterministic contract tests passed (1.500 s), including
exact inventory binding, incomplete graph, unknown version, invalid labels,
output guards and modified retained BOM rejection. Real installed-prefix
generation and recomputation passed: 185 files, 54 SDK target components,
six external link references. BOM SHA-256:
`73f3de3ccc9634b6706c85cf43787c43ea1593ee9234215c70c7e4daaf091a32`.
Generated files retained in ignored local build output. No fresh SDK
build or regression claimed; the package was not rebuilt in this increment.
