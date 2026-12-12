# P03 — Transactions and signing development exit review

Date: 2026-12-11. Authority: efea260e0e1412bf476f5b90ec66551ec159e6af.
Reviewed delivered revision: c6f2f3636ff488b235e1a90f1277728a9ab7c5df.

Decision: implemented and extensively verified lifecycle slices; canonical phase exit remains BLOCKED pending execution evidence on an isolated local EVM chain. No acceptance waiver. Production release remains blocked independently.

| Criterion | Observed evidence |
|---|---|
| Typed transaction preparation and immutable signing identity | f87f830, dfe896c, 87bb14f: canonical type-2 RLP, exact chain/nonce/fees/data, digest and immutable capture tests |
| Simulation, approval and external signer | 3cc7a74, 454b2cb, f68beb5: explicit approval of same immutable capture and block, wrong chain/signer/stale state negatives, real Keccak and recovery fixture, bounded RPC simulation; no key custody |
| Actual Base Sepolia read-only simulation | 007c7bd: installed HTTPS/DNS/Keccak consumer, chain 84532, finalized block 70402679, block-pinned eth_call returned 0x0012abff twice; live disabled by default; no broadcast |
| Signed wire | f84445b: canonical EIP-1559 signed envelope, digest recheck, independent transaction hash fixture, installed real crypto |
| Submission and reorg | 24a0aa2, 0654644, b285fdc, 4db80fc: conservative single-attempt tracker, scripted RPC and exact hash/nonce reconciliation, reorg/reinclusion and atomic rollback, explicit authorization, no automatic retry |
| Durable restart | e76924f, 55a1b7b, ad3142f, a336978, c6f2f36: versioned passive record, explicit durable reservation, read-only restart, opt-in Linux filesystem adapter, real competing processes and SIGKILL after mocked dispatch before outcome; duplicate blocked before RPC |
| Integrated regression and packaging | c6f2f36 local combined 43/43, installed combined 1/1, ASan/UBSan 43/43 (local leaks off), neutral 26/26, actual/negative graph PASS; hosted run 48841808377 baseline 150183516977, formatter 150183516578, journal 150183516789 PASS, leak-enabled 27/27 + installed 1/1 + ordinary 2/2, combined 43/43 + installed 1/1 |
| Actual local-chain submission, receipt and reorg | NOT VERIFIED. Mocked RPC and synthetic signatures in the crash fixture are deliberately not EVM execution. No local-node evidence. Initial host inventory had no Anvil/Geth/evm. Owner subsequently authorized isolated provisioning; pinned Anvil 1.7.1 container and a test-only node transaction/receipt/nonce/revert smoke passed on 2026-12-12 (see LOCAL_EVM.md). The smoke used Cast, not the SDK, and does not satisfy this criterion. |

## Exact outstanding development gate

Use a separately provisioned, version-pinned isolated local EVM node and disposable test-only identity with no public network routing or real funds. Exercise actual SDK prepare, block-pinned simulation, explicit approval, signer/recovery, canonical signed transaction, journaled submission, receipt and account nonce observation. Exercise ambiguous delivery and reorg using controlled local-node behavior and prove no duplicate dispatch. Record node/toolchain versions, exact tests and limits. A mocked transport, public read-only smoke, or CI definition is not substitute evidence. Provisioning and any actual network write must respect owner authorization and dependency provenance requirements. No public testnet or mainnet transaction is required to satisfy a local-chain test.

P03 remains 0/1 accepted packages; P04/P05/P09 remain dependent. P06 is independently eligible through P02 and may proceed without changing P03 acceptance or the graph.

## Independent production gates

Security run 48837889320 failed solely on provenance; all three diagnostics passed. Trusted public keys, maintained exact Boost/OpenSSL candidates, broader platform qualification, external security audit, independent binary ABI comparison and storage-device/power-loss fault qualification remain open. Linux journal assumes protected ancestors/private directory, local filesystem exclusive creation and honest fsync; process death is not power-loss proof. Provider observations are not independently authenticated canonicality/finality proof; replacement block evidence is explicit caller attestation. No production or release approval, no real transaction sent. Carry remaining gates into P10/P11 without waiver.

Evidence: [VERIFICATION.md](VERIFICATION.md), [ROADMAP.md](ROADMAP.md), [ADR-0021 through ADR-0035](adr/), [API.md](API.md).
