# Isolated local EVM qualification environment

Status: owner-authorized provisioning and node readiness verified on 2026-12-12; P03 installed SDK lifecycle, P04 ERC-721/ERC-1155 dispatcher smoke and P04 minimal stateful token semantics fixtures locally verified. Full EIP conformance (including exhaustive event argument checks, broader edge cases and independent production-grade token interoperability) remains open. This environment is strictly for local development, never a public chain or production service.

## Version and source

- Foundry/Anvil 1.7.1, Linux x86-64, commit 4072e48705af9d93e3c0f6e29e93b5e9a40caed8, build profile dist.
- Official release: https://github.com/foundry-rs/foundry/releases/tag/v1.7.1
- Archive: foundry_v1.7.1_linux_amd64.tar.gz, 98,596,412 bytes. SHA-256: cf7e688ed0c4c48adffca788b496076e31060b67ac5afe1e43dbb5499c20c88b. Remote file checksum matched both the publisher's sidecar and GitHub release asset API digest (asset 415095756). Archive and verification sidecars cached under ignored build/anvil-v1.7.1; archive not executed or extracted.
- GitHub API reported three attestations for this archive digest. Installed gh does not support attestation verify; no cryptographic attestation verification claimed. Independent provenance is an outstanding release gate. The server policy disallowed unshare and sha256sum; used the approved file-checksum tool and Docker isolation instead.
- Official container pinned by digest (not a mutable tag): ghcr.io/foundry-rs/foundry@sha256:8347b728d5d393dac1c018691b36f506d23b9dcd78341d40ea0fcb11c3a19cdd. Docker pull completed and RepoDigests and anvil --version were observed. Container artifact attestation remains unverified.

## Reproduce the isolated node

Run only on the approved test host with the image already pulled. Do not expose ports, mount operational data or enable fork URLs. No host-wide installation is needed.

```sh
docker run --rm --name onchain-sdk-anvil-qualification-171 \
  --network none --read-only --cap-drop ALL \
  --security-opt no-new-privileges --user 65534:65534 \
  --tmpfs /tmp:rw,nosuid,nodev,noexec,size=64m \
  --memory 512m --cpus 1 --pids-limit 128 --entrypoint anvil \
  ghcr.io/foundry-rs/foundry@sha256:8347b728d5d393dac1c018691b36f506d23b9dcd78341d40ea0fcb11c3a19cdd \
  --host 127.0.0.1 --port 8545 --chain-id 31337 --accounts 2 --no-mining --silent
```

The RPC address exists only within the isolated container's loopback namespace. Use only the named test container for test RPC, never a public provider. Dispose of the node with docker stop onchain-sdk-anvil-qualification-171. The --rm option removes the container, including its ephemeral test state.

## Observed readiness evidence

Docker inspect confirmed NetworkMode=none, ReadonlyRootfs=true, no published ports, User=65534:65534. Anvil reported 1.7.1 and the expected commit. Cast read chain 31337 and initial height zero. Snapshot 0x0, mine, revert and mine replacement after timestamp change all succeeded. Height-one hashes differed:

- Original: 0x27827340d6032554799426de796245e11392e23514dd9fd765683a7d6d77d077
- Replacement: 0xf9da2db6e17ba5ca8da215c39974bea5d1feea3d9f57036ed599cc56f439d9f7

A second snapshot (0x1) preceded a test-only 1 wei transfer between disposable default Anvil accounts. Cast sent with the node's unlocked test account (not an SDK signer). Transaction hash 0x1e3de25b4af9675df9277c41eabd89ed126568641531fea45b11b091b78806c3. After explicit mining: type 0x2, status 0x1, height 2, block hash 0x81eeee09fbf02273a00292cb9785643306eba6a13caded58a4443b4f752bea06, gas used 0x5208, sender nonce 1. Revert returned true, receipt became null and sender nonce returned to 0. No public write or real funds. No private key or credential recorded.

The temporary container was stopped and absence confirmed via Docker inventory. Only the pinned image and downloaded archive/sidecars remain cached. No persistent service or operational data mutation.

## Remaining acceptance

The standalone installed EventsRpc consumer under tests/consumer/local-evm-events now verifies actual EVM log replay and replacement-branch recovery via a test-only Cast stdio bridge. Each test owns a fresh network-disabled node, uses two disposable test transactions, drops one actual read reply, restores the checkpoint and replays the replacement block. Ordinary and ASan/UBSan fixtures passed 1/1 each (17 real RPC reads per run). This is SDK event replay evidence, not direct production transport, durable application effect integration, or SDK transaction signing qualification. P03 installed SDK fixture under tests/consumer/local-evm-transactions now exercises real prepare/simulate/approve/sign/journal/submit/receipt/nonce and ambiguous delivery/reorg without duplicate dispatch. Normal and instrumented 2/2; combined Crypto/RPC/Journal 62/62 in each build. Public scalar-one test signer funded only inside network-none nodes; actual SDK signing digest and recovered address verified, raw submission once, actual receipt and nonce reversion, reopened native journal and duplicate blocked. P03 development exit accepted; independent production gates remain. P06 requires actual nonempty EVM logs, recovery across a controlled fork and connection interruption, replay and consistent atomic application effects/checkpoints. Run all interactions inside the isolated test boundary; do not relax the no-public-route constraint to connect the SDK. No P06 phase acceptance, independent security review, power-loss or native desktop claim. See P03_EXIT_REVIEW.md and P06_EXIT_REVIEW.md.


## P04 ERC-721 / ERC-1155 EVM selector and result smoke

The opt-in consumer at `tests/consumer/local-evm-contracts` deploys a small test dispatcher to the isolated Anvil node using its disposable unlocked account. The runtime checks both the four-byte selector and exact calldata size; a mismatch reverts. The harness then uses `anvil_setCode` to install a fixed response fixture for each selector and calls the prepared SDK calldata through `eth_call`.

The installed C++ consumer verifies ERC-721 `balanceOf`, `ownerOf`, `isApprovedForAll`, `name`, `transferFrom` and ERC-165; ERC-1155 `balanceOf`, `balanceOfBatch`, `uri`, `setApprovalForAll` and `safeTransferFrom`. It decodes ABI uint256, address, bool, string and dynamic uint256-array results using the SDK. Full argument words and dynamic offsets remain covered by golden calldata tests.

Observed: normal local EVM CTest 1/1 passed (6.22 s); ASan/UBSan local EVM CTest 1/1 passed (6.03 s) with `detect_leaks=0` due the documented LeakSanitizer runner limitation. Both used the digest-pinned image, no network, no published ports and a disposable contract. This dispatcher is not an ERC-721/ERC-1155 storage or authorization implementation; it proves selector/size dispatch and the prepared-call/result-decoder path through an executing EVM, not token semantic compatibility.

Reproduce after installing the SDK:

```sh
cmake -S tests/consumer/local-evm-contracts -B build/local-evm-contracts \
  -G Ninja -DCMAKE_CXX_COMPILER=clang++ \
  -DCMAKE_PREFIX_PATH=/path/to/sdk-prefix \
  -DONCHAIN_RUN_ISOLATED_EVM=ON
cmake --build build/local-evm-contracts
ctest --test-dir build/local-evm-contracts --output-on-failure
```

Docker must already have the pinned Foundry image cached locally. The runner uses `--pull never` and `--network none`. See ADR-0055.


## P04 stateful ERC-721 / ERC-1155 token semantics

The opt-in consumer at `tests/consumer/local-evm-token-semantics` deploys real, minimal Solidity fixtures from checked-in creation bytecode and ABI artifacts. It exercises actual EVM storage and authorization rather than a selector-only dispatcher:

- ERC-721 constructor mint, balances, ownerOf, getApproved, isApprovedForAll, approve, operator approval, transferFrom by token-approved account, safeTransferFrom by approved operator (both overloads), approval clearing, name/symbol/tokenURI and ERC-165.
- ERC-1155 constructor mint, balanceOf, dynamic balanceOfBatch, operator approval, safeTransferFrom, safeBatchTransferFrom, URI and ERC-165.
- ERC-721 Transfer/Approval/ApprovalForAll and ERC-1155 TransferSingle/TransferBatch/ApprovalForAll event topics on successful writes; reverted writes must have no logs.
- Accepting and rejecting receiver contracts for ERC-721 onERC721Received and ERC-1155 single/batch callbacks, including rollback when a receiver returns an invalid selector.
- Expected reverts for unauthorized ERC-721 transfer, unauthorized ERC-1155 transfer, insufficient ERC-1155 balance and rejecting receiver callbacks.

The C++ consumer prepares and decodes calls with the SDK's handwritten Erc721/Erc1155 modules, imports generated bindings from the checked-in Solidity ABI artifacts, compares generated calldata to handwritten calldata, and exercises generated output decoders against the deployed contracts' real return bytes. The runner verifies each artifact's compiler version, settings, Solidity source SHA-256 and creation/runtime bytecode SHA-256 before deployment.

Observed: stateful token semantics CTest 1/1 normal and 1/1 ASan/UBSan. The separate dispatcher smoke also passes 1/1 normal and 1/1 ASan/UBSan. LeakSanitizer is disabled because of the documented runner ptrace limitation. Both fixtures use the pinned Foundry image, no network, no published ports and disposable local Anvil accounts.

These deliberately small fixtures implement the core event topics and receiver callbacks needed by the tested paths. The runner checks exact event topics, indexed topics and non-indexed data against the transaction calldata, but the fixture set does not cover every standard event or edge case. They remain semantic integration fixtures, not complete EIP conformance or production-token audits. See ADR-0057.

### Independent implementation profile

The optional `ONCHAIN_TEST_OPENZEPPELIN=ON` profile deploys thin wrappers around OpenZeppelin Contracts 5.2.0 in the same isolated Anvil environment. Its C++ module bindings are generated from its own Solidity ABI artifacts, not the minimal fixture ABI. The same consumer checks state transitions, authorization, exact receipt event data/topics, receiver acceptance/rejection and rollback. Normal and ASan/UBSan CTest each passed 1/1 on Linux with Clang 23.1.6; leak detection remains disabled by the runner limitation. The pinned source digest and upstream MIT license are retained with the fixture artifacts. OpenZeppelin and Solidity are fixture-generation dependencies only, not SDK runtime dependencies.

Both NFT profiles also deploy OpenZeppelinERC20Fixture (pinned 5.2.0), with independent generated bindings and real local supply, balance, allowance, metadata, approval, direct/delegated transfers, zero transfer, revocation and revert checks. Transfer/Approval indexed addresses and raw amount words are validated against receipt logs. See the installed consumer README and VERIFICATION.md. The ERC-20 fixture is shared, not two independent ERC-20 implementations.

## P05 nonzero operator fee arithmetic

The opt-in installed consumer at `tests/consumer/local-evm-operator-fees` compares nine fixed protocol-width input tuples and both explicit fee formulas with independent EVM arithmetic and Python integers. Deploy an arithmetic-only runtime to the digest-pinned network-none Anvil node on chain 31337; verify runtime bytes, execute MUL/DIV/ADD and return two exact ABI words. Check zero and constant-only cases, nonzero scalar, floor boundaries, formula divergence and maximum uint64/uint32 operands. Normal and SDK/consumer ASan/UBSan fixtures PASS 1/1 each, 18/18 comparisons per run (5.35 s normal, 3.44 s instrumented; detect_leaks=0). See VERIFICATION.md. No actual OP Stack predeploy, refund or nonzero public-chain charge proof; no public write, runtime dependency or production approval.

## P06 combined real EVM and durable application effects

The installed EventsRpc fixture at `tests/consumer/local-evm-events` now connects ReplayCommitter to a disposable SQLite store through the test supervisor. The store independently encodes portable v1 checkpoint bytes from real Anvil headers and receipts and compares all retained identities before each transaction. It uses DELETE journal mode, synchronous=FULL, exact checkpoint compare-and-swap, atomic effect row inserts/deletes, integrity checks and fresh connections on each operation. Actual replacement-block replay follows a dropped read response and a deliberately unknown committed rollback acknowledgement. The SDK freezes on unknown, reloads the committed anchor, attests the retained path and applies the new branch once. Four atomic commits and three reloads; duplicate writes fail. Normal and SDK/consumer ASan/UBSan 1/1 each (10.27 s and 6.91 s, detect_leaks=0); 17 actual SDK RPC reads per run. No public writes, persistent service or runtime SDK dependency. Actual node WebSocket interruption and combined process-crash testing are not established by this bridge; see P06_EXIT_REVIEW.md.

## P06 actual node WebSocket subscription lifecycle

The combined real-EVM/SQLite fixture now uses the digest-pinned image's Cast client over ws://127.0.0.1:8545 inside the existing network-none container. Each branch starts a separate `cast logs --subscribe` filtered to the disposable contract, then mines the transaction and checks the returned log's transaction and block hash against its receipt. Container-local GNU timeout terminates each client with exit status 124. Normal and SDK/consumer ASan/UBSan CTest 1/1 each, 23.44 s and 23.85 s respectively; both retain 17 actual SDK RPC reads, four commits, three reloads and lost rollback acknowledgement. The first external subscriber terminates before SDK replay, and the second observes the replacement branch. This is actual node-side plain-WebSocket lifecycle evidence, not a direct SDK WSS connection failure. The SDK HTTP read bridge still injects a dropped response; no public endpoint or new dependency. See P06_EXIT_REVIEW.md.

## P06 installed SDK WSS transport fault/replay bridge

The installed EventsRpc/Wss consumer now performs authenticated one-shot TLS/WebSocket exchanges with ephemeral loopback peers. After a peer receives the SDK read request, its test-only supervisor executes the allowed read via Cast on the isolated node's actual plain WebSocket service. The bridge correlates real results with the SDK request ID, never exposes a node port, never permits arbitrary RPC or raw TCP forwarding, and closes the actual peer TCP socket after one executed eth_chainId read before returning its result. SDK detects InvalidReply/Unknown and caller-driven recovery uses fresh TLS/WSS connections. 17 real node WS reads, one abrupt TCP close, four atomic SQLite commits, three reloads, lost rollback acknowledgement, replacement branch and duplicate suppression. Normal CTest 1/1 (28.73 s) and installed instrumented P06 SDK/consumer 1/1 (31.97 s, detect_leaks=0). Prior installed persistent SDK WSS controlled-loopback and independent Cast node subscription tests remain complementary evidence. The bridge is application-level and test-only; not native direct persistent SDK subscription to Anvil, node-originated failure or production transport. P06 functional exit accepted; see P06_EXIT_REVIEW.md.

## 2026-12-14 — EarnRpc installed EVM qualification (ADR-0170)

At a0388ba, refreshed the existing Clang 23 RPC/Keccak/HTTPS install prefix and configured a separate standalone EarnRpc consumer with -g0 and the existing Boost.JSON prefix. Rebuilt installed module interfaces and linked both executables. CTest PASS 6/6 (18.91 s), process 9cb37e97-f420-41d9-9f32-c0b8e0b954c5 exit 0. Five installed scripted scenarios plus one independent EVM suite (18.83 s): vault 9 actual exact reads; position, comparison, zero and changed branch 11 each (53 total). Digest-pinned network-disabled Anvil with zero unlocked accounts and synthetic chain 8453; verified two compiled Solidity read-method runtimes, exact independent call parameters and replies, integer-floor conversion, position comparison, and actual replacement-block rejection. Container stopped and absence confirmed. Pinned formatter, diff checks and installed concrete-provider isolation PASS. Initial shell redirection was rejected by restricted mode; generated artifact via permitted compiler stdout and explicit file-write tool. No production source change, new dependency, public network, signing, funds or hosted CI. Fixture does not establish full ERC-4626 conformance, deployed Morpho authenticity, real service access, independent finality, fresh sanitizer/non-Linux qualification or comprehensive authority audit. P08 remains open (8/12 accepted). Free disk observed 4.8 GiB after the run, with no cleanup performed by this increment.

## 2026-12-14 — Verify registry independent synthetic EVM qualification (ADR-0171)

At bc4efb5, added opt-in installed VerifyRpc EVM consumer and digest-checked Solidity candidate ABI oracle compiled with existing solcjs 0.8.30. Reconfigured existing standalone Clang 23 consumer using refreshed prefix from ADR-0170; installed interfaces rebuilt as needed and both executables linked. CTest PASS 5/5 (9.12 s), process 22427ea7-5550-4f21-98c9-49b343615305 exit 0. Four scripted scenarios plus independent EVM suite (9.10 s): selected head 4 exact reads, acquired current heads 6, rejected consumer 5, changed latest head 6 (21 actual reads). Supervisor independently checks full ABI calldata including dynamic bytes, actual positive/negative bool, header identity and timestamp; verifies runtime bytes on pinned blocks. Pinned network-none Anvil, zero unlocked accounts, historical synthetic Base Sepolia identity, no signing or public network; container stopped and absence confirmed. Pinned formatter/layout PASS after correcting alias spacing; diff and installed concrete-provider isolation PASS. No production source or new dependency. This closes candidate ABI execution/installed interoperability only, not actual deployed SignerRegistry proxy linkage, signer validity, real resource-bearing signature, service access or authorization. Prior restricted signature generation not bypassed. Comprehensive authority audit, full regression, new sanitizers/non-Linux and production gates remain open. No hosted CI. P08 remains open (8/12 accepted).
