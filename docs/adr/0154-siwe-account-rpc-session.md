# ADR-0154: Optional SIWE account RPC evidence session

- Date: 2026-12-13
- Base: f691be5
- Engineering authority: efea260e0e1412bf476f5b90ec66551ec159e6af
- Status: Implemented and locally verified; installed Clang, isolated EVM/SQLite, GCC and targeted ASan/UBSan pass. Production and live provider qualification remain open.

## Decision

Add the optional SiweAccountRpc module and installed component, not an RPC dependency of SiweAccount. A caller-driven ReadSession acquires chain, finalized/safe/latest headers, exact empty-code DATA at the captured latest block hash using EIP-1898 requireCanonical, and rechecks latest header and timestamp. Validate supported chain/account, ordered consistent head identities and adjacent ancestry, timestamp range, exact response correlation and terminal state. All six requests use the same absolute deadline and cancellation token. No automatic dispatch until advance, retry, fallback, writes, store invocation or session issuance. Keep pending reply ownership separate from session lifetime; callers serialize access and drain accepted I/O. Evidence owns the captured address, heads and time; observation returns the fixed literal empty-code value. It is a passive provider-attested record, not an unforgeable capability or proof of account eligibility. Non-adjacent ancestry, captured head coherence, provider identity, and freshness at use remain caller trust obligations. Sequential recheck is not an atomic snapshot. Use a current independent policy/clock when explicitly checking or consuming the challenge. No new third-party dependency.

## Verification

V3 additive module, optional export, architecture and tests. Scripted cases exercise exact request sequence, ownership and terminal lifecycle, invalid inputs/chain/header/ancestry/time/code/correlation, cancellation and destruction/drain. Independent installed consumer requests only SiweAccountRpc, runs the same scripted tests and a bounded, independently supervised isolated EVM integration with disposable SQLite, retaining prior observation scenarios. Controlled negative code is synthetic, not a live node observation. Historical crypto fixture does not independently qualify signatures. Actual results are recorded in VERIFICATION.md.
