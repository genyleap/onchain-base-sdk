# E05 independent reference qualification

Scope: owner-approved bounded financial protocol interfaces; development
acceptance and production release remain distinct. Candidate base
8af4b242a9cc5c8cf2b9cb52cf61395294d3f82f. No production code changes in
this increment. Existing offline ABI, numerical and real-provider
signature evidence is retained.

## Independent references

Official published deployment identities inspected 2026-12-14:

- https://developers.uniswap.org/docs/protocols/v2/deployments
- https://developers.uniswap.org/docs/protocols/v3/deployments/v3-base-deployments
- https://developers.uniswap.org/docs/protocols/v4/deployments
- https://github.com/aave-dao/aave-address-book/blob/main/src/AaveV3Base.sol
- https://aave.com/docs/aave-v3/smart-contracts/pool

The addresses are test-fixture selections, not a built-in production
registry. The V4 router selection is the published Universal Router
2.1.2; the selected quoter is the published E1A6...CA47 deployment.
V3 factory constructor state is reproduced from v3-core v1.0.0
UniswapV3Factory.sol blob 3553ce55e8d2e54478ef1eebfbc261a54f954793 and
UniswapV3PoolDeployer.sol blob 02bfd53547614f59dc50d09ad81003c5b1ecb918.

## Reproduction and safety

Use the existing full SDK install and ordinary consumer build:
```sh
cmake -S tests/consumer -B build/p11-full-consumer-ordinary \
  -DONCHAIN_BUILD_DEFI_REFERENCE_PROBE=ON
cmake --build build/p11-full-consumer-ordinary \
  --target onchain_defi_reference_probe --parallel 1
python3 tests/consumer/defi_reference_probe.py --live-and-isolated \
  build/p11-full-consumer-ordinary/onchain_defi_reference_probe
```

The adapter is C++26 using the installed SDK; the independent test-only
orchestrator uses the existing Python standard library, ABI Keccak
oracle, compiled ERC20 fixture and pinned Foundry image. No new runtime
dependency, hosted CI or default live test. Public RPC is restricted
to read methods at the fixed PublicNode endpoint. A provider-reported
finalized block is selected, all state/code calls use requireCanonical
hash selection, and the header is rechecked. The probe independently
encodes the read ABI and compares SDK calldata, result decoding and
contract identity projections. Runtime hashes are observations, not
reproducible source-to-bytecode attestations.

The local lifecycle runner uses the existing digest-pinned Anvil
container with network none, unprivileged UID, read-only filesystem,
no published ports and synthetic accounts on isolated chain 84532.
Observed runtime copies are installed at their original reference
addresses into fresh test storage, not an authenticated fork. V3
fee-tier constructor state and V2 fixture token supply are seeded
only in the isolated environment. Missing position-manager constructor
counters are handled by creating two positions and qualifying ID 1.
Reference pool initialization and all SDK-generated mutations execute
against actual observed bytecode; balances and position reads are
checked independently. No public transaction, credentials or user funds.

## Acceptance boundary

Positive measured evidence: independent ABI and state reads for V2,
V3, V4, Aave V3 and Permit2; isolated V2 liquidity/swap/removal,
V3 Router02 and NFT position mint/increase/decrease/collect, V4
hookless ERC20 position mint/increase/decrease/collect and swap,
and Permit2 allowance/nonce lifecycle. Actual receipt Transfer logs and
before/after balances for all three isolated swaps reconcile exactly
through the SDK's deriveEffects (V2 100 debit / 98 credit; V3 and V4
10 debit / 8 credit). The selected reference
deployment runtime hashes and Aave provider/proxy/oracle identities
are recorded in VERIFICATION.md.

### Aave reference lending lifecycle

The separately published @aave/core-v3 1.19.3 archive (registry gitHead
724a9ef43adf139437ba87dcbab63462394d4601) is read as bounded data, not
installed. SHA-512 integrity is pinned in the test runner. Only contract
JSON artifacts are loaded; library references are linked to independently
deployed library addresses. In the existing network-disabled EVM the
actual constructors and public administrative configuration initialize
PoolAddressesProvider, ACLManager, Pool/Configurator proxies, Oracle,
reserve aTokens/debt tokens and two synthetic ERC20 reserves. No storage
injection is used. The independent fixture deliberately sets zero
interest and fixed base prices; SDK calldata, decoded risk fields, actual
balances and debt-token supply/repay changes match exact reference
expectations. This qualifies the historical reference lending profile,
not the current Base proxy implementation or production economics.

Run separately without repeating the Uniswap/Permit2 suite:

```sh
python3 tests/consumer/aave_reference_lifecycle.py --isolated \
  build/p11-full-consumer-ordinary/onchain_defi_reference_probe
```

Not established: independent consensus/state proof or second provider,
source-to-runtime-bytecode reproducibility, deployed hook behavior and
native funding-domain qualification, qualified delegated Permit2
execution, complete independent economic obligation/trace/fee
qualification, independent security review and full platform/release
gates. The independently deployed historical Aave reference is not a
qualification of the current deployed Base proxy's mutation lifecycle.
No generic arbitrary hook or delegated profile is implied.

Base official mainnet and Sepolia HTTPS endpoints returned HTTP 403
during public preflight; two additional public providers also returned
403. PublicNode was reachable. The failed routes were not bypassed.
The existing acceptance contract is preserved; do not declare full
E05 acceptance from the narrower measured evidence. No new
implementation scope is required merely to repeat an unchanged test.
