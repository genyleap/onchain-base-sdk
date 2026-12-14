# ADR-0177: Offline pinned CycloneDX schema verification

- Date: 2026-12-14
- Base: c7ac683
- Engineering authority: efea260e0e1412bf476f5b90ec66551ec159e6af
- Status: Schema qualification passed; complete dependency and release qualification open.

Add scripts/check_install_sbom_schema.py as an optional development verifier
for the incomplete BOM from ADR-0176. The three official schema documents
are explicitly provisioned from CycloneDX/specification tag 1.6.2, observed
commit e833d732337dd33aceb45ff1991f896796f1e5e7. Require exact SHA-256
digests and identifiers for the main, SPDX and JSF schemas. Use local
Draft-07 validation with the existing host jsonschema 4.10.3 package;
remote HTTP, HTTPS and file reference retrieval is rejected. No automatic
package installation or dependency added to the SDK. The schema checkout
is not vendored; independent source signature authenticity remains open.
Keep the explicit incomplete composition requirement even for a
schema-valid document. The verifier is not a complete semantic SBOM,
licensing, vulnerability, or signature checker.

## Reproduction

Provision the official schema checkout at the exact observed revision:
https://github.com/CycloneDX/specification/tree/e833d732337dd33aceb45ff1991f896796f1e5e7/schema

```sh
python3 scripts/check_install_sbom_schema.py BOM SCHEMA_DIRECTORY
python3 tests/test_install_sbom_schema.py BOM SCHEMA_DIRECTORY
```

Use the previously generated BOM and the explicitly provisioned schema
directory. Six opt-in integration cases exercise the actual document,
invalid component type, invalid digest, removal of the incomplete
composition, modified schema and missing schema. All passed (3.522 s).
Actual installed BOM SHA-256 remains
73f3de3ccc9634b6706c85cf43787c43ea1593ee9234215c70c7e4daaf091a32.
The schema validator is a development-only host dependency, not qualified
as a release dependency; newer jsonschema versions are not verified.

## Additional local dependency observations

The existing selected host library files and local Keccak archive were
read on 2026-12-14. These are observed file identities, not evidence that
the installed SDK or its consumers actually resolve them at runtime.

| File | Bytes | SHA-256 |
|---|---:|---|
| libboost_json.so.1.83.0 | 342480 | d2aaf110eb207783f13da19719cb985e9f67c7714031ede6c68a6e7825cf6a5e |
| libssl.so.3 | 696512 | 4d1e02ad7927d724df5b3d59d6ec4f5a04e871fb74daf01c18d0714e2fafed2f |
| libcrypto.so.3 | 5309400 | 2785b623b3867b92d9c996b65b475a2e7ea048fd62155b80db5fbc1ead88b05e |
| libkeccak.a | 9734 | 2e4361c1fff03b0ffd45803182909d7e8975f136526949d1479bbec2a631ff47 |

The local ethash source checkout remained clean at the previously pinned
commit 83bd5ad51acf7d7fdba215347cc805d51a194d2b. Archive correspondence
to that source is not independently verified. Binary dynamic-link table
inspection via readelf was blocked by the environment command policy;
no attempt was made to bypass it. The observed hashes are not added
as resolved binary identities to the BOM. The initial optional package
inventory query found jsonschema 4.10.3 and no installed referencing
package; the verified local resolver uses the existing compatible API.

No fresh production build, release artifact, dependency installation,
or hosted CI. P10 remains blocked by upstream phase acceptance and
independent security and supply-chain requirements.
