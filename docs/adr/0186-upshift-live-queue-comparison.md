# ADR-0186: Installed public Upshift queue configuration comparison

- Date: 2026-12-14
- Base: 03510f8
- Engineering authority: efea260e0e1412bf476f5b90ec66551ec159e6af
- Status: Installed GCC 16.2 live queue comparison PASS 1/1.

## Decision

Extend the existing opt-in public Earn vault consumer with an explicit
queue-comparison mode. Reuse the bounded TLS/HTTP response acquisition,
canonical block preflight, and installed EarnRpc session from ADR-0185.
Select the Clearstar cbXRP Yield Vault identity independently of the
runtime response, using the published Base Earn Get Vault and List Vaults
examples and the separate-share Upshift EVM-2 ABI reference:

- https://docs.base.org/sdks/base-earn/api-reference/get-vault
- https://docs.base.org/sdks/base-earn/api-reference/list-vaults
- https://docs.upshift.finance/sdk/abi-functions

The fixed policy is vault ID 8d068ba8-072e-421c-b553-6cf989cefeec,
vault 0x2c4198361f5af870ec2be0fffe243610cde7f84b, asset
0xcb585250f852c6c6bf90434ab21a00f02833a4af, share
0xf7cf01e5d58b3f1ba228920978c47b5b79b67bf4, both precisions six.
Require the documented pause flags and lag in the associated public GET.
One shared 45-second deadline, one GET and twelve read-only RPC calls
(two preflight and ten EarnRpc). Match selected block, token identities
and precisions, require all three comparisons to be available, and
verify terminal state. Equality and difference are both valid observations.
No implicit retry, wallet, transaction, credentials, or financial action.
Do not treat this as independent source-to-bytecode or consensus evidence,
proof of queue maturity, withdrawal authorization or a shared API block.

## Executed evidence

Rebuilt the existing GCC 16.2 Debug RPC/HTTPS production profile and
installed into the existing project-local prefix. Configured a fresh
standalone public-catalog consumer using the installed package and
explicit GCC runtime RPATH and approved host dependency prefixes.
Built public_earn_vault_smoke, 52/52 steps. Targeted CTest
public-catalog.earn-queue-comparison PASS 1/1 (2.33 s), session
781c3cea-07a6-4831-800b-94f33afa1ac4 exit 0 (102.374 s overall).

Provider-reported finalized Base block 70250075, hash
0xafc0a86619f1e80ad1dfced3b923962504a6ace9e81a8e285edd5e04ab68eb7f.
Observed depositsPaused=false, withdrawalsPaused=false, lagSeconds=259200.
All three API/chain comparisons equal; no common API block anchor.
Pinned formatter/layout and diff check PASS. No production source or
dependency changes, no unrelated live test repetition, no hosted CI.
Independent source/ABI provenance, production queue maturity,
full SDK regression, installed scripted queue suite, fresh sanitizer,
non-Linux and full manual authority audit remain open.
