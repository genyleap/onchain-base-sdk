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

### Finite ERC20 and Permit2 authority obligations

The separate opt-in authority reference runner uses a fresh synthetic
ERC20 and pinned observed Permit2 runtime in the network-disabled EVM.
Six operations (finite ERC20 approval and revocation, finite Permit2
approval, sequential nonce invalidation, revocation and unordered nonce
invalidation) independently reconcile exact persistent states against
SDK ObligationReview. The two synthetic account balances are unchanged,
no Transfer event occurs, and the other reviewed authority states remain
unchanged for each operation. Exact type-2 transaction fields, parent
block/receipt identity, effective execution gas price, native fee debit
and local fee budget are checked. Rejected decision, changed block and
duplicate obligations fail review. Final run 9096fcf9-26d0-460a-8180-426254d0ed72
exit 0, six of six. No signed or delegated transfer, public mutation,
operator approval qualification, full trace or Base L1/operator fee
claim. See VERIFICATION.md.

### ERC721 operator revocation obligations

The authority runner also has an explicit operator-only mode using
locally deployed, digest-checked OpenZeppelin ERC721 and ERC20 test
fixtures without public RPC. The NFT is minted to the synthetic
owner by its constructor. A synthetic blanket grant is used only to
establish the negative review case and the revocation fixture:
ObligationReview rejects it with ForbiddenAuthority. Revocation and
already-inactive revocation both match observed ApprovalForAll events,
operator state, unchanged NFT ownership, token-specific approval and
asset balances. Exact local execution gas is independently reconciled.
All three cases PASS, session 5069ecfa-5474-4eda-80c1-1aaef89106c6
exit 0. This qualifies the restricted ERC721 operator transition model,
not arbitrary deployed NFT implementations or delegated execution.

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

The subsequent installed C++26 lending-review adapter composes the
actual four borrower operations with ObligationReview. Independently
specified expected collateral/debt/health transitions match observed
account data; complete receipt ERC20 gross effects and before/after
owner balances reconcile. Parent block, transaction identity, nonce,
calldata, empty access list and type-2 fee arithmetic are correlated.
Actual native gas debit and maximum wire fee budget match the SDK.
Rejected approval, changed block/health evidence and insufficient
fee budget are rejected for every operation. Four reviewed operations
PASS (session df8d966e-5e28-40a7-b5bc-24ac3e61474a exit 0).
This is retrospective evidence using an isolated reference execution,
not a prospective approval or independently authenticated trace.
Only local L2-style execution gas is observed; Base L1/operator fees,
allowance obligations, nonzero rates and current deployment remain open.

Run separately without repeating the Uniswap/Permit2 suite:

```sh
python3 tests/consumer/aave_reference_lifecycle.py --isolated \
  build/p11-full-consumer-ordinary/onchain_defi_reference_probe
```

### V4 native funding and reviewed static hooks

Five runtime identities (Permit2, PoolManager, PositionManager, Universal
Router and StateView) match the previously observed pinned Keccak hashes
at the provider-reported finalized block 70455432. Separate isolated
runs use fresh synthetic storage and balances. Native single-pool mint,
increase, exact input/output swap, decrease and collect all pass.
Every payable operation requires an empty target funding balance before
and after, compares the SDK msg.value with the expected cap and measures
actual native debit net of receipt gas against PoolManager balance.
The tested refund is exclusively the synthetic fixture's excess value;
no third-party balance is involved or authorized. This is not a generic
shared-router funding-domain proof or a native multihop execution test.

The static Hook fixture is independently compiled with existing solc
0.8.30+commit.73712a01, optimizer 200, Cancun, metadata hash disabled.
Source/runtime SHA-256 checked; runtime is installed at exact permission
addresses solely in the network-disabled synthetic EVM. It counts
beforeSwap, beforeAddLiquidity and beforeRemoveLiquidity, requires
manager caller and empty hookData, and returns no delta or fee override.
BeforeSwap-only pool is seeded with independent reference calldata.
Actual SDK HookSwapReview and HookLiquidityReview use same-block slot,
code and position observations, including owner, decoded packed position
and uint128 liquidity. A test-only provider verifies the exact canonical
pool preimage and returns the independent Keccak digest (not a general
crypto provider). Static exact-input swap and all four reviewed liquidity
operations execute successfully; callback counters and position/asset
changes match. Neither arbitrary deployed hook behavior nor dynamic-fee,
reviewed multi-hop, or returned-delta behavior is qualified by this run.

The subsequent installed position-review adapter reconciles all four
hook liquidity operations with SDK ObligationReview. NFT identity,
owner and token-specific approval, liquidity, ERC20 gross receipt
effects, before/after balances and exact local type-2 execution fee
are checked. Mint identity is correlated by nextTokenId, owner NFT
count and canonical mint event. Missing NFT obligation, changed
liquidity and rejected approval are rejected. Four obligation cases
and the static swap regression PASS (session
5a6b12c3-864e-4434-8e1e-2b086586e213 exit 0). Retrospective isolated
evidence only; not current deployed hook qualification or an
independent trace proof. Allowance/operator and Permit2 persistent
obligations remain separate.

Run separately without repeating previous suites:

```sh
python3 tests/consumer/v4_native_reference_lifecycle.py --isolated \
  build/p11-full-consumer-ordinary/onchain_defi_reference_probe
python3 tests/consumer/v4_hook_reference_lifecycle.py --isolated \
  build/p11-full-consumer-ordinary/onchain_defi_reference_probe
```

### V4 dynamic fee and two-hop execution

A separate independently compiled beforeSwap-only hook fixture sets a
300 ppm cached LP fee and returns a fixed 500 ppm override with no
returned delta. The existing SDK HookSwapReview and HookPathReview
prepare single-pool and mixed dynamic/hookless two-hop exact-input and
exact-output plans. A test-only provider verifies the exact canonical
pool preimages against independent Keccak hashes. The reference
PoolManager swap logs establish the actual 500 ppm fee while the
cached observation remains 300 ppm; callback counts and exact asset
changes are checked. Changed fee observations and rejected decisions
cannot prepare the reviewed path. Native two-hop exact-input/output
plans use two hookless pools and verify exact wei, gas-adjusted debit,
intermediate owner balances and whole-balance refund in an empty
synthetic funding domain. All six executions pass.

```sh
python3 tests/consumer/v4_path_reference_lifecycle.py --isolated \
  build/p11-full-consumer-ordinary/onchain_defi_reference_probe
```

The dynamic fee cap remains a bound on the observed cached fee, not an
execution-time cap. The fixture uses a fixed override for reproducible
qualification, not arbitrary deployed hook semantics. This execution
covered two hops at that revision.

### V4 three- and four-hop execution

The installed C++26 reference adapter now accepts two to four hops and
checks every observed pool preimage, slot, block and fee. Each hop count
runs in a fresh network-disabled EVM using the same pinned runtime
identities. Mixed dynamic/hookless and native hookless paths execute
both exact-input and exact-output against the reference contracts.
All intermediate owner ERC20 balances remain unchanged; swap events
establish actual fees and the dynamic hook executes exactly once per
reviewed mixed path. A rejected decision, changed fee or last-hop
block observation cannot prepare the mixed path. For native paths,
gas-adjusted owner debit equals the manager's native balance increase,
router balance is zero before/after, and unused value is returned.
All 14 scenarios (six previous plus eight new) PASS, session
4b5c4233-0cdd-4701-9063-47ccb1fc9ac2 exit 0. The command above now
covers all three hop counts. Exact effects and gas are in VERIFICATION.md.
No shared funding-domain authorization or execution-time dynamic fee
cap is implied. A zero-balance snapshot alone is not evidence of
exclusive funding ownership or of execution-time isolation. The
existing whole-balance refund policy is restricted to independently
authorized funding domains; this increment does not relax that
boundary, execute any shared-domain settlement or qualify it.

### Deployment provenance cross-check

The opt-in read-only deployment_provenance.py runner compares the five
pinned V4/Permit2 runtime identities at one provider-reported finalized
Base block against public Sourcify API v2 verification records. It
requires the chain/address identity, exact observed runtime bytes and
equal reconstructed runtime; only declared zero-placeholder immutable
substitutions at compiler-reported nonoverlapping ranges are accepted.
No metadata masking, arbitrary substitutions or compiler execution.
Initially four of five records reconciled; PositionManager was rejected
because its transformation IDs differed from compiler reference IDs.
The subsequent comparator requires complete, nonoverlapping immutable
coverage and a unique bijection of entire reference groups by exact
offset/length signatures, preserving any shared IDs. All eight
PositionManager groups (40 ranges) reconcile uniquely; no source AST
identity is inferred. All five pinned runtimes now reconcile byte for
byte after declared immutable substitutions (5/5, session
23d92749-db1e-4678-af1c-1d10b17efc1b exit 0); the PositionManager result
is separately labeled IMMUTABLE_RANGE_RECONCILED. All five records
are provider-attested rather than local source recompilation and have
runtimeMatch=match, not exact_match. This is narrow cross-provider
compilation/runtime evidence, not source identity, constructor
authentication, independent compiler reproducibility or consensus/state
proof. Synthetic comparator tests PASS 16/16.
See VERIFICATION.md for the anchored result.

### Aave V3 deployment provenance cross-check

The opt-in --aave-read-only mode pins the previously recorded Base
Pool proxy, PoolAddressesProvider, AaveOracle and L2PoolInstance
implementation addresses and runtime hashes. At a single canonical
finalized block it verifies the implementation slot and four reciprocal
provider/pool/oracle getter identities. All five identity checks PASS.
All four compilation/runtime records reconcile against Sourcify and
the pinned RPC runtime bytes: Provider BYTE_EXACT; proxy, oracle and
implementation IMMUTABLE_RECONCILED. The first three records report
exact_match, while L2PoolInstance reports match. Combined with the
existing five V4/Permit2 records, nine of nine reconcile, session
69543f25-a706-4c1b-adfa-e760c0c930dd exit 0. Synthetic comparator and
linkage checks PASS 23/23; changed address and noncanonical address
word rejected. The fixed implementation is not automatically repinned.
This is read-only, provider-attested identity evidence, not a local
recompilation, deployment transaction or state proof, nor qualification
of the deployed pool mutation lifecycle.

### Complete selected Uniswap runtime record cross-check

The explicit --uniswap-read-only scope adds the previously recorded V2
router/factory, V3 factory/quoter/router/positions and V4 quoter runtime
identities. All seven records reconcile; SwapRouter02 uses the existing
bijective immutable range-group rule. Ten same-block getter checks
correlate configured factories, wrapped native token and V4 pool
manager; the selected SwapRouter02 factoryV2 getter is zero, not a
qualification of V2 routing through that deployment. The --all-read-only
scope checks all sixteen pinned runtime records and fifteen identity
links under one finalized block anchor. Session
44ff79f3-0593-4769-b60e-68d3ad043b67 exit 0. Existing synthetic comparator
and Aave linkage cases PASS 23/23. This completes the selected provider
runtime record comparison, not independent local source recompilation,
constructor semantics or the full E05 acceptance gate.

### Historical Base fee reconciliation

The opt-in base_fee_reference.py runner uses the existing installed
C++26 consumer and two historical type-2 receipts from the first eight
indices of fixed finalized Base block 0x4354a3c. It verifies transaction,
receipt and block identity, canonical quantities, the EIP-1559
effective gas price and same-block L1Block operator parameters and
GasPriceOracle operator fee. Independent integer arithmetic agrees
with SDK operatorFee and compose for both receipts. The selected
Jovian formula is explicit, not inferred by the SDK. Both observed
operator parameters are zero, so live evidence cannot distinguish
the formulas; nonzero synthetic inputs distinguish them and negative
cases reject mismatches and overflow. Synthetic 6/6 and historical
2/2 PASS. The subsequent test-only L1 reference reconstructs the published
type-2 bytes and verifies their transaction hashes; a bounded FastLZ
level-1 size counter and Fjord regression formula use independently
read L1Block base/blob fees and scalars. Both receipts match exactly:
3033/1655 and 405/236 wire/compressed byte sizes, respectively.
Nineteen additional boundary cases PASS. This is independent
recomputation for the two selected samples, not a general compression
equivalence proof, independent L1 origin proof or proof of actual
charged fees. No public writes. See VERIFICATION.md.

### Isolated authority call-trace reconciliation

The existing authority lifecycle now compares the local callTracer
root against the correlated type-2 transaction and receipt for six
ERC20/Permit2 and three ERC721 authority operations. The restricted
direct-call profile requires exact sender, destination, calldata,
zero value, matching gasUsed, expected return data, successful
execution and no nested calls. The existing state, event, balance,
fee and SDK obligation checks remain in force. Ten synthetic trace
cases (one positive, nine negative) and nine isolated executions
PASS in session adb28074-bf64-48b0-a42c-cbaf7acfa58e, exit 0.
The synthetic blanket grant remains a rejected SDK review, not
permission to grant authority. Trace observations come from the same
network-disabled reference EVM, not an independent execution engine.
No public tracing service, arbitrary trace analyzer, full opcode/state
diff proof or deployed execution qualification is implied.

### Isolated static V4 nested call-trace reconciliation

The existing static hook lifecycle checks five reviewed swap/liquidity
operations with local callTracer observations. The bounded fixture
profile validates root identity and receipt gas, allowed destinations,
CALL/STATICCALL types, parent identities, zero native value, successful
frames and exactly one manager-originated leaf callback with expected
selector and return data. All five operations PASS (71 total frames)
and eleven synthetic cases PASS, session
310d3238-f5ae-4d3d-abc9-e31447060543 exit 0. Existing swap balance and
callback counters, plus liquidity NFT, gross effects and local fee
checks remain in force. This is same-engine trace evidence restricted
to synthetic static ERC20 hooks, not complete calldata semantics,
independent opcode/state proof or arbitrary deployed hook qualification.

### Isolated historical Aave nested call-trace reconciliation

The existing historical reference lending lifecycle now checks four
borrower operations against bounded local callTracer trees. Root
identity and receipt gas, exact initial proxy implementation call,
fixture deployment destinations, call type and execution-context
continuity, zero native value and successful frames are checked.
Supply, borrow, repay and withdraw PASS with 11, 22, 19 and 14
frames respectively (66 total); ten synthetic comparator cases PASS.
Session 122dd3f3-6657-445f-946a-ed120382cde5 exit 0. Existing risk,
gross effects, balances and exact local fee checks remain intact.
Same-engine historical fixture evidence only; no arbitrary delegated
execution, full nested calldata semantics, opcode/state-diff proof,
or current deployed Base Aave mutation qualification.

### Isolated V3 position obligation reconciliation

The separate v3_position_reference.py runner verifies pinned V3 factory
and position manager runtimes and independently evaluates the Q96
square-root endpoints for the fixed price-one, ticks -10/+10
synthetic fixture. The expected liquidity sequence is 200060,
220066, 210066 and 210066 for mint, increase, decrease and collect.
All four operations reconcile NFT ownership, approval, mint event,
gross token effects, balances, transaction identity and exact local
execution fee with the existing SDK ObligationReview. The decrease
accrues owed tokens without immediate owner credit; collect credits
four units of each token. Session 277eb0b8-84ee-4058-ab10-a872258cda5b
exit 0, four of four PASS. This is fixed synthetic ERC20 reference
evidence, not arbitrary position pricing or deployed-state qualification.

### Independent synthetic fixture source reproduction

The existing compiler script now provides a nonmutating --check mode
and includes both static and dynamic V4 hook fixtures. Using the
already installed exact solcjs 0.8.30 and pinned OpenZeppelin 5.2.0
Solidity source tree, ten of ten selected artifact records match:
ABI, source digest, runtime bytes and hash, settings, and creation
bytes/hash wherever the committed artifact includes them. Session
139f827d-aa39-4365-85ff-64ac9ab95b9b exit 0. No fixture overwritten.
This reproduces synthetic fixtures, not the sixteen deployed contract
sources, and is not independent compiler implementation validation.

Not established: independent consensus/state proof or second provider,
source-to-runtime-bytecode reproducibility, deployed hook behavior,
shared funding-domain qualification,
qualified delegated Permit2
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
