# P05 — Base extensions development exit review

Date: 2026-12-13. Authority: efea260e0e1412bf476f5b90ec66551ec159e6af.
Decision: P05 development accepted under the existing development/security gate split. The bounded external implementation criterion passed; independent production and release qualification remains mandatory.

| Canonical criterion | Evidence and limits |
|---|---|
| L2 fees | ADR-0058/0066/0067/0068: checked uint256 composition, typed type-2 receipt observation, explicit Isthmus and Jovian formulas, absent versus explicit receipt parameters. Same-block public Base Sepolia comparison with L1Block and GasPriceOracle passed for zero parameters at finalized height 70733210. Independent nonzero arithmetic qualification PASS: nine protocol-width input tuples, 18 SDK/EVM/Python integer matches in normal and SDK/consumer ASan/UBSan isolated fixtures. The local arithmetic-only runtime is not the deployed OP Stack oracle; nonzero public-chain comparison remains unverified. |
| Finality | ADR-0061/0062: passive classification, block-pinned RPC observation and identity recheck; installed live Sepolia and synthetic mismatch cases passed 2/2. Provider evidence is not independent consensus proof. |
| ERC-8021 | ADR-0063/0064/0065/0069: bounded schemas 0/1/2, explicit unsigned attribution preparation, independent RLP vectors, immutable draft pin and Ox published exact vectors. New normal and instrumented SDK 63/63 each, installed consumer 38/38. Installed interoperability bridge implemented and verified under GCC 16.2 ASan/UBSan (1/1 CTest, four shared-profile round trips and negative inputs). Pinned Ox bc7121d8daaefdb99dd572cdb6265a2dc21e2a33 independently transpiled from 15 unchanged runtime modules with TypeScript 5.8.3 (upstream lockfile integrity matched). Installed bridge and actual external CTests PASS 2/2; all four shared-profile cases pass in both directions (8/8), with exact compact wire equality. Draft PR 1209 remains unmerged; SDK profile is not full standard or wallet integration. |
| Documented Base RPC extensions with versioned conformance | ADR-0059/0060/0062/0066/0068: typed read-only GasPriceOracle, finality and receipt observations, chain and block identity checks. Installed public Sepolia smoke tests passed and full network regression 126/126 at 6dda833. |

## Functional exit

The owner explicitly approved isolated Ox test-toolchain retrieval and build on 2026-12-13. The pinned reference checkout, TypeScript lock integrity and generated runtime closure were verified; no upstream lifecycle scripts, global installation or production SDK dependency. The actual independent runtime criterion passed. Full upstream ERC-8021 equivalence, finalized standard status, broader chain-ID/CBOR acceptance and production provenance are not claimed.

Current independent production/release gates remain open: trusted-key dependency provenance, external audit, leak-enabled diagnostics, automated formatter, current desktop/platform qualification, complete release checks. No hosted CI claim, no public writes or production authorization. Overall accepted development packages 7/12 (58.3%); P05 and P06 accepted. P07 and P08 now dependency-ready; P09 retains independent eligibility according to the canonical roadmap.

Evidence: [VERIFICATION.md](VERIFICATION.md), [ROADMAP.md](ROADMAP.md), [ADR-0069](adr/0069-erc8021-reference-conformance.md).
