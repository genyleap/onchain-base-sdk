# ADR-0170: Independent EarnRpc installed EVM qualification

- Date: 2026-12-14
- Base: a0388ba
- Engineering authority: efea260e0e1412bf476f5b90ec66551ec159e6af
- Status: Installed consumer PASS 6/6; independent isolated EVM suite PASS with 53 exact reads across five scenarios. Actual Morpho deployment and service access remain open.

Close the independent runtime/installed interoperability gap left by ADR-0167
through ADR-0169 without adding more production API scope. Add an opt-in
standalone consumer of EarnRpc and synthetic Solidity read-method fixtures,
compiled with the existing pinned solcjs 0.8.30 and digest-checked artifacts.
The fixture returns independent exact whole-share and actual balance conversion
values, including integer flooring and a zero position. Reuse the established
test-only stdio bridge and digest-pinned, network-none Anvil helper; allow
isolated chain ID 8453 only with zero unlocked accounts. No public RPC,
credentials, funds, transaction signing/submission or state changes outside
the disposable fixture.

The supervisor installs the two fixture runtimes, mines a block and checks
deployed bytes. It authorizes only independently fixed read requests, checking
exact IDs, selectors, complete argument words, canonical block hash and
expected actual EVM reply. Exercise vault-only, position, synthetic reported
position comparison, zero position, and a genuine replacement block generated
between final call and header recheck. The SDK must release no observation on
the replacement branch. Recheck code and head after each scenario and dispose
of the container. No new production code, module, dependency or hosted CI.

This is read-method ABI/runtime interoperability against an explicitly
synthetic contract, not complete ERC-4626 conformance, deployed Morpho
authenticity, actual Base chain access, real API response qualification,
independent finality or production readiness. Record actual results before
claiming the gate closed. P08 remains open pending the other independent
service, normalization and identity qualification requirements.
