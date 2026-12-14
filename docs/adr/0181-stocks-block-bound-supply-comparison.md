# ADR-0181: Block-bound Stocks ERC-20 supply comparison

- Date: 2026-12-14
- Base: 3099994
- Engineering authority: efea260e0e1412bf476f5b90ec66551ec159e6af
- Status: Affected Clang build and tests PASS 3/3; lexical and affected scanner checks PASS; installed consumer and live acquisition open.

## Decision

Extend the existing Stocks component with a two-read passive plan, using
the existing ERC-20 and block identity interfaces. Require independently
selected Base mainnet token and decimals and a nonzero block hash on the
same chain. Prepare exact decimals() and totalSupply() calls in that order.
Confirm the full call, target, chain, block and method association for
both replies; decode canonical ABI results and reject precision mismatch.
Reuse the ADR-0180 exact normalized-to-atomic conversion on a separately
associated HTTP supply response. Report the owning wire observation, exact
reported atomic value, block-bound chain observation and equality.

The caller authenticates provider, deployment, block canonicality and
the association of both successful replies with their read plans. The API
response does not echo the token identity or establish a shared block
anchor. Difference is an observation, not proof of a service defect.
No RPC dispatch, retry, fallback, signing, trading or financial action.
No new external dependency or existing DTO layout change. Stocks now
explicitly depends on the existing Abi, Contract, Erc20 and BaseFinality
targets and their dependency closure; update the architecture manifest.
Rebuild importers for the changed module interface.

## Verification

Add a targeted supply-read case with independently fixed selectors and
exact high-precision values, equality and difference, sub-atomic rejection,
swapped/missing reads, mismatched block/call, incorrect precision and
malformed ABI words. Register it in the standalone installed consumer.
Use the existing affected Clang build, lexical and affected compiler-scan
checks, and pinned source formatting. No claim of full regression,
actual provider reads or release readiness from these synthetic vectors.
