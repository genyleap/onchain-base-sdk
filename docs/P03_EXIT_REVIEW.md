# P03 — Transactions and signing development exit review

Date: 2026-12-12. Authority: efea260e0e1412bf476f5b90ec66551ec159e6af.
Reviewed delivered lifecycle through c6f2f36 and isolated installed SDK integration on 7602a03 (fixture increment documented below).

Decision: P03 functional development acceptance under the owner-approved development/security gate split. Actual isolated local EVM execution satisfies the previously outstanding development criterion; no scope waiver. Production release remains blocked independently.

| Criterion | Observed evidence |
|---|---|
| Typed transaction preparation and immutable signing identity | f87f830, dfe896c, 87bb14f: canonical type-2 RLP, exact chain/nonce/fees/data, digest and immutable capture tests |
| Simulation, approval and external signer | 3cc7a74, 454b2cb, f68beb5: explicit approval of same immutable capture and block, wrong chain/signer/stale state negatives, real Keccak and recovery fixture, bounded RPC simulation; no key custody |
| Actual Base Sepolia read-only simulation | 007c7bd: installed HTTPS/DNS/Keccak consumer, chain 84532, finalized block 70402679, block-pinned eth_call returned 0x0012abff twice; live disabled by default; no broadcast |
| Signed wire | f84445b: canonical EIP-1559 signed envelope, digest recheck, independent transaction hash fixture, installed real crypto |
| Submission and reorg | 24a0aa2, 0654644, b285fdc, 4db80fc: conservative single-attempt tracker, scripted RPC and exact hash/nonce reconciliation, reorg/reinclusion and atomic rollback, explicit authorization, no automatic retry |
| Durable restart | e76924f, 55a1b7b, ad3142f, a336978, c6f2f36: versioned passive record, explicit durable reservation, read-only restart, opt-in Linux filesystem adapter, real competing processes and SIGKILL after mocked dispatch before outcome; duplicate blocked before RPC |
| Integrated regression and packaging | c6f2f36 local combined 43/43, installed combined 1/1, ASan/UBSan 43/43 (local leaks off), neutral 26/26, actual/negative graph PASS; hosted run 48841808377 baseline 150183516977, formatter 150183516578, journal 150183516789 PASS, leak-enabled 27/27 + installed 1/1 + ordinary 2/2, combined 43/43 + installed 1/1 |
| Actual local-chain submission, receipt and reorg | PASS. Installed SDK with native Journal, TransactionRpc, Keccak and secp256k1 candidates exercised actual prepare, block-pinned simulation, explicit approval, external digest signature and verified recovery, signed type-2 envelope, durable reservation before dispatch, actual Anvil submission, receipt and nonce, acknowledgement and deliberately dropped acknowledgement after node acceptance, same-process journal reopen/passive recovery, explicit reorg and duplicate prevention. Two fresh network-none nodes; 18 SDK RPCs and exactly one real send per scenario. Normal 2/2, SDK/fixture ASan/UBSan 2/2 (detect_leaks=0). See LOCAL_EVM.md and VERIFICATION.md. |

## Development exit evidence and scope

Fresh combined Crypto/RPC/Journal build 555095de-386f-4aaa-a5ac-29176416015e exited 0, CTest 62/62, lexical/actual/negative graph and install PASS. Installed consumer initially failed compile because TransactionHash has no direct equality; corrected comparison of its underlying Hash256 value, incremental build PASS, CTest 4235c22b-79aa-43b6-bfc5-c552fda56691 exited 0, 2/2. Full combined instrumented SDK build 88548fab-4246-4168-91c2-61e25d182e71 exited 0, 62/62 and install PASS; fresh instrumented installed consumer 147a831f-165f-4bd6-8dad-530c8a82c240 exited 0, CTest 63b69f25-ce6b-406a-b44d-b02bf5080d58 exited 0, 2/2, ASan/UBSan detect_leaks=0. Actual SDK-generated EIP-1559 transaction hash 0x718544fda8f05739d57a96a8f3420d64de9b47af2f5b295296e5dbdba323dc37 was mined on each disposable chain, then removed by controlled revert and replacement. Nonce 1 -> 0; missing receipt alone cannot clear inclusion, explicit replacement required. No duplicate dispatch. Prior real process death tests used mocked transport; new fixture reopens the native journal in the same process. The test-only bridge forwards actual RPC to Cast inside Anvil, not production TLS transport. Public deterministic signing identity funded exclusively inside isolated nodes; no public chain write or real funds. Reproduction: tests/consumer/local-evm-transactions/README.md.

P03 is 1/1 accepted development packages; P04/P05/P09 are dependency-ready. P06 remains independently in progress through P02. Overall 4/12 (33.3%).

## Independent production gates

Security run 48837889320 failed solely on provenance; all three diagnostics passed. Trusted public keys, maintained exact Boost/OpenSSL candidates, broader platform qualification, external security audit, independent binary ABI comparison and storage-device/power-loss fault qualification remain open. Linux journal assumes protected ancestors/private directory, local filesystem exclusive creation and honest fsync; process death is not power-loss proof. Provider observations are not independently authenticated canonicality/finality proof; replacement block evidence is explicit caller attestation. No production or release approval, no real transaction sent. Carry remaining gates into P10/P11 without waiver.

Evidence: [VERIFICATION.md](VERIFICATION.md), [ROADMAP.md](ROADMAP.md), [ADR-0021 through ADR-0035](adr/), [API.md](API.md).
