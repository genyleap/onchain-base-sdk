# ADR-0175: Deterministic installed package inventory

- Date: 2026-12-14
- Base: 7713357
- Engineering authority: efea260e0e1412bf476f5b90ec66551ec159e6af
- Status: Development inventory tool verified; full supply-chain and release acceptance open.

## Decision

Add a standard-library-only Python tool outside the SDK target graph. For a
dedicated, quiescent install prefix and its trusted CMake install manifest,
compare the complete regular-file set with the manifest, hash each file with
SHA-256, record its relative path and byte count, and collect the installed
SDK targets and their direct declared CMake link requirements. Parse the
current generated static-export grammar without executing package code; reject
unsupported recognized target/link declarations and missing internal links.
Reject missing/extra files, duplicate or escaping paths, symlinks and nonregular
entries. Sort output deterministically; no absolute prefix in the report.
Create the inventory exclusively outside the prefix, never overwrite it.
Verify by recomputing and comparing against independently retained bytes.

This is supplementary P10/P11 evidence, not a release gate bypass.
The manifest and reference inventory must be supplied from a trusted process.
The input prefix must be immutable during inspection; basic change detection
is not protection against an adversarial concurrent filesystem writer. File
permissions, archive members, resolved transitive dependency versions, build
reproducibility, license conclusions, signatures, vulnerability and complete
SPDX/CycloneDX SBOM evidence remain out of scope. No source authenticity,
runtime equivalence or production readiness is inferred. No dependency or
C++ module change, release, system installation or hosted CI.

## Reproduction

```sh
python3 tests/test_install_inventory.py -v
python3 scripts/install_inventory.py /path/to/prefix /path/to/install_manifest.txt --output /path/outside/prefix/inventory.json
python3 scripts/install_inventory.py /path/to/prefix /path/to/install_manifest.txt --check /path/outside/prefix/inventory.json
```

Use the install manifest of the exact installation being inspected, not
another build or prefix. The output must not already exist. Preserve the
inventory through a separately trusted channel; a checksum alone does not
authenticate it. Do not commit host build artifacts or absolute paths.

## Observed evidence

Fourteen isolated tests passed, covering deterministic/relocated output,
changed bytes, missing/extra files, duplicate/escaping paths, symlinks,
missing internal dependencies, unsupported declarations and output guards.
On the existing installed Clang 23 RPC/Keccak/HTTPS Debug profile, creation
and independent byte-for-byte recomputation passed: 185 files, 75,795,069
bytes, 54 targets, six direct external CMake link names. Inventory SHA-256:
`9facc84d7f70ffd7cc74ac542d5bd6e4f36e2c85fe15ca3efabea178995a4033`.
The inventory describes the observed prefix, not a newly built or signed
artifact for revision 7713357. Pinned knowledge contract and diff check pass.
No fresh SDK build was required for this standalone tool.
