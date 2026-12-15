# Verification evidence

The [2026-12-14 numerical-safety audit](TYPE_SYSTEM_AUDIT.md) records exact changed-file compiler, sanitizer, native capability and residual-risk evidence.

## 2026-12-12: P04 Solidity ABI JSON code generation

The generator fixture is built as a real C++26 module by Clang 23.1.6, not merely inspected as text. `cmake --build build/p03-local-crypto-rpc --parallel 2` exited 0; full combined CTest 73/73. This includes generated-module calldata tests and Python parser/CLI tests (22/22). Generated-module tests cover Ethereum Keccak-256, transfer selector and static words, overloaded selectors, ERC-1155-style nested dynamic arrays, tuple struct layout, dynamic bytes, signed/fixed/function scalar forms, fixed-array cardinality, owning-copy behavior, preflight rejection of excessive dynamic bytes/value nodes, and strict output decoding for bool, signed integers, fixed/function/dynamic bytes, strings, uint256 arrays, tuple/tuple-array and multi-output structs, including empty/truncated/trailing-result rejection.

Lexical architecture, actual CMake/P1689 target/import graph and negative forbidden-edge/cycle checks passed across secp256k1, keccak, rpc, journal and journal_rpc profiles. The generated module owner and generated implementation unit are declared explicitly in architecture.json. The generator is installed as a developer tool under `share/OnchainBaseSdk/tools/abi_codegen.py`; it is not linked into the SDK and creates no Python runtime dependency.

Combined ASan/UBSan CTest passed 73/73 with ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 and UBSAN_OPTIONS=halt_on_error=1; default no-provider ASan/UBSan CTest passed 45/45 under the same settings. LeakSanitizer remains disabled due the documented runner limitation. Fresh install placed the executable generator at share/OnchainBaseSdk/tools/abi_codegen.py; the installed script generated a second module fixture, and the independent installed consumer compiled/imported that generated module and passed 20/20 CTest. `clang-format-18 --dry-run --Werror` passed for all 95 C++ translation units; `git diff --check` passed. Hosted CI requalification remains pending. The local EVM dispatcher smoke is documented below; no ERC-721/ERC-1155 storage/authorization semantics are claimed. Generated ABI output decoders are covered by the generated-module tests.

## 2026-12-12: P04 ERC-721 and ERC-1155 call preparation

Combined Crypto/RPC/Journal normal build in build/p03-local-crypto-rpc exited 0; CTest 71/71. Combined ASan/UBSan build in build/p03-local-crypto-rpc-sanitizer exited 0; CTest 71/71 with ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 and UBSAN_OPTIONS=halt_on_error=1. Default no-provider ASan/UBSan build build/p04-nft-default-sanitizer exited 0; CTest 43/43. LeakSanitizer remains disabled due the documented runner limitation. Fresh installed SDK prefix build/p04-nft-prefix and independent tests/consumer build/p04-nft-consumer exited 0; CTest 19/19. The default no-provider installed prefix and consumer also exited 0; CTest 19/19 with leaks disabled for the instrumented installed binaries. This includes separate importers for Erc721 and Erc1155 from the installed package, not source-tree linkage.

Lexical architecture, actual CMake/P1689 target/import graph and negative forbidden-edge/cycle checks passed for secp256k1, keccak, rpc, journal and journal_rpc profiles. The declared Erc721 graph is Contract + Core + ABI; Erc1155 additionally depends on AbiAggregate. No RPC, transport, signer, wallet or provider edge was introduced.

Foundry Cast 1.7.1 independently confirmed all 17 ERC-721/ERC-1155 selectors inside a pinned network-none container. Golden calldata tests cover static words, dynamic bytes, nested dynamic arrays, exact offsets, raw uint256 IDs/amounts, false booleans, canonical addresses/strings, array length mismatch, 1,024-item batch cap, decoded batch cap, copy ownership and ABI size limits. No live deployed contract execution, token identity verification, signing, submission, ABI JSON binding generator, or P04 phase exit is claimed. See ADR-0053.

## 2026-12-12: P04 contract and ERC-20 initial bindings

Combined Crypto/RPC/Journal incremental build 50a4ddd4-6c51-41b5-92b4-a3cf60ee1f11 exited 0; CTest 65/65, lexical/actual/negative architecture checks (secp256k1, keccak, rpc, journal, journal_rpc) and install PASS. Instrumented combined build b113ad1a-88a0-4584-ae38-c2f4f178a171 exited 0; CTest 65/65 with ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 and UBSAN_OPTIONS=halt_on_error=1. Fresh ordinary installed consumer build d1b61ca1-b71b-4466-9002-98fdb98077a5 exited 0; CTest 13/13. Default no-provider ASan/UBSan build f0d9c430-4581-4c4d-953b-62ba7dbc3a37 exited 0; CTest 37/37 with leaks off. After generating the missing CMake File API index, actual and negative default graph checks PASS. Nine fixed ERC-20 selectors independently confirmed using pinned Foundry Cast 1.7.1 in network-none containers; independent ABI golden words, exact uint256 extremes, chain rejection, ownership, size/alignment limits and strict result decoding covered. No live token contract execution, generator, NFT binding, production release or phase exit claim. See ADR-0052.

## 2026-12-12: isolated installed SDK transaction lifecycle (P03 development exit)

V3 test-only installed integration; no SDK source, ABI, production graph or dependency changes. Fresh Clang 23.1.6/CMake 4.5/Ninja Debug combined Crypto/RPC/Journal configuration with existing ethash 1.1.0, secp256k1 0.8.0 and Boost 1.83.0 prefixes; build 555095de-386f-4aaa-a5ac-29176416015e exited 0, `ctest --test-dir build/p03-local-crypto-rpc --output-on-failure --timeout 30 --no-tests=error` 62/62, lexical/actual/negative graph PASS (secp256k1, keccak, rpc, journal, journal_rpc), install build/p03-local-crypto-rpc-prefix PASS. Fresh installed consumer tests/consumer/local-evm-transactions configured with explicit candidate prefixes and ONCHAIN_RUN_ISOLATED_EVM=ON; initial build 0b0bdf31-142e-4cb7-ba63-e4631c72d094 failed direct TransactionHash equality, corrected comparison of underlying values, incremental build PASS. CTest 4235c22b-79aa-43b6-bfc5-c552fda56691 exited 0, 2/2 (17.89 s). Shared test-only isolated node and stdio bridge extraction, installed Events rebuild PASS and CTest 9372c7f7-25c4-4e41-899b-8b744b5819b5 exited 0, 1/1. Fresh instrumented combined SDK/dependency profile build 88548fab-4246-4168-91c2-61e25d182e71 exited 0; CTest 62/62 and install PASS. Fresh installed instrumented consumer build 147a831f-165f-4bd6-8dad-530c8a82c240 exited 0, CTest 63b69f25-ce6b-406a-b44d-b02bf5080d58 exited 0, 2/2 (12.96 s), ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1. Each fresh isolated Anvil 1.7.1 chain 31337, 18 SDK RPCs and exactly one actual raw submission, external Cast signature on approved digest, real Keccak/secp recovery, block-pinned simulation, journal before submit and reopen, receipt, nonce 1->0, explicit replacement and duplicate blocked before RPC. Digest 0x08064d1d7d3ef72023ee020a7122ff87cf3caa9d43af7f0cfaa6d71f1eb9871f, transaction hash 0x718544fda8f05739d57a96a8f3420d64de9b47af2f5b295296e5dbdba323dc37. Normal acknowledged inclusion 0x98e8e7c251baff952e763fc8299c19bad40cd31891f58efd2c46216cfa423ff0, replacement 0xa9f91d162213dc5bfa6d845b3e7d6c63187af2c89b280de29c13219466d5df12; unknown inclusion 0xd967cde415d5bfd9c2a5a159b9adbcc11abd3f3bdb7b38bb5183b6c0172fa729, replacement 0x6594e5e3cd16154bd414ce32c1860205e8448a6829e2d77ea2d7111bbb617e27. Test-only Cast stdio bridge; dropped acknowledgement after actual node response, not socket interruption. Same-process journal reopen, prior process termination separately verified with mocked dispatch. No real funds, public chain write, host-wide install, physical power loss, independent provenance, leak-enabled, formatter or native desktop requalification claim. P03 functional development acceptance (4/12), independent production gates remain. See P03_EXIT_REVIEW.md and LOCAL_EVM.md.

## 2026-12-12: installed SDK event replay on isolated Anvil

V3 standalone installed consumer tests/consumer/local-evm-events, Clang 23.1.6, CMake 4.5, Ninja, explicit ONCHAIN_RUN_ISOLATED_EVM=ON. Normal configure against build/p03-journal-rpc-prefix, build aeaa0c53-e8d9-4839-9448-849f78893b46 exit 0; CTest faf00e57-be52-4a3c-a9a0-c5910e253058 exit 0, 1/1 (10.43 s). Instrumented configure against build/p06-network-sanitizer-prefix with ONCHAIN_FIXTURE_SANITIZERS=ON, build da8ad101-a579-441b-b6be-da1e56fe6755 exit 0, CTest 7cbc1d91-8522-42ec-b028-15480347c130 exit 0, 1/1 (8.64 s), ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1. Each run uses a fresh pinned network-none Anvil 1.7.1 with no published ports, nonroot/read-only/capability/resource controls. Actual LOG0 execution and mined receipts, snapshot/revert and replacement transaction, exact 17 SDK-driven RPC reads via Cast stdio bridge; one real read result intentionally dropped. Normal height 2 original hash 0xdff111254a887456aa4ac7701ecda16314f593d4ece9b44f3ede5bbaa0a6b8ce, replacement 0x97de0314585763e07a40907d820000151231dc76f115f53dd6f880382667fe02. Actual transaction identities differed; checkpoint encode/decode, interrupted restore, common ancestor rollback=1 and duplicate replay passed. This does not exercise actual WebSocket interruption on the local node, SDK signing, combined persistent effects or independent provenance. No phase exit.

## 2026-12-12: isolated local EVM provisioning and readiness

Owner-authorized test-only Anvil 1.7.1, revision 4072e48705af9d93e3c0f6e29e93b5e9a40caed8, official immutable-version archive SHA-256 cf7e688ed0c4c48adffca788b496076e31060b67ac5afe1e43dbb5499c20c88b matched release sidecar and GitHub asset digest; download session 1d141c84-8a09-4360-9548-fc8c08e8ac63 exited 0. Three upstream attestations listed, cryptographic attestation verification not performed (installed gh lacks subcommand). Official Docker image pinned sha256:8347b728d5d393dac1c018691b36f506d23b9dcd78341d40ea0fcb11c3a19cdd; pull session a48ffc8a-3acd-445c-a69d-6f575e9f9e59 exited 0; runtime anvil --version confirmed expected version. Temporary container network none, no published ports, read-only root, UID/GID 65534, cap-drop ALL, no-new-privileges, resource limits; chain ID 31337 verified. Actual local node snapshot, mining, revert to height zero and replacement block at height one with different hash passed. A 1 wei disposable-account transaction mined successfully (type 2, status 0x1, height 2, nonce 1), reverted receipt to null and nonce 0. Cast-only node readiness, not SDK lifecycle evidence. Container stopped and absence confirmed, image cache retained. No public network transaction, host-wide dependency installation or production deployment. Detailed commands, identities and limitations: LOCAL_EVM.md. No P03/P06 exit claim.

## 2026-12-12: supplemental event checkpoint property testing

V3 isolated test-build topology only; no SDK source/API/production dependency change. Fresh `cmake -S tests/fuzz -B build/p06-events-fuzz -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo -DCMAKE_CXX_COMPILER=<approved-clang>` passed (Clang 23.1.6). `cmake --build build/p06-events-fuzz --target fuzz_events --parallel 2` session 13879c2a-1fea-4a57-bd4d-07ea4158ac6c exited 0. `ctest --test-dir build/p06-events-fuzz -R '^fuzz.events$' -V --timeout 120 --no-tests=error` session 6306fa6c-d9ee-4b93-9359-971e00958a10 exited 0, 2/2 including seed setup, 25,000 executions, final coverage counters 433/features 718, peak RSS 73 MiB. Instrumented Core/Events and harness, detect_leaks=0. Exact accepted wire round-trip, stream separation, interrupted restore, recovery and retained duplicate replay properties; independent public canonical/malformed seeds. Existing maximum-window unit evidence unchanged. No live chain, leak-enabled, native desktop or hosted qualification; no phase exit.

## 2026-12-12: instrumented installed Events/WSS recovery

Fresh configure of tests/consumer/events-wss into build/p06-events-wss-sanitizer using Clang 23.1.6, Ninja, Debug, build/p06-network-sanitizer-prefix, explicit Boost/OpenSSL prefixes and ONCHAIN_FIXTURE_SANITIZERS=ON passed. Build b55f52e4-13a7-4e82-95b9-ac5256da7f8e exited 0. `cmake -E env ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build/p06-events-wss-sanitizer --output-on-failure --no-tests=error` session 3e7a2a60-676e-42ed-be5c-ca384627c823 exited 0, gap/reorg/changed-header 3/3. Both fixture and SDK instrumented; system provider libraries not independently instrumented. P06 exit review remains blocked on isolated EVM fault/replay evidence; no phase exit or production qualification.

## 2026-12-12: read-only Base Sepolia event replay (P06)

ADR-0051, V3 standalone installed-consumer integration; SDK source unchanged. Full enabled SDK sanitizer build 8e9a7d05-db47-4997-a6cc-cf318087ba64 exited 0, `cmake -E env ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build/p01-full-sanitizer --output-on-failure --timeout 30 --no-tests=error` session 3d7cfe28-a389-4265-90db-de61abebb141 exited 0, 91/91; install to build/p06-network-sanitizer-prefix PASS. Fresh installed fixture `tests/consumer/base-sepolia-events` configured against build/p02-https-prefix with Clang 23.1.6, Ninja, Debug, explicit Boost/OpenSSL prefixes and ONCHAIN_RUN_LIVE_SEPOLIA=ON. Initial build ad02246a-e0e3-4041-a832-d1c01f31a68d failed because the offline fixture tried default construction of Hash256; corrected explicit zero bytes, incremental build exit 0, offline 1/1. Live CTest 081b86eb-0349-41a0-8a42-1ed8a9e36658 exited 0, 1/1 in 1.53 s. Observed endpoint https://sepolia.base.org, chain 0x14a34, parent 70600462 hash 0x9ace33fb901be9e6636e70d39d0dbee801350d709084dbd80db9d5149f9bd9d0 (130 logs), finalized tip 70600463 hash 0x98f3d38bc07349047001be370d6e29f008e00c7c64b144cec3a072d8818e92bb (16 logs); checkpoint restored, duplicate replay verified. All calls read-only; provider-attested header rechecks, not independent finality proof. Hosted 38558f4 workflows all failed; no new hosted evidence. CI runner includes offline fixture with live explicitly OFF; no live chain mutation, isolated reorg, full installed fixture sanitizer or phase exit claim.

## 2026-12-12: installed Events/WSS connection replacement and replay (P06)

ADR-0050, V3 installed-consumer integration. `cmake --build build/p02-https --parallel 2` session 52c1c754-e721-4739-87d5-0cb4e9fdf1f5 exited 0; initial short-command CTest timed out during test 56 (not a completed result). `ctest --test-dir build/p02-https --output-on-failure --timeout 30 --no-tests=error` session d0cd2845-1181-442f-84d7-0ac4d9d2e0ec exited 0, 89/89. Lexical/actual/negative graph for rpc, https, rpc_https, wss, rpc_wss PASS; install to build/p02-https-prefix PASS. Fresh configure `tests/consumer/events-wss` to build/p06-events-wss with Ninja, Debug, Clang 23.1.6 and explicit installed SDK/Boost/OpenSSL prefixes PASS; `cmake --build build/p06-events-wss --parallel 2` c4ba769c-e1b0-4ed7-a8d8-f312d380915b exited 0; `ctest --test-dir build/p06-events-wss --output-on-failure --no-tests=error` 0036062b-ba92-46ca-a3ed-2e2e25028298 exited 0, 3/3. Actual loopback peer TCP disconnect, new verified TLS session and subscription, independent read-only RPC WSS exchanges with exact request wires, typed block recheck and recovery/replay, changed-header rejection, old subscription ID rejection. No live EVM, automatic reconnect, durable effect integration in this particular fixture or full sanitizer claim. Added standalone fixture to HTTPS diagnostic runner with instrumentation enabled, AST syntax PASS; hosted path unexecuted locally. Formatter/native desktop/leak qualification pending. No phase exit.

## 2026-12-12: installed event checkpoint SQLite transaction/restart fixture (P06)

ADR-0049, V3 standalone installed-consumer integration only; SDK source and target graph unchanged. Clang 23.1.6, CMake 4.5, SQLite 3.45.1 and Python 3.12.3 already present; /tmp filesystem reported XFS. Configure `cmake -S tests/consumer/events-sqlite -B build/p06-sqlite-consumer -G Ninja -DCMAKE_BUILD_TYPE=Debug -DCMAKE_CXX_COMPILER=<approved-clang> -DCMAKE_PREFIX_PATH=<combined-installed-prefix>` passed after replacing deprecated SQLite::SQLite3 with SQLite3::SQLite3. Initial build acf8bd03-ba37-4aa5-af34-e7536c2e3f41 exited 0, initial six cases 6/6; final build 3c824c7d-2fc0-44af-adfd-9b74a5793e58 exited 0, final `ctest --test-dir build/p06-sqlite-consumer --output-on-failure --no-tests=error` 8/8. Full combined instrumented SDK build 2debebf4-0503-4c36-9064-622ed759e39e exited 0, CTest 60/60 with ASan/UBSan and detect_leaks=0; install to build/p06-sqlite-sanitizer-prefix PASS. Configure equivalent fresh build/p06-sqlite-sanitizer-consumer against instrumented prefix with -DONCHAIN_FIXTURE_SANITIZERS=ON, build 688922c6-dfeb-4f20-b04a-e1d2ebdfa8e5 exited 0; CTest 8/8 with ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1. Eight scenarios use distinct private temporary DBs, exact synthetic effect/checkpoint verification and SQLite integrity_check after independent process exit, normal/reorg, before/after advance and rollback, lost advance/rollback acknowledgement and stale checkpoint. No physical power-cut, arbitrary effect, hostile storage, multiwriter, live EVM, system SQLite sanitizer or production dependency provenance claim. No phase exit.

## 2026-12-12: versioned portable event checkpoint encoding (P06)

ADR-0048, V3 additive Events API. Combined build 1c7a69c5-10c5-421a-b442-9f7e9b54a5eb exited 0, 60/60 CTest; lexical/actual/negative graph and install PASS. Installed ordinary f7880663-0298-496c-93a6-48d707ca0c83 exited 0, 10/10. Instrumented 4e41b703-725a-4f5e-9d08-9f8b3e674e6b exited 0, targeted Events/EventsRpc CTest 14/14 with detect_leaks=0. Installed RPC 224fe2d7-6114-490e-b93d-b7d727f94928 exited 0, 16/16. Independent 258-byte golden fixture, all truncated prefixes, chain/stream mismatch, version/magic/count/parent errors, trailing bytes, exact maximum window (64 x 1024) and UINT64_MAX log index. No checksum/authentication or durable store; native desktop and leak/formatter verification pending. No phase exit.

## 2026-12-12: atomic event replay coordination (P06)

ADR-0047, V3 additive Events API. `cmake --build build/p03-journal-rpc --parallel 2` (e6ceaa5f-a927-4685-84d4-e7bfea2dad0f) exited 0; `ctest --test-dir build/p03-journal-rpc --output-on-failure --timeout 30 --no-tests=error` 59/59. Lexical/actual/negative graph and install PASS. Ordinary installed build 711b99e1-b66f-4cee-832e-87b8447b035a exited 0, 9/9; RPC installed build 9180aa73-8e1a-4941-b581-82dcbe715b79 exited 0, 16/16. Targeted instrumented build 1361b14e-9ae5-4c9c-9bce-555be8d60963 exited 0; `cmake -E env ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build/p03-journal-rpc-sanitizer -R '^events\\.' --output-on-failure --timeout 20 --no-tests=error` 13/13. In-memory transaction model covers duplicate, definite noncommit, reorg rollback, zero-block recovery, committed-but-unacknowledged result, restart/reload, full checkpoint conflict including log identities, history eviction and invalid outcome. No durable engine or end-to-end exactly-once claim. Native desktop, formatter and leak-enabled verification outstanding. No phase exit.

## 2026-12-12: typed event checkpoint snapshot/restore (P06)

ADR-0046. Combined Journal/RPC build 36565bf0-4c39-48da-97bb-efbe3247c3ab exited 0, 58/58 CTest; lexical/actual/negative graph and install PASS. Installed ordinary 4ba71926-26cf-456f-8f92-524b36bdf3d3 exited 0, 8/8; installed RPC da75bbe7-1729-4414-b58a-d02e6ab9c654 exited 0, 16/16. Instrumented build 203ae3ff-e175-48b1-8df3-d3bf6a2f7a9f exited 0, targeted event tests 12/12 ASan/UBSan with detect_leaks=0. Snapshot/restore reuses the existing bounded cursor validation and restores interrupted. No durable persistence or atomic application effect claim; hosted native desktop, leak and formatter gates pending. No phase exit.

## 2026-12-12: interrupted replay recovery (P06)

ADR-0045; additive Core-only Events APIs, no new dependency. Combined Journal/RPC builds 7f946ee3-04c0-4d8e-b796-463f39623d76 and 1f38ef3a-e678-457b-a9b5-7af4d912fde3 exited 0, CTest 57/57; lexical/actual/negative graph and install PASS. Fresh installed ordinary consumer 050b8e7e-d607-4be8-ade6-9fd8037e6dcd exited 0, 7/7; fresh RPC consumer c218eb6c-9bef-4e71-b1ad-3f456b806e45 exited 0, 16/16 after correcting the explicit Boost prefix from producer option to consumer option. Targeted ASan/UBSan build aa057de7-f82d-46fb-996f-72999e3a10c1 exited 0, Events/EventsRpc CTest 11/11 with detect_leaks=0. Scripted reconnect, typed replacement batches, bounded ancestor search and explicit rollback. No live transport reconnect, durable checkpoint or native desktop requalification claim; no phase exit.

## 2026-12-12: TLS/WebSocket subscription composition (P06)

Server actual loopback integration, ADR-0044: targeted build f9c11ac7-9de2-4ca3-9028-a159913135fb exited 0, RPC/WSS 10/10. Full network build a23743ed-1c52-4e1a-a491-2c35f5b3c510 and CTest cf33375a-4530-41f2-ada4-21eb1081564e exited 0, 84/84. Actual and negative architecture checks PASS; install PASS; independent installed WSS consumer 2520a1e7-b9d5-4beb-ba0d-2fef0461793e exited 0, 10/10. New integration tests verify exact subscription and unsubscribe requests, interleaved FIFO notifications, normal close, stop-token cancellation during unsubscribe acknowledgement and terminal abandonment with retained admitted event. No production source change in this increment. New WSS cases not sanitizer-qualified. No live EVM, reconnect or durable application checkpoint claim. Hosted runs for 26af2ea failed; quota exhaustion unconfirmed. Local formatter restricted. No phase exit claim.

## 2026-12-12: dedicated RPC subscription lifecycle (P06)

V3 SubscriptionSession (ADR-0044). Server builds: RPC 9d730abf-fb1f-4824-a897-ff2b7852eb93 exited 0, 53/53; installed RPC e606def0-855f-492f-872d-76ac757f6841 exited 0, 15/15; combined Journal/RPC 83f90a04-f76b-4252-8933-de6cee1b8baa exited 0, 55/55. Lexical, actual and negative graph and RPC profile negatives PASS. ASan/UBSan target build 4fcc52fd-c4f0-4de9-bb6c-0a5134ca9b5d exited 0, targeted codec/event RPC 15/15 with detect_leaks=0. Explicit leak-enabled subscription test (10 s timeout) failed with ptrace/seccomp warning and child signal 31; no leak claim. Hosted 32ce4c7 all workflows failed without Linux step records; cause unknown, no quota diagnosis. Local formatter commands rejected by restricted execution policy. Owner requested continuing server verification; no new dependency, no native desktop requalification or phase exit claim.

## 2026-12-12: block RPC read session (P06)

V3 BlockReadSession, ADR-0043, adds explicit four-read sequence on existing EventsRpc target. Initial local build 1e298165-ad40-417d-a6ec-8da74134eb60 failed missing direct chrono include; corrected c42dabd7-bdb0-4a04-9963-3d064178cffc and final e50a7790-5dd4-4a23-a98c-6124ead8f615 exited 0. Full RPC CTest 52/52, installed RPC consumer 14/14, actual/lexical/negative graph and profile-negative PASS. Targeted ASan/UBSan build 7c315450-3d90-4795-854b-3538e6a6b4d1 and final rerun passed 5/5 (detect_leaks=0). Scripted transport tests: exact method/params and correlation, wrong chain/hash, reorg between reads, cancellation before dispatch/after final completion, inline completion, transport and remote failures, destruction with pending result. Hosted 1b1d016 runs 48911059475, 48911059264, 48911059353 failed with empty step records; baseline log BlobNotFound. Cause unconfirmed; no hosted PASS claim. Physical/live-chain/subscription and formatter/leak qualification remain outstanding. No phase acceptance change.

## 2026-12-12: typed event RPC observations (P06)

Baseline 64451cb: desktop 48909607787 passed; Linux 48909607776 baseline and journal passed, formatting-only failure corrected in dfac9b1. Security 48909607711 diagnostics/RPC/HTTPS passed, provenance failed. New optional EventsRpc, ADR-0042: full local RPC build and final targeted rebuild exited 0 (01d540b4-c4a7-492c-8a2c-723f84919a45, 81bea2de-7ec8-4cf5-b1c6-9ce6eb3436d6); 50/50 tests, installed 12/12, instrumented targeted event RPC 3/3 (detect_leaks=0), lexical/actual/negative graph and disabled-profile checks passed. First compile failed missing direct optional header in tests and was repaired. No new dependency; default Events unchanged. Hosted formatting/leak qualification and read/subscription orchestration remain pending. No phase acceptance change.

## 2026-12-12: strict RPC object/array projections (P06)

Baseline 42d9bda: hosted Linux 48881064328 and candidate platforms 48881064389 passed; security 48881064340 failed provenance only, diagnostics/RPC/HTTPS passed. V3 additive `projectFields`/`projectRows` return owned string/boolean variants with no coercion or partial result, using the existing bounded duplicate-aware parser. `projectStrings` delegates to the shared projection rules, retaining its signature and field order. No new dependency or module edge. Local `cmake --build build/p02-rpc --parallel 2` (session df49da2b-10a9-4b29-9d99-c8259012c94d) exited 0; CTest 47/47, codec 9/9; lexical, actual RPC graph and negative architecture PASS. Installed SDK and `cmake --build build/p02-rpc-consumer --parallel 2` (session 6f43f366-07ed-4caa-8c86-80579f250ca7) exited 0, independent CTest 9/9. `cmake --build build/p03-rpc-sanitizer --parallel 2 --target onchain_rpc_codec_tests` (session afdf9d54-354c-442f-af40-0dba8a3789dd) exited 0; `cmake -E env ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build/p03-rpc-sanitizer -R rpc.codec --output-on-failure --timeout 20 --no-tests=error` passed 9/9. New hosted formatter/leak qualification pending. Actual typed EVM log/header decoding, read orchestration and live replay remain open; no P06 phase exit claim.

## 2026-12-12: bounded block-log replay increment (P06)

Baseline main 02640c5: hosted Linux 48876965575 and desktop 48876965749 passed all six environments; security 48876965501 passed diagnostics/RPC/HTTPS but provenance failed for missing trusted public keys. All historical branch tips retained in main; 19 merged branches removed. V3 additive BlockLogCursor, see ADR-0041; no new dependency or OS-specific implementation. Local Clang 23.1.6/CMake 4.5.1: `cmake --build build/ci-journal-split --parallel 2` session 092fd3d2-381b-439c-8b26-11f886e0f36f exited 0; `ctest --test-dir build/ci-journal-split --output-on-failure --no-tests=error` 31/31. Lexical, actual CMake/P1689 graph and negative tests PASS; install PASS. `cmake --build build/ci-journal-split-ordinary --parallel 2` session 7116f29f-d431-47eb-b9f5-ad69d3c1d8c0 exited 0; installed CTest 6/6. `cmake --build build/neutral-sanitizer --parallel 2 --target onchain_events_tests` session 6ff093af-958c-4e45-ba40-2c3accf388da exited 0. `cmake -E env ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build/neutral-sanitizer -R events --output-on-failure --timeout 20 --no-tests=error` passed 4/4; default local leak-enabled command timed out. Formatter restricted locally; hosted gates pending. P06 subscription/orchestration and durable application replay remain unverified; P03 isolated chain gate remains blocked. No phase acceptance change.

## 2026-12-11: initial core and rename

Authority checkout: 6f8e24ec1d88320402a7d39d8b9fef4a5063cdbf.
Toolchain: Clang 23.1.6, CMake 4.5.1, Ninja 1.11.1; Ubuntu clang-format 18.1.3.
Initial core owns Address, Hash256 and UInt256; strict length/prefix/digit checks, canonical quantity encoding and checked addition/subtraction. No external library dependencies.

After renaming project and directory, fresh configure, all 10 build steps, four CTest cases and three-file formatter/layout gate passed (exit 0).

```sh
cmake -S . -B build/rename-debug -G Ninja -DCMAKE_BUILD_TYPE=Debug -DCMAKE_CXX_COMPILER=/usr/bin/clang++-23
cmake --build build/rename-debug --parallel 2 --target all
ctest --test-dir build/rename-debug --output-on-failure --no-tests=error
python3 /opt/genyleap/ai-for-modern-cpp/scripts/check-format.py --clang-format /usr/bin/clang-format-18 /opt/genyleap/onchain-base-sdk/src/core/core.cppm /opt/genyleap/onchain-base-sdk/src/core/core.cpp /opt/genyleap/onchain-base-sdk/tests/core_tests.cpp
```

CTest: core.address, core.hash, core.quantity, core.arithmetic all passed. The CMake test executable imports the public core module. This is not an independent installed consumer test.

NOT VERIFIED: full P00 acceptance, architecture fitness and negative graph tests, install/export package, sanitizers, release readiness, other platforms, live Base integration. No cryptography or signing implemented. The pinned policy and relevant guides were consulted; full conformance is not established by formatting and four tests.

## 2026-12-11: installed consumer increment

Reconciled initial commit 410cc42c17e5add528ec72a7b87cf468af4eca61 against origin/main; clean at entry. Added CMake install/export and exact-version package configuration, independent consumer fixture and opt-in sanitizer build switches.

Commands (all exited 0):
```sh
cmake -S . -B build/qualification -G Ninja -DCMAKE_BUILD_TYPE=Debug -DCMAKE_CXX_COMPILER=/usr/bin/clang++-23
cmake --build build/qualification --parallel 2 --target all
ctest --test-dir build/qualification --output-on-failure --no-tests=error
cmake --install build/qualification --prefix /opt/genyleap/onchain-base-sdk/build/qualification-prefix
cmake -S tests/consumer -B build/qualification-consumer -G Ninja -DCMAKE_BUILD_TYPE=Debug -DCMAKE_CXX_COMPILER=/usr/bin/clang++-23 -DCMAKE_PREFIX_PATH=/opt/genyleap/onchain-base-sdk/build/qualification-prefix
cmake --build build/qualification-consumer --parallel 2
ctest --test-dir build/qualification-consumer --output-on-failure --no-tests=error
```

Core 4/4; installed consumer 1/1. Consumer imports installed .cppm and links installed static archive via find_package(OnchainBaseSdk 0.1.0 EXACT CONFIG REQUIRED). Same toolchain only; no cross-compiler BMI/ABI claim. CMake File API reply exists; architecture checks and sanitizer execution remain NOT VERIFIED. Public namespace rename is a proposal, not implemented. No new commit or push authorized.

## 2026-12-11: neutral API and P00 gate

Owner approved the public migration to onchain.* / onchain::*. Internal targets are onchain_core and onchain_core_tests. Package remains OnchainBaseSdk 0.1.0. Source layout (four C++ units) passed with clang-format 18.1.3.

Clean configure/build in build/neutral (Clang 23.1.6, CMake 4.5.1, Ninja): 10/10 steps; CTest 4/4. Installed to build/neutral-prefix; separate build/neutral-consumer rebuilt the installed onchain.core interface and linked the installed libonchain_core.a: CTest 1/1.

Architecture manifest and checkers (derived from pinned ai-for-modern-cpp) passed:
```sh
python3 scripts/check-architecture.py architecture.json
python3 scripts/check-build-architecture.py architecture.json build/neutral --config Debug
python3 tests/architecture_negative.py build/neutral
```
Observed targets: onchain_core -> none; onchain_core_tests -> onchain_core.
Observed modules: onchain.core -> none; @consumer -> onchain.core. P1689 implementation-unit self-requirement is normalized only for the explicitly mapped implementation file, with a distinct interface provider required. Negative checks rejected actual target/import edges against a stricter policy and a lexical forbidden edge/cycle.

Sanitizer build in build/neutral-sanitizer (-DONCHAIN_ENABLE_SANITIZERS=ON): configure/build passed. Default run stalled at the first test; process terminated, no result claimed. Rerun with leak detection disabled passed 4/4:
```sh
cmake -E env ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build/neutral-sanitizer --timeout 15 --output-on-failure --no-tests=error
```
ASan and UBSan passed for these cases; LeakSanitizer remains NOT VERIFIED. Exact cause of stall not established. P00 baseline acceptance met on this Linux toolchain only; release, external security review, cross-platform compatibility and live Base remain NOT VERIFIED.

## 2026-12-11: P01 RLP byte-string increment

Protocol reference: https://ethereum.org/developers/docs/data-structures-and-encoding/rlp/. New independently consumable onchain.encoding.rlp module and OnchainBaseSdk::Rlp target. No third-party library or dependency on core. Byte-string encoding/decoding only, fixed 1 MiB payload budget, checked length accumulation, rejects noncanonical forms, trailing/truncated bytes and lists. No claim of complete RLP.

Fresh build/p01-rlp configured with Clang 23.1.6/Ninja, Debug, File API codemodel-v2 query: full build 20/20 and CTest 5/5. RLP test covers empty, single byte, dog vector, 55/56 length transition, malformed encodings and max/oversized payload. Architecture lexical and actual graph checks and negative tests passed using build/p01-rlp. Observed onchain.core and onchain.encoding.rlp have no project dependencies. Both targets installed to build/p01-rlp-prefix.

Independent consumer initially failed because std::vector comparison requires its owning standard header in the importer. Added <vector>; rebuilt and ran CTest in build/p01-rlp-consumer: 1/1 passed with both installed targets. No architecture change or project header fallback.

Reconfigured and built build/neutral-sanitizer with new RLP target, ran the prior ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 bounded CTest command: 5/5 passed. LeakSanitizer NOT VERIFIED. Final formatter check passed for all 7 C++ sources and git diff --check exited 0. Full RLP list/nesting, integer interpretation, ABI, Keccak, signing, fuzz qualification and non-Linux toolchains remain unverified.

P00 remains verified; P01 remains in progress. No new commit or push.

## 2026-12-11: SYN-013 policy refresh and audit

New authority: efea260e0e1412bf476f5b90ec66551ec159e6af. See [namespace audit](NAMESPACE_AUDIT.md). Production source unchanged by this audit; existing five CTest cases passed, independent installed consumer rebuilt and passed 1/1, all architecture checks and negative cases passed. No ABI comparison tool executed; no production symbol changes from this audit. Earlier sanitizer result retained for the unchanged library/tests. Initial neutral API and RLP work plus audited consumer delivered as a coherent checkpoint, not P01 completion.

## 2026-12-11: P01 bounded RLP lists and unsigned integers

Added canonical list framing, recursive descendant validation, bounded depth/item counts, and 256-bit unsigned integer encoding/decoding. Existing byte-string exports and enum ordering retained. Resource policies and alternatives recorded in ADR-0002. SYN-013 reviewed: owning implementation namespace, private frame helpers, selective consumer declaration and qualified RLP alias; no broad directives or changed lookup/ADL.

Incremental build/p01-rlp configure/build completed, CTest 7/7 (rlp.bytes, rlp.lists, rlp.unsigned, four core tests). List tests cover empty/nested golden vectors, 55/56-byte boundary, malformed/trailing child frames, depth 32/33 and item count 65,536/65,537 including root. Unsigned tests cover zero, leading zeros, 256-bit maximum and oversized values. Lexical, actual CMake/P1689 and negative architecture checks passed. Install/export and independent installed consumer with both modules passed 1/1. Formatter --apply passed for all four affected C++ files; git diff --check passed. Repeated full formatter invocation timed out on the loaded host, so no new all-file check is claimed.

Sanitizer build in build/neutral-sanitizer was started after installed consumer PASS, but compilation remained slow on the shared host (observed compiler CPU progress ~10–12% each, no final result). Stopped the owned process 36a99e23-19d5-4564-861a-ec8a218874f3 via SIGTERM after ~349 seconds; Ninja reported interruption. ASan/UBSan for the new RLP increment NOT VERIFIED. Earlier 5/5 sanitizer result applies only to prior checkpoint. No LeakSanitizer or fuzz qualification. Resume sanitizer build with existing compatible tree, then bounded tests, before accepting/pushing this increment. P01 remains in progress.

## 2026-12-11: resumed RLP acceptance

Local and remote main reconciled at 4455e00cb24a55cc7b34a9a392cc8dee1510abc0; authority checkout at efea260e0e1412bf476f5b90ec66551ec159e6af. Full seven-file source layout gate and git diff --check completed successfully. Sanitizer restart denied by Remote Operations: maximum active process session count reached (2). Both sessions belong to /opt/playarc-next; neither was interrupted. No new sanitizer result or commit/push claimed. Resume once a process slot is available; no alternate execution path used to bypass the limit.

## 2026-12-11: RLP list/integer acceptance recovered

Session e52555f4-c9d7-41a0-af5d-4fa86f999e29 succeeded (exit 0) after a slot became available. Reused build/neutral-sanitizer with --parallel 1 to reduce shared-host contention; remaining four build steps completed. ASan/UBSan CTest 7/7 passed (0.57 seconds) with ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 and UBSAN_OPTIONS=halt_on_error=1, timeout 15. Combined with previous ordinary, architecture, installed-consumer and full seven-file format gates, the bounded RLP increment is accepted for the current Linux toolchain. LeakSanitizer, fuzz qualification and other toolchains remain NOT VERIFIED. P01 still requires ABI and cryptography.

## 2026-12-11: P01 initial strict ABI tuple acceptance

Introduced onchain.encoding.abi / OnchainBaseSdk::Abi with only the inward onchain.core dependency. ADR-0003 records type scope, strict decoding, ownership and resource limits. Solidity ABI reference: https://docs.soliditylang.org/en/latest/abi-spec.html. Static tuple tests compare independent hand-authored wire vectors for uint256/address/bool/bytes32; dynamic tests cover ordered offsets, empty and mixed byte tails, overlapping/gapped offsets, nonzero padding, malformed lengths, truncation and trailing bytes; resource tests cover 1 MiB encoding and parameter overflow. These are targeted vectors, not full external ABI conformance. SYN-013: owning module namespace, qualified standard calls and explicit core names; tests/importer use meaningful aliases; no broad directives. Existing core/RLP interface files untouched.

Build/p01-rlp and CTest 10/10 passed. Final lexical/CMake/P1689 checks and negative cases passed, observed ABI -> core and test importer -> ABI/core. Install/export and independent consumer using all three modules passed 1/1. Session 1bbac954-6657-4e72-9efa-0fa607f27761 succeeded (exit 0), sanitizer build with --parallel 1 and ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1: CTest 10/10 passed (0.81 s). All 10 C++ units passed upstream source-layout gate and git diff --check. Initial ABI slice accepted on qualified Linux toolchain. General ABI types, crypto providers, cross-platform, LeakSanitizer and fuzz qualification remain NOT VERIFIED.

## 2026-12-11: isolated cryptography provider probe

ADR-0004 and tests/providers document independent provider qualification. Fresh configure: cmake -S tests/providers -B build/providers-final -G Ninja -DCMAKE_CXX_COMPILER=/usr/bin/clang++-23. Session 982afdc5-5820-43eb-b53f-93f9e719e277 exited 0. OpenSSL 3.0.13 KECCAK-256 vectors (empty and abc) UNQUALIFIED; earlier probe independently confirmed compile/link success and runtime exit 1. libsecp256k1 package metadata 0.2.0, recovery header and system library found. Known-answer compact verification, generator public key recovery, low-S verification/high-S rejection and altered digest rejection PASS. Probe configure success is not qualification of all providers. Crypto++ and ethash were not found in preliminary default search. No production crypto module, secret signing, dependency installation, external audit or full provider qualification claimed. Test fixture C++ sources formatted; no broad using-directives. Production SDK unchanged from 4345d86.

## 2026-12-11: ABI scalar widths and UTF-8 strings

Added explicit ScalarType/ScalarValue and SignedWord APIs in the existing owning module; existing Type/Value and encode/decode declarations unchanged. All 32 integer widths (unsigned maximum, signed minimum/maximum), all 32 fixed-byte widths, bad zero/sign extension, invalid fixed-byte length/padding, malformed schema, UTF-8 byte length and embedded NUL, invalid sequences, value/schema mismatch and size-limit cases exercised. ADR-0005 records compatibility and resource choices. Explicit qualification retained at original codec delegation to exclude new ADL candidates; no broad namespace directives. No independent binary ABI comparison or complete Solidity conformance claim.

Session 8fb0567a-e138-49f1-a35a-7726fc0c83d8 exited 0: ordinary CTest 12/12, CMake codemodel/P1689 and architecture negative checks PASS; installed consumer exercised original API and new mixed scalar tuple (uint16/string/bool/address), CTest 1/1. ASan/UBSan CTest 12/12 (0.61 s), ASAN_OPTIONS=detect_leaks=0:halt_on_error=1, UBSAN_OPTIONS=halt_on_error=1. Full 12-file source-layout check and git diff --check PASS. No new runtime dependency or import edge. Reference https://docs.soliditylang.org/en/latest/abi-spec.html. Arrays, nested tuples, fixed point/function values, selectors, production crypto, fuzz, LeakSanitizer and other platform qualification remain incomplete.

## 2026-12-11: P01 bounded ABI aggregate acceptance

Added onchain.encoding.abi.aggregate / OnchainBaseSdk::AbiAggregate and additive scalar schema validation. Existing scalar and legacy flat API signatures unchanged. Hand-authored independent wire vectors exercise mixed multiword static heads, nested dynamic tuples, arrays of static tuples, fixed/dynamic arrays of dynamic strings, empty tuples/arrays and correct local offset bases. Negative cases cover nested offset/padding, truncation/trailing bytes, shape and scalar-schema mismatches, size limit, 32/33 depth and 4,096/4,097 expanded nodes even for zero-width tuple elements. See ADR-0006 for ownership, strict decoding and resource policy; no unbounded recursion from wire. SYN-013 owning namespaces, explicit parent ABI calls and scoped declarations reviewed.

Session f6d61463-2d5d-4dbf-a89c-df88474ce8cc exited 0: ordinary CTest 15/15, actual CMake/P1689 and negative architecture tests PASS. Observed module edge aggregate -> ABI only; target edge to ABI and transitive Core permitted. Session 7f083a70-70fd-45d6-8482-c242bcb6ecd6 exited 0: install/export and independent installed consumer (all four modules, scalar and aggregate) PASS 1/1; ASan/UBSan CTest 15/15 (0.80 s) with leak detection disabled. Full 15-file upstream layout gate and git diff --check PASS. No new external runtime dependency. Complete external ABI conformance, fixed-point/function types, selectors, production crypto, LeakSanitizer, fuzz and other platform qualification remain open.

## 2026-12-11: pinned crypto candidate qualification

Observed exact remote tag objects and peeled commits for OpenSSL 3.5.10 and libsecp256k1 0.8.0 in dependencies.json; source/release/license references and reproducible isolated build commands in docs/DEPENDENCIES.md. OpenSSL 3.5.10 is a 3.5 LTS candidate; existing host 3.0.13 remains unqualified for Ethereum Keccak. Restricted command policy denied both perl -v and make --version, so the newer OpenSSL source build was not attempted. No bypass or system installation.

libsecp256k1 source clone in ignored build/secp256k1-v0.8.0 verified clean at 6e2c8bc4ecdc6e71dbe7a368f360d8d453ce435d, tag object matched. Local git verify-tag failed: no public key. Source provenance signature therefore NOT independently verified; no untrusted key imported. Session 1304043b-65bc-406c-ad45-298476b55ab6 succeeded: Clang 23.1.6 C, static PIC Release with recovery only, 10/10 build steps, upstream 129/129 CTest (84.73 s), including exhaustive and ECDSA recovery; Valgrind constant-time suite disabled/unavailable. Installed into project-local ignored build prefix only. Fresh configure tests/providers -B build/providers-pinned with exact ONCHAIN_SECP_PREFIX, session 5a021a2f-4cae-4fc1-a625-2cc482aedaca exited 0; selected libsecp256k1 0.8.0 at that prefix, compact verification/recovery/high-S and altered digest vectors PASS. Host OpenSSL KECCAK-256 UNQUALIFIED. Candidate qualification evidence only, not production crypto or security audit. Production SDK source unchanged from 0410932; earlier 15/15 ordinary and sanitizer evidence remains applicable. No dependency binaries or sources staged for distribution.

## 2026-12-11: P01 fixed-point and function ABI increment

Added fixed/ufixed schemas via a named factory, exact scaled integer values, and 24-byte function representations. Existing ScalarType and ScalarValue layouts and previous signatures preserved by adding enum values and encoding bit-width/scale within the existing width field for new fixed-point kinds only. ADR-0007 records this design decision. Known wire vectors cover signed/unsigned 16x2, function selector bytes and right padding; all 5,120 signed/unsigned width/scale schema combinations validated, malformed schema and range/padding rejected. No floating-point arithmetic or automatic decimal conversion. Session 4af903a1-c0a4-4237-a1b1-15126d47076d exited 0: ordinary CTest 16/16, CMake/P1689 and architecture negatives PASS, installed consumer 1/1, ASan/UBSan 16/16 (0.69 s) with leak detection off. Full 15-source formatter and Git whitespace checks passed. No new dependency edges. No independent binary ABI comparison or complete external conformance claim. Reference: https://docs.soliditylang.org/en/latest/abi-spec.html.

## 2026-12-11: P01 provider-independent crypto contracts

Added onchain.crypto / OnchainBaseSdk::Crypto, depending only on core. Canonical Signature validates length, nonzero scalar bounds below curve order, low-S and parity 0/1; PublicKey validates uncompressed SEC1 wire shape only. Explicit KeccakProvider and RecoveryProvider references, selector derivation, recovered-key comparison and recovered-address slicing exercised with test-only scripted providers, including exact input bytes and error propagation. ADR-0008 describes scope and trust boundary; no concrete digest/recovery implementation, secret signing or production cryptographic conformance claimed. SYN-013 owning namespace, explicit cross-module types and selective consumer declarations; no new external dependency.

Session 66e92655-e7c2-49f5-8795-a24d3e98a064 exited 0: ordinary CTest 19/19 and actual CMake/P1689, lexical and negative architecture tests PASS; observed crypto -> core. Session d71e9072-ee00-4c5d-87e2-109037a16b5a exited 0: installed consumer (all five modules) 1/1, ASan/UBSan CTest 19/19 (0.83 s) with leak detection disabled. Local gpg --version denied by restricted command policy; official maintainer fingerprint corroborated by upstream security policy (https://github.com/bitcoin-core/secp256k1/security), no signature verification or key import claimed. OpenSSL 3.5.10 still not provisioned. No SHA3 fallback. External security review and other platform/fuzz/leak gates remain open.

## 2026-12-11: experimental secp256k1 recovery component

Source candidate and exact provider version remain as pinned in dependencies.json. Real SDK adapter (not a scripted provider) wraps the previously built libsecp256k1 0.8.0; provider remains opt-in, source tag authenticity and production security review unverified. Known-answer public generator vector and negative generator for parity 1, wrong-digest key mismatch, non-curve r-coordinate failure, and prior structural low-S/r/s checks exercised. Initial fresh compilation in 715157c5-cde9-4291-962c-4bc0fba6856a caught missing owning <array> header in importer for std::array comparison; fixed without changing exports. Session 23dbd0db-0219-4eed-a170-c72e16b4344c exited 0: ordinary CTest 20/20, actual CMake/P1689 and negative architecture gates passed (profile secp256k1). Session 1bff431b-aaa8-40f1-920c-7b7ae47e23c8 exited 0: baseline 19/19, default architecture and installed consumer 1/1. Session 7ec3d6ab-b8e7-4594-a09c-14c3d1e44d89 exited 0: installed experimental consumer 1/1, ordinary consumer of experimental-enabled installation 1/1. Added explicit assertion that ordinary consumers do not load external or adapter targets; both ordinary configurations passed after assertion. tests/secp_profile_negative.py rejected both mismatched architecture profiles, absent component in baseline, missing explicit provider prefix for enabled build and enabled installed consumer. Session 47ccdaec-1842-48d9-9d6d-82e21b4963cf exited 0: clean SDK sanitizer build 60/60, ASan/UBSan CTest 20/20 (2.28 s), leak detection disabled. Prebuilt upstream release library itself was not sanitizer-instrumented. No external review, real funds, signing, system install, production release or fully qualified Keccak. GPG/perl/make restrictions unchanged. ADR-0009 records experimental opt-in design, self-test behavior and trust boundary.

## 2026-12-11: experimental Keccak and real address recovery

Pinned standalone ethash::keccak 1.1.0 candidate (ADR-0010, dependencies.json), clone/tag/commit matched exact upstream IDs; git verify-tag reported missing public key. Session ac6a5b9f-3bcf-4184-beb5-2a54113a5efc exited 0: Keccak-only static PIC Release C build 2/2, installed in project-local ignored prefix. No PoW/global context, dependency download or system install. Upstream ETHASH_TESTING disabled to avoid implicit Hunter dependency fetch; upstream test suite not run.

Actual Ethereum Keccak-256 adapter uses explicit binary span, non-null empty sentinel, bounded one-MiB input and memcpy of native union object representation. SDK known-answer tests cover empty, abc, full ERC-20 transfer digest, 139-byte independent numeric-pattern and unaligned 0xbd vectors (noir-lang/keccak256), real selector a9059cbb, maximum accepted and oversized rejected. Installed two-provider fixture recovered expected address 0x7e5f4552091a69125d5dfcb7b8c2659029395bdf from public test-only ECDSA vector, without fake digest or recovery. No funds or secret inputs.

Session ac5e6502-003f-4279-a931-0dc4390be349 exited 0: fresh combined build 70/70, CTest 21/21, actual and lexical architecture including negative edge/cycle PASS. Session b6cc3242-8ab4-4705-9936-85c74c2c0011 exited 0: SDK ASan/UBSan 21/21 (2.56 s), leak detection disabled; external prebuilt Release C archives NOT sanitizer-instrumented. Session 924e9f9f-8068-460d-b615-5a3233e9488a exited 0: clean Keccak-only build 60/60, CTest 20/20, all four build-profile architecture checks passed. Session 1238280f-e7da-4c1f-bfc0-7f83c0effaa0 exited 0: installed combined, Keccak-only and ordinary consumers 1/1 each. Session 45ecdeb9-bdbb-48bb-82e4-00e89fa90ca5 exited 0: installed Secp256k1-only consumer of combined package, default consumer, default CTest 19/19, actual/default architecture and negative edge tests PASS. All consumer assertions reject unrelated provider discovery. tests/keccak_profile_negative.py rejected mismatched profiles, absent Keccak component and missing explicit prefixes. No full upstream audit, source signature authentication, other platform, fuzz completion or LeakSanitizer claimed. P01 functional candidate path established but acceptance remains open pending provenance/conformance review. OpenSSL remains pinned for future TLS; no need to build it to exercise Ethereum hashing candidate.

## 2026-12-11: hosted provenance, provider instrumentation and bounded fuzz campaign

Read-only GitHub REST tag-object queries for the exact two pinned tag object IDs reported verified=true, reason=valid; timestamps in dependencies.json and docs/DEPENDENCIES.md. Local clean source pins reconfirmed. Independent trusted-key verification still missing. Instrumented provider builds 79d0357e-4d5a-4e8a-b8e5-90aecded97f1 and 41a51d8a-8d4a-4885-ab9b-368b5b8ec499 exited 0, 4/4 and 2/2 build steps respectively; observed ASan/UBSan flags on native C units. SDK clean combined build dc131762-1767-442b-9bc7-a904dfda8af7 exited 0: 70/70 build, all 21/21 CTest with both instrumented archives (2.72 s). Native assembly and uninstrumented runtime paths not covered. No new runtime dependency or production code change.

Separate Clang/libFuzzer project tests/fuzz: initial build 7f9ba284-1455-4254-a173-7355ee2a82f4 exited 0, 79/79 build steps; actual Ninja flags confirm fuzzer-no-link,address,undefined in SDK and harness units. CTest seed fixture plus four campaigns c8e5ff81-10f7-42dd-85a4-cdfc87db206f exited 0 (5/5 tests, 13.52 s). RLP 25,000 runs cov=269 ft=873; ABI 25,000 cov=925 ft=2018; Core 25,000 cov=254 ft=530; Crypto 5,000 cov=77 ft=119. Total 80,000 completed executions without crashes or sanitizer findings in these runs. Max configured input 4096 bytes (observed libFuzzer final length limits 177/384/140/95 respectively), fixed seed 20261211, leak detection off. Counters are not source-line coverage; external archives lack fuzzer coverage counters. Crypto oracle is a consistency test; known-answer unit vectors remain separate. See docs/FUZZING.md.

Separate LeakSanitizer probe 6c5a98b9-bdef-47ab-85af-ea920db55357 exited 8: five crypto tests each timed out after 10 s; 0/5 passed. Runtime warning: ptrace appears blocked (is seccomp enabled?), LeakSanitizer may hang; child signal 31. Gate FAILED on this runner, cause indicated by diagnostic, no security policy changes. ASan/UBSan tests above remain pass with leak detection off. No source security audit, upstream Ethash full suite, independent GPG verification, other platform, or exhaustive fuzz coverage claim.

## 2026-12-11: pinned upstream Keccak vector replay

Reconciled local/remote SDK main at 2d7830f and authority at efea260e0e1412bf476f5b90ec66551ec159e6af. GoogleTest headers/default CMake package unavailable. Added test-only extraction and replay project under tests/providers/upstream-keccak; validates clean exact ethash source checkout at 83bd5ad51acf7d7fdba215347cc805d51a194d2b and 167 original ordered vector pairs (input lengths 0–166). No automatic dependency fetch or system install. Generated attributed vector data is build-local. Independent installed SDK consumer linked ASan/UBSan-instrumented SDK and native ethash C archive. Session aa4a3186-e590-4868-ac1f-cea4d0d0f8dd exited 0: initial clean build 13/13, CTest 1/1, 4,012 checks. Final explicit 64-bit alignment and selective local using-declaration in session b5b93297-3a63-46d8-a035-5d4e012b9ad2 exited 0: incremental 4/4, CTest 1/1, 4,012 checks, 0.08 s. Counts: 167 pairs x 8 offsets x 3 comparisons (SDK Keccak-256, native Keccak-256/512), plus 2 null-input and 2 fixed-size entry comparisons. ASan/UBSan no findings with leak detection disabled; no claim of upstream GoogleTest suite or PoW execution. Source layout and lexical architecture checks passed. No production API/ABI or module graph changed.

P01 exit review: exact value/checked arithmetic, canonical RLP/ABI, malformed input tests, actual digest/recovery/selector/address vectors, hosted provenance, provider-instrumented ASan/UBSan and bounded fuzz have observed evidence. Independent trusted-key source verification and LeakSanitizer remain unresolved; external crypto/security review and broader qualification remain open. No gate waived; keep experimental providers opt-in and P01 in progress, P02 dependency-blocked. See docs/P01_EXIT_REVIEW.md.

## 2026-12-11: owner-approved CI and development/security gate separation

The owner approved the proposal to separate functional development acceptance from independent security/platform and release qualification, establish GitHub-hosted CI, and begin P02. P01 functional acceptance is supported by prior 21/21 combined SDK tests, 129/129 upstream secp tests, 80,000 fuzz executions, and 4,012 upstream Keccak replay checks. Change is explicitly governed by RDM-002/004 and EXE-006; no production provider qualification or release gate was waived. Development register now 2/12 (16.7%). Open independent provenance, LSan and wider security/platform gates carried to P10/P11.

V3 (CI/build and acceptance governance). Three workflow YAML documents parsed with PyYAML BaseLoader; Python AST parsed; checkout action exact v5.0.0 ref checked via git ls-remote; repository Actions enabled. Local CI baseline entry point: session fdfad31c-79be-4f2c-b11d-5bfb306ba64f exited 0, fresh configure 50/50 build, CTest 19/19, lexical and actual compiler/codemodel architecture and negative checks, install, separate consumer build 19/19 steps and 1/1 test. Final logging update rerun a8dc1d93-a58d-48ac-a603-2cd42d73dc7a exited 0: CMake 4.5.1, Ninja 1.11.1, Clang 23.1.6, baseline 19/19 and installed 1/1, architecture positive/negative. Missing approved public key fixture failed closed before GPG execution. No remote server system provisioning. GitHub-hosted toolchain bootstrap, actual hosted diagnostics/provenance, action-specific schema lint and OS candidates not verified by local execution. Public-key variables require independently validated public certificates. No release, deployment, secrets or automatic production actions.

## 2026-12-11: first hosted CI and P02 transport contract

At exact commit 2002e465b65c883e8cd828aac4e969496da0b85c, hosted run 48750846700 baseline succeeded; hosted security run 48750846692 concluded failure overall, but diagnostics job 149865920720 succeeded. Observed logs: Clang 23.1.8, instrumented external native archives, combined CTest 21/21, replay 1/1, installed crypto consumer 1/1, and fuzz CTest 5/5. The committed runner script passes ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 and UBSAN_OPTIONS=halt_on_error=1 to combined SDK/replay/crypto-consumer; fuzz CTest fixture sets detect_leaks=0. P01 baseline hosted LeakSanitizer gate therefore passed; restricted local runner failure remains documented. Provenance job 149865920011 failed closed with Missing independently approved public key: SECP256K1_TRUSTED_PUBLIC_KEY. No independent signature success claimed. Hosted platforms not run. See https://github.com/genyleap/onchain-base-sdk/actions/runs/48750846700 and https://github.com/genyleap/onchain-base-sdk/actions/runs/48750846692.

P02 V3 initial transport increment: ADR-0011, onchain.transport / OnchainBaseSdk::Transport. Owning validated request and reply helper, bounded message/reply size, monotonic deadline and cancellation priority, structured delivery failure, explicit owning move-only completion contract. No native network adapter or real RPC; test fixture deterministic deferred single-slot only. New feature probe ONCHAIN_HAS_TRANSPORT_CONTRACT passed. Session 0b65c258-3ec5-4c8a-ba43-8a32a716116a exited 0: configure/build, CTest 22/22, lexical/actual CMake P1689 architecture and negative checks, install and rebuilt independent consumer 1/1. Session c7cf1ec6-9c01-421b-87b7-5f9959432c30 exited 0: combined SDK and instrumented external C archives ASan/UBSan 24/24 (0.97 s; leak detection disabled locally). Tests cover owning copies, binary payload, empty/over-limit and deadline boundaries, cancellation priority, deferred owning move-only completion, refusal, exactly-once fixture behavior and late complete reply classification. Compile-time checks prohibit rvalue payload views and copying Completion. SYN-013: owning namespace, qualified standard types, selective aliases in fixture and consumer; no broad namespace directives or prior export change. No backend concurrency/shutdown/real I/O guarantee inferred. Local formatter for four changed C++ files passed; final Git whitespace and review required before delivery. Hosted evidence for new commit pending; P02 not yet accepted as a full phase.

## 2026-12-11: bounded JSON-RPC codec and transport hosted qualification

Reconciled f14eb330ad3544bb0c9412081c59499ca16decaf, clean working tree and pinned authority efea260e0e1412bf476f5b90ec66551ec159e6af. Hosted Linux baseline run 48751914408 succeeded; security run 48751914571 diagnostics job 149869522989 succeeded (Clang 23.1.8, combined 24/24 leak-enabled tests, replay and installed crypto 1/1 each, fuzz suite 5/5 leak detection off), provenance job 149869523487 failed. No independent GPG or other-platform pass.

V3 initial optional onchain.rpc.codec / OnchainBaseSdk::RpcCodec. Exact installed Boost.JSON 1.83.0 candidate, selected SAX for duplicate detection and exact numeric lexemes, bounded message/tree/string/token limits, no native public types, no network. Initial clean configure/build session f905eb77-6e93-41d5-83fa-a5e83b1e05df completed 70/70 build but 25/26 tests: response serialization failed due json::value initializer-list constructor. Replaced with direct scalar-string construction, added public fixture diagnostic; session 5e06ca8c-d086-42e7-b702-e4369e37f2bd exited 0: incremental build, CTest 26/26, actual and lexical architecture and negative checks. Tests cover request wire/string maximum uint64 ID, method/params, exact >2^53 and >uint64 numeric tokens, decimals and exponent spelling, null, UTF-8/escapes, duplicate escaped keys, malformed envelopes, ID mismatch, exact error int64, absent vs null data, size/depth/node/member/string/number limits. No general external conformance suite or actual asynchronous dispatch.

Session 394b8167-a5e4-4376-a97a-b8f52f773ffc exited 0: installed RPC component independent importer 4/4, ordinary importer of enabled installation 1/1, no Boost target loaded by ordinary consumer. Session 835d4415-602f-4cad-bd0e-0e152dbe1b49 exited 0: combined local SDK/crypto/RPC ASan/UBSan 28/28, leak detection off; installed Boost binary not instrumented. Session 5f027d52-5b1c-4218-a606-3bf1e0e93640 exited 0: targeted RPC fuzz 25,000 executions, 2/2 CTest, no findings. Session 1cc38df8-b07f-4d10-b2ac-bba33f6344d5 exited 0: default CI script 22/22, installed consumer 1/1, actual/lexical architecture and negatives. tests/rpc_profile_negative.py rejected disabled-profile mismatch and missing explicit build/consumer prefixes. Python AST and YAML parsing passed. Formatter gate four changed C++ files; owning namespace and narrow aliases, no broad using-directives. Added candidate CI job; hosted evidence for this revision pending. No production provenance, external security review, full Boost upstream suite, independently instrumented Boost binary or broader platform support claimed. See ADR-0012, docs/DEPENDENCIES.md, docs/CI.md and docs/FUZZING.md.

## 2026-12-11: asynchronous RPC client

Reconciled local and remote 0db05bf028eeec366730c4010ca04cea0e61661c and clean authority efea260e0e1412bf476f5b90ec66551ec159e6af. Prior hosted baseline 48756889206 and diagnostics 149886518717 / rpc-diagnostics 149886519216 succeeded; provenance 149886519314 failed. Hosted codec profile 26/26 leak-enabled, installed codec 4/4, ordinary consumer 1/1, bounded fuzz passed. No independent signature verification.

V3 experimental Client slice: onchain.rpc.client / OnchainBaseSdk::RpcClient, monotonic nonwrapping per-client IDs, owned callback state with no Client capture, transport and codec composition, typed delivery-preserving errors, no retry. ADR-0013 records caller serialization/lifetime and backend contracts. Offline scripted fixtures cover out-of-order replies, exact wire and correlation, remote errors, rejected/consumed IDs, Unknown delivery without retry, controls and response size, ID exhaustion, inline completion and completion after Client destruction. Session 19c285e9-1cdb-43d4-acc2-e9c28d236c32 exited 0: RPC profile 30/30, actual compiler/codemodel and negative architecture checks. Session 87f3472e-5173-442e-8064-488a01fe2c99: installed Client 4/4, Codec 4/4 and ordinary 1/1 passed; final negative assertion failed because the checker correctly identified the new client target before the codec target. Updated the assertion to match the disabled RPC target family, then reran all three profile negative configurations successfully. No suppression of actual architecture violations. Session d132450e-adc0-4b4c-90f0-fb467be04fa6 exited 0: combined SDK and instrumented crypto C archives ASan/UBSan 32/32, 0.97 s, leak detection disabled on local runner; prebuilt Boost not separately instrumented. Hosted RPC job updated for independent installed client. No concrete network I/O, live Base test, general concurrent transport guarantee or production readiness claim. SYN-013 owning namespace, explicit sibling names and narrow aliases. No prior API replaced.

## 2026-12-11: network provider capability and hosted RPC client

Hosted commit 7cc4e06030b3b571c70b5bb450e63ef14b40cf4b baseline run 48762321745 PASS; security run 48762321757 failed overall, diagnostics 149905127147 and rpc-diagnostics 149905127654 PASS, provenance 149905127611 FAIL. RPC job logs: Clang 23.1.8, leak-enabled 30/30, independent installed codec/client 4/4 each, ordinary 1/1, profile negative checks and RPC fuzz 2/2 (including seed setup; leaks off for fuzz). No GPG or production approval.

Independent tests/providers/network compile/link/run fixture: session bb82dfc6-990b-4e5e-a366-4e24c0f122af exited 0, fresh build 4/4, CTest 3/3 (0.04 s), Boost 1.83.0, OpenSSL 3.0.13 SSL/Crypto, Clang 23.1.6. Verified fixed and chunked HTTP parser body limits and header limit, TLS minimum protocol/peer verification/system CA setup/SNI and hostname configuration, WebSocket message limit configuration and one cancelled timer callback. No socket connections, handshake, certificate rejection tests or real WebSocket messages. Not actual transport implementation or provider provenance approval. Formatter passed for new fixture, no SDK API/ABI or project graph changes. Reproduction and limitations in docs/DEPENDENCIES.md.

## 2026-12-11: experimental caller-polled HTTPS transport

Reconciled local/remote 98716a0cbf89d781df82e9dd9e10ed850ca39e07 and clean authority efea260e0e1412bf476f5b90ec66551ec159e6af. Previous hosted baseline 48762853042 succeeded, security workflow 48762853142 failed overall. New opt-in HTTPS module depends only on Transport, privately using exact installed host Boost 1.83.0/OpenSSL 3.0.13/Threads; no external provider installation on development server. ADR-0014 records caller-driven single-thread polling, one operation, explicit numeric route and TLS DNS identity, no DNS lookup or retries, framing limits and delivery semantics. Actual loopback TLS server generated ephemeral test-only RSA key/certificate via library API, with public certificate in build tree removed after test and private key only in memory. The openssl command was denied by restricted policy; no CLI workaround or system changes. No public endpoint or funds.

Session 6226482e-d2a9-47d0-b94e-23cefcbc111f exited 0: fresh build 70/70, CTest 26/26 (4.54 s), actual CMake/P1689 and negative architecture checks passed. Four HTTPS cases exercised POST/wire/host and single-slot rejection, body cap fixed/chunked, 429 and redirect rejection, nonidentity encoding, rejection of EOF-delimited body, trusted certificate success, untrusted cert and hostname mismatch before application data, invalid host/target, stop after server received request with Unknown delivery, expiry before send with NotSent. Session 9bae34ef-dab4-49ca-b786-a9cd3d39b98b exited 0: installed HTTPS 4/4, ordinary installed consumer 1/1 (no HTTPS or external provider discovery), disabled profile and missing explicit prefixes rejected. Session b314f610-1f21-4280-a42b-3c2e97dd810b exited 0: combined ASan/UBSan 36/36 (8.40 s), instrumented SDK and prior crypto C archives; local leak detection disabled, system Boost/OpenSSL binaries not independently instrumented. CI and negative Python scripts AST and YAML parsed; new hosted HTTPS diagnostics job added, not yet observed. SYN-013 owning namespace and meaningful private/test aliases; layout and lexical checks passed. No real DNS, WS, public Base endpoint, concurrent execution, full lifecycle/resource failure, independent source/binary provenance, platform qualification or production security claim.

## 2026-12-11: real RPC/HTTPS composition and HTTPS lifecycle

Reconciled local/remote 6a0ef72281f0008b75db338a2963036bf677dad3, clean authority efea260e0e1412bf476f5b90ec66551ec159e6af. Hosted baseline run 48765583203 PASS; security run 48765583399 failed overall, provenance job 149916330483 FAIL, diagnostics 149916330611, RPC 149916329938 and HTTPS 149916330567 PASS. HTTPS observed logs Clang 23.1.8, leak-enabled SDK CTest 26/26, HTTPS consumer 4/4, ordinary 1/1 and prefix/profile negatives. No independent GPG or production approval.

V3 test-only integration increment. Shared test-only HTTPS fixture moved to tests/support/https_fixture.hpp (not installed), preserving ephemeral RSA key in memory, test certificate cleanup and loopback binding. No production source/module API/ABI changes. Extended HTTPS lifecycle fixture proves truncated body -> InvalidReply/Unknown, explicit cancellation before I/O -> Cancelled/NotSent, resubmission after cancellation, defensive destruction after peer read -> Cancelled/Unknown exactly once, deadline after send -> DeadlineExceeded/Unknown. Five rpc.https cases use actual RpcClient, Codec, HttpsTransport and local TLS peer: exact read-only eth_chainId request, simulated response 0x14a34, correlated remote error, correlation mismatch, cancellation after peer read, HTTP 429. No live Base endpoint or actual chain identity evidence. New optional architecture profile rpc_https is selected with https and rpc when both options enabled. Combined installed consumer requests RpcClient and Https together, without crypto providers. Hosted HTTPS job extended to combined profile.

Session 3c5ebe32-1ca4-4cea-a31d-25723c811297 exited 0: combined RPC+HTTPS CTest 40/40 (26.23 s), actual CMake/P1689 architecture and negative edge/cycle checks. Session ef130592-e943-477c-ab40-626b2196a5b3 observed combined ASan/UBSan CTest 42/42 (11.40 s), local leak detection off, SDK and prior crypto C archives instrumented; installed Boost/OpenSSL binary libraries not separately instrumented. Installed combined consumer 5/5 (4.21 s). Formatter passed for three affected C++ files including private test header, Python AST/YAML parsed, git diff whitespace check passed. No broader concurrency, native exceptional-resource, DNS, WS, live Base, provenance or platform qualification claimed.
Final exit of session ef130592-e943-477c-ab40-626b2196a5b3 confirmed 0: independent HTTPS-only 5/5 (19.01 s), ordinary installed consumer 1/1, disabled-profile mismatch and missing explicit prefix rejections passed. No other provider loaded by HTTPS-only or ordinary consumer. Combined consumer and sanitizer counts above confirmed. New hosted combined workflow pending.

## 2026-12-11: opt-in asynchronous HTTPS name resolution

Reconciled local/remote 2cbc3f8b6ffe8f28c945a2d1f14de748f7c9a480 and clean authority efea260e0e1412bf476f5b90ec66551ec159e6af. Hosted baseline 48772834858 and diagnostics 149941103687, RPC 149941105598 and HTTPS/RPC 149941103120 succeeded; security workflow 48772834374 failed overall, provenance 149941103478 failed. Observed hosted combined logs Clang 23.1.8, leak-enabled 40/40, installed HTTPS/combined 5/5 each, ordinary 1/1.

V3 additive HttpsTransport::createResolved factory, existing numeric factory rejects empty address as before. Asio system resolution on caller-polled context, fixed 16-entry SDK route budget, duplicate route elimination, bounded TCP candidate fallback only before TLS/write. Same configured hostname for certificate verification, SNI and Host. Resolution failure NotSent; no HTTP retry. Cancelled/expired lookup completion may precede native resolver handler drain; refuse new operation and report not idle until handler drains. Provider worker and OS allocations/shutdown not hard bounded. ADR-0015. Tests use localhost and actual loopback TLS, reject mismatched factory mode, cancel after lookup initiation before connect, check exactly-once NotSent completion, drain and resubmit successfully. Localhost may resolve via hosts/NSS; no claim of external DNS query or deterministic forced-stall, >16-result or independent IPv6 qualification.

Initial session 0d27ca0f-3900-4a23-95f2-6633f4da71aa exited 0: 41/41, architecture and negative checks. Review of Asio resolver cancel implementation found potential token allocation in noexcept path; final implementation resets/destroys resolver and recreates it on next lookup, with late handler referencing Impl rather than Exchange. Final session 1b187112-512d-4cee-905f-b2aa1552491f exited 0: rebuilt exact final source, combined 41/41 (8.89 s), actual CMake/P1689 and negative graph checks, combined ASan/UBSan 43/43 (11.23 s; local leak detection off; prebuilt Boost/OpenSSL not separately instrumented), installed HTTPS 6/6 (6.90 s), installed combined RPC/HTTPS 5/5, ordinary 1/1, missing explicit prefix and disabled profile rejections. Formatter 3 changed C++ files, lexical architecture and whitespace checks passed. No new module edge, external provider or system installation. Additive static factory, existing public fields and virtual interface preserved; no independent binary ABI comparison. New hosted DNS result pending; no external audit, WS, public Base connection, production approval or real-money operation.

## 2026-12-11: experimental one-shot WSS transport

Reconciled local/remote 26365a93e8ef2030e2e0e8944333bf5bf1f3f8e8 and clean authority efea260e0e1412bf476f5b90ec66551ec159e6af. Hosted baseline 48774597832 and diagnostics 149947102717, RPC 149947102591, HTTPS/RPC 149947102610 PASS; observed leak-enabled combined 41/41, installed HTTPS 6/6, combined 5/5 and ordinary 1/1. Provenance 149947102283 FAIL; security run 48774597708 failed overall.

V3 experimental onchain.transport.websocket / OnchainBaseSdk::Wss, separate opt-in build/profile/export, same explicit Boost 1.83.0 and OpenSSL 3.0.13 candidates. One-shot caller-polled TCP/TLS/WS upgrade, one UTF-8 write, first complete text message read, mandatory trust/hostname verification, numeric route, no compression/redirect/retry. Incremental receive budget with one sentinel byte and provider-wide cap; binary reply rejected. Additive transport::Error::InvalidPayload appended without renumbering prior values. Shared private TLS identity fixture, no secret files, no new public dependency or existing module layout change; independent binary ABI comparison not performed. ADR-0016 records limited one-shot semantics, provider upgrade HTTP defaults and no persistent session, subscription, graceful close guarantee or WSS DNS.

Initial session 917ee57f-3918-4322-938b-8923ec7d6b98 failed compiling fixture with stale BMI because shared enum changed during build; rebuilt. Session ea074fac-da13-4760-b904-5160e2d3031e built but 25/26 tests (wss.limits failed). Diagnostic session a2d4c820-da85-4608-8462-d7c346359662 confirmed oversized message surfaced InvalidReply/Unknown rather than SizeLimit. Boost 1.83 read error/teardown source can replace original protocol failure with shutdown error. Changed to incremental async_read_some, bounded replyLimit+1 buffer, immediate SDK overflow rejection and absolute provider cap. Final session 04c3a16e-8b67-48d9-9d8a-15cb1584642b exited 0: WSS-only 26/26 (2.71 s), CMake/P1689 and negative architecture checks. Four WSS test cases cover actual verified TLS/WS upgrade, exact text exchange, invalid outbound UTF-8 preflight, single-flight refusal, oversized message, binary response, untrusted certificate and wrong hostname, invalid endpoint, pre-I/O cancellation and post-write defensive destructor. Native errors before SDK observes overflow may still be classified InvalidReply; no full RFC conformance or protocol close guarantee.

Session 351aeca6-07c3-40d8-b53c-4ad5e0facb6a exited 0: full combined local ASan/UBSan 47/47 (14.27 s, leak detection off; SDK and prior crypto C archives instrumented, prebuilt system Boost/OpenSSL not separately instrumented), installed WSS 4/4 (2.03 s), WSS profile/missing explicit build and installed prefixes rejected, ordinary installed consumer 1/1. Lexical architecture and six affected C++ files format gate PASS, CI Python AST/YAML parsed, git whitespace checked. Hosted combined job now includes WSS and its independent installed consumer. Hosted WSS results, persistent session/RPC integration, external DNS/IPv6, native exceptional resources, full provider provenance, external audit and other platforms remain unverified. No public endpoint, funds, deployment or release.

## 2026-12-11: real RPC over one-shot WSS

Reconciled local/remote 407fa60feab00add4460da6890d97efe4f3e7f7e and authority efea260e0e1412bf476f5b90ec66551ec159e6af, both clean at entry. Hosted baseline 48777210876 passed; security run 48777210952 failed overall because provenance 149956063432 failed. Diagnostics 149956063780, RPC 149956063726 and combined network 149956063842 succeeded. Observed combined job Clang 23.1.8, leak-enabled 45/45, installed HTTPS 6/6, WSS 4/4, RPC/HTTPS 5/5 and ordinary 1/1.

Test-only integration slice: shared private WSS fixture moved to tests/support/wss_fixture.hpp (not installed), reusing ephemeral test-only TLS identity. Six actual loopback TCP/TLS/WS RPC cases exercise exact eth_chainId request and simulated Base Sepolia reply, structured remote error, wrong correlation ID, cancellation after peer read, rejection of unsolicited eth_subscription notification as a reply, and rejection of binary response. One-shot notification rejection terminates the exchange, not subscription delivery. No production C++ source or public API/ABI changes. Added rpc_wss optional integration profile, combined installed importer and hosted CI extension. ADR-0017 is proposed persistent-session design only.

Session 981567f6-3b2a-4a4d-ba62-1eb5690fc124 exited 0: combined network profile 51/51 (14.41 s), CMake/P1689 actual graph and negative architecture checks. Session de55c7d1-ceaf-4420-8384-b5efe7dbedea exited 0: all-profile local ASan/UBSan 53/53 (32.06 s), local leak detection disabled, prebuilt system Boost/OpenSSL not independently instrumented. Formatter three affected C++ files, lexical architecture, CI Python AST and whitespace checks passed. No public endpoint, persistent session, external audit, independent provider provenance or other-platform qualification claimed. Installed combined/profile checks remain in session b0071130-24bc-4001-bf73-b2e22f31096a at this entry.
Final session b0071130-24bc-4001-bf73-b2e22f31096a exited 0: independent installed RPC/WSS 6/6 (2.40 s), WSS-only 4/4 (1.46 s), ordinary 1/1, disabled profile and explicit build/consumer prefix negatives for WSS and HTTPS passed. Combined importer did not load HTTPS or optional crypto targets; WSS-only did not load RPC/HTTPS or optional crypto. New hosted combined revision pending. No public SDK source change.

## 2026-12-11: inbound response and notification classification

Reconciled local/remote 80d6b3e62f3144f304cb44f0b967b60cb2baec59 and clean authority efea260e0e1412bf476f5b90ec66551ec159e6af. Hosted baseline 48778823770 passed; security run 48778823932 failed overall (provenance 149961582045 failed); diagnostics 149961581672, RPC 149961582174 and network 149961582083 passed. Observed Clang 23.1.8 logs: leak-enabled network 51/51, installed HTTPS 6/6, WSS 4/4, RPC/WSS 6/6, RPC/HTTPS 5/5 and ordinary 1/1.

Additive codec API decodeInbound/Response/SubscriptionNotification/Inbound, two appended errors, opaque visible ASCII subscription ID up to 256 bytes, canonical decimal uint64 response ID, strict disjoint envelopes, shared existing bounded SAX parse and reply extraction, numeric token preservation and owning data. Existing decodeResponse behavior/order preserved; no independent binary ABI comparison. No subscription registration/dispatch or persistent connection. ADR-0018, no additional module edges/providers. New inbound unit tests cover success and remote error, max/overflow/zero/invalid IDs, escaped opaque identifier, owned output, malformed/ambiguous notification and response, bounds and escaped duplicate keys.

Initial sessions a197c26f-d8ff-4684-99f4-d46ddff4e0b6 and 2b6f4904-1947-4e90-a46c-65267d01b7c4 failed compiling a test comparison against optional; corrected direct optional includes and checked dereference. Final session 84572cd2-02fd-4333-85c6-6b9d895d54cb exited 0: normal network 52/52 (22.09 s), actual CMake/P1689 and negative architecture. Session f33036a5-b797-477d-a75d-a5ea63956833 exited 0: all-profile ASan/UBSan 54/54 (13.82 s, leaks off), additional 25,000 RPC fuzz runs, 2/2 including seed setup, no findings (20 s, peak RSS 219 MiB, coverage counters 1205/features 3357). Prebuilt system Boost/OpenSSL not independently instrumented. Session 5a646cdb-4fad-4637-acdd-641c2b4c2bb8: installed codec 5/5, client 4/4 and ordinary 1/1 passed; final negative script expected disabled RPC but combined build correctly reported disabled HTTPS first. Re-ran original RPC-only profile negative script against build/p02-rpc and newly installed prefix: exit 0, disabled profile and missing explicit prefixes rejected. No checker relaxation. Formatter four files, lexical architecture, Python AST, whitespace PASS. No live Base, persistent WSS, release provenance, full audit or other-platform qualification. New hosted result pending.

## 2026-12-11: sequential persistent WSS session

At entry reconciled a3dc5f72d630589acc9da18383f6a1ead1185b02 and authority efea260e0e1412bf476f5b90ec66551ec159e6af. Hosted baseline 48780305910 passed; security run 48780305668 failed overall, provenance 149966682895 failed. Diagnostics 149966682828, RPC 149966682524 and network 149966683335 passed. Observed network logs Clang 23.1.8, leak-enabled 52/52, installed HTTPS 6/6, WSS 4/4, RPC/WSS 6/6, RPC/HTTPS 5/5, ordinary 1/1. Hosted RPC profile 31/31, installed codec 5/5, client 4/4, ordinary 1/1, fuzz setup/campaign 2/2.

Additive WssSession in existing Wss module/component, no new module edge or provider. Explicit single logical connection, one accepted operation total, owning bounded UTF-8 send and text receive, connect/normal close, abort, controls and terminal state; appended PeerClosed without renumbering previous Error values. Existing one-shot WssTransport remains. No independent binary ABI comparison. ADR-0019 records sequential rather than simultaneous send/read scope. Three new fixture cases cover three messages on one actual TCP/TLS/WS connection, busy rejection, copying outgoing payload, normal close, peer close, receive cap, abort before send and destruction with pending receive. Direct new-session negative trust, deadline/stop-token at each stage, empty-text, fragmented/control frame and callback resubmission tests remain open. No subscription dispatch, auto reconnect, idle read, WSS DNS or public network.

Session 2061384e-464d-4130-afee-0e6ca2bf95a2 exited 0: WSS-only 29/29 (4.96 s), actual CMake/P1689 and negative architecture. Concurrent builds on one-CPU host suffered long output stalls and memory/swap pressure; after >13 minutes with no new output and short diagnostic command timeouts, terminated only owned sanitizer session ca93d4e6-390b-4112-8c4b-b968ba16190f via SIGTERM; Ninja reported interrupted. No sanitizer result from interrupted run. Normal build immediately progressed, session f0b57d94-7936-4388-bd74-42d891fa464d exited 0: network 55/55 (15.71 s), actual and negative architecture. Source format five affected C++ files, lexical graph and whitespace passed. Previous short install/consumer configure timed out; no acceptance from that command. Restarted remaining sanitizer/install/negative qualification sequentially in session c60a4392-99f9-4a75-a8c9-324e580cc30f. On resume the authority working tree contained unrelated uncommitted changes; committed local/remote authority pin remained exactly efea260e0e1412bf476f5b90ec66551ec159e6af; did not modify or adopt those uncommitted changes. Existing formatter was unchanged. No release approval, provider provenance or other-platform claim.
Sequential session c60a4392-99f9-4a75-a8c9-324e580cc30f: all-profile local ASan/UBSan CTest 57/57 (17.72 s), local leak detection off, system Boost/OpenSSL not separately instrumented. Fresh installed WSS consumer configuration succeeded with Clang 23.1.6; build/test and negatives still pending at this entry.
Final session c60a4392-99f9-4a75-a8c9-324e580cc30f exited 0: installed WSS 7/7 (4.40 s), ordinary 1/1, disabled profile and missing explicit provider prefixes rejected. WSS-only and ordinary package component isolation checks passed. All pending local qualification gates complete for this sequential development slice; hosted requalification pending. No source edits during the final verification run.

## 2026-12-11: bounded single-flight session routing

Reconciled local/remote 02b6af30fcc7c0ecbf99b3306c0474f3bbc9d678 and pinned authority efea260e0e1412bf476f5b90ec66551ec159e6af; authority working-tree changes remain untouched. Hosted baseline 48785246220 passed; security run 48785246143 failed overall, provenance 149983808271 failed. Diagnostics 149983807943, RPC 149983808265 and network 149983808349 passed. Observed network logs Clang 23.1.8, leak-enabled 55/55, installed HTTPS 6/6, WSS 7/7, RPC/WSS 6/6, RPC/HTTPS 5/5 and ordinary 1/1.

Additive SessionRouter, PendingRequest, RoutingError/Failure in existing RpcCodec, no new module edge/provider. One reserved request ID at a time, nonwrapping monotonic nonzero uint64 sequence, up to 64 opaque registered IDs, each up to 256 visible ASCII bytes, exact case/spelling; no automatic registration. Matching response consumes reservation; known notification preserves it. Unknown subscription, unexpected response, malformed message or resource failure permanently invalidates routing state. Explicit caller composition and abort/invalidate obligations, no automatic connection ownership or delivery proof. ADR-0020. Router unit cases exercise encode rejection, reservation, interleaving, owning ID, capacity, duplicate/invalid/oversized registration, removal, remote error, ID exhaustion, unexpected/unsolicited reply and malformed input. Added scripted test-only WSS fixture batches; actual TLS/WS persistent loopback cases check simulated subscribe acknowledgement, known notification before correlated chain response, and unknown notification followed by explicit session abort. No real subscription or live chain identity claim.

Session 8dfb1a3c-f06d-4df9-97a2-35c4b16b8805 exited 0: combined normal 58/58 (20.37 s), CMake/P1689 actual and negative architecture checks. Five affected C++ files formatter, lexical graph and whitespace passed. Sequential remaining qualification session 16bcbe65-44f5-4b9a-8bbf-e0a17c60cd1e active at this entry; no claim of pending results. No simultaneous heavy builds, system install, security gate waiver, independent binary ABI comparison or production approval.
Sequential session 16bcbe65-44f5-4b9a-8bbf-e0a17c60cd1e: local all-profile ASan/UBSan 60/60 (16.66 s, leak detection off; prebuilt Boost/OpenSSL not separately instrumented), installed RpcCodec 6/6 (0.03 s). Installed combined and profile checks still pending at this entry.
Final session 16bcbe65-44f5-4b9a-8bbf-e0a17c60cd1e exited 0: installed RPC/WSS 8/8 (2.65 s), ordinary 1/1, RPC-only and combined WSS disabled-profile and explicit prefix negatives passed. Independent package isolation checks passed. All local acceptance gates for this bounded routing slice complete. Hosted requalification pending. No source edits during final build/test.

## 2026-12-11: persistent WSS lifecycle and control-frame qualification

Reconciled local/remote a7ce8443135416cf3d9b6e85a58f1f814b696fe6 and pinned authority efea260e0e1412bf476f5b90ec66551ec159e6af. Hosted baseline 48789412163 passed; security run 48789412120 failed overall, provenance 149998181252 failed. Diagnostics 149998180947, RPC 149998181290 and network 149998181488 passed. Observed Clang 23.1.8 network logs: leak-enabled 58/58, installed HTTPS 6/6, WSS 7/7, RPC/WSS 8/8, RPC/HTTPS 5/5 and ordinary 1/1.

Test-only extension of ADR-0019. Three new cases: direct WssSession untrusted certificate and wrong hostname failures with NotSent, invalid endpoint; immediate rejected expired/invalid controls, accepted connect cancellation with server handshake withheld, pre-write stop token, pending receive stop and expiry with Unknown, expired close before I/O; callback-chained receive, explicitly split two-fragment text with interleaved ping and observed pong, empty subsequent text and normal close. Tests use private TLS loopback identity, no external network or production credentials. No production C++ source or API/ABI changes, no new dependency. Session c6937d03-3820-4374-9077-294df7060af5 exited 0: combined network 61/61 (19.56 s), actual CMake/P1689 and negative graph checks. Two affected C++ files format, lexical graph and whitespace passed. Active sequential qualification session eff07c9e-f77e-4246-84d9-2fbba57debbd at this entry. Remaining: exact sanitizer/install evidence, broader per-stage controls and protocol fault coverage, concurrent I/O, public read-only Base integration, provider provenance/audit and platforms.
Final sequential session eff07c9e-f77e-4246-84d9-2fbba57debbd exited 0: local all-profile ASan/UBSan 63/63 (19.89 s, leak detection off; system Boost/OpenSSL not separately instrumented), installed WSS 10/10 (8.88 s), RPC/WSS 8/8 (3.32 s), ordinary 1/1 and WSS disabled-profile/missing explicit prefixes rejected. No production source changes during verification. All local acceptance gates for this test-only increment complete; hosted requalification pending. Connect cancellation fixture does not distinguish the exact native TCP versus TLS substage; the peer is deliberately not pumped until cancellation. These are selected lifecycle paths, not exhaustive per-stage or RFC conformance qualification.

## 2026-12-11: installed SDK public Base Sepolia smoke and P02 exit

Reconciled local/remote 5843eff8d22cd43615ec7a1c3323bcea0d75e4de, pinned authority efea260e0e1412bf476f5b90ec66551ec159e6af. Hosted baseline 48791275708 PASS; security run 48791275717 failed overall (provenance 150004689131 FAIL); diagnostics 150004689304, RPC 150004688729 and network 150004689293 PASS. Observed Clang 23.1.8 network logs: leak-enabled 61/61, HTTPS 6/6, WSS 10/10, RPC/WSS 8/8, RPC/HTTPS 5/5, ordinary 1/1.

New standalone installed consumer tests/consumer/base-sepolia imports Core, RpcClient/Codec, Transport and HTTPS; uses HttpsTransport::createResolved and system trust, fixed public hostname and zero address, correlated eth_chainId before eth_getBalance latest, exact UInt256 from normalized string quantity, no retry or transaction. 15-second per-operation deadlines, 4096-byte reply limit, owning observation state, external CTest timeout 45 s; no hard native DNS teardown guarantee. Wrong-chain offline fixture ensures no balance query, malformed quantity and remote error rejected, exact 0x20000000000001 preserved. Initial formatter flagged SYN-024 on comment layout; corrected Doxygen and direct cstdio include. Final layout, lexical graph, CI AST, whitespace and optional component isolation passed. No new production module/dependency/API/ABI changes.

Session f3487816-f856-4621-8bac-aa253820746d exited 0: installed normal offline 1/1, actual HTTPS live 1/1 (0.41 s), endpoint=https://sepolia.base.org chainId=0x14a34 address=0x0000000000000000000000000000000000000000 block=latest balanceWei=0x3aee78335bd33f42dd. Session 5bed629d-02cb-4b9b-9918-51c11faa657f exited 0: final rebuilt normal offline/live 2/2, same observed values; independently installed all-profile instrumented SDK consumer with ASan/UBSan compile flags and live OFF passed offline 1/1 (0.01 s, leaks off). Two live runs total, four read-only RPC requests, no credentials or signing. Balance is endpoint-reported at latest, not a pinned block/cryptographic proof. Official Base RPC overview confirms public endpoints are HTTP(S)-only; live WSS not qualified. Hosted offline smoke job added but result pending. P02 functional exit accepted per existing canonical roadmap and approved gate split; P03 eligible, P06 dependency-ready. Mandatory release gates retained without waiver. See P02_EXIT_REVIEW.md.

## 2026-12-11: P03 initial offline transaction preparation (pending delivery)

Base revision 8144ffd76702d05a891e05fa01339652b0505422. Authority efea260e0e1412bf476f5b90ec66551ec159e6af. V3 additive module/build/install surface. Session e1bcb0da-328b-4fa0-ac54-e76487a3565a exited 0: cmake --build build/neutral --parallel 1 (automatic CMake reconfigure successful), ctest --test-dir build/neutral --output-on-failure --no-tests=error (25/25), python3 scripts/check-build-architecture.py architecture.json build/neutral --config Debug and python3 tests/architecture_negative.py build/neutral passed. Lexical architecture passed. Session b3fc8846-d528-4f88-8d4f-551a63c589a7 exited 0: installed SDK in build/neutral-prefix; independent ordinary consumer configured, built, CTest 1/1; neutral-sanitizer configured and built, ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 CTest 25/25. Both use Clang 23 and Debug, no optional providers. Source/build diff reviewed and git diff --check passed. New module reuses Core/RLP, no broad namespace directives; no existing module interface changed. Initial preparation returns owning mutable wire bytes, not an immutable approval artifact. Empty access list only, no signing, network, submission or chain-state proof. Formatter gate not verified (restricted remote command; no local executable). Combined optional profiles and hosted CI for new revision not run. No new commit or push claimed; phase remains in progress.

Owner directed GitHub Actions qualification for the local formatter restriction. CI now includes a separate hosted clang-format-18 job on all tracked C++ sources, emitting the exact formatting diff and failing on any difference. The verification branch permits qualification before main fast-forward. The job is pending until observed, not a pass; no local policy bypass. Existing baseline checks remain enabled.

Hosted candidate fd9d8f18e80fc34bc97d0e0a8416cb99bdedcac1: run 48797434788 baseline job 150026224239 PASS (25/25 plus installed 1/1), formatting job 150026223574 FAIL solely on two files. Applied exact hosted whitespace diffs; resulting Git blob hashes match hosted formatted output ab3a5147104de464c2ca71e6703790c34360480a and 48533f1c07a5e518eeff726535ebf46b5240a3ef. No semantic edits. Requalification pending.

Final hosted verification f87f8301c27db99d2642ff930fc715688711799d: run 48799283860 baseline 150032657792 PASS (25/25 plus installed 1/1 and graph checks), formatting 150032658295 PASS (all tracked C++). Fast-forward to main and push verified via ls-remote at exact SHA. Initial bounded preparation accepted for development; full P03 and production gates open. Main requalification 48799739589 and 48799739697 pending at entry.

## 2026-12-11: P03 signing digest (pending delivery)

Neutral build session 45d55002-5f35-44fb-bbdf-f4aafda4eadc exited 0, Clang 23 Debug CTest 26/26; observed CMake/P1689 and negative graph checks passed. Initial build e16223e9-3021-43b1-aa04-9ef8579973a3 failed on nonexistent Hash256 default constructor; explicit value initialization required. Scripted provider checks exact type-2 bytes 02c90180808001808080c0, chain rejection before dispatch and exact provider error propagation. Independent golden digest d1105519f56c57e63dd7f0bf743feda38357b3649d76c82251687a1bd71ecd12 calculated in local analysis environment with libnettle.so.8 nettle_sha3_permute, 136-byte rate, Keccak 0x01 domain padding and final 0x80, little-endian lane representation; empty input cross-check matched canonical c5d2460186f7233c927e7db2dcc703c0e500b653ca82273b7bfad8045d85a470. Added opt-in EthashKeccak integration using this independent digest; no new SDK dependency. Session 3830cb55-3407-4625-b1a9-9fcd10c72a3a active at entry; exact results pending. Prior main f87f830 hosted baseline 48799739589 PASS; security 48799739697 FAIL overall solely provenance, diagnostics/RPC/HTTPS all PASS. No live signing or submission.

Session 3830cb55-3407-4625-b1a9-9fcd10c72a3a exited 0: experimental Keccak profile CTest 27/27 (includes actual independent signing digest vector), CMake/P1689 graph with --profile keccak PASS, installed ordinary/signing consumer 2/2, neutral ASan/UBSan CTest 26/26 (leaks off). No changes to existing transaction or crypto public contracts. Hosted qualification remains pending; no production approval.

Hosted verification dfe896c3c3d002214860981cf130002378de9987 run 48801236354 baseline 150039505243 PASS (26/26, installed 2/2), formatting 150039506219 PASS. Fast-forward and push to main confirmed at exact SHA. Main baseline 48801548582 PASS; security 48801548895 pending at entry. ADR-0022 accepted for bounded development only.

## 2026-12-11: immutable transaction snapshot (pending delivery)

Base dfe896c. Main baseline 48801548582 PASS, security 48801548895 FAIL solely provenance; three diagnostics jobs PASS. Additive PreparedTransaction factory and accessors in signing module; const shared ownership, no default or assignment, rvalue construction copies handle, independent preimage copy, explicit expected signer (not verified). c574cb85-663c-49e4-95f0-72e34612795e exited 0: neutral 26/26, lexical/actual/negative graph PASS. Strengthened scripted provider assertion to exact nonempty-calldata canonical input on second call; final session 6a54c472-c636-4497-9058-da015cf8efa9 exited 0: neutral 26/26, installed 2/2, ASan/UBSan 26/26 (leaks off). No new dependency, live signing, approval or submission. Hosted qualification pending.

Hosted snapshot candidate f913ff0 run 48802978103: baseline 150045704842 PASS; formatting 150045705417 failed solely on tests/signing_tests.cpp. Applied exact hosted whitespace corrections; git hash-object matches formatted blob prefix 6081100 (full 6081100c5ca312055df16c73998910a0a207381a), git diff --check PASS. Requalification pending.

Snapshot candidate 87bb14fae0cde06e4e2ab79095de0d92614c1b7e hosted run 48803762592 baseline 150048431013 PASS (26/26, installed 2/2), formatting 150048431686 PASS. Fast-forward and remote main HEAD confirmed. ADR-0023 accepted for bounded development only.

## 2026-12-11: simulation evidence and explicit approval (pending delivery)

Base 87bb14f; neutral verification a22fde11-835c-497c-94dd-1d0f49824429 exited 0, CTest 26/26, lexical/actual/negative architecture PASS. Caller-attested success, same immutable capture, exact observed block and explicit Approve required; rejected outcome, chain mismatch, denied/undecided, different capture with equal scripted digest, changed block height/hash and revalidation tested. Added independent identical-byte capture rejection and wrong-current-chain check after initial run. Final sequential local verification 35430621-9118-4407-85d6-76a205d18a52 active. No actual RPC simulation or signing, no independent freshness/replay guarantee, no new dependency.

Final approval local session 35430621-9118-4407-85d6-76a205d18a52 exited 0: neutral CTest 26/26, installed consumer 2/2, neutral ASan/UBSan 26/26 (leaks off). Independent identical-byte capture rejected and wrong-current-chain revalidation passed. Main snapshot baseline 48804827239 PASS; security 48804827195 pending at entry with provenance FAIL and two diagnostics PASS. Hosted approval qualification pending.

Hosted approval candidate f0bab37 run 48805616292: formatting 150055034853 failed on three files; applied exact five hosted whitespace hunks; blob prefixes 9404e46, b38e212 and d4360d0 match hosted output. No semantic edits. Requalification pending.

Approval candidate 3cc7a74a76e960eda9aa60d7cb998ebe467b6e74 hosted run 48805940342 baseline 150056168697 PASS (26/26, installed 2/2), formatting 150056169242 PASS. Fast-forward to main confirmed at exact SHA; main baseline 48806270246 PASS. Previous snapshot security 48804827195 FAIL solely provenance, all three diagnostics PASS. ADR-0024 accepted for bounded development.

## 2026-12-11: external signer boundary (pending delivery)

Signer/VerifiedSignature in existing signing module. Local neutral ba071ae2-87f9-4868-82a7-3a4c8a4ee476 exited 0, 26/26 and lexical/actual/negative graph PASS; ca21fe6f-8459-4096-aa2c-3cd9e4fd8ad2 exited 0: installed 2/2 and neutral ASan/UBSan 26/26 (leaks off). Scripted stale block/digest mismatch/provider failure before signer invocation, unknown outcome no retry, wrong recovered signer, recovery failure and bound success. Added installed combined crypto fixture with real EthashKeccak/Secp256k1Recovery: independent existing digest d1105519f56c57e63dd7f0bf743feda38357b3649d76c82251687a1bd71ecd12 and public deterministic r=Gx, s=4acebb98ef4913929378535542c6f8abcb44d3591bfc50bfeb889cea1de0a369, parity 0; public test-only known address, gas 1, synthetic simulation evidence. No private key code, live transaction, or broadcast. Combined session e8063c5c-52c4-4542-b23c-9d1b8d9f86bd active. No new dependency.

Combined session e8063c5c-52c4-4542-b23c-9d1b8d9f86bd exited 0: CTest 28/28, CMake/P1689 graph with secp256k1 and keccak profiles PASS, installed combined crypto consumer 1/1 with actual provider recovery of expected address and exact digest. Local V3 public API/integration gate PASS; hosted formatting/baseline pending. No independent binary ABI comparison, production provider qualification or live simulation/signing/submission.

Signer candidate 5db4fef hosted run 48807142488: baseline 150060462392 PASS; formatting 150060462982 FAIL solely on two test files. Applied all six exact hosted formatting hunks, blob prefixes 97dee07 and dee7179 matched. Approval main security 48806270228 FAIL solely provenance; all three diagnostics PASS. Requalification pending.

Signer candidate 454b2cbe81918b51ee6b12085dd7a2cd58c7f4f9 run 48807464966 baseline 150061599515 PASS, formatting 150061598785 PASS; fast-forward main and remote HEAD confirmed. ADR-0025 accepted for bounded development.

## 2026-12-11: signed transaction envelope (pending delivery)

Base 454b2cb. Added SignedTransaction/TransactionHash, exact type-2 assembly from verified capture, nonce extraction, original digest recheck and separate wire hash; direct private RLP edge. Scripted exact wire/error and ownership tests; real installed fixture independent Nettle Keccak digest 927cbb060347db26c7ec07073f613e42e0aaa3c105b6ccfcc0f24bacfffe37e1 over 79-byte signed wire, canonical empty input and unsigned digest cross-checks passed in independent computation. No actual signing operation or network broadcast. Neutral verification ac994c43-bdc4-45ae-bbe8-642fc003a61b active at entry.

Initial envelope local session ac994c43-bdc4-45ae-bbe8-642fc003a61b exited 0: 26/26 and lexical/actual/negative graph PASS. Strengthened coverage with maximum uint64 nonce, odd parity, exact wire and no second signer dispatch. Final sequential local session 5670755a-1512-435c-a47a-5e0f46f4e842 active; neutral 26/26 already observed; installed, ASan/UBSan and combined candidate pending.

Final envelope session 5670755a-1512-435c-a47a-5e0f46f4e842 exited 0: neutral 26/26, installed ordinary 2/2, neutral ASan/UBSan 26/26 (leaks off), combined candidate 28/28, actual graph PASS and installed real-provider hash fixture 1/1. Main signer baseline 48807727630 PASS; security 48807727671 FAIL solely provenance; all three diagnostics PASS. Local V3 gate PASS, hosted baseline/formatter pending.

Envelope candidate ec33fdd hosted run 48808815112: baseline 150066376291 PASS; formatting 150066375483 FAIL on signing.cpp and signing_tests.cpp. Applied exact seven reported whitespace hunks; formatted blob prefixes d23a7eb and e295b53 match hosted result. Requalification pending.

Envelope f84445b0c3475a7026213945a355963e9347ac2c run 48809354328 baseline 150068261486 and formatting 150068262169 PASS; fast-forward to main and exact remote HEAD confirmed. ADR-0026 accepted for bounded development.

## 2026-12-11: submission reconciliation tracker (pending delivery)

Base f84445b. Caller-driven single-attempt tracker with explicit submission authorization, exact-block check, classified delivery, matching receipt identity, explicit replacement-block observation and reinclusion. No network, automatic retry, durable journal or finality proof. Neutral verification b323c359-462e-4f88-a9b5-3978b720827c active. No new dependency.

Initial submission tracker neutral session b323c359-462e-4f88-a9b5-3978b720827c exited 0: CTest 26/26, lexical/actual/negative graph PASS. Added wrong-chain/undecided submission, invalid receipt enum and repeated replacement observation checks. Final sequential verification bee6d254-1ae5-4a4c-b958-e662bbb9116e active. All observations synthetic, no actual RPC or broadcast.

Final tracker session bee6d254-1ae5-4a4c-b958-e662bbb9116e exited 0: neutral 26/26, installed 2/2 and neutral ASan/UBSan 26/26 (leaks off). V3 API verification PASS; hosted formatting/baseline pending. Main envelope baseline 48809719884 PASS. No real RPC simulation, submission, durable recovery or production qualification.

Tracker candidate ebe6a4a run 48810388842: baseline 150071899230 PASS; formatting 150071899849 FAIL on signing.cpp, signing.cppm and signing_tests.cpp. Applied all twelve exact hosted formatting hunks; blob prefixes 1caa8b1, a2752c6, c70c7aa match. No semantic edits. Requalification pending.

Tracker candidate 24a0aa260aea88c9a561185963892691c12676fc run 48810821501 baseline 150073408821 and formatting 150073408435 PASS; fast-forward main and exact remote HEAD confirmed. ADR-0027 accepted for bounded development.

## 2026-12-11: read-only RPC simulation (pending delivery)

Base 24a0aa2. New optional TransactionRpc module uses actual RpcClient, canonical type-2 projection, exact chain gate, EIP-1898 hash pin, bounded output and explicit callback ownership. Scripted transport integration; actual node execution not yet verified. Initial RPC verification 2554c5bd-b0fc-49d8-bca2-4ae7c3c4a055 active. No live signing or broadcast or new dependency.

RPC initial session 2554c5bd-b0fc-49d8-bca2-4ae7c3c4a055 exited 0: 37/37 and lexical/actual/negative graph PASS. Added final result cancellation/deadline checks before/after bounded output decode, expired and between-stage controls, correlation mismatch, inline completion and oversized return tests. First rebuild 476c2f83-165b-42d3-8297-4aa274c6c68c failed because chrono operator declarations were not visible; direct <chrono> include fixed. Rebuild fb2bdd6e-b55b-48fc-a764-a7d657a251cb RPC 37/37 PASS, install succeeded; installed consumer configure failed because cached OnchainBaseSdk_DIR selected older HTTPS prefix. Reconfigure explicit package directory; sequential session 89637b85-3065-4d20-b7d5-aa9600cf3929 active. Main tracker baseline 48811138364 PASS; security 48811138391 FAIL solely provenance, all three diagnostics PASS.

Final RPC session 89637b85-3065-4d20-b7d5-aa9600cf3929 exited 0: installed RPC 5/5, ordinary 2/2, RPC-only ASan/UBSan 37/37 (leaks off). Baseline/profile session fb45c4e2-8d33-4554-9d6a-f2ca37225b46 exited 0: neutral 26/26, lexical/actual RPC and neutral graphs, negative architecture and disabled/missing-prefix profile rejection PASS. Local V3 qualification complete; hosted baseline/formatter and actual node simulation remain open. No new dependency, signing or broadcast.

RPC simulation candidate 25ffeb9 run 48813575633: baseline 150083132467 PASS; formatting 150083132050 FAIL on transaction_rpc.cpp and transaction_rpc_tests.cpp. Applied all fifteen exact hosted whitespace hunks; formatted blob prefixes cec970a and b587512 match. No semantic edits. Requalification pending.

RPC simulation f68beb5fa6b61f9ce7c2fa751f323e187ed3746e run 48815373733 baseline 150089520459 and formatting 150089520878 PASS; fast-forward main and exact remote HEAD confirmed. ADR-0028 accepted for bounded development, actual node and main RPC diagnostics remain separate.

## 2026-12-11: installed Base Sepolia simulation smoke (pending delivery)

Isolated consumer tests/consumer/base-sepolia-simulation imports TransactionRpc, Https, Keccak; does not load WSS or secp256k1. Existing candidate Boost.JSON used only in consumer to extract finalized block identity after SDK envelope validation. Explicit chain check, exact uint64 height, canonical hash and EIP-1898 eth_call to identity precompile with synthetic zero sender, zero value, 100000 gas and fixed four-byte input. Real Keccak digest, read-only, no signer or broadcast. Live CTest opt-in OFF; offline block/chain parsing tests. Active sequential all-profile ASan/UBSan (leaks off), install, configure/build and offline/live consumer session 9048868a-f1ea-482e-b2b6-2a0c7c63a4d7. No node result claimed yet.

Installed smoke initial session 9048868a-f1ea-482e-b2b6-2a0c7c63a4d7 exited 0: full candidate ASan/UBSan 68/68 (leaks off), clean consumer configure/build and offline/live CTest 2/2, live 0.86 s. Final graph/consumer-instrumentation session 7c64903a-604f-4a24-b98d-cf3c19ab601a stopped on missing CMake File API index; requested codemodel-v2 and regenerated compatible configuration, session 59ad9f89-7d68-420c-a898-cfbde6ec5441 exited 0: actual all-profile graph PASS, consumer ASan/UBSan offline 1/1 (live OFF), enabled live/offline 2/2, live 0.77 s. Both observations: https://sepolia.base.org, chainId=0x14a34, block=70402679, blockHash=0xdb1353020ea2e7e587ca6c60c1e0e7f6c93bf07fa331143c03af211f17139e84, signingDigest=0x88d10bb0fee1805ef4dc3c9a29b61db2a422d839d18330bb460b1e4df92b7fc9, exact output=0x0012abff. No independent canonicality proof, signer, submission or credentials. Main f68beb5 baseline 48815714651 PASS; security 48815714654 FAIL solely provenance, all three diagnostics PASS (leak-enabled RPC 37/37, installed RPC client/simulation 5/5; network 66/66). Local V3 smoke gate PASS; hosted formatting/baseline pending. The live test is not run in hosted CI.

Sepolia simulation smoke candidate 5ade25f run 48816895154: baseline 150094898700 PASS, formatting 150094899092 FAIL solely smoke.cpp. Applied all seven exact reported formatting hunks, resulting blob 908d4eab4b5e80e5bdbcdefddd18057bbaf256de matches hosted result. No semantic change; requalification pending.

Sepolia smoke 007c7bd5cf9ca880177c13dd5adb55624feddfb4 run 48817294163 baseline 150096319504 and formatting 150096318992 PASS; formatted instrumented consumer offline 1/1 (4f413d43-4373-4100-8402-7f62a3dfe0fb). Fast-forward to main and exact remote HEAD confirmed.

## 2026-12-11: explicit RPC submission session (pending delivery)

Base 007c7bd. Caller-driven SubmissionSession composes Client and single-attempt tracker, requires explicit decision and current block at both dispatch steps, read-only chain check before write; conservative outcome and exact acknowledgement hash. Scripted transport only; synthetic fixture gas=1, no actual signer/key/broadcast or new dependency. Initial RPC build/test/graph session cfa30c43-a4f6-494d-9020-bdc6c33bc27f active.

Initial submission session cfa30c43-a4f6-494d-9020-bdc6c33bc27f exited 0: 37/37 and lexical/actual graph PASS. Added separate submission CTest case and installed counterpart, cancellation between stages and malformed chain quantity tests. Final session eb077fe9-0ab1-40b1-82f5-e93eb296c5d3 active; RPC 38/38 observed, installed/sanitizer/neutral pending. No live write.

Final submission verification eb077fe9-0ab1-40b1-82f5-e93eb296c5d3 exited 0: RPC 38/38 including independent submission test, installed RPC 6/6, RPC ASan/UBSan 38/38 (leaks off), neutral 26/26, actual graph PASS. Main Sepolia smoke baseline 48817592939 PASS; security 48817592941 FAIL solely provenance, all three diagnostics PASS. V3 local gate PASS. No live signing or submission, durable recovery, or production qualification. Hosted baseline/formatting pending.

RPC submission candidate c44e1e0 run 48819023162: baseline 150102474698 PASS, formatting 150102474151 FAIL on transaction_rpc.cpp and transaction_rpc_tests.cpp. All twelve exact hosted formatting hunks applied; resulting blob prefixes ff28b68 and 48d3a59 match. No semantic change. Requalification pending.

RPC submission 065464478ddf83b1a687095661040aeea707440e run 48819456668 baseline 150104023514 and formatting 150104022909 PASS; fast-forward main and exact remote HEAD confirmed. ADR-0029 accepted for bounded development.

## 2026-12-11: read-only RPC reconciliation observations (pending delivery)

Base 0654644. Strict bounded codec string projection and ReconciliationSession over immutable signed identity, chain check, receipt/hash/sender/status, block identity checks and EIP-1898 nonce query. Scripted transport only; passive observations, no tracker mutation, signer, broadcast or automatic retry. Initial session de186e04-6e33-4a25-8a22-bce1687f46c1 active. No new dependency.

Initial observations session de186e04-6e33-4a25-8a22-bce1687f46c1 exited 0: RPC 40/40 (separate codec projection and reconciliation cases), lexical/actual graph and diff check PASS. Final sequential installed codec/client, RPC ASan/UBSan (leaks off), neutral and negative graph/profile session 880af51e-eea0-4c84-b745-81788d75b2a7 active. Explicit installed codec package directory avoids stale cached HTTPS prefix. Main submission baseline 48819736618 PASS; security diagnostics pending.

Final observations session 880af51e-eea0-4c84-b745-81788d75b2a7 exited 0: installed codec 7/7, RPC client 7/7, RPC ASan/UBSan 40/40 (leaks off), neutral 26/26, actual/negative graph and profile rejection PASS. Main submission baseline 48819736618 PASS; security 48819736621 FAIL solely provenance, three diagnostic jobs PASS. Local qualification complete; hosted baseline/formatter pending. Observations remain passive; no live submission or durable recovery.

Observations candidate 9e6ee33 run 48821213983: baseline 150110246817 PASS, formatting 150110246808 FAIL on transaction_rpc.cpp, transaction_rpc.cppm and two test files. All sixteen exact hosted formatting hunks applied; resulting blob prefixes 67f86b6, bb003fc, cda21d0, 13ab5a4 match. No semantic edits. Requalification pending.

RPC observations b285fdcc4a0358e9d07609f27b28445b00856364 run 48821602077 baseline 150111647838 and formatting 150111648209 PASS; fast-forward main and exact remote HEAD confirmed. ADR-0030 accepted for bounded development. Main baseline 48821832133 PASS; security 48821831988 pending.

## 2026-12-11: atomic reconciliation application (pending delivery)

Base b285fdc. Explicit identity-checked application of passive observations, atomic in-memory receipt/reorg transitions with existing tracker rules; nonce relation passive. Tests include actual scripted RPC success/revert application, absent/conflicting/mismatched evidence, rollback, reorg/reinclusion and no resend. Initial session 69d51420-b1e8-43d0-a962-928fbda4a926 active. No new dependency, durable journal or live broadcast.

Initial application session 69d51420-b1e8-43d0-a962-928fbda4a926 exited 0: RPC 40/40, lexical and actual architecture PASS. Final installed, RPC ASan/UBSan (leaks off), neutral/installed and negative graph session ccbc4322-dd25-4586-a642-5bc7fdb2254e active.

Final application session ccbc4322-dd25-4586-a642-5bc7fdb2254e exited 0: installed RPC 7/7, RPC ASan/UBSan 40/40 (leaks off), neutral 26/26, installed ordinary 2/2, actual and negative graph and diff check PASS. Main observations baseline 48821832133 PASS; security 48821831988 FAIL solely provenance; all three diagnostics PASS. Local qualification complete; hosted baseline and formatting pending. Atomicity is limited to serialized in-memory state, not storage durability; replacement observations are caller-attested. No live broadcast.

Atomic application candidate 9cd61c6 run 48823097080: baseline 150116974140 PASS, formatting 150116973465 FAIL on transaction_rpc.cpp and transaction_rpc_tests.cpp. All seven exact hosted formatting hunks applied; resulting blob prefixes fd3e3b0 and 7b6c366 match. No semantic edits. Requalification pending.

Atomic application 4db80fcd97418b72ad384c3eecd95ebc2e686cc8 run 48823481227 baseline 150118337899 and formatting 150118338534 PASS; fast-forward main and exact remote HEAD confirmed. ADR-0031 accepted for bounded development.

## 2026-12-11: recovery record v1 (pending delivery)

Base 4db80fc. Fixed 129-byte reconciliation-only identity with OBTX header/version, chain/sender/nonce/hash and Keccak checksum. No signed wire, approval, signer or filesystem writes. Initial neutral session 6bad2731-adfa-4b15-b7ce-e53c455eb29d exited 0: 26/26 and lexical/actual graph PASS. Synthetic checksum failure injection, exact offsets/max nonce, malformed/corruption and provider errors. Independent Nettle Keccak calculation in local analysis environment (nettle_sha3_permute, 136-byte rate, Keccak padding 0x01/0x80, canonical empty digest verified): 97-byte record payload checksum 90edaf083f026fdd71919fabe4e90eb1835c274df8e4060ac780d5a563e31e61. Installed real fixture added; sequential session 49bc00fb-684b-4efe-baae-3db8954bf17d active. Storage integrity/authentication, atomic durable reservation and recovery-only RPC integration remain open.

Final record session 49bc00fb-684b-4efe-baae-3db8954bf17d exited 0: installed neutral 2/2, ASan/UBSan 26/26 (leaks off), combined crypto 28/28, actual graph PASS and installed real-provider checksum fixture 1/1. No new dependency, filesystem persistence or live transaction; hosted baseline/formatting pending. Actual storage commit/crash recovery and read-only restart query are not yet verified.

Recovery record candidate 4b10c60 run 48824732709: baseline 150122753358 PASS, formatting 150122754084 FAIL on signing.cpp and signing_tests.cpp. All six exact hosted formatting hunks applied; resulting blob prefixes 7080f55 and d9b25d2 match. No semantic edits. Requalification pending.

Recovery record e76924ffc3e70afcbc394697e5d90756b75f392f run 48825090018 baseline 150124027704 and formatting 150124028453 PASS; fast-forward main and exact remote HEAD confirmed. ADR-0032 accepted for bounded development.

## 2026-12-11: journal reservation boundary (unverified)

Base e76924f; AttemptJournal and opt-in JournaledSubmissionSession, explicit reserve before RPC and fail-closed on duplicate, failure, unknown commit or exception; scripted tests added. No actual storage implementation, cross-process/crash durability, or live submission. Initial start_process rejected because maximum active process sessions (2) were occupied by unrelated workloads; no test result, commit or push for this increment. Preserve other workloads. Exact recovery action in EXECUTION_STATE.md.

On resume initial journal session f6938a13-c43f-4d89-88c6-59c2cc7d7fa3 exited 0: RPC 40/40 and lexical/actual graph PASS. Final installed, RPC ASan/UBSan (leaks off), neutral/installed and negative graph session 2dfb244a-5987-4504-9c17-14f251ffeeda active. Main recovery record baseline 48825395039 PASS; security 48825392857 FAIL solely provenance; all three diagnostics PASS.

Final journal reservation session 2dfb244a-5987-4504-9c17-14f251ffeeda exited 0: installed RPC 7/7, RPC ASan/UBSan 40/40 (leaks off), neutral 26/26, installed ordinary 2/2, actual/negative graph and diff check PASS. Local qualification complete; hosted baseline/formatter pending. Journal double models reservation outcomes only, not persistence or cross-process durability. No live submission.

Journal candidate f4fcf46 run 48827599136: baseline 150132976713 PASS; formatting 150132976504 FAIL. Applied all fifteen exact hosted formatting hunks; resulting blob prefixes f7c394d, 8d6dc68, 3142469 match. No semantic edits. Requalification pending.

Journal 55a1b7b3020c62ab87229b845b71b6d4d00ca879 run 48828010969 baseline 150134448845 and formatting 150134449331 PASS; fast-forward main and exact remote HEAD confirmed. ADR-0033 accepted for bounded development.

## 2026-12-11: restart observations (pending delivery)

Base 55a1b7b. RecoveryObservationSession retains only decoded record identity, shares private observation engine with ReconciliationSession, preserving existing layout and public signatures. Standalone restart test with synthetic checksum, no signer/signed envelope, no write RPC. Initial RPC build/test/graph session fd5684e4-c6fe-4ba6-ae05-0cb5b51b0194 active. No new dependency or actual storage adapter.

Initial restart observation session fd5684e4-c6fe-4ba6-ae05-0cb5b51b0194 exited 0: RPC 41/41, lexical/actual graph and diff check PASS. Final sequential installed RPC, ASan/UBSan (leaks off), neutral and negative graph/profile session 76822eb7-9aa6-4d86-a721-2b84049e8c08 active.

Final restart session 76822eb7-9aa6-4d86-a721-2b84049e8c08 exited 0: installed RPC 8/8, RPC ASan/UBSan 41/41 (leaks off), neutral 26/26, actual/negative architecture, profile rejection and diff check PASS. Main journal baseline 48828315309 PASS; security 48828315687 FAIL solely provenance, all three diagnostics PASS. Local qualification complete. No actual storage durability or live submission; hosted baseline/formatting pending.

Restart candidate 0798b2f run 48830215485: baseline 150142264980 PASS, formatting 150142264210 FAIL. Applied all six exact hosted formatting hunks; resulting blob prefixes 3b9e4c0 and cc2490a match. No semantic edits. Requalification pending.

Restart observation ad3142f1723eeeef990336d5389ebec7188aa6b1 run 48830573139 baseline 150143554790 and formatting 150143555557 PASS; fast-forward main and exact remote HEAD confirmed. ADR-0034 accepted for bounded development.

## 2026-12-11: optional Linux attempt journal (pending delivery)

Base ad3142f. Explicit LinuxJournal module and target, opt-in Linux local filesystem adapter, native RAII descriptors, typed key exclusive creation, file/directory fsync, bounded verified record load. Temporary-directory test fixture with separate processes and simulated partial record. Installed and dedicated hosted journal diagnostics added. Initial build/test/graph session a75dbac2-45b0-4d85-8477-c78640a73c5e active. No new external dependency or live transaction; true power-loss/storage fault injection not claimed.

Initial Linux journal session a75dbac2-45b0-4d85-8477-c78640a73c5e exited 0: 27/27, lexical/actual graph and diff check PASS. Real local filesystem tests include independent-process reservation, reopening and successful child _exit, competing reservations, and simulated damaged record. Final sequential session c306451a-eb81-43c6-981f-57e5107ea85c active: installed journal/ordinary consumers, ASan/UBSan (leaks off), neutral and negative architecture checks.

Final Linux journal session c306451a-eb81-43c6-981f-57e5107ea85c exited 0: installed journal 1/1, ordinary consumer 2/2, journal ASan/UBSan 27/27 (leaks off), neutral 26/26, actual/negative architecture and diff check PASS. Main restart baseline 48830820117 PASS; security 48830820447 FAIL solely provenance, all three diagnostics PASS. Local qualification complete; hosted baseline/formatter/journal pending. No power-loss or mid-syscall crash proof, no live broadcast.

Linux journal candidate 47b1fd8 run 48837134497: baseline 150166827001 PASS, journal 150166827640 PASS, formatting 150166827750 FAIL. All eleven exact hosted formatting hunks applied; formatted blob prefixes 4c239b8, e98062f and 44081c3 match. No semantic changes. Requalification pending.

Linux journal a33697853f7ef4e21acdb1732764c269eed7931d run 48837558351 baseline 150168328338, formatting 150168328491 and journal 150168327715 PASS; fast-forward main and exact remote HEAD confirmed. ADR-0035 accepted for bounded development. Initial hosted journal job 150166827640 reported leak-enabled 27/27, installed journal 1/1 and ordinary 2/2.

## 2026-12-11: combined journal/RPC restart integration (pending delivery)

Base a336978. New combined-profile test uses actual Linux filesystem journal and scripted RPC, synthetic crypto and gas=1. Child reserves durably and accepts a mock submission, then self-terminates with SIGKILL before outcome consumption; parent reopens, loads original passive record, reconciles receipt/nonce and proves duplicate rejected before any RPC. No network writes or keys. New combined installed consumer and hosted journal-RPC diagnostics. Initial session 358df4c3-3eed-41a4-a3b4-05666c01e759 active. No actual power-loss/storage-device fault test, no local-chain broadcast, no production qualification.

Initial combined restart session 358df4c3-3eed-41a4-a3b4-05666c01e759 exited 0: 43/43, lexical and actual combined profile graph PASS. SIGKILL of the isolated child after mocked dispatch verified by waitpid, exact recovered identity and receipt/nonce observation, duplicate rejected before RPC. Final sequential installed, ASan/UBSan (leaks off) and neutral/negative graph session 59eb4ecf-bad5-4aae-b162-9ad3cb9c7047 active. Main journal baseline/formatter/journal 48837889378 PASS; security 48837889320 pending.

Final combined restart session 59eb4ecf-bad5-4aae-b162-9ad3cb9c7047 exited 0: installed journal/RPC 1/1, combined ASan/UBSan 43/43 (leaks off), neutral 26/26, actual/negative graph and diff check PASS. Main Linux journal baseline 48837889378 PASS; security 48837889320 FAIL solely provenance, all three diagnostics PASS. Local qualification complete; hosted baseline/formatting/journal pending. No actual chain broadcast or machine power-loss proof.

Combined restart candidate 8ebf8c7 run 48839406847: baseline 150174944353 PASS, journal 150174944896 PASS, formatting 150174945472 FAIL. All seven exact hosted formatting hunks applied; formatted blob 6c1bc215bb39785ec2f2bccb111d01875cee31e0 matches CI prefix. No semantic change. Requalification pending.

Combined restart c6f2f3636ff488b235e1a90f1277728a9ab7c5df run 48841808377 baseline 150183516977, formatting 150183516578 and journal 150183516789 PASS; fast-forward main and exact remote HEAD confirmed. Hosted leak-enabled journal 27/27, installed 1/1, ordinary 2/2; combined 43/43 and installed 1/1. P03 exit review records lifecycle evidence and missing actual isolated local-chain write/reorg integration; P03 not accepted. P06 is independently dependency-ready via P02. No power-loss proof or real transaction.

## 2026-12-11: P06 bounded notification queue (pending delivery)

Base f23dd24. P03 exit review delivered, no acceptance waiver. P06 independent through P02. NotificationQueue in existing codec, FIFO owning copy, 64-item and 1 MiB logical byte bounds, sticky failure and drain, shared subscription ID validation. No parser re-entry, network, replay or new dependency. Initial session 08e640d2-2b5a-4f31-98f0-70cccccebd46 active. No allocation-failure injection or end-to-end replay claim.

Initial queue session 08e640d2-2b5a-4f31-98f0-70cccccebd46 exited 0: RPC 42/42 and lexical/actual graph, diff check PASS. Final sequential installed codec/client, ASan/UBSan (leaks off), neutral and graph/profile negatives session ffcc4dbd-e7a3-4f1d-aa67-74951da1bd1d active. Main P03 review baseline 48842702202 PASS; security 48842702165 pending.

Final queue session ffcc4dbd-e7a3-4f1d-aa67-74951da1bd1d exited 0: installed codec 8/8, installed RPC client 8/8, RPC ASan/UBSan 42/42 (leaks off), neutral 26/26, actual/negative graph and profile rejection PASS. Local qualification complete; hosted baseline/formatting/journal-RPC pending. P03 exit review main baseline 48842702202 PASS; security 48842702165 provenance FAIL, diagnostics/RPC PASS, HTTPS pending.

Queue candidate 6606459 run 48843766638: baseline 150190454463 PASS, journal 150190454495 PASS, formatting 150190453794 FAIL. All six exact hosted formatting hunks applied; resulting blob prefixes 717af25 and 9f59eca match. No semantic edits. Requalification pending. Main P03 review security 48842702165 completed: three diagnostics PASS, provenance FAIL only.

Queue 05097fa796f426cd854984ee21c6a2afe92ff7d5 run 48844310001 baseline 150192398254, formatting 150192398177, journal 150192397727 PASS; fast-forward main and exact remote HEAD confirmed. Leak-enabled journal 27/27, installed 1/1, ordinary 2/2, combined 44/44 and installed 1/1. ADR-0036 accepted for bounded development. Main baseline 48845298498 PASS; security 48845298425 FAIL solely provenance, all three diagnostics PASS.

## 2026-12-11: P06 block continuity cursor (pending delivery)

Base 05097fa. Core-only default Events module/target and typed block/log identities; bounded 64-header parent-linked continuity cursor, exact retained duplicates, sticky gap/fork/conflict, explicit caller-attested rewind, no network or durability. Initial session ba45e794-cce3-4a7f-9f96-78c3a0bf1077 failed compiling tests due to missing direct optional header; fixed and changed test scope to selective using-declarations. Rerun 4e059046-794f-4f85-91f9-967782c5363c exited 0: neutral 28/28 and lexical/actual/negative graph, diff check PASS. Final installed, ASan/UBSan (leaks off), combined and graph session 754ffa0c-2e1a-4a71-8257-df84b3a5e4a6 active. No automatic replay, log deduplication, storage or canonicality proof.

Final block cursor session 754ffa0c-2e1a-4a71-8257-df84b3a5e4a6 exited 0: installed ordinary 4/4, ASan/UBSan neutral 28/28 (leaks off), combined journal/RPC 46/46 and actual combined graph, diff check PASS. Local qualification complete; hosted baseline/formatting/journal-RPC pending. No new external dependency, real subscription or durable replay.


## 2026-12-12: P04 isolated EVM selector/result smoke

The installed `tests/consumer/local-evm-contracts` executable was built against the installed package and executed through the digest-pinned Anvil fixture. The deployed dispatcher checks the selector and exact calldata length in EVM bytecode and reverts on mismatch; the C++ consumer sends prepared calls through `eth_call` and validates SDK decoders for uint256, address, bool, dynamic string and dynamic uint256-array results. Covered calls: ERC-721 balanceOf, ownerOf, isApprovedForAll, name, transferFrom and supportsInterface; ERC-1155 balanceOf, balanceOfBatch, uri, setApprovalForAll and safeTransferFrom.

Normal local EVM CTest: 1/1 passed (6.22 s). ASan/UBSan local EVM CTest: 1/1 passed (6.03 s), with leak detection disabled due the runner ptrace limitation. This is a selector/size dispatch and result-decoder integration smoke, not ERC token storage, ownership or authorization semantics. Golden vectors continue to verify full argument words and dynamic offsets.

Exact local CI-equivalent scripts also passed: `scripts/ci/run.py baseline` (default CTest 45/45 and installed ordinary consumer 20/20) and `scripts/ci/run.py journal-native` (Journal-enabled CTest 46/46, installed native journal consumer 1/1 and installed ordinary/codegen consumer 20/20). The combined all-provider profile remained normal 73/73 and ASan/UBSan 73/73; default no-provider ASan/UBSan 45/45.

## Hosted CI requalification status

Commits `c9de4246db8fccd320a99500299e09a2774a7c59` (ABI generator), `8a4ba98a30961c33650633868b70fa64cb13f296` (isolated EVM smoke), `a8cc444f0767578c3ff900a480ec44472c829aa4` (strict ABI result decoders) and `2c0555aa2b6aad2a5063f2ee6028ddd496633377` (stateful token semantics) were pushed to `main`. GitHub Actions for those commits: 48934060937/48934060907/48934060963, 48935360756/48935360718/48935360813, 48937397303/48937397347/48937397328 and 48939580448/48939580424/48939580380 (baseline/security/platforms respectively). All four sets concluded failure. Job records exposed `logs_url=null` and `steps=null` for every failed job; fetching logs returned no log blob, and reruns of the first set returned the same state. The available evidence cannot identify a source-code failure or establish whether account quota, runner allocation or another GitHub-side issue caused it. No hosted pass is claimed. Local baseline, journal-native, normal, sanitizer, architecture, installed-consumer and isolated EVM results above are independent server-side evidence.


## 2026-12-12: P04 stateful ERC token semantics

The opt-in installed consumer `tests/consumer/local-evm-token-semantics` deployed checked-in TestERC721 and TestERC1155 bytecode to the pinned network-none Anvil node. The C++ consumer used the SDK's handwritten ERC-721/1155 modules and generated bindings from each fixture's ABI, compared generated and handwritten calldata, and decoded actual contract return bytes.

Observed stateful coverage: ERC-721 initial mint/balance/owner, token approval, approved transferFrom, operator approval, both safeTransferFrom overloads, approval clearing, metadata and ERC-165; ERC-1155 initial mints, single and batch balances, operator approval, single and batch safe transfers, URI and ERC-165. Expected reverts were confirmed for unauthorized ERC-721 transfer, unauthorized ERC-1155 transfer and insufficient ERC-1155 balance.

Normal token-semantics CTest: 1/1 passed. ASan/UBSan token-semantics CTest: 1/1 passed, with leak detection disabled due the runner ptrace limitation. The separate selector/result dispatcher smoke also passed 1/1 normal and 1/1 ASan/UBSan.

Solidity fixtures are compiled with solc 0.8.30, optimizer 200 runs, Cancun target and metadata bytecode hash disabled. Checked-in artifacts include source and creation/runtime bytecode SHA-256 digests; the runner verifies all hashes/settings before deployment. A regeneration script is provided. These fixtures emit core ERC event topics and exercise accepting/rejecting ERC-721 and ERC-1155 receiver callbacks, including rollback on invalid selectors. The runner checks exact topic0, indexed topics and non-indexed event data against the transaction calldata, and verifies reverted transactions have no logs. This is semantic integration coverage, not full EIP conformance or a production-token audit.

### OpenZeppelin ERC-721/ERC-1155 interoperability

Both independent implementation wrappers were compiled with solc 0.8.30 using OpenZeppelin Contracts 5.2.0; the generator regenerated all six checked-in token/receiver artifacts and checked the pinned OpenZeppelin source digest. Installed SDK consumer configured with `ONCHAIN_TEST_OPENZEPPELIN=ON` generated and compiled the two independent ABI C++26 module bindings. Normal CTest passed 1/1 (24.46 s); ASan/UBSan-instrumented consumer and generated bindings passed 1/1 (14.23 s; leak detection disabled). The minimal-profile normal regression passed 1/1 (14.91 s). ABI codegen unit tests passed 22/22. No full EIP conformance, external RPC, public-chain transaction or production security claim. The upstream v5.2.0 MIT license accompanies the derived fixture bytecode.

After pinning the OpenZeppelin source digest and verifying artifact provenance metadata at runtime, artifact regeneration and ABI codegen (22/22) passed; the OpenZeppelin normal re-run passed 1/1 (25.70 s) and the minimal ASan/UBSan regression passed 1/1 (27.21 s; leak detection disabled). The server command policy denied direct invocation of clang-format-18; formatting qualification for this increment remains unverified.

### ERC-20 independent contract integration

OpenZeppelinERC20Fixture uses the same pinned OpenZeppelin Contracts 5.2.0 source digest and solc 0.8.30 settings as the NFT fixtures; all seven artifacts regenerated successfully (session 6524829a-29b6-4c89-a8ec-2d9178d2d476). Only the new ERC-20 artifact changed the tracked fixture set. Both NFT profiles now deploy this ERC-20 fixture, generate its own C++26 bindings and compare handwritten/generated calldata and actual read/simulation decoders. Coverage includes supply, balances, allowance, name/symbol/decimals, direct/delegated transfers, allowance consumption and revocation, zero transfer, insufficient allowance/balance reverts, unchanged final state, exact Transfer/Approval logs and absence of reverted logs. OpenZeppelin profile build and CTest passed 1/1 (35.72 s; d7616653-3283-42c1-b648-da5925874c13); ASan/UBSan consumer/generated bindings passed 1/1 (26.39 s; ac538d26-6ed7-4cee-a4f9-e6ece14bcf38, detect_leaks=0, ordinary installed SDK prefix). Python generator 22/22 and Python syntax and git diff checks passed. Owner directed server-side development verification without waiting for GitHub Actions; existing CI configuration retained, independent production gates remain open. No production token or public-chain transaction claim.

Final minimal NFT + shared OpenZeppelin ERC-20 regression passed normal 1/1 (32.26 s; 5aa14cb8-57d3-4824-8f97-9fbee0d152a3) and ASan/UBSan consumer/generated bindings 1/1 (37.90 s; 1929c432-9bd4-4128-acb1-4ac86301a091), both exit 0. See P04_EXIT_REVIEW.md for functional acceptance and remaining independent release gates.

## 2026-12-12: P05 exact fee composition

New portable BaseFees component built on Core only; golden ordinary and full-width boundary vectors pass. Server build/test/architecture/install/installed consumer session 2d16e94a-cbe5-40e7-9d79-088e6394f49e exited 0: SDK 47/47, lexical/actual/negative architecture PASS, installed consumer 22/22. SDK ASan/UBSan session ccffbd1b-74da-42f8-a82e-a70c483d0ba3 exited 0: 47/47 (detect_leaks=0). No hosted CI awaited; latest independent formatter and native platform verification remain open. This is an arithmetic layer only, not live gas estimation; P05 remains open.

## 2026-12-12: P05 passive GasPriceOracle bindings

BaseOracle adds canonical selectors, Base Mainnet/Sepolia predeploy targeting, explicit method-availability profiles, owning bounded unsigned wire input and strict uint256 result decoding. Golden calldata, unavailable method/chain/profile, ownership, size and return-length tests passed. Initial normal and ASan builds failed because the test importer lacked its direct <string> include; corrected before rerunning. Final server baseline/architecture/install/installed consumer session a8e267c2-1519-46f1-a72c-4d8d1b1e0b2d exited 0, SDK 50/50, installed consumer 25/25, lexical/actual/negative architecture and packaging PASS. SDK ASan/UBSan session 5c9b1526-61dd-4710-adae-1cc990c08bca exited 0, 50/50 with detect_leaks=0. No live oracle observation, hosted CI, independent formatter or native desktop requalification claimed. See ADR-0059.

## 2026-12-12: P05 block-pinned oracle RPC observation

Optional BaseOracleRpc component composes the existing correlated client, codec and transport with the three passive oracle query builders. Scripted transport tests cover all three exact RPC request sequences and selectors, owning input, successful fee decode, wrong chain, malformed chain/fee, correlated remote failure, changed block hash/height, cancellation after reply and destruction with accepted completion pending. Combined Crypto/RPC/Journal normal SDK 81/81, installed independent RPC consumer 19/19 and install passed (session f8f6e905-5be0-4333-9385-4410ae420c0b exited 0); SDK ASan/UBSan 81/81 (session b2ba31fa-0bab-4895-a63e-254082f7a559 exited 0; detect_leaks=0). Lexical and actual CMake/compiler graph and negative architecture checks passed for secp256k1/keccak/rpc/journal/journal_rpc profiles. No live Base oracle observation, provider-independent finality proof, hosted CI or latest native desktop/formatting qualification claimed. See ADR-0060.

## 2026-12-12: P05 deployed Base Sepolia oracle qualification

Commit 177228c delivers block-pinned BaseOracleRpc. Default no-provider SDK regression 50/50 and actual architecture PASS (27ab7d8f-8227-4e4b-95e4-587fe6cd023b). RPC/HTTPS/WSS build and install PASS (083d5bad-cd43-402c-a6b2-52fe80d6f25c), full network regression 108/108 (3d552204-6886-4826-9993-697bfee96686, exit 0), actual and negative architecture PASS. New independent installed fixture tests/consumer/base-sepolia-oracle built with Clang 23.1.6; offline and explicitly enabled live CTest 2/2 (f508f0dd-19b9-4f66-8dba-d842e96cd644, exit 0). Public read-only TLS endpoint sepolia.base.org reported chain 84532, finalized block 70692443 (0x436ae5b), hash 0x185f1b8ce92a59c0d99ca68a158a3f27390e6b61ee56ef4c46a16923b5f70b11. A synthetic unsigned 40-byte type-2 preimage produced getL1Fee=416 wei, getL1FeeUpperBound=416 wei and getOperatorFee(21000)=0 wei. Repeated getL1Fee at the same block matched. Each observation performed chain check, EIP-1898 call and height/hash recheck. Live 1.92 s. Illustrative total 21000000000416 wei uses fixture-supplied 1 gwei execution price, not a live quote. No signing, submission or public writes. Live disabled by default; provider-attested finality only, not independent proof. Live fixture not sanitizer-instrumented; prior combined SDK sanitizer 81/81. Independent formatter/native desktop/leak gates remain open.

## 2026-12-12: P05 passive Base finality classification

BaseFinality reuses Events block identity and Core, without RPC/provider dependencies. Tests cover exact unsafe/safe/finalized heads, historical membership requiring canonical identity, missing evidence, conflicting candidate, future height, collapsed heads, invalid chain/hash/order, contradictory same-height head and canonical observation. Server normal build, SDK 52/52, install, independent installed consumer 27/27, lexical/actual/negative architecture PASS (c627a524-1270-4121-8de3-fc63b8c29b46, exit 0); default SDK ASan/UBSan 52/52 (e8e4f787-eee9-4fe0-87e6-bc9ed6c916fe, exit 0, detect_leaks=0). No independent ancestry verification, live finality RPC test, formatter or native desktop requalification claimed. ADR-0061.

## 2026-12-12: P05 Base finality RPC observation

Optional BaseFinalityRpc reuses EventsRpc and the passive classifier. Scripted tests validate exact correlated request sequences, historical canonical and fork candidates, safe/unsafe heads, future unknown, wrong chain, malformed header, inverted heads, invalid adjacent parent link, wrong historical height, changed head/candidate recheck, cancellation and destruction with accepted completion pending. Combined Crypto/RPC/Journal SDK 86/86, installed RPC consumer 22/22, install and lexical/actual/negative architecture PASS (76317c48-1808-47cb-a59d-27a6baa17756, exit 0). SDK ASan/UBSan 86/86 (23bfdfbb-1ad4-42d0-ae9b-9baffd374e79, exit 0, detect_leaks=0). No live finality RPC, independent consensus proof, formatter or native desktop requalification claimed. See ADR-0062.

## 2026-12-12: P05 installed live Base Sepolia finality qualification

At f3ceda2 the RPC/HTTPS/WSS SDK build and installation succeeded (44813328-32e8-48ef-8517-73dea7ccc025, exit 0); network regression 113/113 (52.43 s), actual and negative architecture PASS (0bb47535-9f83-4b71-b548-20bf2cd6aefe, exit 0). New independent installed consumer tests/consumer/base-sepolia-finality compiled with Clang 23; offline/live 2/2 (5c94453b-8b6c-4a05-bad6-6ea8f6956870, exit 0, live 2.68 s). Public TLS endpoint sepolia.base.org, chain 84532, historical candidate 70698759 hash 0x0fce75147f88cd6002008f3d201ff7220d6855cfb550287c0a12ab6e7691d47c classified Finalized. Captured finalized 70698760 hash 0x961bcf3b726847b4338eec9d39dba667eb3d55a540acf3eb6ca9b7e8910516eb; safe 70703357 hash 0x81804e05c6be7c119a089a2d7cb1ca080a960964bec430286be7754aa5eafbb7; unsafe 70704083 hash 0xb5350548b38efbd577e40ebc591ae55e808136354902ff2c58fab167520ee324. A synthetic different hash at the historical height classified Noncanonical with matching canonical identity. Not a real fork/reorg test. Live disabled by default; no public writes, credentials or independent consensus proof. Live fixture not sanitizer-instrumented; prior combined SDK ASan/UBSan 86/86. Formatter, native desktop and leak gates remain open.

## 2026-12-12: P05 ERC-8021 compact attribution schemas

BaseAttribution adds draft PR 1209 schema 0 and cross-chain schema 1 suffix encoding and decoding, using Core only. Both reference calldata examples, data boundary, 255-byte budget and overflow, full-width registry chain, invalid code/delimiter, malformed marker-bearing suffix, unsupported schema and zero chain cases passed. Default SDK normal 55/55, independent installed consumer 30/30, install and lexical/actual/negative architecture PASS (4a1bbae9-96e3-4633-a011-b451f55dfbcf, exit 0). Default SDK ASan/UBSan 55/55 (98b865ed-7afc-4096-9fc0-5e816b905b10, exit 0, detect_leaks=0); initial process slot limit required starting sanitizer after normal completion. No live registry, CBOR, independent formatter or native desktop requalification claimed. Draft profile restrictions and compatibility caveats in ADR-0063.

## 2026-12-12: P05 ERC-8021 structured attribution

Schema 2 added to BaseAttribution with separate structured API, existing compact behavior preserved. Draft single-app/services reference vectors, mixed field order, two registry identities, nested metadata including UTF-8 and negative integers, exact length boundary, node/depth limits, malformed lengths, invalid UTF-8/duplicate keys, unsupported types/fields, invalid codes and registry ID tests passed. Default SDK 58/58, installed consumer 33/33, lexical/actual/negative architecture and packaging PASS (876a26e0-8e11-4cb3-860d-21c0fc84b098, exit 0). SDK ASan/UBSan 58/58 (a7d369b3-4534-4b5c-9d85-433183964df4, exit 0, detect_leaks=0). Initial sanitizer dispatch was denied by process slot limit; rerun completed successfully after normal build. No full CBOR conformance, live registry, independent formatter, native desktop or leak qualification claimed. See ADR-0064 for bounded profile and moving-draft caveat.

## 2026-12-12: P05 explicit attribution transaction integration

BaseAttributionTransaction preserves generic EVM transaction behavior and composes the three attribution schemas into owning unsigned EIP-1559 calldata and preimage. Tests compare independent RLP vectors, exact decoded boundary, duplicate/malformed marker rejection, target policy, chain scope, contract creation rejection, codec/transaction error propagation, ownership and 64 KiB combined limit. Default SDK 61/61, installed consumer 36/36, install and lexical/actual/negative architecture PASS (96c817fd-e788-4c63-aacb-9a031a1cdcf1, exit 0); ASan/UBSan 61/61 (7bc62c84-5d01-4534-a156-a06e42d37022, exit 0, detect_leaks=0). Reference vectors independently calculated, not third-party library interoperability; Python rlp/eth_account/cbor2 unavailable in server default environment. No contract execution, signing, public writes, independent formatter/native desktop or leak qualification claimed. ADR-0065.

## 2026-12-12: P05 Base receipt fee observation

BaseReceiptRpc type-2 profile tests cover explicit L1 fee and execution inputs, success/revert, zero fee, null receipt, chain/transaction mismatch, unsupported type, invalid quantities/status, missing field and duplicate JSON key rejection. Combined Crypto/RPC/Journal SDK 97/97, installed RPC consumer 24/24, install and lexical/actual/negative architecture PASS (50d1a4f5-74fc-4ca9-aac2-87535ff4be47, exit 0). ASan/UBSan 97/97 (78152ee5-e9ae-4ce0-b328-aac8a0811330, exit 0, detect_leaks=0). ERC-8021 isolated Python dependency setup was denied by restricted command policy; no bypass or third-party interoperability claim. No live receipt, operator fee formula, independent formatter/native desktop or leak-enabled qualification claimed. See ADR-0066.

## 2026-12-12: P05 installed live Base Sepolia receipt qualification

At 58db164, RPC/HTTPS/WSS SDK build/install PASS (6d6273a9-a58a-4ce7-aa45-fc0df82da18c, exit 0); network regression 124/124 (32.69 s) and actual/negative architecture PASS (d080c9f0-ffe8-4be2-8707-8f43bf1c834c, exit 0). Installed receipt consumer initially failed to compile due to missing explicit RpcClient target (d44a0a13-ccc8-41b1-9b97-410fe9502607); corrected the fixture dependency and reran successfully, offline/live 2/2 (9a0b75bf-64e7-4ac4-b1ea-00277db42af4, exit 0, live 0.96 s). Provider sepolia.base.org, chain 84532, finalized block 70721952 hash 0x2302b5aa1e1e4e167f92fbd661d885b16df8020bc1fd187b228afc5aaafcb9ea, type-2 transaction 0xdf8efabcb5cb327f974e340d340eb1dc170354503bc68a3412a57057beec4333. Receipt success=true, gasUsed=198982, effectiveGasPrice=6000000 wei, l1Fee=110 wei, execution-plus-L1 subtotal=1193892000110 wei (independent integer calculation matches). Block identity recheck PASS. Operator fee unobserved; not a full total. No public writes or independent consensus proof. Live disabled by default and not sanitizer-instrumented; preceding combined SDK ASan/UBSan 97/97. Third-party attribution interoperability, native desktop, formatter and leak qualification remain open.

## 2026-12-12: P05 versioned operator fee arithmetic

Isthmus and Jovian explicit formulas added to BaseFees. Independent integer reference fixtures verify fractional floor, zero/constant-only, division boundaries, maximum uint64/uint32 operands and unsupported formula. Default SDK 62/62, installed consumer 37/37, installation and lexical/actual/negative architecture PASS (711fceb5-abf1-49b5-910f-612405969363, exit 0); ASan/UBSan 62/62 (836d182f-2d6f-494c-8a7c-6a18a3050765, exit 0, detect_leaks=0). No live operator formula comparison, active fork resolution, receipt parameter inference or refund accounting claimed. See ADR-0067.

## 2026-12-12: P05 supplemental combined operator-fee regression

At d14f5d3180bed02af50a56a635d8f6157d3581b2: `cmake --build build/p03-local-crypto-rpc --parallel 2` (automatic CMake configure/generate PASS) and `ctest --test-dir build/p03-local-crypto-rpc --output-on-failure --no-tests=error` PASS 98/98 (1.51 s, session f5ab409a-72ce-4b57-a3c5-59dad8f049ac, exit 0). `cmake --build build/p03-local-crypto-rpc-sanitizer --parallel 2` and `ASAN_OPTIONS=detect_leaks=0 ctest --test-dir build/p03-local-crypto-rpc-sanitizer --output-on-failure --no-tests=error` PASS 98/98 (3.37 s, session 97b0f441-4f27-4e34-a46b-fee88c35da79, exit 0). A separate targeted leak-enabled default-profile invocation timed out; the retry with detect_leaks=0 passed 3/3. Lexical architecture, actual codemodel/compiler scan and negative graph checks passed with all enabled profiles (rpc, secp256k1, keccak, journal, journal_rpc); initial invocations omitted active profile flags and correctly rejected the mismatch. `git diff --check` passed. No new production implementation or leak-enabled success claimed. Per the OP Stack Isthmus execution-engine specification, operatorFeeScalar and operatorFeeConstant are receipt extensions whose presence is conditional on nonzero parameters; Jovian changes the calculation but retains the parameter types. Preserve absent versus explicit evidence, never infer a fork or full charged fee from absence. References: https://specs.optimism.io/protocol/isthmus/exec-engine.html and https://specs.optimism.io/protocol/jovian/exec-engine.html. Receipt parameter decoding and block-pinned comparison remain unimplemented.

## 2026-12-12: P05 explicit receipt operator parameters

Base revision 506f51eeac1ba3b7554fbe0a8891c58139ce3825. V3 additive public API and test registration; no module graph/dependency changes. Authority efea260e0e1412bf476f5b90ec66551ec159e6af; existing ownership and SYN-013, API/MDL/SAFE/TST/VER contracts applied. New optional JSON projection reuses parser and schema validation; existing decodeFees and FeeObservation remain unchanged. Tests cover absence, explicit zero, maximum uint32/uint64, one-field-only, noncanonical/overflow/wrong-kind/null, nested and top-level duplicate keys, wrong transaction and unsupported receipt type. Targeted normal, ASan/UBSan and installed consumer 4/4 each. No inferred fork, charge or canonicality. No new external dependency.

`cmake --build build/p03-local-crypto-rpc --parallel 2` (automatic configure/generate PASS), `ctest --test-dir build/p03-local-crypto-rpc --output-on-failure --no-tests=error` PASS 99/99 (4.11 s; 6e81bca6-3036-47ef-9896-79d08e7b66f7, exit 0). `cmake --build build/p03-local-crypto-rpc-sanitizer --parallel 2` (automatic configure/generate PASS), `ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build/p03-local-crypto-rpc-sanitizer --output-on-failure --no-tests=error` PASS 99/99 (7.45 s; cb4aaaa3-a9db-421b-a868-54f6ef059e1c, exit 0).

`python3 scripts/check-architecture.py architecture.json`, `python3 scripts/check-build-architecture.py architecture.json build/p03-local-crypto-rpc --config Debug --profile rpc --profile secp256k1 --profile keccak --profile journal --profile journal_rpc`, and `python3 tests/architecture_negative.py build/p03-local-crypto-rpc --profile rpc --profile secp256k1 --profile keccak --profile journal --profile journal_rpc` PASS. `cmake --install build/p03-local-crypto-rpc --prefix build/p03-local-crypto-rpc-prefix`, `cmake -S tests/consumer/rpc -B build/p05-oracle-rpc-consumer`, `cmake --build build/p05-oracle-rpc-consumer --parallel 2`, `ctest --test-dir build/p05-oracle-rpc-consumer --output-on-failure --no-tests=error` PASS 25/25 (0.12 s; cb7c1e88-21d8-4b0c-ad30-1a5c62183c57, exit 0). Diff review and git diff --check PASS. Formatter invocation clang-format-18 denied by restricted remote command policy; automated formatting NOT VERIFIED, no bypass attempted. LeakSanitizer, current native desktop/hosted requalification, independent attribution and live operator comparison remain unverified. See ADR-0068.

## 2026-12-12: P05 same-block receipt/operator oracle comparison

Base revision eb8a43a7c1ae956ccea524c2404c7125be6e8ebe. Installed test fixture only (no production source, API or module graph change); explicit BaseOracleRpc dependency, unchanged live opt-in default OFF. OP Stack Isthmus conditional receipt presence and Jovian formula reviewed: https://specs.optimism.io/protocol/isthmus/exec-engine.html and https://specs.optimism.io/protocol/jovian/exec-engine.html. The fixture reads the L1Block scalar/constant getters at the same canonical block hash, with exactly one ABI word and checked width, checks the receipt pair (or independently observed zero), then reads getOperatorFee for exact receipt gasUsed via the existing SDK ReadSession. Compare chain, block height/hash, call target and calldata before accepting the explicitly selected Jovian calculation. Recheck height/hash after the comparisons. Offline negative tests reject mismatched formula, state, block number/hash, gas calldata, chain and destination; absent parameters with nonzero state, wrong-length and overflow ABI words fail. No automatic activation inference or independent fee-charge/finality proof.

RPC/HTTPS/WSS build and install PASS: cmake --build build/p02-https --parallel 2; cmake --install build/p02-https --prefix build/p05-receipt-https-prefix (49730976-0828-4d7c-bda4-a2685c388d91, exit 0). Installed consumer configure/build and CTest offline/live 2/2 PASS (live 1.63 s), full network CTest 126/126 PASS (33.72 s), session 34547b74-8148-498f-a9ad-5a2952e9e353; later architecture invocation in that session rejected missing rpc_https/rpc_wss profile flags, hence session exit 1. Corrected actual and negative graph commands with rpc, https, rpc_https, wss and rpc_wss profiles PASS exit 0; lexical architecture and git diff --check PASS.

Live sepolia.base.org, chain 84532, provider-reported finalized height 70733210, hash 0x3b741cfac01304165bfc127e95ef580f899995c5b691ded1f90c823a1c4cb381; type-2 transaction 0x93488ab8c3b61be9b732970a332140cd73278bd398ec2ea82a6e78e786454098; gasUsed 355265, effectiveGasPrice 6000000 wei, l1Fee 933 wei, receipt pair absent, L1Block scalar=0 constant=0, oracle operatorFee=0 wei, computed total 2131590000933 wei, receipt success=true, block identity recheck PASS. Independently recomputed integer total equals reported total. Zero-valued live sample cannot distinguish active formulas; nonzero fixture distinguishes Isthmus/Jovian offline only. New fixture was not sanitizer-instrumented; previous SDK combined ASan/UBSan 99/99 remains historical evidence. No hosted CI, automated formatter or leak-enabled qualification claimed. No public writes, signing or keys.

## 2026-12-12: P05 immutable ERC-8021 draft and external reference vectors

Base revision 6dda83385cce5d8f48feb44f1ce1b2d205cb87fc. Test and documentation increment only. Draft PR 1209 head 457532f5c064a4619868ee5e4950f0cc32a7917e, blob 443368270ba61fcb0f67bd08c0a82d333c31e72f; Ox reference tests bc7121d8daaefdb99dd572cdb6265a2dc21e2a33, blob cd9bbbc98d51fcb817dbed10968e7a85235c16e2. See ADR-0069. New reference_vectors case covers exact published compact suffixes, full structured registry/metadata vector, original data boundary, semantic re-encoding and explicit stricter empty-list rejection. Initial normal and ASan/UBSan runs each failed one case because two manually transcribed marker strings were short by two bytes; corrected the fixture literals directly against the pinned upstream file. No production implementation change. A targeted leak-enabled diagnostic also encountered the existing ptrace/seccomp restriction; no leak-enabled pass claimed.

Final normal build and CTest 63/63, install and independently configured consumer 38/38 (0.64 s) PASS, session af348377-b0a0-48c7-adcc-e719267c83a3 exit 0. Final default ASan/UBSan build and CTest 63/63 PASS (6.26 s; detect_leaks=0, halt_on_error=1), session 2bcfe0a3-efbc-42ce-8327-38a66f8b7cef exit 0. Lexical/actual/negative architecture checks on build/neutral Debug and git diff --check PASS. No new runtime dependency, external package installation, hosted CI, formatter or executable external-library interoperability claim. P05 remains open as documented in P05_EXIT_REVIEW.md.

## 2026-12-12: P05 independent nonzero operator fee execution

Base revision e442d671779bee27b2bd5046748ec85aa3b03190. Standalone opt-in installed BaseFees integration fixture only (V2 test surface; new isolated consumer CMake configuration; no production module, API, ABI or root target graph change). Use existing pinned network-none Anvil 1.7.1 harness; deploy arithmetic-only EVM runtime, verify deployed bytes, execute exact 96-byte input and two 32-byte outputs, compare nine tuples with both SDK and Python integer reference. 18/18 matched per run. Sample gas=21001 scalar=1234567 constant=99: Isthmus 26026 wei, Jovian 2592714156799 wei. Max-width inputs: Isthmus 79246609239891303067154 wei, Jovian 7922816249600206095627652694115 wei. No public writes; fixture does not execute the deployed OP Stack oracle or prove actual charged fee/refund semantics.

Configure/build/test normal: cmake -S tests/consumer/local-evm-operator-fees -B build/p05-local-evm-operator-fees -G Ninja -DCMAKE_CXX_COMPILER=/usr/bin/clang++-23 -DCMAKE_BUILD_TYPE=Debug -DCMAKE_PREFIX_PATH=/opt/genyleap/onchain-base-sdk/build/p04-nft-default-prefix -DONCHAIN_RUN_ISOLATED_EVM=ON; cmake --build build/p05-local-evm-operator-fees --parallel 2; ctest --test-dir build/p05-local-evm-operator-fees --output-on-failure --no-tests=error -V. PASS configure/build and 1/1 (5.35 s). Install instrumented SDK: cmake --install build/p04-nft-default-sanitizer --prefix build/p05-operator-sanitizer-prefix. Configure corresponding build/p05-local-evm-operator-fees-sanitizer with the instrumented prefix, same compiler, Ninja, Debug, opt-in EVM and -DONCHAIN_FIXTURE_SANITIZERS=ON; build --parallel 2; ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build/p05-local-evm-operator-fees-sanitizer --output-on-failure --no-tests=error -V. PASS configure/build and 1/1 (3.44 s). Session 46eb85f5-ba90-4674-94f2-8b81251aadb6 exit 0. Previous SDK normal/ASan regression 63/63 and installed 38/38 at e442d67 remain evidence for unchanged production code. No hosted CI, formatter or leak-enabled qualification claimed.

## 2026-12-12: P06 combined real EVM and SQLite effect recovery

Base revision 526fc2317413b300fe0483a631f1082901c5ebab. Test-only installed EventsRpc consumer and supervisor changes; no production source or SDK dependency change. Existing digest-pinned isolated Anvil, chain 31337. SQLite DELETE journal and synchronous=FULL, independently encoded v1 checkpoints from real headers/receipt identities, exact expected checkpoint/effects and atomic transitions. A dropped read response freezes replay; a committed rollback acknowledgement is lost; reload authoritative anchor, attest retained path, apply replacement once. Four atomic commits, three fresh-connection reloads, 17 actual SDK RPC reads per run, no duplicate effect or stale effect. Normal old/new height-2 hashes ca249730243c4bc983f42659053476c1f790599ae8c1f71d8479bfa448d68987 / df7d5e2e0346d150ed838a2e6a45d7ed87039b5d50b29723a1beadf2e0b35c5c. First attempt failed due literal-escape error in independent checkpoint fixture; fixed. Second failed because recovery path after committed rollback started above retained tip; fixed fixture to use rechecked anchor-only path. No production change. Final commands: cmake --build build/p06-local-evm --parallel 2; ctest --test-dir build/p06-local-evm --output-on-failure --no-tests=error -V; cmake --build build/p06-local-evm-sanitizer --parallel 2; ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build/p06-local-evm-sanitizer --output-on-failure --no-tests=error -V. Build and CTest PASS 1/1 normal (10.27 s) and 1/1 instrumented (6.91 s), session a8fd922e-acff-45e1-ad73-85684f06a132 exit 0. Existing configured installed prefixes reused. Python SQLite library not sanitizer-instrumented. Actual socket interruption, combined process crash, production store, formatter, leak-enabled and hosted qualification remain open. P06 stays open. P05 executable attribution reference unavailable in inspected existing dependencies, no installation or bypass attempted.

## 2026-12-12: P06 actual Anvil WebSocket subscription/termination evidence

Base revision 1199f67ab70112d7092fc6114a2c77faa284e482. Test supervisor only; no C++ or CMake change. Existing isolated Anvil 1.7.1 digest and disposable LOG0 fixture. `docker exec -t` invokes container-local `timeout -k 1s 8s cast logs --subscribe --address <fixture> --rpc-url ws://127.0.0.1:8545 --no-proxy --rpc-timeout 4 --color never`. Mine after bounded startup delay; require actual receipt transaction and block hash in stream output and timeout exit 124. Fresh client observes replacement branch. Initial attempts failed because --json and --color conflict, then because JSON stream had no matching output before timeout. Corrected to text streaming on container TTY, removed explicit latest filter, increased bounded startup/termination windows; no acceptance check weakened. Both final runs matched original transaction ec8465fd5ba2f77b6c6a7d4a9ecdc3d2db6d6f380c90616261d621a698b95845 and replacement e0510177f9c1feb42d4d1dac14060d00a73240936ab8fadbff7966b24ee968b7 and their distinct receipt block hashes. Existing SDK recovery sequence unchanged. CTest commands: ctest --test-dir build/p06-local-evm --output-on-failure --no-tests=error -V; ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build/p06-local-evm-sanitizer --output-on-failure --no-tests=error -V. PASS 1/1 normal (23.44 s), 1/1 instrumented (23.85 s), session a8097420-58dd-4b50-922f-5048094d9ce4 exit 0. Configure/build reused unchanged installed SDK consumers. No native SDK WSS-to-node interruption, external Cast instrumentation, leak-enabled diagnostics, hosted CI or production gate claim. P06 acceptance remains open.

## 2026-12-12: P06 actual SDK WSS fault/replay through isolated EVM bridge

Base revision 44ae5b3f69919f922037561605c31b08a321d1e3. V3 isolated installed-consumer integration and shared test fixture change; no production API/ABI, target graph or runtime dependency changes. Existing Anvil 1.7.1 digest, chain 31337, no network or published ports. Actual SDK WssTransport authenticated loopback TLS, read-only allowlist, actual node plain-WebSocket RPC via Cast, peer closes TCP after real eth_chainId read before returning result; exact InvalidReply/Unknown, no synthetic SDK error. 17 node WS reads, four atomic SQLite commits, three reloads, lost rollback acknowledgement, duplicate/reorg recovery, both actual branch subscriptions via independent Cast. Initial configure/build/CTest 1/1 passed (1a99958e-f7a0-42de-b6c0-c6f2d35a2da4); stronger fault assertion initially failed because one-shot WSS reports InvalidReply rather than IoFailure for incomplete reply (814f443a-0382-4ccb-bab9-f5d989acc4a9, exit 8). Corrected assertion against implementation; final normal and instrumented configure/build/CTest PASS 1/1 each, 28.73 s/31.97 s, session d0eb0087-3425-4c81-8921-dc52cfef6561 exit 0. Normal prefix p05-receipt-https-prefix; instrumented prior P06 network prefix p06-network-sanitizer-prefix (before additive projectOptionalStrings receipt API; relevant Events/Wss path unchanged; not a full current SDK sanitizer regression). Configure: cmake -S tests/consumer/local-evm-events -B build/p06-local-evm-wss -G Ninja -DCMAKE_CXX_COMPILER=/usr/bin/clang++-23 -DCMAKE_BUILD_TYPE=Debug -DCMAKE_PREFIX_PATH=<installed-network-prefix> -DOnchainBaseSdk_BOOST_JSON_PREFIX=/usr -DOnchainBaseSdk_HTTPS_BOOST_PREFIX=/usr -DOnchainBaseSdk_HTTPS_OPENSSL_PREFIX=/usr -DONCHAIN_RUN_ISOLATED_EVM=ON; cmake --build build/p06-local-evm-wss --parallel 2; ctest --test-dir build/p06-local-evm-wss --output-on-failure --no-tests=error -V. Instrumented configure uses build/p06-local-evm-wss-sanitizer, instrumented prefix and -DONCHAIN_FIXTURE_SANITIZERS=ON; cmake --build build/p06-local-evm-wss-sanitizer --parallel 2; ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build/p06-local-evm-wss-sanitizer --output-on-failure --no-tests=error -V. Lexical graph and diff check PASS. No native persistent SDK subscription to Anvil, node-originated interruption, combined actual-chain process crash, production store, current desktop, formatter, leak-enabled or hosted CI claim. Accept P06 development with all independent security/release gates preserved.

Shared WSS fixture regression: cmake --build build/p06-events-wss --parallel 2; ctest --test-dir build/p06-events-wss --output-on-failure --no-tests=error. Existing configured prefix reused, rebuild PASS, CTest 3/3 gap/reorg/changed-header (18.07 s), session 677c48e5-704b-450c-ad0f-bbc508892b5d exit 0. No full shared WSS test-suite rebuild or current full network sanitizer regression claimed.

## 2026-12-12: P09 optional Qt external signer

Base revision 2a6f31b2ccead94788d01e0bef5d4106968c3fd6. V3 standalone optional module and CMake integration. Qt 6.12.1 Core, Clang 23.1.6, CMake 4.5+, Ninja, Linux x86_64. Source-built adapter, no core source/API/ABI or root package graph change. Owned binary request, exact 64-byte compact signature and parity, existing structural validation and recovered-address verification; 12 cases, public fixed non-executable transaction fixture only. First normal build/CTest 7/7 (ad2ee0e8-5a5a-4357-8b30-d09eb51d0765, exit 0); expanded final normal configure/build/CTest 12/12 (0.22 s) and provider-free neutral configure/build PASS (6a81e6cd-da30-4162-b6b8-bda556d7a624, exit 0); no neutral tests configured. Instrumented configure/build/CTest 12/12 (0.17 s), session 6652223d-6fe4-4914-9750-0c5b91bff77f exit 0, detect_leaks=0. Qt binary not instrumented; SDK and provider prefixes from prior installed builds; not a full current SDK regression.

Normal configure: cmake -S adapters/qt -B build/p09-qt-signer -G Ninja -DCMAKE_CXX_COMPILER=/usr/bin/clang++-23 -DCMAKE_BUILD_TYPE=Debug -DCMAKE_PREFIX_PATH=<build/p03-local-crypto-rpc-prefix> -DQt6_DIR=<Qt 6.12.1 gcc_64 Qt6 config> -DOnchainBaseSdk_KECCAK_PREFIX=<build/ethash-v1.1.0-prefix> -DOnchainBaseSdk_SECP256K1_PREFIX=<build/secp256k1-v0.8.0-prefix> -DONCHAIN_QT_SIGNER_TESTS=ON; cmake --build build/p09-qt-signer --parallel 2; ctest --test-dir build/p09-qt-signer --output-on-failure --no-tests=error. Neutral configure uses build/p09-qt-signer-neutral, build/p04-nft-default-prefix, no provider prefixes and default tests OFF; cmake --build build/p09-qt-signer-neutral --parallel 2. Instrumented configure uses build/p09-qt-signer-sanitizer, build/p03-local-crypto-rpc-sanitizer-prefix, build/ethash-sanitized-prefix and build/secp256k1-sanitized-prefix with -DONCHAIN_QT_SIGNER_SANITIZERS=ON; cmake --build build/p09-qt-signer-sanitizer --parallel 2; ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build/p09-qt-signer-sanitizer --output-on-failure --no-tests=error. Prefix paths above resolved to existing local installations. Exact P1689 .ddi import sets: interface Crypto and TransactionSigning; implementation Core, Crypto, TransactionSigning and own module. Root python3 scripts/check-architecture.py architecture.json PASS; standalone target is outside root manifest. No hosted CI, formatter, LeakSanitizer, live wallet, package export/import, GUI/QML or Android/iOS/WASM qualification claimed. P09 remains open. See ADR-0070 and P09_EXIT_REVIEW.md.

## 2026-12-12: P09 caller-driven asynchronous Qt signer lifecycle

Base revision c6f53e70a48001bec71ea199d759198764c2fd6a. V3 additive optional Qt module API and standalone test target; unchanged root SDK API, implementation and module edges. Existing source-built adapter configurations reused, automatic CMake reconfigure PASS in normal, neutral and sanitizer. Actual Qt QEventLoop/QTimer deferred response delivery; 17 new cases (success, cancellation before/after handoff, stale before/after, mismatched/null UUID, explicit rejection, unavailable, unknown, malformed, wrong signer, digest mismatch before/after, exceptions before/after, early reply); repeated begin/complete and terminal cancellation checks, owning request mutation cannot affect retained capture, real Keccak and address recovery, exact public fixture transaction hash. No private keys, real external signing or broadcast. Exact commands: cmake --build build/p09-qt-signer --parallel 2; ctest --test-dir build/p09-qt-signer --output-on-failure --no-tests=error; cmake --build build/p09-qt-signer-neutral --parallel 2; cmake --build build/p09-qt-signer-sanitizer --parallel 2; ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build/p09-qt-signer-sanitizer --output-on-failure --no-tests=error. All PASS, session 8711a65c-b696-424f-8fe6-36ca60764717 exit 0. Normal CTest 29/29 (0.17 s), instrumented 29/29 (0.44 s); 12 synchronous regressions included. Neutral library build PASS, tests disabled. Existing installed SDK/provider prefixes and Qt 6.12.1/Clang 23.1.6 as previous increment; Qt binary not instrumented. No independent package export, live wallet, thread scheduling or remote cancellation proof, current platform or leak-enabled qualification. P09 stays open.

## 2026-12-12: P09 owner-directed removal of Qt and framework-neutral signer migration

Base revision 600c8ddcdbc4fddaf23867d440e8ff1a3c440f63. V3: remove six tracked standalone Qt adapter files, migrate synchronous callback and single-use async lifecycle into existing TransactionSigning module, typed owning request, nonzero caller-supplied 16-byte AttemptId, canonical signature validation and existing verification. Existing signing interfaces/layouts retained; additive public API, no new module edges or runtime dependencies. Port 29 signer cases to installed crypto consumer (no Qt event-loop claim; caller-separated begin/complete); provider-independent lifecycle smoke extends ordinary signing test. Update current requirements, architecture, README, P09 roadmap and supersede historical ADR-0070/0071 with ADR-0072. No keys, actual external signer, network write or broadcast.

Neutral: cmake --build build/neutral --parallel 2; ctest --test-dir build/neutral --output-on-failure --no-tests=error; cmake --install build/neutral --prefix build/p09-stdlib-neutral-prefix; cmake -S tests/consumer -B build/p09-stdlib-neutral-consumer -G Ninja -DCMAKE_CXX_COMPILER=/usr/bin/clang++-23 -DCMAKE_BUILD_TYPE=Debug -DCMAKE_PREFIX_PATH=<absolute build/p09-stdlib-neutral-prefix>; cmake --build build/p09-stdlib-neutral-consumer --parallel 2; ctest --test-dir build/p09-stdlib-neutral-consumer --output-on-failure --no-tests=error. PASS 63/63 SDK (3.54 s), 38/38 consumer (0.88 s), session 7bb50cc5-8400-4440-8478-e0bf540d68f6 exit 0. Consumer asserts no Qt target or optional providers discovered.

Combined: cmake --build build/p03-local-crypto-rpc --parallel 2; ctest --test-dir build/p03-local-crypto-rpc --output-on-failure --no-tests=error; cmake --install build/p03-local-crypto-rpc --prefix build/p09-stdlib-crypto-prefix; cmake -S tests/consumer/crypto -B build/p09-stdlib-crypto-consumer -G Ninja -DCMAKE_CXX_COMPILER=/usr/bin/clang++-23 -DCMAKE_BUILD_TYPE=Debug -DCMAKE_PREFIX_PATH=<absolute build/p09-stdlib-crypto-prefix> -DOnchainBaseSdk_KECCAK_PREFIX=<absolute build/ethash-v1.1.0-prefix> -DOnchainBaseSdk_SECP256K1_PREFIX=<absolute build/secp256k1-v0.8.0-prefix> -DCMAKE_DISABLE_FIND_PACKAGE_Qt6=ON; cmake --build build/p09-stdlib-crypto-consumer --parallel 2; ctest --test-dir build/p09-stdlib-crypto-consumer --output-on-failure --no-tests=error. PASS 100/100 SDK (3.89 s), 30/30 consumer (0.25 s, 29 new signer cases), session fc923786-6180-46a2-a9b6-e661cbe2b4d4 exit 0. CMake reported unused Qt disable variable, consistent with no Qt discovery. Existing unrelated ERC-8021 fixture missing services initializer warning in full rebuild remains. Neutral sanitizer: cmake --build build/p04-nft-default-sanitizer --parallel 2; ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build/p04-nft-default-sanitizer --output-on-failure --no-tests=error; PASS 63/63 (2.19 s), cf83c6ec-dd56-43bf-b873-8b7298da2b8b exit 0. Actual CMake and P1689, lexical and negative graph: python3 scripts/check-architecture.py architecture.json; python3 scripts/check-build-architecture.py architecture.json build/neutral --config Debug; python3 tests/architecture_negative.py build/neutral PASS. No Qt source/build reference in SDK; ordinary test contains only negative target assertion. CMake 4.5.1, Ninja 1.11.1, Clang 23.1.6. No instrumented real-provider consumer, formatter, hosted CI, current Windows/macOS/mobile/WASM or leak-enabled claim. P09 remains open.

## 2026-12-12: P09 GCC 16.2 framework-neutral signing qualification

Tested source revision ce18d9a257121fc4d7bef5c492021da5b04ba100; no production source or build-definition change. V3 bounded toolchain integration probe (not V4 platform or release qualification). Linux x86_64; CMake 4.5.1, Ninja 1.11.1, locally installed GNU 16.2.0 with matching libstdc++ runtime path. Fresh configure: cmake -S . -B build/p09-gcc16-neutral -G Ninja -DCMAKE_CXX_COMPILER=<installed GCC 16.2 bin/g++> -DCMAKE_BUILD_TYPE=Debug -DCMAKE_BUILD_RPATH=<matching GCC lib64> -DCMAKE_INSTALL_RPATH=<matching GCC lib64>. Required expected and transport-contract feature probes PASS. Build: cmake --build build/p09-gcc16-neutral --parallel 2 --target onchain_transaction_signing_tests PASS (37 steps). Test: ctest --test-dir build/p09-gcc16-neutral -R '^transaction.signing_digest$' --output-on-failure --no-tests=error PASS 1/1 (0.02 s), session 9ad34819-71a7-4b94-a90c-21b7645984b5 exit 0. Actual GCC .o.ddi interface imports Core, Transaction, Crypto; implementation imports own module, Core, RLP, Transaction, Crypto. Lexical architecture PASS. No new Qt dependency, no full GCC build/import, concrete provider or desktop/mobile/WASM qualification implied. Direct compiler version shell command denied by restricted runner; CMake observed compiler ID/version in supported build. Inspected standard toolchain paths have no MinGW, Android SDK/NDK or Emscripten. Prior installed GCC kit used without new dependency installation. Current P09 acceptance unchanged.

### Instrumented installed crypto consumer requalification

Same source revision ce18d9a257121fc4d7bef5c492021da5b04ba100. Initial targeted build (cmake --build build/p03-local-crypto-rpc-sanitizer --parallel 2 --target onchain_transaction_signing onchain_keccak onchain_secp256k1) PASS; install into build/p09-stdlib-sanitizer-prefix failed because the existing build tree lacked libonchain_abi.a; session 6910d60e-cb33-478f-b4b7-a5ee706dff80 exit 1, consumer not reached. Corrected by full configured-profile build: cmake --build build/p03-local-crypto-rpc-sanitizer --parallel 2; ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build/p03-local-crypto-rpc-sanitizer --output-on-failure --no-tests=error; cmake --install build/p03-local-crypto-rpc-sanitizer --prefix build/p09-stdlib-sanitizer-prefix. PASS SDK 100/100 (7.95 s), install PASS. Fresh configure: cmake -S tests/consumer/crypto -B build/p09-stdlib-crypto-sanitizer-consumer -G Ninja -DCMAKE_CXX_COMPILER=<Clang 23.1.6> -DCMAKE_BUILD_TYPE=Debug -DCMAKE_PREFIX_PATH=<absolute build/p09-stdlib-sanitizer-prefix> -DOnchainBaseSdk_KECCAK_PREFIX=<absolute build/ethash-sanitized-prefix> -DOnchainBaseSdk_SECP256K1_PREFIX=<absolute build/secp256k1-sanitized-prefix> '-DCMAKE_CXX_FLAGS=-fsanitize=address,undefined -fno-omit-frame-pointer'; cmake --build build/p09-stdlib-crypto-sanitizer-consumer --parallel 2; ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build/p09-stdlib-crypto-sanitizer-consumer --output-on-failure --no-tests=error. PASS configure, build and 30/30 CTest (0.69 s), including all 29 signing cases. Session 1dff4a59-cace-438b-9777-cddbbf5a1a3a exit 0. Provider C build caches confirm ASan/UBSan flags; system Boost is not independently instrumented. Existing ERC-8021 fixture missing services initializer warning remains unrelated. No LeakSanitizer, full GCC SDK/consumer, live wallet or native mobile/WASM evidence. No source or dependency change. P09 remains open.

## 2026-12-12: P09 full GCC default profile and installed consumer

Base revision d883d304e6dbbf0b906aeff5755634f90f203113. V4 default-profile toolchain qualification, using the fresh GCC 16.2 tree configured at the previous checkpoint from identical production sources; only five test files add direct <variant> includes (base_oracle_tests.cpp, erc20_tests.cpp, erc721_tests.cpp, erc1155_tests.cpp, abi_codegen_tests.cpp). Missing comparison operator diagnostics from GCC exposed reliance on implicit STL declaration visibility; no changed test assertions, no API/ABI/module edge/dependency changes. First full build stopped on base_oracle_tests.cpp (8508d36d-adb8-4d61-83aa-b05e94787ad0 exit 1); second stopped on ERC-20/ERC-721 (ec4743c6-f5d8-4424-846a-e697e6c17296 exit 1). Corrected all five directly relevant test units. Build and CTest 63/63 passed (0.99 s); architecture gate then reported missing CMake File API index (cf11a30e-7dae-4258-a3c4-04e7a36f2b12 exit 1). Created the CI-equivalent codemodel query and reconfigured, without changing build definitions.

Commands (from SDK root): cmake -E make_directory build/p09-gcc16-neutral/.cmake/api/v1/query; cmake -E touch build/p09-gcc16-neutral/.cmake/api/v1/query/codemodel-v2; cmake -S . -B build/p09-gcc16-neutral; cmake --build build/p09-gcc16-neutral --parallel 2; ctest --test-dir build/p09-gcc16-neutral --output-on-failure --no-tests=error; python3 scripts/check-architecture.py architecture.json; python3 scripts/check-build-architecture.py architecture.json build/p09-gcc16-neutral --config Debug; python3 tests/architecture_negative.py build/p09-gcc16-neutral; cmake --install build/p09-gcc16-neutral --prefix build/p09-gcc16-prefix; cmake -S tests/consumer -B build/p09-gcc16-consumer -G Ninja -DCMAKE_CXX_COMPILER=<installed GCC 16.2 bin/g++> -DCMAKE_BUILD_TYPE=Debug -DCMAKE_BUILD_RPATH=<matching GCC lib64> -DCMAKE_PREFIX_PATH=<absolute build/p09-gcc16-prefix>; cmake --build build/p09-gcc16-consumer --parallel 2; ctest --test-dir build/p09-gcc16-consumer --output-on-failure --no-tests=error. All PASS (9e5bd6a7-3156-472a-96bb-9c9d1f98566f exit 0), SDK 63/63 (0.92 s), consumer 38/38 (0.26 s), actual CMake codemodel and GCC P1689 boundaries and negative fixtures PASS. CMake generated synthetic standard-library leaf, not a project import-std strategy change. Clang targeted oracle regression 3/3 (6611c420-78a2-41e9-8569-647b3797d0a6 exit 0) and full default cmake --build build/neutral --parallel 2; ctest --test-dir build/neutral --output-on-failure --no-tests=error PASS 63/63 (3.40 s, 033da917-cb1c-4226-9a73-4aac076cf5be exit 0). Existing unrelated attribution fixture missing-field-initializer warnings remain (GCC services and walletRegistry). clang-format-18 --dry-run --Werror on five changed tests denied by restricted runner; formatting manually reviewed, automated formatter NOT VERIFIED. Knowledge contract: cmake -DAIMCPP_SOURCE_DIR=<authority checkout> -P tests/knowledge_contract.cmake PASS at local authority checkout f12b1f912c5ec5a9aca4e78cb8fd1a8b63d76dcf; the pinned efea260 revision was consulted for rules but its executable contract was not run from an independent pinned checkout. No new sanitizer run, optional GCC providers/network/journal, other OS/mobile/WASM or release qualification claimed. P09 remains open.

## 2026-12-12: P09 GCC combined crypto/RPC/journal and installed consumers

Tested source revision df711cdc2f4218975c45fd425b7c3a859d11a83f. V4 bounded toolchain gate for the selected combined profile; no production, test, build-definition, API/ABI or dependency changes. Linux x86_64, GCC 16.2.0 with matching libstdc++ runtime, CMake 4.5.1, Ninja 1.11.1, Debug. Existing ethash 1.1.0 and secp256k1 0.8.0 C archives and system Boost JSON reused (no new provider provenance claim). Fresh configure: cmake -E make_directory build/p09-gcc16-combined/.cmake/api/v1/query; cmake -E touch build/p09-gcc16-combined/.cmake/api/v1/query/codemodel-v2; cmake -S . -B build/p09-gcc16-combined -G Ninja -DCMAKE_CXX_COMPILER=<installed GCC 16.2 bin/g++> -DCMAKE_BUILD_TYPE=Debug -DCMAKE_BUILD_RPATH=<matching GCC lib64> -DONCHAIN_ENABLE_EXPERIMENTAL_KECCAK=ON -DONCHAIN_ENABLE_EXPERIMENTAL_SECP256K1=ON -DONCHAIN_ENABLE_EXPERIMENTAL_RPC=ON -DONCHAIN_ENABLE_JOURNAL=ON -DONCHAIN_BOOST_JSON_PREFIX=<system Boost prefix> -DONCHAIN_KECCAK_PREFIX=<absolute build/ethash-v1.1.0-prefix> -DONCHAIN_SECP_PREFIX=<absolute build/secp256k1-v0.8.0-prefix>. Configure and expected/transport contract probes PASS. cmake --build build/p09-gcc16-combined --parallel 2 PASS (298 steps); ctest --test-dir build/p09-gcc16-combined --output-on-failure --no-tests=error PASS 100/100 (2.89 s). Session 477f6c90-0986-464a-b5a4-3ba02490cefa exit 1 because the subsequent graph invocation omitted journal_rpc from enabled profiles, not due to compilation/test failure. Corrected invocation: python3 scripts/check-build-architecture.py architecture.json build/p09-gcc16-combined --config Debug --profile rpc --profile keccak --profile secp256k1 --profile journal --profile journal_rpc; python3 tests/architecture_negative.py build/p09-gcc16-combined --profile rpc --profile keccak --profile secp256k1 --profile journal --profile journal_rpc; both PASS. python3 scripts/check-architecture.py architecture.json PASS. cmake --install build/p09-gcc16-combined --prefix build/p09-gcc16-combined-prefix PASS.

Installed consumer commands for each profile p in crypto, rpc, rpc-client, journal, journal-rpc: cmake -S tests/consumer/<p> -B build/p09-gcc16-<p>-consumer -G Ninja -DCMAKE_CXX_COMPILER=<installed GCC 16.2 bin/g++> -DCMAKE_BUILD_TYPE=Debug -DCMAKE_BUILD_RPATH=<matching GCC lib64> -DCMAKE_PREFIX_PATH=<absolute build/p09-gcc16-combined-prefix>. For crypto additionally set -DOnchainBaseSdk_KECCAK_PREFIX=<absolute build/ethash-v1.1.0-prefix> -DOnchainBaseSdk_SECP256K1_PREFIX=<absolute build/secp256k1-v0.8.0-prefix>; for rpc, rpc-client, journal-rpc additionally set -DOnchainBaseSdk_BOOST_JSON_PREFIX=<system Boost prefix>. cmake --build build/p09-gcc16-<p>-consumer --parallel 2; ctest --test-dir build/p09-gcc16-<p>-consumer --output-on-failure --no-tests=error. All configure/build/test PASS: Crypto 30/30 (0.08 s; includes 29 signer cases), RPC 25/25 (0.25 s), RPC client 8/8 (0.04 s), native journal 1/1 (0.10 s), Journal/RPC restart 1/1 (0.05 s), total 65/65. Corrected graph/install/consumers session 2d28dbdc-0c9c-43e4-80f6-a6fa0d79f35d exit 0. Existing warnings: missing services/walletRegistry initializers in attribution fixture and copy of structured binding in transaction RPC test. No source edits; formatter not applicable to this docs-only increment. Knowledge contract cmake -DAIMCPP_SOURCE_DIR=<authority checkout> -P tests/knowledge_contract.cmake PASS on local authority checkout f12b1f912c5ec5a9aca4e78cb8fd1a8b63d76dcf; pinned efea260 rules consulted, pinned executable contract not independently run. HTTPS, WSS, GCC ASan/UBSan and LeakSanitizer, other target OSes/mobile/WASM, live signer, dependency security/provenance and release gate NOT VERIFIED by this run. P09 remains open; overall 6/12.

## 2026-12-12: P09 GCC all-enabled SDK network profile

Tested source revision cc95ffd51d53df0ab0cb47c37cc610b8c9446b9b. V3 incremental profile integration using previously qualified GCC 16.2 Debug build (not a fresh all-enabled V4 release build). Reconfigured with cmake -S . -B build/p09-gcc16-combined -DONCHAIN_ENABLE_EXPERIMENTAL_HTTPS=ON -DONCHAIN_ENABLE_EXPERIMENTAL_WSS=ON -DONCHAIN_HTTPS_BOOST_PREFIX=<system prefix> -DONCHAIN_HTTPS_OPENSSL_PREFIX=<system prefix>. All previously enabled Crypto/RPC/POSIX Journal settings retained. Configure PASS. Initial build --parallel 2 interrupted deliberately after >65 min elapsed with active compiler processes and 99% disk usage (session 7f897754-edf9-487b-8373-f74c5ffb1114, no numeric exit code). No compiler defect established; no files deleted. After free space recovered to 6 GiB, cmake --build build/p09-gcc16-combined --parallel 1 PASS; ctest --test-dir build/p09-gcc16-combined --output-on-failure --no-tests=error PASS 131/131 (23.56 s), including local TLS/WebSocket and RPC integration. python3 scripts/check-build-architecture.py architecture.json build/p09-gcc16-combined --config Debug --profile rpc --profile keccak --profile secp256k1 --profile journal --profile journal_rpc --profile https --profile rpc_https --profile wss --profile rpc_wss; python3 tests/architecture_negative.py build/p09-gcc16-combined --profile rpc --profile keccak --profile secp256k1 --profile journal --profile journal_rpc --profile https --profile rpc_https --profile wss --profile rpc_wss; both PASS. cmake --install build/p09-gcc16-combined --prefix build/p09-gcc16-network-prefix PASS. Session 61c1736d-75c0-481c-abd2-6b3af5202b0b exit 0. Standalone network consumer session d953c0c4-594c-4c3a-a229-009f3cbfa4cf started; HTTPS consumer configure/build/CTest PASS 6/6 (6.54 s). All remaining standalone network consumers configure/build/CTest PASS: WSS 10/10 (7.15 s), RPC/HTTPS 5/5 (1.71 s), RPC/WSS 10/10 (4.51 s), Events/WSS 3/3 (17.24 s; gap 5.42 s, reorg 7.15 s, changed-header 4.66 s). Total 34/34 across five independent consumer projects; session d953c0c4-594c-4c3a-a229-009f3cbfa4cf exit 0. For each p in https, wss, rpc-https, rpc-wss, events-wss: cmake -S tests/consumer/<p> -B build/p09-gcc16-<p>-consumer -G Ninja -DCMAKE_CXX_COMPILER=<installed GCC 16.2 bin/g++> -DCMAKE_BUILD_TYPE=Debug -DCMAKE_BUILD_RPATH=<matching GCC lib64> -DCMAKE_PREFIX_PATH=<absolute build/p09-gcc16-network-prefix> -DOnchainBaseSdk_HTTPS_BOOST_PREFIX=<system prefix> -DOnchainBaseSdk_HTTPS_OPENSSL_PREFIX=<system prefix>; additionally -DOnchainBaseSdk_BOOST_JSON_PREFIX=<system prefix> for rpc-https, rpc-wss, events-wss. cmake --build build/p09-gcc16-<p>-consumer --parallel 1; ctest --test-dir build/p09-gcc16-<p>-consumer --output-on-failure --no-tests=error. Installed component isolation assertions and consumer-generated BMIs PASS. Knowledge contract PASS on available authority checkout f12b1f912c5ec5a9aca4e78cb8fd1a8b63d76dcf (pinned executable contract not independently run). No production/test/build-definition/dependency changes, no GCC sanitizer or other OS qualification claimed. P09 remains open.

## 2026-12-12: P09 GCC neutral ASan/UBSan and installed consumer

Tested revision 27327b6ef9618c6585343c960809ac32ef6f3cbf; fresh GCC 16.2.0 Linux x86_64 CMake 4.5.1 Ninja Debug build with matching GCC lib64 RPATH and ONCHAIN_ENABLE_SANITIZERS=ON, all optional providers and journal OFF. File API codemodel-v2 query created before configure. cmake --build build/p09-gcc16-neutral-sanitizer --parallel 1 PASS; ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build/p09-gcc16-neutral-sanitizer --output-on-failure --no-tests=error PASS 63/63 (2.47 s); actual and negative graph checks PASS. Session 9dc942a3-a2ec-4503-a4a1-d2a37c89665d exit 0. Existing base_attribution_tests.cpp:217 warnings: services and walletRegistry missing initializers. No sanitizer failure reported. cmake --install build/p09-gcc16-neutral-sanitizer --prefix build/p09-gcc16-neutral-sanitizer-prefix PASS. Independent tests/consumer configure in build/p09-gcc16-neutral-sanitizer-consumer with matching GCC/Debug/RPATH, absolute installed prefix and CMAKE_CXX_FLAGS="-fsanitize=address,undefined -fno-omit-frame-pointer"; build --parallel 1 and same sanitizer environment CTest PASS 38/38 (1.34 s), session f9e9c882-253c-4765-a55a-3ce17e9a6ad0 exit 0. Both SDK and consumer instrumented; total 101/101 in neutral profile. Knowledge contract PASS on local authority checkout f12b1f912c5ec5a9aca4e78cb8fd1a8b63d76dcf, not independently executed at the pinned revision. No optional-provider GCC sanitizer, leak-enabled, cross-platform, or release qualification claim. MinGW, Android SDK/NDK, and Emscripten not found in inspected standard paths; Linux host cannot establish native Apple execution. No production/test/build-definition/dependency changes. P09 remains open.

## 2026-12-12: P09 GCC combined Crypto/RPC/Journal ASan/UBSan

Tested revision 015deb79d80bcb4de19c0cb0c91a26c61002aae0. Existing clean ethash 1.1.0 checkout 83bd5ad51acf7d7fdba215347cc805d51a194d2b and secp256k1 0.8.0 checkout 6e2c8bc4ecdc6e71dbe7a368f360d8d453ce435d configured with GCC 16.2 C compiler, static PIC RelWithDebInfo, CMAKE_C_FLAGS="-fsanitize=address,undefined -fno-omit-frame-pointer", same provider options as previous Clang instrumented builds (Keccak only, recovery enabled, upstream test binaries disabled). Build/install PASS in build/p09-gcc16-{ethash,secp}-sanitizer and corresponding -prefix directories. Reused neutral SDK sanitizer tree with Crypto/RPC/Journal enabled, matching new instrumented providers and system Boost.JSON; HTTPS/WSS disabled. Configure/build --parallel 1 PASS, ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 CTest PASS 100/100 (6.00 s); actual/negative graph PASS for rpc, keccak, secp256k1, journal, journal_rpc; install build/p09-gcc16-combined-sanitizer-prefix PASS (633c140a-fc4b-4813-a1b5-41a02c7f30a0 exit 0). Existing transaction_rpc_tests.cpp:884 range-loop structured-binding copy warning. Independent tests/consumer/crypto configured in build/p09-gcc16-combined-sanitizer-crypto-consumer with matching GCC compiler, Debug, lib64 RPATH, installed SDK prefix, CMAKE_CXX_FLAGS="-fsanitize=address,undefined -fno-omit-frame-pointer", OnchainBaseSdk_KECCAK_PREFIX and OnchainBaseSdk_SECP256K1_PREFIX pointing to the instrumented provider prefixes. Initial invocation mistakenly used OnchainBaseSdk_SECP_PREFIX (ad93b7af-6af5-43f6-a4a9-28f66161a57a exit 1); package correctly failed closed. Corrected cache option, configure/build/CTest 30/30 (0.40 s), including 29 signer cases, PASS (9818c447-baa6-44e7-8383-ca0d41cb0ec9 exit 0). No source, package or dependency changes. SDK, C providers and consumer instrumented, system Boost.JSON not separately instrumented; leak detection disabled, provider upstream suites not run in this increment. Independent instrumented RPC/Journal consumer chain d23651b8-cb2a-43b8-af2e-3b79223305e9 exit 0: for p in rpc, rpc-client, journal, journal-rpc, configure tests/consumer/<p> into build/p09-gcc16-combined-sanitizer-<p>-consumer with matching GCC 16.2, Debug, lib64 RPATH, combined installed prefix, CMAKE_CXX_FLAGS="-fsanitize=address,undefined -fno-omit-frame-pointer", and OnchainBaseSdk_BOOST_JSON_PREFIX=/usr for RPC consumers; build --parallel 1 and CTest with ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1. Configure/build/CTest PASS RPC 25/25 (0.74 s), RPC client 8/8 (0.20 s), Journal 1/1 (0.65 s), Journal/RPC 1/1 (0.06 s). Total installed consumers 65/65 and combined SDK 100/100. Knowledge contract PASS on available authority checkout f12b1f912c5ec5a9aca4e78cb8fd1a8b63d76dcf, not independently executed at the pinned revision. P09 remains open.

## 2026-12-12: P09 GCC HTTPS-enabled ASan/UBSan profile

Tested revision d7799e3612bbec225bfb2296457ee3d152b456f1. Incrementally expanded the previously qualified combined GCC 16.2 Debug ASan/UBSan tree build/p09-gcc16-neutral-sanitizer with -DONCHAIN_ENABLE_EXPERIMENTAL_HTTPS=ON -DONCHAIN_HTTPS_BOOST_PREFIX=/usr -DONCHAIN_HTTPS_OPENSSL_PREFIX=/usr; WSS OFF, Crypto/RPC/POSIX Journal and GCC-instrumented ethash/secp256k1 providers retained. Configure/build --parallel 1 PASS. ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build/p09-gcc16-neutral-sanitizer --output-on-failure --no-tests=error PASS 111/111 (12.82 s). Actual and negative graph checks PASS with rpc, keccak, secp256k1, journal, journal_rpc, https, rpc_https. Install build/p09-gcc16-https-sanitizer-prefix PASS. Session bb244585-3ea8-4740-ab43-dfab29372202 exit 0. Independent instrumented HTTPS and RPC/HTTPS consumers fresh configure/build/CTest PASS 6/6 (8.56 s) and 5/5 (6.90 s); session 86a69f91-6811-47d0-a706-962d335701f2 exit 0. Each uses tests/consumer/<p>, build/p09-gcc16-sanitizer-<p>-consumer, matching GCC 16.2 Debug/lib64 RPATH, absolute HTTPS sanitizer SDK prefix, OnchainBaseSdk_HTTPS_BOOST_PREFIX=/usr, OnchainBaseSdk_HTTPS_OPENSSL_PREFIX=/usr, CMAKE_CXX_FLAGS="-fsanitize=address,undefined -fno-omit-frame-pointer", additional OnchainBaseSdk_BOOST_JSON_PREFIX=/usr for rpc-https, build --parallel 1 and same sanitizer CTest environment. Total SDK 111/111 and consumers 11/11; no error reported. SDK and C providers instrumented, system Boost.JSON/OpenSSL binaries not separately instrumented; no leak-enabled, WSS sanitizer, other-platform or release qualification claim. Disk 3.3 GiB free after SDK build. Knowledge contract PASS on available authority checkout f12b1f912c5ec5a9aca4e78cb8fd1a8b63d76dcf, not independently executed at the pinned revision. No source/dependency/build-definition change. P09 remains open.

## 2026-12-12: P09 bounded GCC WSS diagnostic retry and pinned knowledge contract

At SDK revision b2b420e381bc443e53fa179230f61b40149acf5d, all-enabled GCC 16.2 Debug ASan/UBSan WSS target configuration, dependency scans and interface build PASS; implementation produced no new output for over 77 minutes, repeated resource commands timed out. Only owned session 1a4af408-ac02-464d-bd39-1072d2ed3b11 was terminated via SIGTERM; Ninja interrupted, no numeric exit code. Host responsive afterward, shell and cc1plus absent, disk 3.1 GiB free, RAM 1992 MiB available. Exact cause and compiler defect not established. Fresh WSS-only profile build/p09-gcc16-wss-sanitizer-minimal: CMake File API codemodel-v2 query, Ninja, GCC 16.2 Debug, matching lib64 RPATH, CMAKE_CXX_FLAGS_DEBUG=-g1, ONCHAIN_ENABLE_SANITIZERS=ON, ONCHAIN_ENABLE_EXPERIMENTAL_WSS=ON, existing system Boost/OpenSSL prefixes, other optional components OFF. cmake --build build/p09-gcc16-wss-sanitizer-minimal --target onchain_wss --parallel 1 PASS 15/15, session a9b02d06-8fca-4ee6-abdd-7440b834b351 exit 0. Static WSS archive 70 MiB, build tree 186 MiB, 2.9 GiB free at target completion. Reduced debug information and isolated profile; effect of either change not independently measured. Full WSS-only build/CTest/graph/install session 7b25601e-228f-4946-8a86-c2d0d2d6bd45 exit 0: build 185/185, ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 CTest 73/73 (25.70 s), actual/negative graph --profile wss PASS, install build/p09-gcc16-wss-sanitizer-minimal-prefix PASS. Existing attribution fixture missing-field warnings. System OpenSSL not separately instrumented. Independent WSS installed consumer started in build/p09-gcc16-wss-sanitizer-minimal-consumer with matching GCC Debug -g1, lib64 RPATH, CMAKE_CXX_FLAGS="-fsanitize=address,undefined -fno-omit-frame-pointer", explicit installed SDK/Boost/OpenSSL prefixes, --parallel 1 and same CTest sanitizer environment, session 5e612a11-5572-4e74-8ba5-893a0c52151f, interrupted by SIGTERM at owner request after imported BMIs, no CTest result. Subsequent scoped cleanup of 26 generated P09 build trees via CMake clean targets (session 8309b67c-0ee1-414d-8098-9e80885f9120 exit 0) reduced project build storage from 6.7 to 3.2 GiB and raised host free disk from 2.3 to 5.5 GiB; installed WSS archives and LastTest.log verified preserved. No source, installed prefix, pinned checkout or other-project data deleted. Execution stopped pending owner instruction. Owner resumed on 2026-12-12 after separately authorized cleanup; fresh installed WSS consumer retry build/p09-gcc16-wss-sanitizer-consumer-resume session c86a5406-5580-4b1b-998a-7ae5a1dbb6ff, same GCC 16.2 Debug -g1 and ASan/UBSan configuration, dependency scan/full build 13/13 PASS, exit 0, CTest 10/10 (8.27 s); standalone WSS-only SDK and independent installed consumer 83/83 total, no ASan/UBSan diagnostics reported, detect_leaks=0 and system OpenSSL not separately instrumented. 13 GiB host free disk before retry. All-enabled fresh GCC ASan/UBSan Debug -g1 build started in build/p09-gcc16-all-sanitizer, session ce94f94d-4834-48d9-a55c-3f212744ff57, all six optional feature switches ON, pinned instrumented crypto providers and system Boost/OpenSSL, parallel 1; configure and initial compilation PASS, full SDK CTest, actual/negative architecture and installation pending. All-enabled session ce94f94d-4834-48d9-a55c-3f212744ff57 reached 310/326, including compiled WSS library and WSS fixture, then produced no new output for 57 minutes while compiling rpc_wss_tests.cpp; host 1 CPU, 605691904 bytes available RAM, resource commands timed out, free disk 10.8 GiB. Terminated only owned session by SIGTERM, Ninja interrupted, no numeric exit code or CTest result from that session. Host responsive afterward, no cc1plus, available RAM 1957 MiB, disk 11 GiB. Exact cause or compiler defect not established. Reused same all-enabled tree and flags; targeted Codegen/Transport completion followed by CTest excluding exactly ^rpc[.]wss[.] in session 52d77404-f8f5-49ac-b0ff-00b2ca914dd0 exit 0: 121/121 (23.56 s), ASan/UBSan detect_leaks=0. No SDK feature or sanitizer disabled; ten RPC/WSS cases not executed. Targeted retry of onchain_rpc_wss_tests in unchanged configuration, session caa6e39c-a7de-4a69-b3fc-c53895797137, again showed prolonged compilation: cc1plus elapsed 14:05, CPU 6:49, RSS 1466064 KiB, sampled D/R states, approximately 600 MiB available RAM and 996 MiB swap used. CPU time increased; no compiler hang or defect established. Terminated only owned retry via SIGTERM; no CTest result. Host recovered to 1977 MiB available RAM. Local-only CMake project include build/p09-gcc16-all-sanitizer/host-gcc-memory.cmake adds --param=ggc-min-expand=10 and --param=ggc-min-heapsize=32768 specifically to onchain_rpc_wss_tests using deferred target_compile_options. Existing ASan/UBSan and -g1 retained; CMake also generates matching synthetic BMIs. Configure PASS; targeted retry session 1bbdcdfa-e013-46ae-b031-52e0d909c7af completed RPC/WSS and full build, ASan/UBSan CTest 131/131 (27.48 s), then actual graph failed on five CMake-generated BMI variant dependencies (exit 1; install not reached). Target-local memory tuning retained; no controlled performance comparison. V3 verifier correction: scripts/check-build-architecture.py checks synthetic interface ownership, exact original module sources, paired original edges, dependency parity, equivalent P1689 scan signatures and synthetic cycles; existing standard-library leaf rule retained and extra variants require matching interface sources. tests/architecture_negative.py verifies valid variant and rejects extra dependencies, mismatched sources/imports, missing original edges, unknown ownership and cycles. Actual nine-profile codemodel/P1689 and negative tests PASS; unchanged manifest, no source/CMake target edits. cmake --install build/p09-gcc16-all-sanitizer --prefix build/p09-gcc16-all-sanitizer-prefix PASS. Fresh independent RPC/WSS consumer session 55ef65fd-3582-47fd-95a7-0cc5d408c9c2 in build/p09-gcc16-all-sanitizer-rpc-wss-consumer with GCC 16.2 Debug -g1, matching ASan/UBSan, memory parameters, installed prefix, lib64 RPATH and explicit system Boost/OpenSSL prefixes, parallel 1: configure and initial scans PASS, reached 17/19, then owner explicitly stopped session via SIGTERM (Ninja interrupted, no CTest result). Owner resumed; clean main at d0ca3de matching origin, installed prefix and existing consumer tree retained. Ninja dry-run confirmed only two remaining steps (fixture compile and link), matching cached flags. Revalidated corrected actual/negative architecture checker on retained ordinary all-enabled GCC, neutral GCC and WSS-only sanitizer scan evidence, all PASS without rebuilding those trees. Waited for concurrent independent project build to finish without modifying it; host then had 1980 MiB available RAM, no cc1plus. Resumed unchanged RPC/WSS consumer build, parallel 1, followed by its ten CTests and on success fresh Events/WSS consumer configure/build/three CTests from same installed prefix (ONCHAIN_FIXTURE_SANITIZERS=ON, matching GCC 16.2 Debug -g1, memory parameters, system Boost/OpenSSL prefixes, lib64 RPATH, detect_leaks=0). Session 36121208-30bf-4aed-97d0-258e2edbc7b2 exit 0: RPC/WSS remaining compile/link 2/2 PASS, installed CTest 10/10 (6.63 s); fresh Events/WSS configure and full build 28/28 PASS, installed CTest 3/3 (17.76 s). All-enabled SDK and these two independent consumers 144/144 total, no ASan/UBSan diagnostics reported; detect_leaks=0 and system OpenSSL not separately instrumented. Linux combined graph/install and RPC/WSS plus Events/WSS consumer qualification complete. Host 2121 MiB available RAM and 11 GiB free disk. Located existing Emscripten candidate files outside SDK tree (compiler wrapper, Clang symlink, toolchain file); direct compiler version invocation rejected by restricted command policy. No WASM configure/build/runtime evidence yet; no modification of external toolchain. Android SDK/NDK absent at inspected standard paths; native OS gates remain open. Next: qualify actual supported cross-platform toolchains where authorized and available; do not infer portability from Linux. Earlier WSS-only SDK installation had 2.4 GiB free. No source or dependency changes, no files deleted.

Exact pinned authority knowledge contract now independently PASS. Created clean detached worktree build/p09-pinned-authority from locally available commit efea260e0e1412bf476f5b90ec66551ec159e6af using git worktree add --detach; verified exact HEAD and clean status. Executed cmake -DAIMCPP_SOURCE_DIR=/opt/genyleap/onchain-base-sdk/build/p09-pinned-authority -P /opt/genyleap/onchain-base-sdk/build/p09-pinned-authority/tests/knowledge_contract.cmake, exit 0. Original authority main checkout not changed. This resolves the previously recorded pinned executable knowledge-contract limitation, not a blanket claim of project-wide policy compliance. P09 remains open.

## 2026-12-13 — Installed ERC-8021 interoperability bridge

V3 standalone installed-consumer integration; no SDK production or architecture manifest changes. Base revision 58700cbd1ec10733bfb028ea737464bc7084dc8e. New tests/consumer/base-attribution-interop CMake, C++ bridge, Node ESM runner and instructions. Four fixed shared-profile cases (compact, custom registry, compact 255-byte limit, structured with application/wallet/services/registry/single-key metadata), explicit four-byte prefix, malformed hex/truncation/wrong prefix/unknown-case rejection. The pinned Ox Attribution.ts API was read at bc7121d8daaefdb99dd572cdb6265a2dc21e2a33; no external source executed. node --check tests/consumer/base-attribution-interop/interop.mjs PASS. Fresh configure: cmake -S tests/consumer/base-attribution-interop -B build/p05-attribution-interop -G Ninja -DCMAKE_CXX_COMPILER=/opt/gcc-16.2.0/bin/g++ -DCMAKE_BUILD_TYPE=Debug -DCMAKE_CXX_FLAGS_DEBUG=-g1 -DCMAKE_BUILD_RPATH=/opt/gcc-16.2.0/lib64 -DCMAKE_PREFIX_PATH=<SDK root>/build/p09-gcc16-all-sanitizer-prefix '-DCMAKE_CXX_FLAGS=-fsanitize=address,undefined -fno-omit-frame-pointer' PASS; initial build failed due missing direct standard-library headers in new fixture (session 0342c7b4-e604-483e-b1e0-e30ccf6760b2). Added direct expected/vector includes; cmake --build build/p05-attribution-interop --parallel 1 PASS 4/4; ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build/p05-attribution-interop --output-on-failure --no-tests=error PASS 1/1 (0.05 s), session f2f4c865-ae0f-4990-8588-73de574f7ae1 exit 0. External CTest deliberately not registered without explicit approved Ox checkout and built module. Node 22 available; inspected npm cache has no Ox/viem/cbor-x entries. System libcbor runtime library present but not an independent ERC-8021 implementation; no new package installed or policy bypass. External runtime interoperability remains NOT VERIFIED. Next action: obtain approved pinned executable Ox entry and build provenance, run both CTests; P05 remains incomplete and P07/P08 dependency-blocked. Other independent eligible P09 platform qualification remains open.

## 2026-12-13 — P05 executable reference acceptance

V3 external installed-consumer integration at SDK base 7233f7170520874c4995d1df4df948f4abd60a03. Owner explicitly approved isolated test dependency retrieval/build; no system installation. git clone --no-checkout https://github.com/wevm/ox.git build/p05-ox-reference and git -C build/p05-ox-reference checkout --detach bc7121d8daaefdb99dd572cdb6265a2dc21e2a33 PASS (session 97d2ed2e-e666-475f-a5fc-8205bc2c819d exit 0, clean tracked source, Attribution.ts blob 0ecf04c6003b900a4a1aa2fde15093f7c39123fa). npm install --prefix build/p05-ox-toolchain --ignore-scripts --no-audit --no-fund --save-exact typescript@5.8.3 PASS (session f25d60c0-d403-47c3-8c95-7912649b0b63 exit 0, one package; package-lock integrity equals pinned Ox pnpm-lock entry). node --check tests/consumer/base-attribution-interop/build-reference.mjs and node tests/consumer/base-attribution-interop/build-reference.mjs build/p05-ox-reference build/p05-ox-toolchain PASS, 15 tracked runtime modules emitted, no source edits, no external runtime imports, no upstream lifecycle scripts. Reconfigure existing instrumented consumer: cmake -S tests/consumer/base-attribution-interop -B build/p05-attribution-interop -DONCHAIN_OX_CHECKOUT=<SDK root>/build/p05-ox-reference -DONCHAIN_OX_MODULE=<SDK root>/build/p05-ox-reference/interop-dist/src/erc8021/Attribution.js PASS; cmake --build build/p05-attribution-interop --parallel 1 PASS; ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build/p05-attribution-interop -V --no-tests=error PASS 2/2 (0.28 s), bridge 0.06 s, external 0.22 s, compact/custom/compact-limit/structured both directions 8/8, compact wire equality. SDK production/API/ABI unchanged; no controlled full-upstream Ox suite, exhaustive ERC conformance, leak qualification or trusted-key provenance claim. Existing public fee/finality/receipt and local nonzero fee evidence plus actual bounded external ERC-8021 satisfy P05 functional exit. 7/12 (58.3%); P07/P08 ready; P09 independent platform work open. Next dependency-ready increment P07: inspect existing transaction/contract/approval owners and pin current x402 protocol and exact payment scheme specifications before implementation. No real-money transaction or implicit financial action authorized. All independent production/release gates retained.

## 2026-12-13 — Canonical decimal raw-unit conversion (ADR-0073)

V3 additive Core API; base 1cb396d4bed91ea896ee88f8f016ca5e382ae87e. Existing neutral GCC 16.2 configure PASS (cmake -S . -B build/p09-gcc16-neutral), targeted Core build and CTest 5/5 PASS. Full cmake --build build/p09-gcc16-neutral --parallel 1 PASS 177/177; ctest --test-dir build/p09-gcc16-neutral --output-on-failure --no-tests=error PASS 64/64 (0.97 s); cmake --install build/p09-gcc16-neutral --prefix build/p09-gcc16-prefix PASS, session 4cd0368d-a6f2-41b7-865c-84889ac2c6cb exit 0. Lexical check (python3 scripts/check-architecture.py architecture.json), actual graph (python3 scripts/check-build-architecture.py architecture.json build/p09-gcc16-neutral --config Debug), and negative graph (python3 tests/architecture_negative.py build/p09-gcc16-neutral) PASS. Independent installed GCC consumer: cmake -S tests/consumer -B build/p09-gcc16-consumer; cmake --build build/p09-gcc16-consumer --target onchain_consumer --parallel 1; ctest --test-dir build/p09-gcc16-consumer -R '^installed\\.core$' --output-on-failure --no-tests=error PASS 1/1, session b6a2ffc6-4c80-4b5c-b32b-0189cb9ca333 exit 0. Clang 23 neutral instrumented Core: cmake -S . -B build/neutral-sanitizer; cmake --build build/neutral-sanitizer --target onchain_core_tests --parallel 1; ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build/neutral-sanitizer -R '^core\\.' --output-on-failure --no-tests=error PASS 5/5 (0.11 s). Pinned authority knowledge contract PASS. New source warning-free in observed builds; pre-existing attribution aggregate initializer warnings in full GCC build. Formatter restricted by server command policy; automated formatting, full optional-profile rebuild, full installed suite, leak-enabled diagnostics and other platforms NOT VERIFIED for this increment. No x402 conformance or phase acceptance claim.

## 2026-12-13 — Passive x402 V2 requirements (ADR-0074)

V3 additive default X402 module at SDK base d2c0b91ac1a5f22300041adad87913285ddc51ab; pinned x402 core and EIP-3009 exact EVM reference 5a7491165101cfeb52125fed3e7dd364978ed236. New module imports only Core; CMake target/export, consumer and architecture manifest wired. GCC 16.2 configure (cmake -S . -B build/p09-gcc16-neutral) PASS; initial targeted build compiled library but failed at test due missing direct <array> for imported defaulted equality; added direct header and reran affected build. cmake --build build/p09-gcc16-neutral --target onchain_x402_tests --parallel 1 and ctest --test-dir build/p09-gcc16-neutral -R '^payment\\.x402\\.' --output-on-failure --no-tests=error PASS 4/4. Full build --parallel 1 and ctest --test-dir build/p09-gcc16-neutral --output-on-failure --no-tests=error PASS 68/68 (1.03 s). Lexical (python3 scripts/check-architecture.py architecture.json), actual (python3 scripts/check-build-architecture.py architecture.json build/p09-gcc16-neutral --config Debug), negative (python3 tests/architecture_negative.py build/p09-gcc16-neutral) PASS. Installation (cmake --install build/p09-gcc16-neutral --prefix build/p09-gcc16-prefix), independent consumer configure (cmake -S tests/consumer -B build/p09-gcc16-consumer), cmake --build build/p09-gcc16-consumer --target onchain_x402_consumer --parallel 1 and ctest --test-dir build/p09-gcc16-consumer -R '^installed\\.payment\\.x402\\.' --output-on-failure --no-tests=error PASS 4/4. Clang 23 targeted ASan/UBSan: cmake -S . -B build/neutral-sanitizer; cmake --build build/neutral-sanitizer --target onchain_x402_tests --parallel 1; ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build/neutral-sanitizer -R '^payment\\.x402\\.' --output-on-failure --no-tests=error PASS 4/4 (0.03 s). No new dependency, network write, signature, or settlement. Full instrumented/optional profile rebuild and full independent installed suite not run; leak-enabled diagnostics and formatter not verified.

## 2026-12-13 — Shared JSON parser and x402 wire projection (ADR-0075)

V3 parser extraction + wire module at SDK base 3f3e422eceefb94b88f2abbc7d3c193a1798d6a5. Pinned x402 reference 5a7491165101cfeb52125fed3e7dd364978ed236 section 5.1. Handler and provider-error classifier source identical after alias normalization; RPC serializer and public definitions unchanged byte-for-byte. Shared parse adds upper-budget checks; public RpcCodec header unchanged and typed mapping preserves errors. Lexical graph, pinned knowledge contract, git diff --check PASS. GCC 16.2 neutral: cmake -S . -B build/p09-gcc16-neutral; cmake --build build/p09-gcc16-neutral --parallel 1; ctest --test-dir build/p09-gcc16-neutral --output-on-failure --no-tests=error PASS 68/68; actual/negative neutral graph PASS. Ordinary package install/configure and X402 installed 4/4 PASS with Json/X402Json absent. Clang 23 targeted RPC regression 10/10 (session 51a3e015-e8f5-4da1-b3ee-6ecb9b65a9f7 exit 0) and X402 JSON 3/3 PASS. Clang instrumented targets: cmake -S . -B build/p03-rpc-sanitizer; cmake --build build/p03-rpc-sanitizer --target onchain_rpc_codec_tests onchain_x402_json_tests --parallel 1; ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build/p03-rpc-sanitizer -R '^(rpc\\.codec\\.|payment\\.x402\\.json\\.)' --output-on-failure --no-tests=error PASS 13/13 (session 4f80bb10-a981-4fc4-b706-5aa56d992483 exit 0). GCC combined targeted: cmake -S . -B build/p09-gcc16-combined; cmake --build build/p09-gcc16-combined --target onchain_rpc_codec_tests onchain_x402_json_tests --parallel 1; ctest --test-dir build/p09-gcc16-combined -R '^(rpc\\.codec\\.|payment\\.x402\\.json\\.)' --output-on-failure --no-tests=error PASS 13/13 (session 18c800a4-cc79-488f-b38a-e9a7ea4c5d5a exit 0). Clang RPC install (cmake --install build/p02-rpc --prefix build/p02-rpc-prefix), standalone X402Json-only configure with explicit Boost prefix /usr; cmake --build build/p07-x402-json-consumer --parallel 1 and ctest --test-dir build/p07-x402-json-consumer --output-on-failure --no-tests=error PASS 3/3. Existing RPC consumer configure/build of rpc_consumer and x402_json_consumer; installed targeted 13/13 PASS, session 2e0ce8c8-d729-4f6d-9793-cfd1e3c5cdef exit 0. RPC profile negative test initially assumed specific first disabled target; corrected to match exact diagnostic for any manifest-declared RPC target, extended missing-prefix rejection to X402Json-only consumer. First invocation with relative prefix failed at package discovery, corrected absolute path; python3 tests/rpc_profile_negative.py build/p02-rpc /opt/genyleap/onchain-base-sdk/build/p02-rpc-prefix /usr/bin/clang++-23 PASS. No full combined profile, leak-enabled sanitizer, automated formatter or production provider qualification claim.

Full Clang 23 RPC profile: cmake -S . -B build/p02-rpc; cmake --build build/p02-rpc --parallel 1; ctest --test-dir build/p02-rpc --output-on-failure --no-tests=error PASS 104/104 (2.55 s); python3 scripts/check-build-architecture.py architecture.json build/p02-rpc --config Debug --profile rpc and python3 tests/architecture_negative.py build/p02-rpc --profile rpc PASS, session d76a28c9-4411-4a6d-8d02-6f664ed4be89 exit 0. Pre-existing attribution aggregate initializer warning observed, no new source warning recorded. Installed X402Json-only 3/3 and installed RPC/X402Json 13/13 PASS. No system install.

## 2026-12-13 — Canonical Base64 and passive HTTP 402 projection (ADR-0076)

V3 additive Base64 and X402Http at SDK base 3885327befbc6e5bf21d14d6f7b67e7ee4e78778. References RFC 4648 and pinned x402 HTTP spec 5a7491165101cfeb52125fed3e7dd364978ed236. Default Base64 has no third-party dependencies; X402Http is opt-in via existing JSON provider profile. Strict canonical padded standard alphabet, size budgets, case-insensitive HTTP field matching, duplicate rejection, caller-provided parsed status/headers. Existing message Transport unchanged. GCC 16.2 neutral configure (cmake -S . -B build/p09-gcc16-neutral), full build (cmake --build build/p09-gcc16-neutral --parallel 1), ctest --test-dir build/p09-gcc16-neutral --output-on-failure --no-tests=error PASS 71/71; actual graph (python3 scripts/check-build-architecture.py architecture.json build/p09-gcc16-neutral --config Debug), negative graph (python3 tests/architecture_negative.py build/p09-gcc16-neutral), local install (cmake --install build/p09-gcc16-neutral --prefix build/p09-gcc16-prefix), independent ordinary consumer configure/build (cmake -S tests/consumer -B build/p09-gcc16-consumer; cmake --build build/p09-gcc16-consumer --target onchain_base64_consumer --parallel 1) and ctest --test-dir build/p09-gcc16-consumer -R '^installed\\.base64\\.' --output-on-failure --no-tests=error PASS 3/3; session 4ddb21df-6158-470f-b371-9a6bb09aa13f exit 0. Clang 23 RPC profile configure (cmake -S . -B build/p02-rpc), full build (cmake --build build/p02-rpc --parallel 1), ctest --test-dir build/p02-rpc --output-on-failure --no-tests=error PASS 110/110; actual graph (python3 scripts/check-build-architecture.py architecture.json build/p02-rpc --config Debug --profile rpc) and negative (python3 tests/architecture_negative.py build/p02-rpc --profile rpc) PASS. Local install (cmake --install build/p02-rpc --prefix build/p02-rpc-prefix), standalone X402Http-only consumer configure with Clang 23, Ninja Debug, explicit installed package and Boost prefix /usr, cmake --build build/p07-x402-http-consumer --parallel 1 and ctest --test-dir build/p07-x402-http-consumer --output-on-failure --no-tests=error PASS 3/3; session 0a170e02-9817-4476-8f29-48c85fd31407 exit 0. Clang instrumented configure (cmake -S . -B build/p03-rpc-sanitizer), target build (cmake --build build/p03-rpc-sanitizer --target onchain_base64_tests onchain_x402_http_tests --parallel 1), ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build/p03-rpc-sanitizer -R '^(base64\\.|payment\\.x402\\.http\\.)' --output-on-failure --no-tests=error PASS 6/6; session 2891af0f-9c4e-4a58-87d0-aafd6282fe34 exit 0. GCC combined-profile configure (cmake -S . -B build/p09-gcc16-combined), target build (cmake --build build/p09-gcc16-combined --target onchain_base64_tests onchain_x402_http_tests --parallel 1), ctest --test-dir build/p09-gcc16-combined -R '^(base64\\.|payment\\.x402\\.http\\.)' --output-on-failure --no-tests=error PASS 6/6; session c6b791a4-15ef-4efd-9778-035ee51a9bee exit 0. RPC profile negative, lexical graph, pinned knowledge contract and diff check PASS. Full combined profile, complete installed suites, automated formatter, leak-enabled diagnostics and non-Linux targets not verified in this increment. No raw HTTP parser, HTTP network adapter, signing, settlement or production acceptance.

## 2026-12-13 — Independent HTTP exchange contract (ADR-0077)

V3 additive HTTP module and package component at SDK base 9b7cc350b15c9ee195f2854994778f34f4ab5de8. Provider-neutral owning GET/POST request and final response, separate from body-only Transport; preserve status and individual initial header occurrences. Existing RPC/HTTPS implementation unchanged. Initial GCC and Clang builds failed because the implementation lacked a direct chrono header for time-point comparison (sessions 69f0463f-e344-41fe-a9dd-eb67b3bb7fe5 and ad990e63-b1b0-4453-a6e3-140738ccd09b, exit 1); corrected direct standard headers and reran builds. GCC 16.2 neutral configure (cmake -S . -B build/p09-gcc16-neutral), full build (cmake --build build/p09-gcc16-neutral --parallel 1), ctest --test-dir build/p09-gcc16-neutral --output-on-failure --no-tests=error PASS 75/75; actual graph (python3 scripts/check-build-architecture.py architecture.json build/p09-gcc16-neutral --config Debug) and negative graph (python3 tests/architecture_negative.py build/p09-gcc16-neutral) PASS. Local install (cmake --install build/p09-gcc16-neutral --prefix build/p09-gcc16-prefix), ordinary consumer configure/build (cmake -S tests/consumer -B build/p09-gcc16-consumer; cmake --build build/p09-gcc16-consumer --target onchain_http_consumer --parallel 1) and ctest --test-dir build/p09-gcc16-consumer -R '^installed\\.transport\\.http\\.' --output-on-failure --no-tests=error PASS 4/4, session 82151763-4e96-4242-b9fb-429c0c0b6627 exit 0. Clang instrumented configure (cmake -S . -B build/p03-rpc-sanitizer), target build (cmake --build build/p03-rpc-sanitizer --target onchain_http_tests --parallel 1), ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build/p03-rpc-sanitizer -R '^transport\\.http\\.' --output-on-failure --no-tests=error PASS 4/4, session 8340db4f-8caf-4568-bc4d-92b4e97d6543 exit 0. Clang 23 RPC configure (cmake -S . -B build/p02-rpc), full build (cmake --build build/p02-rpc --parallel 1), ctest --test-dir build/p02-rpc --output-on-failure --no-tests=error PASS 114/114; actual graph (python3 scripts/check-build-architecture.py architecture.json build/p02-rpc --config Debug --profile rpc) and negative graph (python3 tests/architecture_negative.py build/p02-rpc --profile rpc) PASS, session 58d0f047-4177-47c6-acaf-bf66522972d2 exit 0. Lexical graph, pinned knowledge contract and diff check PASS. No concrete HTTP network adapter or x402 bridge, no live network verification or payment. Complete combined optional profile, full installed suite, formatter, leak-enabled sanitizer and non-Linux platform verification not performed.

## 2026-12-13 — Typed HTTP response-to-x402 projection (ADR-0078)

V3 additive typed response overload and import/link edge at SDK base 0cd7542a8e93794dd4ebe2b4340edd1929840abb. Preserve existing raw Header API; project owning Http Response's initial fields into fixed-size bounded borrowed views and delegate to existing validator. No body fallback, no origin authentication or payment. Clang 23 RPC configure (cmake -S . -B build/p02-rpc), full build (cmake --build build/p02-rpc --parallel 1), ctest --test-dir build/p02-rpc --output-on-failure --no-tests=error PASS 115/115; actual graph (python3 scripts/check-build-architecture.py architecture.json build/p02-rpc --config Debug --profile rpc) and negative graph (python3 tests/architecture_negative.py build/p02-rpc --profile rpc) PASS. Local install (cmake --install build/p02-rpc --prefix build/p02-rpc-prefix), installed X402Http-only configure (cmake -S tests/consumer/x402-http -B build/p07-x402-http-consumer), build (cmake --build build/p07-x402-http-consumer --parallel 1), ctest --test-dir build/p07-x402-http-consumer --output-on-failure --no-tests=error PASS 4/4; session 1dd7279f-5bc2-45c2-8339-c82e9adb8c92 exit 0. RPC/JSON profile negative (python3 tests/rpc_profile_negative.py build/p02-rpc /opt/genyleap/onchain-base-sdk/build/p02-rpc-prefix /usr/bin/clang++-23), lexical graph, pinned knowledge contract and git diff --check PASS. Concurrent process limit temporarily prevented starting GCC; no other project's process was interrupted. GCC combined and targeted Clang ASan/UBSan sequential verification session cea17d9f-cff2-47f1-a836-36945af05535 launched after Clang/installed completion; observe final results before claiming them.

GCC 16.2 combined-profile configure (cmake -S . -B build/p09-gcc16-combined), targeted build (cmake --build build/p09-gcc16-combined --target onchain_x402_http_tests --parallel 1), ctest --test-dir build/p09-gcc16-combined -R '^payment\\.x402\\.http\\.' --output-on-failure --no-tests=error PASS 4/4. Clang 23 instrumented configure (cmake -S . -B build/p03-rpc-sanitizer), targeted build (cmake --build build/p03-rpc-sanitizer --target onchain_x402_http_tests --parallel 1), ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build/p03-rpc-sanitizer -R '^payment\\.x402\\.http\\.' --output-on-failure --no-tests=error PASS 4/4; sequential session cea17d9f-cff2-47f1-a836-36945af05535 exit 0. Full neutral and full combined profile, formatter, leak-enabled sanitizer and non-Linux platform verification not rerun in this increment. No new concrete network adapter, authenticated network traffic, signature or payment.

## 2026-12-13 — Shared private HTTPS engine and HTTP adapter (ADR-0079)

V3 additive public adapter and private engine refactoring at base 62ab47292438a2ce82e7373a921e23072f260a97. Clang 23 combined RPC/HTTPS/WSS configured tree: `cmake -S . -B build/p02-https`; `cmake --build build/p02-https --target onchain_https_tests onchain_rpc_https_tests --parallel 1`; `ctest --test-dir build/p02-https -R '^(https\.|rpc\.https\.)' --output-on-failure --no-tests=error` PASS 14/14 (12.09 s), session 51f33dbd-53be-4b78-8c34-19fd391e3f8b exit 0. Full Clang graph not verified: initial profile argument used unsupported comma separation; corrected `--profile rpc --profile https --profile rpc_https --profile wss --profile rpc_wss` reports missing compiler scan for onchain_base64 in targeted tree. Do not infer a full-profile pass. GCC 16.2 existing neutral tree temporarily configured for HTTPS-only optional profile (`cmake -S . -B build/p09-gcc16-neutral -DONCHAIN_ENABLE_EXPERIMENTAL_HTTPS=ON -DONCHAIN_HTTPS_BOOST_PREFIX=/usr -DONCHAIN_HTTPS_OPENSSL_PREFIX=/usr`), full build `cmake --build build/p09-gcc16-neutral --parallel 1`, full CTest `ctest --test-dir build/p09-gcc16-neutral --output-on-failure --no-tests=error` PASS 84/84; actual graph `python3 scripts/check-build-architecture.py architecture.json build/p09-gcc16-neutral --config Debug --profile https` and negative graph `python3 tests/architecture_negative.py build/p09-gcc16-neutral --profile https` PASS. Local install to build/p07-gcc16-https-prefix and standalone Https-only consumer configure PASS; session caf24752-04dc-4de4-85a0-8bf77d562633 active for installed consumer build/test and restoration of neutral configuration; inspect final status before claiming. No new system dependencies. Lexical graph and pinned knowledge contract PASS. Explicit-length/bodyless HTTP profile; parsed duplicate occurrences preserved, provider groups same names. No live public traffic or payment.

GCC 16.2 installed Https-only consumer configure/build succeeded but first run 0/9 failed at loader startup because the local build lacked GCC 16.2 runtime RPATH (GLIBCXX_3.4.35 not found; session caf24752-04dc-4de4-85a0-8bf77d562633 exit 8). Existing GCC neutral cache uses /opt/gcc-16.2.0/lib64; corrected only this consumer build with `cmake -S tests/consumer/https -B build/p07-gcc16-https-consumer -DCMAKE_BUILD_RPATH=/opt/gcc-16.2.0/lib64`, `cmake --build build/p07-gcc16-https-consumer --parallel 1`, `ctest --test-dir build/p07-gcc16-https-consumer --output-on-failure --no-tests=error` PASS 9/9 (12.20 s). Restored neutral configuration using `cmake -S . -B build/p09-gcc16-neutral -DONCHAIN_ENABLE_EXPERIMENTAL_HTTPS=OFF -DONCHAIN_HTTPS_BOOST_PREFIX= -DONCHAIN_HTTPS_OPENSSL_PREFIX=` PASS. Session 28b594e9-3386-4511-8095-5ad28dde0058 exit 0. No source workaround or system runtime changes. Full Clang combined suite/graph, ASan/UBSan and leak-enabled tests of changed HTTPS engine, new adapter DNS-specific fixture, formatter, non-Linux qualification, and end-to-end TLS-to-X402 decoding not verified in this increment. No public traffic, signer, payment or production qualification.

## 2026-12-13 — Local authenticated x402 HTTPS projection (ADR-0080)

V3 integration tests and installed consumer, base a908a14a1ebdc98bf56b2f64b0de47a5bc6d2763. No production implementation changes. Shared pinned PaymentRequired fixture, local numeric and resolved-localhost TLS, duplicate/missing header and policy rejection, wrong hostname before write, response ownership after teardown. Clang 23 RPC+HTTPS configure (cmake -S . -B build/p02-rpc -DONCHAIN_ENABLE_EXPERIMENTAL_HTTPS=ON -DONCHAIN_HTTPS_BOOST_PREFIX=/usr -DONCHAIN_HTTPS_OPENSSL_PREFIX=/usr), full build (cmake --build build/p02-rpc --parallel 1), ctest --test-dir build/p02-rpc --output-on-failure --no-tests=error PASS 132/132; actual graph (python3 scripts/check-build-architecture.py architecture.json build/p02-rpc --config Debug --profile rpc --profile https --profile rpc_https) and negative graph (python3 tests/architecture_negative.py build/p02-rpc --profile rpc --profile https --profile rpc_https) PASS. Install to build/p07-x402-https-prefix and independent consumer configure using tests/consumer/x402-https, build/p07-x402-https-consumer, Ninja Debug Clang 23 and explicit Boost.JSON, HTTPS Boost/OpenSSL prefixes /usr; cmake --build build/p07-x402-https-consumer --parallel 1; ctest --test-dir build/p07-x402-https-consumer --output-on-failure --no-tests=error PASS 3/3, session 340b1c4f-3654-45d1-a508-6fa861fcb591 exit 0. Clang 23 instrumented build/p03-rpc-sanitizer temporarily enabled HTTPS with same explicit prefixes; cmake --build build/p03-rpc-sanitizer --target onchain_https_tests onchain_rpc_https_tests onchain_x402_https_tests onchain_x402_http_tests --parallel 1; ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build/p03-rpc-sanitizer -R '^(https\\.|rpc\\.https\\.|payment\\.x402\\.(https|http)\\.)' --output-on-failure --no-tests=error PASS 21/21 (22.24 s), session fc8a043e-14e2-485d-a746-ca4a686ad249 exit 0. Both build caches restored to RPC-only (HTTPS OFF, explicit HTTPS prefixes cleared). Lexical graph, pinned knowledge contract, diff check PASS. GCC integration fixture, full all-optional profile, leak-enabled/TSan diagnostics and non-Linux qualification not run; no production origin/resource binding, deployed token verification, signature, facilitator, payment or release acceptance.

## 2026-12-13 — Passive EIP-3009 preparation (ADR-0081)

GCC 16.2 neutral full build and CTest 78/78; actual and negative graph checks PASS; installed authorization consumer 3/3, session 2948164a-fbde-4315-9629-c9d0b8d81f66 exit 0. Clang 23 ASan/UBSan targeted authorization 3/3, session 6f01fe04-e503-4cb4-b9fd-9b852da7be40 exit 0 (detect_leaks=0). Lexical graph, pinned knowledge contract and diff check PASS. Exact commands: cmake -S . -B build/p09-gcc16-neutral; cmake --build build/p09-gcc16-neutral --parallel 1; ctest --test-dir build/p09-gcc16-neutral --output-on-failure --no-tests=error; python3 scripts/check-build-architecture.py architecture.json build/p09-gcc16-neutral --config Debug; python3 tests/architecture_negative.py build/p09-gcc16-neutral; cmake --install build/p09-gcc16-neutral --prefix build/p09-gcc16-prefix; cmake -S tests/consumer -B build/p09-gcc16-consumer; cmake --build build/p09-gcc16-consumer --target onchain_x402_authorization_consumer --parallel 1; ctest --test-dir build/p09-gcc16-consumer -R '^installed\.payment\.x402\.authorization\.' --output-on-failure --no-tests=error. Sanitizer: cmake -S . -B build/p03-rpc-sanitizer; cmake --build build/p03-rpc-sanitizer --target onchain_x402_authorization_tests --parallel 1; ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build/p03-rpc-sanitizer -R '^payment\.x402\.authorization\.' --output-on-failure --no-tests=error. Full optional profiles, formatter, leak-enabled/TSan and non-Linux not verified. No digest, signing, approval, nonce uniqueness or chain observation established.

## 2026-12-13 — Passive EIP-712 authorization digest (ADR-0082)

V3 additive default module and component at base facf922834173ccb5270c6d4e6813548160405cd. No signer, approval or payment. Independent synthetic vector checked against the existing EthashKeccak provider; Python Crypto package unavailable, so a standalone reference Keccak-f calculation in the local analysis environment was checked against known empty/abc and ERC-3009 domain/transfer type hashes. No package installed and no reference implementation added to SDK. GCC 16.2 neutral configure/build (cmake -S . -B build/p09-gcc16-neutral; cmake --build build/p09-gcc16-neutral --parallel 1), ctest --test-dir build/p09-gcc16-neutral --output-on-failure --no-tests=error PASS 80/80; actual graph (python3 scripts/check-build-architecture.py architecture.json build/p09-gcc16-neutral --config Debug) and negative graph (python3 tests/architecture_negative.py build/p09-gcc16-neutral) PASS. Install to build/p09-gcc16-prefix, cmake -S tests/consumer -B build/p09-gcc16-consumer; cmake --build build/p09-gcc16-consumer --target onchain_x402_digest_consumer --parallel 1; ctest --test-dir build/p09-gcc16-consumer -R '^installed\\.payment\\.x402\\.digest\\.' --output-on-failure --no-tests=error PASS 2/2; session d153aa61-3a9b-42e8-9dde-11f5037e8ebd exit 0. Temporarily enabled Keccak in same neutral tree (cmake -S . -B build/p09-gcc16-neutral -DONCHAIN_ENABLE_EXPERIMENTAL_KECCAK=ON -DONCHAIN_KECCAK_PREFIX=/opt/genyleap/onchain-base-sdk/build/ethash-v1.1.0-prefix); full build and CTest PASS 82/82, actual/negative graph with --profile keccak PASS, install to build/p07-digest-keccak-prefix and independent tests/consumer/keccak configure with GCC 16.2, explicit provider prefix and local GCC runtime RPATH, build target onchain_x402_digest_keccak_consumer and ctest --test-dir build/p07-digest-keccak-consumer -R '^installed\\.payment\\.x402\\.digest\\.keccak$' --output-on-failure --no-tests=error PASS 1/1. Restored neutral Keccak OFF and prefix cleared, session 1fb5dadc-67da-445c-8a79-9fc688abbc17 exit 0. Clang 23 RPC sanitizer tree temporarily enabled Keccak with same prefix, cmake --build build/p03-rpc-sanitizer --target onchain_x402_digest_tests onchain_x402_digest_keccak_tests --parallel 1; ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build/p03-rpc-sanitizer -R '^payment\\.x402\\.digest\\.' --output-on-failure --no-tests=error PASS 3/3, Keccak OFF and prefix cleared afterward; session 5f2b293a-afc6-4f86-81c2-4bd45507a394 exit 0. Lexical graph, pinned knowledge contract and diff check PASS. Full combined optional suite, full installed suites, formatter, leak-enabled and TSan tests, non-Linux qualification not verified. Digest does not bind resource identity or independent policy, and is not approval or evidence of current deployed domain/nonce state. No real payment or signing.

## 2026-12-13 — Explicit local authorization review and approval (ADR-0083)

V3 additive default module/component at base 70d08bfb7625b9fc0c2fa7e8bbf29dc471c69645. GCC 16.2 neutral configure/build: cmake -S . -B build/p09-gcc16-neutral; cmake --build build/p09-gcc16-neutral --parallel 1; ctest --test-dir build/p09-gcc16-neutral --output-on-failure --no-tests=error PASS 83/83. Actual graph (python3 scripts/check-build-architecture.py architecture.json build/p09-gcc16-neutral --config Debug) and negative graph (python3 tests/architecture_negative.py build/p09-gcc16-neutral) PASS. Install (cmake --install build/p09-gcc16-neutral --prefix build/p09-gcc16-prefix), independent existing consumer configure (cmake -S tests/consumer -B build/p09-gcc16-consumer), build target onchain_x402_approval_consumer with --parallel 1; ctest --test-dir build/p09-gcc16-consumer -R '^installed\\.payment\\.x402\\.approval\\.' --output-on-failure --no-tests=error PASS 3/3, session 437056de-066e-44a1-b6ef-cd55b67dd413 exit 0. Clang 23 RPC sanitizer configure cmake -S . -B build/p03-rpc-sanitizer, build target onchain_x402_approval_tests --parallel 1; ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build/p03-rpc-sanitizer -R '^payment\\.x402\\.approval\\.' --output-on-failure --no-tests=error PASS 3/3, session d19e2b2b-dc52-4c7f-83e0-31b9e63cbfcb exit 0. Lexical architecture, pinned knowledge contract and diff check PASS. Synthetic provider tests exercise contract only, not actual crypto; real Keccak digest verified in prior increment. No live chain evidence, human identity authentication, signer, or payment. Full optional profile, real-provider approval integration, formatter, leak-enabled/TSan and non-Linux qualification not run.

## 2026-12-13 — Real-provider authorization approval qualification (ADR-0084)

V3 integration-only change at base 68a4b562a4d455c7f88c70d8b551166cfca77176. No production API or implementation change. Reuse synthetic digest vector from ADR-0082 and existing EthashKeccak provider; test review, explicit approval, current policy, two resources with identical EIP-712 digest, mismatched deployed domain, changed nonce status and backdate expiry. GCC 16.2 neutral tree temporarily enabled Keccak: cmake -S . -B build/p09-gcc16-neutral -DONCHAIN_ENABLE_EXPERIMENTAL_KECCAK=ON -DONCHAIN_KECCAK_PREFIX=/opt/genyleap/onchain-base-sdk/build/ethash-v1.1.0-prefix; cmake --build build/p09-gcc16-neutral --parallel 1; ctest --test-dir build/p09-gcc16-neutral --output-on-failure --no-tests=error PASS 86/86; actual graph (python3 scripts/check-build-architecture.py architecture.json build/p09-gcc16-neutral --config Debug --profile keccak) and negative graph (python3 tests/architecture_negative.py build/p09-gcc16-neutral --profile keccak) PASS; cmake --install build/p09-gcc16-neutral --prefix build/p07-digest-keccak-prefix PASS. Initial complete installed consumer build exposed an existing missing Transaction and TransactionSigning link edge in the legacy Keccak test (session 31393bbe-9372-46b8-bdee-7617cab44de7 exit 1). Corrected consumer's target dependencies to match its imports and existing in-tree target; cmake -S tests/consumer/keccak -B build/p07-digest-keccak-consumer; cmake --build build/p07-digest-keccak-consumer --parallel 1; ctest --test-dir build/p07-digest-keccak-consumer --output-on-failure --no-tests=error PASS 3/3; restored neutral configuration with Keccak OFF and prefix cleared, session 8e85cb81-a7a9-4302-901d-211cb91e3842 exit 0. Clang 23 RPC sanitizer temporarily enabled same Keccak prefix, cmake --build build/p03-rpc-sanitizer --target onchain_x402_digest_keccak_tests onchain_x402_approval_tests --parallel 1; ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build/p03-rpc-sanitizer -R '^(payment\\.x402\\.approval\\.|payment\\.x402\\.digest\\.keccak$)' --output-on-failure --no-tests=error PASS 5/5; restored Keccak OFF, session 5ace2efe-d6ac-4832-8af4-51ef40ecf71b exit 0. Lexical architecture, pinned knowledge contract and diff check PASS. Full optional profiles, leak-enabled/TSan, formatter and non-Linux qualification not run. No signature verification implementation, live chain evidence, key custody, signing or payment.

## 2026-12-13 — Passive typed-data signature verification (ADR-0085)

V3 additive default component at base 506b75f0dc7ead837a17980d4246ba857ed667c0. GCC 16.2 neutral configure/build: cmake -S . -B build/p09-gcc16-neutral; cmake --build build/p09-gcc16-neutral --parallel 1; ctest --test-dir build/p09-gcc16-neutral --output-on-failure --no-tests=error PASS 84/84. Actual graph (python3 scripts/check-build-architecture.py architecture.json build/p09-gcc16-neutral --config Debug), negative graph (python3 tests/architecture_negative.py build/p09-gcc16-neutral) and lexical graph PASS. Install to build/p09-gcc16-prefix; cmake -S tests/consumer -B build/p09-gcc16-consumer; cmake --build build/p09-gcc16-consumer --target onchain_x402_approval_consumer --parallel 1; ctest --test-dir build/p09-gcc16-consumer -R '^installed\.payment\.x402\.approval\.' --output-on-failure --no-tests=error PASS 4/4; session 5f4848d9-86b6-4740-999a-2e8a2bb782d1 exit 0. Clang 23 RPC sanitizer configure/build: cmake -S . -B build/p03-rpc-sanitizer; cmake --build build/p03-rpc-sanitizer --target onchain_x402_approval_tests --parallel 1; ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build/p03-rpc-sanitizer -R '^payment\.x402\.approval\.' --output-on-failure --no-tests=error PASS 4/4; session c41cc549-5a76-4dfd-8665-d74eb77da5a7 exit 0. Synthetic provider checks only; real-provider end-to-end verification of the supplied typed-data signature, full optional profiles, formatter, leak-enabled/TSan and non-Linux qualification not run. No signer invocation, key material, live chain observation, payment or settlement.

## 2026-12-13 — Real-provider x402 signature verification qualification (ADR-0086)

V3 optional integration-only change at base 1fd7cff6f1cca940c93e3ee296b9b059c042b90a. Independent offline fixture generated in the local analysis environment using a standalone Keccak-f reference checked against empty/abc and the previous ADR-0082 domain/digest values, plus installed Python cryptography ECDSA with an ephemeral disposable secp256k1 key. ECDSA verification and normalized parity independently checked; no private key exported or retained, no live signing, network, deployed token or payment. Fixture has fictional token and recipient, expired Unix timestamps. Only public test constants are committed. Existing EthashKeccak and Secp256k1Recovery verify the approved digest; wrong parity, changed amount, resource, nonce observation and stale observation reject. No production API or implementation change. GCC 16.2 full neutral tree temporarily configured with ONCHAIN_ENABLE_EXPERIMENTAL_KECCAK=ON, ONCHAIN_KECCAK_PREFIX=/opt/genyleap/onchain-base-sdk/build/ethash-v1.1.0-prefix, ONCHAIN_ENABLE_EXPERIMENTAL_SECP256K1=ON, ONCHAIN_SECP_PREFIX=/opt/genyleap/onchain-base-sdk/build/secp256k1-v0.8.0-prefix; cmake --build build/p09-gcc16-neutral --parallel 1; ctest --test-dir build/p09-gcc16-neutral --output-on-failure --no-tests=error PASS 91/91; actual and negative graph PASS with --profile keccak --profile secp256k1 --profile x402_crypto. Install to build/p07-digest-keccak-prefix PASS. Initial installed consumer configure failed because the command mistakenly supplied OnchainBaseSdk_SECP_PREFIX rather than OnchainBaseSdk_SECP256K1_PREFIX; session c4221e15-8fad-4a12-922b-b86184260271 exit 1 after all in-tree tests/graph/install passed. Corrected the consumer cache with the documented prefix variable, no production workaround: cmake -S tests/consumer/crypto -B build/p07-x402-crypto-consumer -DOnchainBaseSdk_SECP256K1_PREFIX=/opt/genyleap/onchain-base-sdk/build/secp256k1-v0.8.0-prefix -UOnchainBaseSdk_SECP_PREFIX; cmake --build build/p07-x402-crypto-consumer --target onchain_x402_verification_crypto_consumer --parallel 1; ctest --test-dir build/p07-x402-crypto-consumer -R '^installed\.payment\.x402\.verification\.crypto\.' --output-on-failure --no-tests=error PASS 3/3; session 82156469-5f69-4ca2-a662-830ed99159ee exit 0. Clang 23 RPC sanitizer tree temporarily enabled both providers with identical explicit prefixes; cmake --build build/p03-rpc-sanitizer --target onchain_x402_verification_crypto_tests --parallel 1; ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build/p03-rpc-sanitizer -R '^payment\.x402\.verification\.crypto\.' --output-on-failure --no-tests=error PASS 3/3; session 69c5248d-4204-460f-8506-7632b44cbe59 exit 0. Both build caches restored to previous provider-disabled configurations. Existing provider C archives reused; their internals were not independently sanitizer-instrumented for this run. Added combined x402_crypto graph profile and updated existing security script's graph arguments, no hosted CI run. Full optional combined suite, complete installed crypto consumer suite, provider provenance, leak-enabled/TSan, formatter and non-Linux verification remain open. No live chain observation, resource delivery or settlement.

## 2026-12-13 — Passive settlement report decoding (ADR-0087)

V3 additive API in existing optional X402Json component, base 6579d08d09876d8fd5572e6df14a4adeb58cf9d4. Pinned core spec revision 5a7491165101cfeb52125fed3e7dd364978ed236, blob 7f324a6d9af1a2403387dc64e65ad9555d2dd1fc, sections 5.2, 5.3 and 9. No new dependency or provider. Both initial Clang 23 builds compiled the implementation but failed the consumer test due to missing direct <optional> include (sessions a4904bd3-a0f6-4ed9-95ba-c22566e97342 and 1464408a-1fde-491d-8fc8-34c5318f2152, exit 1). Added the direct include and reran build from the failed stage. cmake -S . -B build/p02-rpc; cmake --build build/p02-rpc --parallel 1; ctest --test-dir build/p02-rpc --output-on-failure --no-tests=error PASS 126/126. Actual graph (python3 scripts/check-build-architecture.py architecture.json build/p02-rpc --config Debug --profile rpc) and negative graph (python3 tests/architecture_negative.py build/p02-rpc --profile rpc) PASS. Install to build/p02-rpc-prefix; configure standalone tests/consumer/x402-json in build/p07-settlement-json-consumer with Ninja, Debug, Clang 23, explicit installed prefix and OnchainBaseSdk_BOOST_JSON_PREFIX=/usr; cmake --build build/p07-settlement-json-consumer --parallel 1; ctest --test-dir build/p07-settlement-json-consumer --output-on-failure --no-tests=error PASS 5/5. RPC disabled-profile and missing-prefix negative checks PASS via python3 tests/rpc_profile_negative.py build/p02-rpc /opt/genyleap/onchain-base-sdk/build/p02-rpc-prefix /usr/bin/clang++-23. Session a55a7fec-3f01-4ee0-84b0-fe4c18fef0a2 exit 0. Clang 23 sanitizer: cmake -S . -B build/p03-rpc-sanitizer; cmake --build build/p03-rpc-sanitizer --target onchain_x402_json_tests onchain_x402_http_tests --parallel 1; ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build/p03-rpc-sanitizer -R '^payment\.x402\.(json|http)\.' --output-on-failure --no-tests=error PASS 9/9, session 2b11c935-c012-43a8-a859-30a594e54137 exit 0. Lexical graph, pinned knowledge contract and diff check PASS. GCC, full installed RPC suite, full optional combination, provider-internal instrumentation, formatter, leak-enabled/TSan and non-Linux qualification not run. No full engineering-authority compliance audit or live settlement claim.

## 2026-12-13 — Passive PAYMENT-RESPONSE projection (ADR-0088)

V3 additive API and shared private header-selection/projection refactor in existing optional X402Http component, base 809f7005292a520a92f72f379853680071765bb8. Pinned x402 HTTP transport spec revision 5a7491165101cfeb52125fed3e7dd364978ed236, blob fc720582dc2e7697997e8129680260081ba494fe. Clang 23.1.6 RPC-only configuration: cmake -S . -B build/p02-rpc; cmake --build build/p02-rpc --parallel 1; ctest --test-dir build/p02-rpc --output-on-failure --no-tests=error PASS 129/129. Actual graph (python3 scripts/check-build-architecture.py architecture.json build/p02-rpc --config Debug --profile rpc) and negative graph (python3 tests/architecture_negative.py build/p02-rpc --profile rpc) PASS. Install to build/p02-rpc-prefix and independent tests/consumer/x402-http configure in build/p07-settlement-http-consumer using Ninja, Debug, /usr/bin/clang++-23, CMAKE_PREFIX_PATH=/opt/genyleap/onchain-base-sdk/build/p02-rpc-prefix and OnchainBaseSdk_BOOST_JSON_PREFIX=/usr. Build --parallel 1 and ctest --test-dir build/p07-settlement-http-consumer --output-on-failure --no-tests=error PASS 7/7, session 12de892c-2e38-4499-90e7-6d4c316b352a exit 0. Clang RPC sanitizer: cmake -S . -B build/p03-rpc-sanitizer; cmake --build build/p03-rpc-sanitizer --target onchain_x402_http_tests onchain_x402_json_tests --parallel 1; ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build/p03-rpc-sanitizer -R '^payment\.x402\.(http|json)\.' --output-on-failure --no-tests=error PASS 12/12, session d7f04a9d-2752-4ecc-a942-106ce3365b4e exit 0. Lexical architecture, pinned knowledge contract and diff check PASS. New tests cover pinned success header, 402 pending/failure, 500 with reported success retained for reconciliation, duplicate/missing header, noncanonical/combined Base64, limits, nested policy error and owning HTTP projection. No new dependency, signer or network action. GCC, real HTTPS integration for settlement header, all-optional profiles, leak-enabled/TSan, automated formatting, non-Linux qualification and complete engineering-authority audit not verified.

## 2026-12-13 — Passive PaymentPayload matching (ADR-0089)

V3 additive API in existing optional X402Json at base 0e0e01046849f7e6b90e2cf59ae8793f5c372bbb. Pinned x402 V2 spec 5a7491165101cfeb52125fed3e7dd364978ed236, exact EVM blob cda2ed42b0169e8db05969c193a8012f74fb0b20. Reuse existing bounded parser and option validator. Synthetic structural test signature, not authenticated or usable payment evidence. Clang 23 RPC: cmake -S . -B build/p02-rpc; cmake --build build/p02-rpc --parallel 1; ctest --test-dir build/p02-rpc --output-on-failure --no-tests=error PASS 131/131; actual graph (python3 scripts/check-build-architecture.py architecture.json build/p02-rpc --config Debug --profile rpc) and negative graph (python3 tests/architecture_negative.py build/p02-rpc --profile rpc) PASS. Install to build/p02-rpc-prefix; cmake -S tests/consumer/x402-json -B build/p07-settlement-json-consumer; build --parallel 1 and ctest --test-dir build/p07-settlement-json-consumer --output-on-failure --no-tests=error PASS 7/7, session da6c7e2e-18fa-4a13-951b-66e027057112 exit 0. Initial sanitizer launch blocked by two-process server capacity; retried after normal build finished, without interrupting another project. Clang 23 sanitizer: cmake -S . -B build/p03-rpc-sanitizer; cmake --build build/p03-rpc-sanitizer --target onchain_x402_json_tests onchain_x402_http_tests --parallel 1; ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build/p03-rpc-sanitizer -R '^payment\.x402\.(json|http)\.' --output-on-failure --no-tests=error PASS 14/14, session 6faf94e4-c372-440a-b69d-7171cf6a8216 exit 0. Lexical architecture, pinned knowledge contract and diff check PASS. GCC, real-provider-to-payload integration, full combined optional profiles, formatter, full authority audit, leak-enabled/TSan and non-Linux qualification not verified. No live signing or settlement.

## 2026-12-13 — Typed passive payload matching (ADR-0090)

V3 additive opt-in X402Payload component at base d4c1eec73e4f7530b5425b67dd548bfd21264a22. Separate composition module preserves X402Json and X402Verification dependency directions. Recheck current approval using its existing owner before parsing; derive exact expected requirement and authorization fields from the immutable verified record, not independent caller-supplied signature text. Private temporary signature comparison representation only; no returned payload or signature, signing or request submission. Synthetic provider fixture (not cryptographic integration) exercises matching, changed parity, changed amount, changed block, stale observation and changed policy. Clang 23 RPC configure/build and full CTest PASS 133/133; actual and negative graph with --profile rpc PASS; install to build/p02-rpc-prefix and independent tests/consumer/x402-payload configure in build/p07-typed-payload-consumer, Ninja Debug /usr/bin/clang++-23, explicit installed prefix and OnchainBaseSdk_BOOST_JSON_PREFIX=/usr; build --parallel 1 and CTest PASS 2/2, session 72cf1d3f-cc5e-483a-a463-8458a84646d3 exit 0. Clang 23 ASan/UBSan configure build/p03-rpc-sanitizer, build target onchain_x402_payload_tests --parallel 1, ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build/p03-rpc-sanitizer -R '^payment\.x402\.payload\.' --output-on-failure --no-tests=error PASS 2/2, session 4c685e6d-9443-4820-821c-60660c999a3e exit 0. Lexical graph, pinned knowledge contract and diff check PASS. No GCC, concrete-provider payload integration, full optional suite, full authority audit, formatter, leak-enabled/TSan or non-Linux qualification. No live payment or settlement.

## 2026-12-13 — Real-provider typed payload qualification (ADR-0091)

V3 integration-only qualification at base 1646b603e5348afe1746ae48ff4cf1e22dc35238. Shared existing expired synthetic offline signature fixture with the verification regression; new combined RPC/Keccak/secp256k1 test exercises typed payload match, changed signature parity, changed nonce observation and stale observation. No production API or implementation change. Clang 23 RPC tree temporarily enabled existing Keccak and secp256k1 providers using explicit local prefixes; full build --parallel 1 and CTest PASS 142/142. Actual and negative architecture checks PASS with profiles rpc, keccak, secp256k1, x402_crypto and x402_payload_crypto. Install to build/p02-rpc-prefix and independent tests/consumer/x402-payload-crypto configure in build/p07-payload-crypto-consumer with Ninja, Debug, /usr/bin/clang++-23 and explicit Boost.JSON, Keccak and secp256k1 prefixes; build and CTest PASS 2/2. Restored prior provider-disabled build configuration, session 1b4f8542-4c8d-4115-9ca8-d6e4b6fb0e22 exit 0. Clang 23 sanitizer tree temporarily enabled both existing providers, built onchain_x402_payload_crypto_tests and onchain_x402_verification_crypto_tests; ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build/p03-rpc-sanitizer -R '^payment\.x402\.(payload|verification)\.crypto\.' --output-on-failure --no-tests=error PASS 5/5. Restored prior provider-disabled configuration, session b27904a0-41e2-4971-806a-471b2bb2fc46 exit 0. Lexical graph, pinned knowledge contract and diff check PASS. GCC, full optional profiles, independent provider-internal instrumentation, formatter, full authority audit, leak-enabled/TSan and non-Linux qualification not run. No live chain, signing, submission or settlement.

## 2026-12-13 — Typed passive settlement reconciliation (ADR-0092)

V3 additive optional X402Settlement composition at base d63ac6232e3b898f222729c2216fea343c8c7abe. Uses existing VerifiedAuthorization, SettlementReport, event identities and BaseFinality. ERC-3009 AuthorizationUsed event and exclusive validity window reference: https://eips.ethereum.org/EIPS/eip-3009. Caller-attested decoded logs/receipt only; no raw RPC decoder or cryptographic inclusion proof. Clang 23 RPC configure/build, full CTest PASS 136/136; actual and negative architecture checks with --profile rpc PASS; installed package at build/p02-rpc-prefix, standalone tests/consumer/x402-settlement in build/p07-reconciliation-consumer with Ninja Debug /usr/bin/clang++-23 and explicit Boost.JSON prefix, build and CTest PASS 3/3; session d87604aa-7cdf-4cf4-acb0-c3b885d40f76 exit 0. Clang 23 sanitizer build/p03-rpc-sanitizer target onchain_x402_settlement_tests; ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build/p03-rpc-sanitizer -R '^payment\.x402\.settlement\.' --output-on-failure --no-tests=error PASS 3/3, session 70f84ec7-d68a-4725-84a5-7564709f56ed exit 0. Synthetic provider and receipt fixtures cover missing receipt, reverted, incomplete and matching events, contradictory remote status, transaction/amount/nonce mismatch, validity, repeated log index and unknown/safe/finalized/noncanonical classification. Explicit event count limit and extra selected-token event branches require additional boundary tests. No GCC, raw receipt/log parsing integration, live chain/test-chain, all optional profiles, formatter, full authority audit, leak-enabled/TSan or non-Linux verification. No signer, payment execution, retry or resource-delivery claim.

## 2026-12-13 — Settlement reconciliation identities and bounds (ADR-0093)

V3 public result refinement at base 562430018af797e8a7a2c2bc432c8c028b2d8a7a. Retain owning chain ID, optional reported transaction and optional observed block identity in all successful reconciliation results, including missing receipts, reverted receipts and noncanonical blocks. Original three status members remain in order. This changes the pre-release aggregate layout and structured-binding arity; rebuild consumers. The event budget accepts 128 and rejects 129 observations, rejects duplicate selected-token Transfer and AuthorizationUsed observations, and rejects invalid transaction/block identities and zero emitters even on unrelated-token observations. Initial normal and sanitizer builds failed in the new test because Event contains non-default-constructible Hash256 and Address values; corrected the test fixture to initialize a bounded vector from an existing valid event, without changing production value types (sessions 554ce651-2f25-4642-9226-9ef772c8514a and 29330472-1eeb-48ee-9bfe-5eb09cce7203 exit 1). Clang 23 RPC full build and CTest PASS 137/137, actual and negative architecture with --profile rpc PASS, install to build/p02-rpc-prefix and independent existing tests/consumer/x402-settlement in build/p07-reconciliation-consumer build/CTest PASS 4/4; session 843c47c5-d453-4ec6-908a-353770008064 exit 0. Clang 23 sanitizer build/p03-rpc-sanitizer target onchain_x402_settlement_tests; ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build/p03-rpc-sanitizer -R '^payment\.x402\.settlement\.' --output-on-failure --no-tests=error PASS 4/4, session 5851d712-f539-48b6-909a-8344afb3ec28 exit 0. GCC, raw receipt/log decoding, live test-chain, full optional combinations, formatting, leak-enabled/TSan, non-Linux and full engineering-authority audit remain open. No transaction submission or independent consensus proof.

## 2026-12-13 — Passive settlement receipt decoder (ADR-0094)

V3 additive existing X402Settlement API at base 05f57569ccab466599ca1412fd935586f03023ad. Bounded passive receipt and independently correlated block JSON decoder; use existing encoding::json parser, exact Base chain and expected transaction/token, preserve null receipt, match block hash/height and canonical uint64 timestamp; bound all receipt logs to 128, validate identity/order, reject removed=true or malformed flag, accept absent removed flag for receipt logs, validate topics and hex data, project exact selected-token Transfer and AuthorizationUsed ABI shapes. Topic constants independently calculated with offline Keccak reference checked against empty digest and known ERC-20 Transfer topic; ERC-3009 event declaration reference https://eips.ethereum.org/EIPS/eip-3009. Returned owning ReceiptObservation exposes lvalue-only borrowed view. No new provider, target or network operation. Clang 23 RPC configure/build and full CTest PASS 139/139; actual and negative architecture checks --profile rpc PASS; install to build/p02-rpc-prefix and standalone tests/consumer/x402-settlement build/CTest PASS 6/6, session 36f16a6f-9317-4b15-a9b5-ffd708e929b1 exit 0. Initial sanitizer launch blocked by two-session server capacity; retried after normal build. Clang 23 sanitizer build/p03-rpc-sanitizer target onchain_x402_settlement_tests; ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build/p03-rpc-sanitizer -R '^payment\.x402\.settlement\.' --output-on-failure --no-tests=error PASS 6/6, session 7217a4f3-75ad-4af0-9540-49806eccb8ca exit 0. Lexical architecture, pinned knowledge and diff checks PASS. Tests cover synthetic raw receipt to matched reconciliation, null/reverted, mismatched block, malformed time, removed/repeated logs, invalid indexed address padding, invalid event data and duplicate JSON keys. Direct raw decoder count-boundary and unrelated-event regression cases remain open; existing reconciliation bounds tested. GCC, full optional combinations, live RPC acquisition, test-chain, leak-enabled/TSan, formatting and non-Linux not verified. Complete manual engineering authority coverage not established; API_DESIGN and NAMESPACE_USAGE were consulted.

## 2026-12-13 — Settlement decoder bounds and correlated RPC qualification (ADR-0095)

V3 test-only integration at base 51884d6156f791a12778cd2e268072c3272f8ae5. Extend settlement fixture to exercise the raw all-log budget (128 accepted, 129 rejected), selected-token unknown and unrelated-token filtering, incomplete evidence after filtering, invalid unrelated log transaction/block identity, malformed hex data/topic and uint64 overflow, and invalid chain expectation. Exercise already-correlated JSON-RPC success envelopes through existing RpcCodec::decodeResponse into settlement::decodeReceipt and reconcile; wrong ID rejected, remote error remains distinct, null result remains absent. No production API, implementation or dependency change; test consumer explicitly requests RpcCodec. Clang 23 RPC full configure/build and CTest PASS 141/141, actual and negative architecture checks --profile rpc PASS, installed independent X402Settlement/RpcCodec consumer PASS 8/8, session 72b67ce9-5436-4125-bc00-ff9a3cae5d6d exit 0. Clang 23 sanitizer build/p03-rpc-sanitizer target onchain_x402_settlement_tests; ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build/p03-rpc-sanitizer -R '^payment\.x402\.settlement\.' --output-on-failure --no-tests=error PASS 8/8, session 99a787af-619f-4f9f-9d65-acd9f2e0de0f exit 0. Initial sanitizer start blocked by server process capacity, retried successfully after normal build. Lexical architecture, pinned knowledge contract and diff checks PASS. No live RPC, real local chain execution, GCC, full optional combinations, leak-enabled/TSan, formatting or non-Linux qualification. Full manual engineering-authority audit not established.

## 2026-12-13 — Loopback HTTPS and real-crypto settlement qualification (ADR-0096)

V3 test-only integration at base 8c17367639f4c05b127f61f8eeb2aa47efc001fc. Reuse the existing TLS fixture, extract its read-only receive helper, and compose the existing expired synthetic signature vector with actual EthashKeccak and Secp256k1Recovery. Receive three scripted HTTPS GET responses over authenticated loopback TCP/TLS: PAYMENT-RESPONSE, correlated receipt result envelope and block result envelope. No PAYMENT-SIGNATURE or request body is sent. Match typed historical authorization, decoded Transfer and AuthorizationUsed, receipt identity and independently supplied synthetic canonical view; reject wrong response ID and preserve noncanonical classification. No new production API or dependency. Clang 23 RPC tree temporarily enabled HTTPS, Keccak, secp256k1 with the existing explicit local provider prefixes; full configure/build and CTest PASS 170/170, actual and negative architecture checks with --profile rpc --profile https --profile rpc_https --profile keccak --profile secp256k1 --profile x402_crypto --profile x402_payload_crypto --profile x402_settlement_https_crypto PASS. Install to build/p02-rpc-prefix and independent tests/consumer/x402-settlement-https-crypto configure/build in build/p07-settlement-https-crypto-consumer with Ninja, Debug, Clang 23, explicit Boost.JSON, HTTPS Boost/OpenSSL, Keccak and secp256k1 prefixes, CTest PASS 3/3, session 34c24153-fe18-4a7d-87c1-6e29567d577b exit 0. Clang 23 sanitizer tree temporarily enabled the same providers, built onchain_x402_settlement_https_crypto_tests and onchain_x402_https_tests; ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build/p03-rpc-sanitizer -R '^payment\.x402\.(settlement\.https-crypto|https)\.' --output-on-failure --no-tests=error PASS 6/6, session ee55f744-939e-4f87-85fe-2088674cce47 exit 0. Both caches restored to previous provider-disabled configurations. Lexical architecture, knowledge contract and diff checks PASS. P07 actual test-chain integration remains open: prior isolated_evm.py uses pinned Docker Anvil with network none and chain 31337, while current x402 profile accepts Base chain IDs only. Foundry v1.7.1 archive exists in build/anvil-v1.7.1; executable availability and isolated execution not established. Do not widen production chain policy merely for a test. No live RPC requests to a node, actual EVM execution, signing, payment, deployment or resource delivery. GCC, full optional profiles, provider internals, leak-enabled/TSan, full authority audit, formatting and non-Linux qualification remain open.

## 2026-12-13 — Isolated read-only x402 EVM oracle (ADR-0097)

V3 test-only isolated EVM oracle at base 4ccd34ade45e9207b43c724d5c1c2d94f62056af. Existing pinned Docker image digest 8347b728d5d393dac1c018691b36f506d23b9dcd78341d40ea0fcb11c3a19cdd confirmed cached. Reuse isolated_evm.py with restricted keyword-only chain_id (31337 default or 84532); verify actual eth_chainId after existing network-none/read-only/non-root/no-published-port isolation checks. No change to SDK chain policy. Read-only eth_call state override of a small test-only KECCAK256 oracle, plus native ECRECOVER precompile, independently derives the domain, struct hash, final digest and payer of the existing expired public synthetic fixture. Known empty digest, changed parity and changed amount checked. Verify unchanged block number and absent oracle code before/after calls. No private key, contract deployment, state-changing RPC, signed payment submission, or public chain. Clang 23 standalone installed crypto consumer configured in build/p07-x402-evm-consumer with Ninja Debug, /usr/bin/clang++-23, installed build/p02-rpc-prefix, explicit Keccak/secp256k1 prefixes and ONCHAIN_RUN_ISOLATED_EVM=ON; build target onchain_x402_verification_crypto_consumer --parallel 1; ctest --test-dir build/p07-x402-evm-consumer -R '^installed\.payment\.x402\.verification\.' --output-on-failure --no-tests=error PASS 4/4, session 0ba11381-5df4-4eaa-804f-98f02873d649 exit 0. Clang 23 sanitizer build/p03-rpc-sanitizer temporarily enabled existing concrete Keccak and secp256k1 providers; built onchain_x402_verification_crypto_tests --parallel 1 and ran ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 python3 tests/consumer/crypto/x402_evm.py build/p03-rpc-sanitizer/onchain_x402_verification_crypto_tests PASS; restored prior disabled settings, session f9ea37f4-a83b-4d1d-b336-62c67c9c9950 exit 0. Existing default-chain operator fees isolated test PASS 1/1 (ctest --test-dir build/p05-local-evm-operator-fees --output-on-failure --no-tests=error), session 1cb513b1-bbb3-499a-8a08-eead62cd1e0c exit 0. Initial attempt to launch default regression in parallel was blocked by shared two-session capacity; retried after sanitizer. No production C++ or dependencies changed. Not a stateful ERC-3009 contract execution or receipt of actual token movement. Actual local token-state/receipt integration and P07 exit review remain open. No full regression across all isolated consumers, GCC, independent provider-internal instrumentation, leak-enabled/TSan, non-Linux, or full manual engineering authority audit in this increment.

## 2026-12-13 — Historical isolated x402 state and receipt qualification (ADR-0098)

V3 test-only stateful integration at base 382ffa82e2bd08eb77e18f8ae3ebc942eab24654. Existing pinned network-none Anvil runner gains an explicit historical x402 fixture mode restricted to isolated chain 84532, Cancun and genesis timestamp 900, retaining defaults. Cancun avoids later precompile assignments at the existing synthetic token address 0x11. Existing expired public signature vector is unchanged; no private key generation or custody. TestX402Authorization is a fixed-vector Solidity test oracle, not a production ERC-20/ERC-3009 implementation. Reuse pinned solc 0.8.30 and existing artifact generator. First compilation rejected the address checksum; corrected to compiler-supplied checksum, session 22fd7e03-6eb2-4a80-9911-c85a4b60bf9d exit 1, rerun 3db7bf70-78e7-49d7-928e-9effaf74fd60 exit 0; all existing tracked fixture artifacts unchanged. Install only fixed runtime code inside ephemeral isolated Anvil after checking chain and empty address, verify runtime/source hashes and compiler/EVM target. Exercise actual mined disposable local transactions with fixed calldata, before/after balances, unused/used nonce, independent domain, wrong amount/parity, exclusive early/expiry bounds, replay, reverted/no logs and unchanged state. Restore a fixture snapshot before expiry test to establish independent unused-nonce expiry rejection. Installed C++ consumer verifies reviewed authorization with real providers before successful local execution and reconciles actual receipt/block result JSON with the historical verified record; success and replay receipts classify matched/reverted, preserving identity, with a deliberately conservative fixture-only head view (not actual Base consensus). Clang 23 installed normal package, build/p07-x402-evm-consumer with ONCHAIN_RUN_ISOLATED_X402_STATE=ON, explicit Boost.JSON prefix and existing Keccak/secp256k1 configuration; target onchain_x402_settlement_evm_consumer plus onchain_x402_verification_crypto_consumer, CTest '^installed\\.payment\\.x402\\.' final PASS 5/5, session 6a4ae457-5274-4b7b-b031-3dec5edc43f8 exit 0. Prior successful iterations 72424a46-1241-40cc-90d4-14308e1d0fc6 and e3a11f2f-be97-41fd-8436-34fbbaa5b112. Full instrumented SDK rebuild started then explicitly terminated due to stale cache and hundreds of unrelated rebuild steps (633e1b31-5cc4-41f8-80a4-8de39a34d740 SIGTERM); no full SDK sanitizer result from that attempt. Restored RPC-only cache. Reconfigured installed normal consumer with ONCHAIN_FIXTURE_SANITIZERS=ON, built new consumer, ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 CTest '^installed\\.payment\\.x402\\.settlement\\.evm$' PASS 1/1; consumer only instrumented, linked SDK/provider archives normal. Restored consumer option OFF. Default 31337 local operator fees regression PASS 1/1; session 374486ee-c959-40fb-93ec-1c1d4c1339d7 exit 0. No new production C++ or dependency, no public-chain activity, payment, production deployment, automatic signer or real funds. Full SDK/consumer instrumented stateful integration, GCC, full isolated regression, LeakSanitizer/TSan, full engineering authority audit, provider provenance, non-Linux and production qualification not established.

## 2026-12-13 — P07 functional exit review

Reviewed 60e823fa279201a2d40c9d10eb7dae2fe5a1add8. Owner-approved development/security split and original P07 criteria remain unchanged. Production source, root CMake, architecture graph and package config are unchanged since combined 4ccd34a qualification; the intervening changes are test-only and documentation. V0 documentation/state transition with existing V3 functional evidence and fresh installed regressions; not a V4 release or fresh all-profile build. cmake --build build/p07-x402-evm-consumer --target onchain_x402_settlement_evm_consumer onchain_x402_verification_crypto_consumer --parallel 1 PASS; ctest --test-dir build/p07-x402-evm-consumer -R '^installed\.payment\.x402\.' --output-on-failure --no-tests=error PASS 5/5; ctest --test-dir build/p07-settlement-https-crypto-consumer --output-on-failure --no-tests=error PASS 3/3, session 15d58dfb-7a19-444c-910d-5a74d0d0d5d1 exit 0. Existing combined Clang 23 RPC+HTTPS+crypto 170/170 and actual/negative graph results apply to unchanged production inputs (ADR-0096); stateful installed consumer-only ASan/UBSan 1/1, not full SDK instrumentation (ADR-0098). No new toolchain/platform qualification or independent production audit.
See [P07_EXIT_REVIEW.md](P07_EXIT_REVIEW.md). Development accepted, independent security/release gates unchanged.

## 2026-12-13 — Restricted passive SIWE validation (ADR-0099)

V3 additive default Siwe module and component at base d9b5bc3504dd271e7718665614aeeda9f44fb195. Reference ethereum/ERCs ERCS/erc-4361.md Git blob a2bd2284f7fded9e5bf7058ba2a1147605571ce7, ERCS/erc-191.md blob 9a166d62af91f78683cd3b4601d6299ddc8e72e2 (exact fetched content identifiers, not repository commit IDs). GCC 16.2 neutral configure cmake -S . -B build/p09-gcc16-neutral PASS; cmake --build build/p09-gcc16-neutral --parallel 1 PASS; ctest --test-dir build/p09-gcc16-neutral --output-on-failure --no-tests=error PASS 88/88; lexical architecture python3 scripts/check-architecture.py architecture.json, actual graph python3 scripts/check-build-architecture.py architecture.json build/p09-gcc16-neutral --config Debug, negative graph python3 tests/architecture_negative.py build/p09-gcc16-neutral PASS. cmake --install build/p09-gcc16-neutral --prefix build/p09-gcc16-prefix PASS; standalone cmake -S tests/consumer/siwe -B build/p08-siwe-consumer -G Ninja -DCMAKE_BUILD_TYPE=Debug -DCMAKE_CXX_COMPILER=/opt/gcc-16.2.0/bin/g++ -DCMAKE_BUILD_RPATH=/opt/gcc-16.2.0/lib64 -DCMAKE_PREFIX_PATH=/opt/genyleap/onchain-base-sdk/build/p09-gcc16-prefix PASS; cmake --build build/p08-siwe-consumer --parallel 1 PASS; ctest --test-dir build/p08-siwe-consumer --output-on-failure --no-tests=error PASS 4/4. Session 2afc4e6d-ad4e-44bc-ac4e-8b7fa0cf94f7 exit 0. Clang instrumented neutral configure cmake -S . -B build/neutral-sanitizer; cmake --build build/neutral-sanitizer --target onchain_siwe_tests --parallel 1; ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build/neutral-sanitizer -R '^identity\.siwe\.' --output-on-failure --no-tests=error PASS 4/4, session 9116e0e3-0cf4-4bfd-a7bc-13a2ec546385 exit 0. No full optional profile, formatter, leak-enabled/TSan or non-Linux qualification. Canonical policies FOUNDATIONS, ARCHITECTURE, CPP_ENGINEERING, PLATFORM_AND_BUILD, VERIFICATION_AND_DELIVERY and SYSTEM_DESIGN plus NAMESPACE_USAGE and API_DESIGN were consulted at pinned authority; complete manual reading of all routed detailed guides was not established, so full authority audit is not claimed.

## 2026-12-13 — SIWE EOA verification (ADR-0100)

V3 additive default SiweVerification boundary at base 248fd6e6765bcbc126472088666c39b23a15bdef. Existing SIWE validation is called on the raw input before any provider invocation. Canonical ERC-55 spelling is compared with the exact address line, then the original message is hashed with ERC-191 version 0x45 and its decimal byte length; use existing canonical low-S Signature and recoverAddress. Return an owning immutable verification record (copyable, nonassignable), not account-type proof, session or replay authority. The checksum implementation is local to this only current consumer; Core Address remains byte-oriented and provider-neutral. ERC-55 exact content Git blob 325a70f9683ef06b76e6e526c4526af5c9b5b69b; ERC-191 and ERC-4361 content identifiers recorded in ADR-0099. Fixed expired synthetic example.invalid vector generated offline with Python cryptography secp256k1 and independent Python Keccak reference, checked against empty digest and ERC-55 example; ECDSA signature checked with the independent public key, canonicalized low-S and recovery parity, no private key retained. Test-only fixture records public values. Mock tests check exact checksum input, ERC-191 preimage, public-key bytes, validation before providers, wrong case, provider failures and recovered-account mismatch. Real providers confirm the independent expected hash/public key/account and reject changed parity, case, explicit scheme and changed nonce under correspondingly changed policy.

Normal GCC 16.2 session 379bb669-cc13-41f5-bbca-08e8de00e035 exit 0. cmake -S . -B build/p09-gcc16-neutral; cmake --build build/p09-gcc16-neutral --parallel 1; ctest --test-dir build/p09-gcc16-neutral --output-on-failure --no-tests=error PASS 92/92. Lexical architecture and actual/negative graph PASS (python3 scripts/check-architecture.py architecture.json; python3 scripts/check-build-architecture.py architecture.json build/p09-gcc16-neutral --config Debug; python3 tests/architecture_negative.py build/p09-gcc16-neutral). cmake --install build/p09-gcc16-neutral --prefix build/p09-gcc16-prefix; independent consumer tests/consumer/siwe-verification configured in build/p08-siwe-verification-consumer, Ninja Debug GCC 16.2, explicit installed prefix and GCC runtime RPATH; build --parallel 1 and CTest PASS 4/4. Reconfigure same SDK tree with ONCHAIN_ENABLE_EXPERIMENTAL_KECCAK=ON and ONCHAIN_ENABLE_EXPERIMENTAL_SECP256K1=ON and existing explicit ethash 1.1.0 and secp256k1 0.8.0 prefixes; full build and CTest PASS 101/101; actual/negative graph PASS with --profile keccak --profile secp256k1 --profile x402_crypto --profile siwe_crypto. Reinstall and independently configure tests/consumer/siwe-verification-crypto in build/p08-siwe-verification-crypto-consumer with same GCC/runtime configuration plus explicit installed provider prefixes; build and CTest PASS 2/2. Restored neutral configure.

Clang 23 sanitizer session 03324228-3bbf-4003-a587-59b90dd5960e exit 0: cmake -S . -B build/neutral-sanitizer with existing explicit Keccak and secp256k1 prefixes and both experimental flags ON; cmake --build build/neutral-sanitizer --target onchain_siwe_tests onchain_siwe_verification_tests onchain_siwe_verification_crypto_tests --parallel 1; ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build/neutral-sanitizer -R '^identity\.siwe\.' --output-on-failure --no-tests=error PASS 10/10. Restored neutral configure. Existing external provider archives not independently instrumented. No new runtime dependency; no hosted CI, RPC/HTTPS/full optional matrix, leak-enabled/TSan, formatter, non-Linux, independent account-type or session/replay integration. NAMESPACE_USAGE and CORE_GUIDELINES consulted at pinned revision, canonical policies available from immediately preceding increment; complete manual per-increment routed-guide coverage not established. No full engineering-authority audit claimed.

## 2026-12-13 — Independent SIWE EVM qualification (ADR-0101)

V3 test-only installed consumer integration at base 876cb39916c3bcc25483d36cc21b14ecd6fabf52. Add explicit opt-in ONCHAIN_RUN_ISOLATED_SIWE_EVM, reuse pinned network-disabled Anvil runner with accounts=0 and chain_id=84532. A fixed expired synthetic SIWE vector independently checks EVM KECCAK256, canonical ERC-55 encoding (including normative mixed-case reference), exact ERC-191 byte-length prefix and digest, ECRECOVER address and rejection of changed parity, scheme and nonce. Use only read-only eth_call with ephemeral hash oracle override; verify unchanged block height and absent oracle code. Run installed SDK valid/mutation cases before oracle. No production C++ or package dependency changed, no private keys or signed/state-changing RPC, external network, deployment or session.
GCC 16.2 installed consumer: cmake -S tests/consumer/siwe-verification-crypto -B build/p08-siwe-verification-crypto-consumer -DONCHAIN_RUN_ISOLATED_SIWE_EVM=ON; cmake --build build/p08-siwe-verification-crypto-consumer --parallel 1; ctest --test-dir build/p08-siwe-verification-crypto-consumer --output-on-failure --no-tests=error PASS 3/3, session 95701966-2614-448d-952e-5b5167e5df26 exit 0. Reuse unchanged previously instrumented Clang 23 binary from ADR-0100 (SDK/test instrumented, external provider archives not independently instrumented): ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 python3 tests/consumer/siwe-verification-crypto/siwe_evm.py build/neutral-sanitizer/onchain_siwe_verification_crypto_tests PASS. Lexical architecture, pinned knowledge contract and diff checks PASS; session e9108d1f-38d8-4f3c-b650-c32d7eb229f7 exit 0. No fresh full SDK build, full optional profiles, leak-enabled/TSan, non-Linux, live account-type observation or full manual engineering audit. No nonce store, atomic consumption or session implementation in this increment.

## 2026-12-13 — SIWE atomic challenge boundary (ADR-0102)

V3 additive default SiweChallenge component at base b9e41cf48fb6d108864012d51132e0de311dc978. Revalidate the exact immutable verified message under current independently authenticated policy before dispatch; reject zero relying-party/session scope identifiers. Borrow a complete synchronous request containing scope, account, chain, domain, URI, nonce, message bytes, digest and timestamps. Delegate exactly one compareAndConsume to the application-owned store; preserve consumed/already-consumed/missing-or-mismatched/expired/unavailable/indeterminate outcomes and fail closed for unknown enum values. Store contract requires atomic durable match and commit, authoritative commit-time check, relying-party nonce uniqueness across sessions and restarts; no production store, session or retry implemented. Test-only atomic in-memory fixture covers concurrent callers, scope mismatch, expiry at store, clock rollback, local validation before dispatch, known unavailability, invalid outcome and lost acknowledgement after consumption. Initial GCC and Clang verification passed but emitted a shared optional fixture helper unused-function warning; marked helper maybe_unused and fixed test worker creation failure cleanup, then reran affected builds without warnings. Initial GCC 16.2 session d3753f45-bef6-43d5-b867-461ff5888389 exit 0: lexical graph, cmake -S . -B build/p09-gcc16-neutral, cmake --build build/p09-gcc16-neutral --parallel 1, ctest --test-dir build/p09-gcc16-neutral --output-on-failure --no-tests=error 96/96, actual/negative graph, cmake --install build/p09-gcc16-neutral --prefix build/p09-gcc16-prefix, independent Ninja Debug GCC 16.2 consumer tests/consumer/siwe-challenge configured in build/p08-siwe-challenge-consumer with explicit installed prefix and GCC runtime RPATH, build and CTest 4/4. Final GCC session 29ba48ad-1254-47cd-9518-ddfa9284c15b exit 0: incremental full neutral build, CTest 96/96; python3 scripts/check-build-architecture.py architecture.json build/p09-gcc16-neutral --config Debug and python3 tests/architecture_negative.py build/p09-gcc16-neutral PASS; independent consumer rebuild and ctest --test-dir build/p08-siwe-challenge-consumer --output-on-failure --no-tests=error 4/4. Production inputs unchanged between initial install and final test-only fixes. Clang 23 sanitizer initial session a94e95f7-50d4-4403-a5f3-7ae05cf651a8 exit 0, final session 836158c7-ac47-4cb1-9821-a38ef163d444 exit 0: cmake -S . -B build/neutral-sanitizer (initial), cmake --build build/neutral-sanitizer --target onchain_siwe_challenge_tests onchain_siwe_verification_tests onchain_siwe_tests --parallel 1; ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build/neutral-sanitizer -R '^identity\.siwe\.' --output-on-failure --no-tests=error PASS 12/12. No durable database, process restart, real multi-process atomicity, TSan, leak-enabled, new full optional profile, non-Linux or full engineering-authority qualification. API_DESIGN and NAMESPACE_USAGE read at pinned authority; complete per-increment required policy and routed-guide reading not established; no full SYN-013 audit claimed.

## 2026-12-13 — Durable SIWE challenge qualification fixture (ADR-0103)

V3 standalone test-only SQLite integration at base 9bff7c70a04d3de29bf8448341c45b9526e5726d. No production source, SDK dependency, root build graph or installed API change. Extract existing scripted crypto/scope fixture into a shared test-only textual helper. Use a disposable private temporary database initialized independently from the historical synthetic SIWE vector. SQLite 3.45.1, rollback journal DELETE, synchronous FULL, schema/application identity checks, prepared bound values, unique (relying_party, nonce) constraint, BEGIN IMMEDIATE transaction, exact record match and independent fixed historical commit-clock check. Exercise independent processes and connection reopening, one successful compare-and-consume among two contenders, abrupt process exit before commit (rollback) and after commit (persisted), lost acknowledgement (Indeterminate without SDK retry), exact field/scope mismatches, cross-session nonce uniqueness, commit-time expiry/clock rollback, actual lock contention and incompatible schema version. Inspect persisted row and integrity after each scenario, explicitly attempt a later consume from a new process and require AlreadyConsumed. No production clock, database, network, session or private keys. Fixed scripted crypto fixture is used here, not real provider invocation; real crypto and independent EVM verification recorded separately in ADR-0100/0101. This is process-exit/reopen durability evidence, not power-loss/fsync fault qualification.
GCC 16.2 standalone configure: cmake -S tests/consumer/siwe-challenge-sqlite -B build/p08-siwe-challenge-sqlite-consumer -G Ninja -DCMAKE_BUILD_TYPE=Debug -DCMAKE_CXX_COMPILER=/opt/gcc-16.2.0/bin/g++ -DCMAKE_BUILD_RPATH=/opt/gcc-16.2.0/lib64 -DCMAKE_PREFIX_PATH=build/p09-gcc16-prefix (absolute prefix used). Build --parallel 1 and ctest --test-dir build/p08-siwe-challenge-sqlite-consumer --output-on-failure --no-tests=error PASS 8/8; cmake --build build/p09-gcc16-neutral --target onchain_siwe_challenge_tests --parallel 1 and ctest --test-dir build/p09-gcc16-neutral -R '^identity\.siwe\.challenge\.' --output-on-failure --no-tests=error PASS 4/4. Session 16ef4045-83ec-437d-b665-307ad5e44b9c exit 0. Final Python connection-close improvement followed by normal installed regression PASS 8/8, configure same standalone tree -DONCHAIN_FIXTURE_SANITIZERS=ON, build --parallel 1 and ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build/p08-siwe-challenge-sqlite-consumer --output-on-failure --no-tests=error PASS 8/8; restored option OFF. Session 7b392d22-c088-4097-958c-ae966fd783c2 exit 0. GCC standalone fixture only instrumented; linked installed SDK and SQLite not instrumented in that run. Separate Clang 23 SDK/test instrumented regression: cmake --build build/neutral-sanitizer --target onchain_siwe_challenge_tests --parallel 1 and ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build/neutral-sanitizer -R '^identity\.siwe\.challenge\.' --output-on-failure --no-tests=error PASS 4/4, session a759393f-de81-4397-8dbf-d394c70bf105 exit 0. Initial parallel sanitizer launch rejected by shared session limit; targeted checks subsequently completed. Full instrumented SQLite+SDK integration not run; full SDK sanitizer installation would require unrelated missing targets. No fresh full SDK matrix, TSan, leak-enabled checks, native non-Linux, actual account eligibility/session issuance, production store, alternate database engine or power-loss evidence. PERSISTENCE, ERRORS_AND_RESOURCES, SAFETY_AND_LIFETIME, NAMESPACE_USAGE, CMAKE_AND_TOOLCHAINS and canonical ARCHITECTURE consulted at pinned authority; complete per-increment canonical/routed reading and full SYN-013 audit not established.

## 2026-12-13 — SIWE account observation (ADR-0104)

V3 additive default SiweAccount component at base 992131f1439cd417bceddaaad2372a255bd6a4f0. Revalidate exact historical verified message under current independent SIWE policy. Require independently attested account code result correlated to the same account, Base chain and exact current unsafe-head block identity, with coherent heads checked through existing BaseFinality. Require block time at or after issuedAt and at or before current trusted time, and an independently chosen positive age limit no greater than 24 hours. Accept only the exact empty DATA value 0x; absent or any other value fails closed, including nonempty delegation code. Return passive account/block/time/finality snapshot, not EOA proof or session authority. No RPC, signature generation, challenge consumption or store coupling. Tests use the existing scripted crypto fixture, not live account evidence. GCC 16.2 neutral configure cmake -S . -B build/p09-gcc16-neutral, full build --parallel 1, ctest --test-dir build/p09-gcc16-neutral --output-on-failure --no-tests=error PASS 100/100. Lexical architecture, actual graph python3 scripts/check-build-architecture.py architecture.json build/p09-gcc16-neutral --config Debug and negative graph python3 tests/architecture_negative.py build/p09-gcc16-neutral PASS. Install build/p09-gcc16-prefix, standalone tests/consumer/siwe-account in build/p08-siwe-account-consumer with Ninja Debug GCC 16.2 and explicit prefix/runtime RPATH, build and CTest PASS 4/4. Session adb69377-74b5-4386-a352-a4dc0e5c206f exit 0. Clang 23 sanitizer neutral configure, build targets onchain_siwe_account_tests onchain_siwe_challenge_tests onchain_siwe_verification_tests onchain_siwe_tests --parallel 1; ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build/neutral-sanitizer -R '^identity\.siwe\.' --output-on-failure --no-tests=error PASS 16/16, session dfc2e80a-673e-4be3-844e-604bc8c0fd54 exit 0. Lexical architecture, knowledge contract and diff checks PASS. No independent live account-code acquisition, EIP-1271 verification, consensus proof, atomic chain-state/session binding, full optional profiles, leak-enabled/TSan or non-Linux qualification. API_DESIGN, NAMESPACE_USAGE, DATA_MODELING, TESTING_AND_VERIFICATION and SYSTEM_DESIGN consulted; complete canonical and routed-guide reading and full SYN-013 audit not established.

## 2026-12-13 — SIWE isolated account RPC observation (ADR-0105)

V3 standalone test-only SIWE account RPC integration at base 4f50ace90f3b3030d89720ce446f959ce4480c70. Reuse network-disabled pinned Anvil runner with a restricted historical SIWE mode, chain 84532, zero unlocked accounts and genesis timestamp 1709164850 (fixed expired fixture). Read actual chain ID, latest/safe/finalized headers, account code using a block-hash selector with requireCanonical, then latest again. Verify unchanged head and empty code. Test harness obtains actual result values through the existing local Cast runner, reconstructs JSON-RPC result envelopes with fixture IDs (not raw wire captures), and exercises installed RpcCodec, EventsRpc header decoder, Json scalar projection and SiweAccount with the existing scripted crypto fixture. Controlled negative mutations cover wrong ID, wrong chain, null code, nonempty and malformed code, changed head and noncanonical timestamp. No production RPC adapter, live endpoint, account state mutation, actual session, signature generation, storage coupling or dependency change. Full Clang 23 RPC configure/build in build/p02-rpc with existing local Boost.JSON, parallel 1; CTest 157/157 PASS; actual and negative graph checks --profile rpc PASS; install to build/p02-rpc-prefix PASS, session a81f150f-9307-4f90-aa95-f01fb1155817 exit 0. Independent consumer tests/consumer/siwe-account-rpc configured in build/p08-siwe-account-rpc-consumer (Ninja, Debug, /usr/bin/clang++-23, explicit installed prefix, OnchainBaseSdk_BOOST_JSON_PREFIX=/usr); build --parallel 1 and ctest --test-dir build/p08-siwe-account-rpc-consumer --output-on-failure --no-tests=error PASS 1/1 covering eight harness invocations, session 9cc0cd8c-a7f6-401a-9e83-30e5a3637604 exit 0. No fresh sanitizer for this test-only RPC integration, full optional profiles, independent provider truth, real EOA eligibility, actual nonempty code observation, raw wire correlation, full manual engineering authority audit or non-Linux qualification. Prior SiweAccount ASan/UBSan and independent real crypto/EVM tests remain recorded in ADR-0100, ADR-0101 and ADR-0104.

## 2026-12-13 — P08 Basenames reference vectors

V0 reference-only: six frozen offline Cast Namehash cases PASS via `python3 -B tests/basenames_reference.py`; existing GCC neutral CTest 100/100; lexical architecture and pinned knowledge contract PASS. See [ADR-0106](adr/0106-basenames-reference-baseline.md) for exact references, scope and open gates. No SDK implementation or new build verified.

## 2026-12-13 — P08 local Basenames namehash (ADR-0107)

V3 additive default Basenames component at base bbf7fcc2653eda10e826a3a3e6e1588d0c6a0a1e. Core/Crypto only; restricted canonical ASCII namehash, root, explicit Base 8453/84532 reverse-node derivation, complete pre-dispatch validation and provider error propagation. GCC 16.2 neutral: `cmake -S . -B build/p09-gcc16-neutral`, `cmake --build build/p09-gcc16-neutral --parallel 1`, `ctest --test-dir build/p09-gcc16-neutral --output-on-failure --no-tests=error` PASS 104/104; actual/negative architecture PASS; install to build/p09-gcc16-prefix, session 86efa747-d224-494f-98ab-332905a29ca0 exit 0. Installed consumer: `cmake -S tests/consumer/basenames -B build/p08-basenames-consumer -G Ninja -DCMAKE_CXX_COMPILER=/opt/gcc-16.2.0/bin/g++ -DCMAKE_BUILD_TYPE=Debug` with explicit installed prefix and GCC runtime RPATH; build and CTest PASS 4/4. First sanitizer configure failed due stale ethash_DIR (session 2efa12d6-778f-43fb-aaed-149f573722d2). Corrected explicit prefix/config: `cmake -S . -B build/neutral-sanitizer -DONCHAIN_ENABLE_EXPERIMENTAL_KECCAK=ON` with ONCHAIN_KECCAK_PREFIX=build/ethash-sanitized-prefix and matching ethash_DIR (absolute paths); `cmake --build build/neutral-sanitizer --target onchain_basenames_tests onchain_basenames_keccak_tests --parallel 1`; `ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build/neutral-sanitizer -R '^identity\\.basenames\\.' --output-on-failure --no-tests=error` PASS 5/5, including six Namehash and two reverse-node independent vector comparisons, session 0b70954a-a716-40eb-9577-7a962fb97ba2 exit 0. Restored neutral sanitizer feature settings. Clang-format 18.1.3 and source layout PASS for four new C++ files. After formatting, short GCC rebuild timed out; durable retry full build, CTest 104/104, install, installed rebuild and CTest 4/4 PASS, session a4bb7cc4-ad9b-4f5e-905e-91d7ab6106c4 exit 0. Lexical architecture, pinned knowledge contract and diff check PASS. Full optional graph, full manual authority audit, non-Linux, LeakSanitizer/TSan, full ENSIP-15 and native/L1 resolution remain open. No new external dependency, Qt or network operations.

## 2026-12-13 — P08 native Basenames resolver contract (ADR-0108)

V3 additive default BasenamesResolver at base 90e148de17913f3ed305962eccf2e7dcc499fd72. Passive registry resolver, chain-specific forward address and reverse-name calls; strict ABI decode, explicit absent/error separation, raw candidate cap and shared coinType mapping. No network dispatch or verified-primary claim. Pinned offline Cast selector and calldata comparisons, synthetic ABI spot checks. GCC 16.2 neutral `cmake -S . -B build/p09-gcc16-neutral`, `cmake --build build/p09-gcc16-neutral --parallel 1`, `ctest --test-dir build/p09-gcc16-neutral --output-on-failure --no-tests=error` PASS 108/108; `python3 scripts/check-build-architecture.py architecture.json build/p09-gcc16-neutral --config Debug` and `python3 tests/architecture_negative.py build/p09-gcc16-neutral` PASS; `cmake --install build/p09-gcc16-neutral --prefix build/p09-gcc16-prefix` PASS, session 539edfb0-3561-4583-8f2b-cfb38586ef36 exit 0. Installed consumer: `cmake -S tests/consumer/basenames-resolver -B build/p08-basenames-resolver-consumer -G Ninja -DCMAKE_CXX_COMPILER=/opt/gcc-16.2.0/bin/g++ -DCMAKE_BUILD_TYPE=Debug` with explicit installed prefix and GCC runtime RPATH; build --parallel 1 and CTest PASS 4/4. Clang 23 ASan/UBSan: `cmake -S . -B build/neutral-sanitizer -DONCHAIN_ENABLE_EXPERIMENTAL_KECCAK=ON` with existing ethash-sanitized-prefix and matching ethash_DIR; `cmake --build build/neutral-sanitizer --target onchain_basenames_tests onchain_basenames_keccak_tests onchain_basenames_resolver_tests --parallel 1`; `ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build/neutral-sanitizer -R '^identity\.basenames\.' --output-on-failure --no-tests=error` PASS 9/9 including previous independent Namehash/reverse-node vectors, session 3462ad97-9bd2-4131-9b49-370d38a729a1 exit 0. Neutral sanitizer configuration restored (unused ethash_DIR warning). Formatter/layout 5 files, lexical architecture, pinned knowledge contract and diff check PASS. Full optional profiles, non-Linux, leak detection, complete authority audit, pinned inherited ENS dependency revision, real deployment/RPC integration, normalization and primary confirmation not verified.

## 2026-12-13 — P08 block-correlated native Basenames RPC (ADR-0109)

V3 additive optional BasenamesResolverRpc at base 9c06cb0484e539ac844e4832870fa760e5379e48. One-shot registry/address/name reads use correlated RPC IDs, chain check, EIP-1898 canonical block hash and height/hash recheck before observation; no primary confirmation or deployment proof. Clang 23 RPC profile: `cmake -S . -B build/p02-rpc`, `cmake --build build/p02-rpc --parallel 1`, `ctest --test-dir build/p02-rpc --output-on-failure --no-tests=error` PASS 168/168; `python3 scripts/check-build-architecture.py architecture.json build/p02-rpc --config Debug --profile rpc`, `python3 tests/architecture_negative.py build/p02-rpc --profile rpc`, `cmake --install build/p02-rpc --prefix build/p02-rpc-prefix` PASS; session 219af214-a7ea-4b88-989f-4bbcc0847f4e exit 0. Installed consumer configured from tests/consumer/basenames-resolver-rpc with Ninja, Clang 23, Debug, explicit installed SDK prefix and OnchainBaseSdk_BOOST_JSON_PREFIX=/usr; build and CTest PASS 3/3. ASan/UBSan RPC profile: `cmake -S . -B build/p03-rpc-sanitizer`, `cmake --build build/p03-rpc-sanitizer --target onchain_basenames_resolver_rpc_tests onchain_basenames_resolver_tests onchain_basenames_tests --parallel 1`, `ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build/p03-rpc-sanitizer -R '^identity\\.basenames\\.' --output-on-failure --no-tests=error` PASS 11/11; session 2574569a-6fd2-4194-a885-bb000f6149e4 exit 0. Formatter/layout 3 files, lexical architecture and knowledge contract PASS. Scripted transport only; no new EVM execution fixture, full ENSIP-15, primary-name confirmation, deployment verification, all-platform/all-profile or complete manual authority audit. No new dependency; optional RPC reuses existing Boost.JSON. Leak detection disabled.

## 2026-12-13 — P08 primary-name correlation (ADR-0110)

V3 additive API in BasenamesResolverRpc at base 0501e9bbef3fc8a2ac6f6f8d915184f46662be19. Correlates four trusted native observations against recomputed exact node, chain, block, destination and calldata; distinguishes missing records, wrong account and provider failures. Clang 23 RPC profile: `cmake -S . -B build/p02-rpc`, `cmake --build build/p02-rpc --parallel 1`, `ctest --test-dir build/p02-rpc --output-on-failure --no-tests=error` PASS 169/169; actual and negative RPC architecture gates, install to build/p02-rpc-prefix PASS; session 0989e8fc-222d-4941-b520-59f31648005b exit 0. Installed consumer reconfigured and rebuilt with Clang 23, explicit prefix and existing Boost.JSON, CTest 4/4 PASS. RPC ASan/UBSan profile configured and built three Basenames test targets; `ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build/p03-rpc-sanitizer -R '^identity\.basenames\.' --output-on-failure --no-tests=error` PASS 12/12; session b17db673-fefb-4fbd-9829-a80c85c8d364 exit 0. Source layout (3 files), lexical architecture, knowledge contract and diff checks PASS. Confirmation uses synthetic observations and a deterministic test-only provider; independent real Keccak and isolated contract execution for this composition remain unverified. No new external dependencies or network writes. Leak detection, other platforms, full profiles, full ENSIP-15 and comprehensive manual authority audit remain open.

## 2026-12-13 — P08 isolated native Basenames EVM (ADR-0111)

Standalone installed-package consumer exercises four real native record reads and same-block confirmation using Ethash Keccak and three synthetic pure Solidity contracts in the pinned network-disabled Anvil fixture, Base Sepolia chain ID 84532, zero unlocked accounts. Exact 12 read requests, independently frozen node/selector/coin-type expectations, code and head recheck. Solidity 0.8.30 artifact reproduction PASS. Existing Clang 23 RPC+Keccak profile configure/build, CTest 173/173, actual architecture check with rpc and keccak profiles, install to build/p02-rpc-prefix, standalone consumer build and CTest installed.identity.basenames.evm 1/1 PASS (7.48 s); session 38301443-bdb2-4ddb-80ff-09950247e675 exit 0. Explicit existing Boost.JSON /usr and ethash-v1.1.0-prefix; no new production dependencies or source/API change. No real deployment, full ENSIP-15, independent finality, live network or sanitizer qualification of this new fixture.

## 2026-12-13 — P08 restricted ASCII normalization and deployment reference (ADR-0112)

Additive normalizeAsciiName API, explicit ASCII A-Z mapping with existing strict validation, no change to nameHash or confirmation semantics. Tests cover all 256 single-byte inputs, idempotence, mixed case, malformed labels and length boundaries. Clang 23 RPC+Keccak configure/build, CTest 174/174, actual architecture gate, install and rebuilt isolated EVM consumer CTest 1/1 (5.14 s), session 6728ece3-aaa2-4a24-ae10-6d21971725a8 exit 0. Neutral ASan/UBSan targeted 5/5 (leak detection disabled); GCC 16.2 neutral configure/build, CTest 109/109, actual architecture gate, install and rebuilt standalone consumer 5/5, session 0476545c-0878-4d91-9d46-18e3c2ae2800 exit 0. Formatter and lexical architecture checked. Published registry/proxy addresses recorded from pinned Base README; no live RPC, deployment code or proxy state verification. Full ENSIP-15, complete manual authority audit, other platforms and release qualification remain open. No new dependency.

## 2026-12-13 — P08 Base Verify response contract (ADR-0113)

Additive optional Verify component, strict bounded JSON response projection with wallet/action correlation, distinct negative status reports, no request dispatch or token authorization. Official Base Verify demo docs/api.md and docs/core-concepts.md blob revisions recorded in ADR-0113. Clang 23 RPC+Keccak full configure/build, CTest 178/178, actual architecture gate and install PASS, session 4ee16733-8ae9-450c-a7f0-14c627f60c18 exit 0. Standalone installed consumer CTest 4/4 PASS; targeted Clang 23 ASan/UBSan CTest 4/4 PASS (leak detection disabled), session 4b9fb40d-34aa-42f4-b8c1-cc9fc17e5f1d exit 0. Pinned formatter/layout and lexical architecture PASS. All data synthetic; no live API access, secret, authenticated transport, resource-aware SIWE validation or atomic token consumption established. No new dependency; existing optional JSON backend reused. Full engineering authority and platform qualification remain open.

## 2026-12-13 — P08 restricted Verify resource policy (ADR-0114)

Additive validateRequest API with exact backend-owned provider/action/trait resource-set correlation, reuse of restricted SIWE prefix validator, preservation of full original message, and no signature-verification or dispatch claim. Clang 23 RPC+Keccak full build, CTest 180/180, actual architecture gate, install and installed consumer 6/6 PASS, session 8607fb42-c819-42ac-959b-9110f71c3a6f exit 0. Targeted ASan/UBSan 6/6, lexical architecture, pinned formatter/layout and diff checks PASS, session 38b15998-e12e-4c79-95c6-06bc167bb225 exit 0; leak detection disabled. Official source blobs and compatibility boundaries recorded in ADR-0114. No new external dependencies. Statements, fractional timestamps, string/list traits, complete signature verification, replay consumption, live access and comprehensive manual authority audit remain open.

## 2026-12-13 — P08 exact Verify message signature recovery (ADR-0115)

Additive VerifiedRequest API validates exact provider/action/trait policy and full original message, checks ERC-55 spelling and computes the ERC-191 digest over original bytes including Resources, and requires exact recovered account. Owning projection retains the original signed data and policy correlation. Clang 23 RPC+Keccak full configure/build, CTest 181/181, actual architecture gate, install and installed consumer 7/7 PASS (session cb513d73-f798-4125-aecb-b1cb87f07655 exit 0). Targeted ASan/UBSan 7/7, lexical architecture and diff check PASS (session 6d680b6b-6026-4745-82f3-b2861a3dcc07 exit 0; leak detection disabled). Pinned formatter/layout verified 3 files. Provider stand-ins use existing synthetic SIWE fixture outputs, not an independent signature of the Verify message; original preimage is checked byte-for-byte. New offline signature fixture generation was blocked; no alternate signing attempted. Positive real-crypto Verify fixture, EOA eligibility, replay consumption, authenticated dispatch, live access, full manual authority audit and other platform qualification remain open. No new external dependency.

## 2026-12-13 — P08 Verify challenge consumption (ADR-0116)

Additive consumeRequest API revalidates the exact resource-bearing signed message against current policy and time and forwards full identity, scope, nonce, message and digest to the existing application-owned SiweChallenge Store boundary. Distinct outcomes fail closed; no retry or dispatch. Clang 23 RPC+Keccak configure/build, CTest 182/182, actual architecture gate, install and installed consumer 8/8 PASS (session 082ea8f8-6fa6-4838-8914-7e1e9ef6f934 exit 0). Targeted ASan/UBSan 8/8, lexical architecture and diff checks PASS (session 8a8ddcfe-4e4c-47d3-88be-2a5cc4827dbf exit 0; leak detection disabled). Pinned formatter/layout verified three files. Test double validates exact forwarded fields, local rejection before store access, duplicate consumption and all store outcomes; it is not evidence of durable concurrent Verify-store behavior. No new external dependencies. Positive real-crypto fixture, persistent Verify store qualification, backend serialization and authenticated dispatch, service token consumption, live access and comprehensive manual authority audit remain open.

## 2026-12-13 — P08 Verify backend request projection (ADR-0117)

Additive move-only PreparedRequest API serializes the exact signed message and conventional 65-byte EOA signature into the documented two-field JSON payload before attempting challenge consumption. Only confirmed consumption yields the payload; response decoding uses owned wallet/action expectations. No automatic dispatch, credentials, transport or retry. Clang 23 RPC+Keccak full configure/build, CTest 183/183, actual architecture gate, install and installed consumer 9/9 PASS (session 7ee89534-7676-4c93-8e6c-bfef6c9e36a8 exit 0). Targeted ASan/UBSan 9/9, lexical architecture and diff checks PASS (session 09766137-2469-45de-b2b2-86e0c2fb5568 exit 0; leak detection disabled). Pinned formatter/layout verified three files. Synthetic provider and store doubles; no proof of live service acceptance, independent response authentication, durable Verify-store behavior or valid resource-bearing cryptographic fixture. The backend owns authenticated association and dispatch timing; move-only ownership is not an exactly-once dispatch guarantee. No new external dependencies. Full manual authority audit and platform qualification remain open.

## 2026-12-13 — P08 Verify token consumption and durable challenge fixture (ADR-0118)

Additive PreparedRequest::consumeToken and TokenStore interface; stable application ID plus exact token uniqueness, no wallet/session/action partition; exact wallet/action response correlation, one atomic store attempt, no automatic retry or reward grant. Initial build e6f46877-905c-4612-86a5-2b7298ef63f9 failed on test-double non-default-constructible Core fields; corrected explicit zero initialization. Final Clang 23 RPC+Keccak configure/build, CTest 184/184, actual architecture gate, install, installed Verify consumer 10/10, new installed SQLite Verify challenge consumer 8/8 (4.84 s), and rebuilt original GCC 16.2 installed SIWE SQLite consumer 8/8 (7.11 s), session ea8d826b-00df-45ac-9ca1-12bd05af4e08 exit 0. Both SQLite consumers share test-only store; full resource-bearing challenge text bound; restart, concurrent processes, before/after commit process exit, lost ack, binding, clock, unavailable cases PASS. Targeted Clang ASan/UBSan Verify 10/10, lexical architecture and diff checks PASS, session 0b9d648e-153c-4177-b5f8-38120453b713 exit 0; leak detection disabled. Pinned formatter/layout 6 files and knowledge contract PASS. No new production external dependency. SQLite Verify fixture uses synthetic crypto, normal SDK and system SQLite; no instrumented SQLite integration or physical power-loss claim. TokenStore is tested with a synchronous double only, not a durable token-store fixture. Real resource-bearing signature, authenticated transport, live service access, production persistence, other platforms and full manual authority audit remain open.

## 2026-12-13 — P08 durable Verify token store fixture (ADR-0119)

Standalone installed Verify consumer exercises PreparedRequest::consumeToken against a disposable SQLite store with exact binary (application, token) primary key, wallet/action audit fields, bound values, BEGIN IMMEDIATE, synchronous FULL, DELETE journaling. Nine scenarios cover restart, cross-wallet/action duplicate rejection, namespace and token-case separation, competing wallet processes, before/after-commit exits, lost acknowledgement, policy rejection and unavailable database/schema. Check exact stored records and integrity after independent processes. Clang 23 installed Verify SQLite build and CTest 17/17 (9 token + 8 challenge; 8.46 s), original GCC 16.2 SIWE SQLite regression 8/8 (4.45 s), lexical architecture and diff check PASS, session 76bc576c-3d40-431e-a19e-f6e6d254824e exit 0. Pinned source layout for two modified C++ fixture files PASS. No production API/ABI, target graph or runtime dependency changes. Synthetic crypto and one-shot local challenge double isolate token persistence; actual challenge persistence has separate evidence. No new instrumented integration, physical power-loss, production store, real signature, live API, authenticated transport or comprehensive manual authority audit claim.

## 2026-12-13 — P08 Base Earn vault discovery (ADR-0120)

Add optional Earn component and bounded passive mainnet vault catalog projection using existing Core and JSON owners. Official Base Earn overview/list-vaults/get-vault references recorded in ADR-0120. Tests cover both provider modes, independent token decimals, optional field presence, page metadata, wrong types/network/provider/mode/address, duplicate IDs/keys, HTTP status and size limits. Initial build 3d32f1b0-dcd2-43b0-a6b3-cbf6d8afb80b failed on test-only optional comparisons; corrected explicit presence/value checks. Final Clang 23 RPC+Keccak build, CTest 188/188, actual architecture gate, install and standalone Earn consumer 4/4 PASS, session 1ce4cd8f-0c05-4dbb-9450-684e74a3b555 exit 0. Targeted ASan/UBSan 4/4, lexical architecture and diff checks PASS, session f55447c6-df7a-41cb-96fb-3e9c4209bc79 exit 0; leak detection disabled. Pinned formatter/layout verified three files. Synthetic fixtures only; no live service, deployment validation, metrics, fees, incentive projection, pagination traversal, writes or financial actions. No new external dependency. Full engineering-authority audit and platform qualification remain open.

## 2026-12-13 — P08 Base Earn vault details and metrics (ADR-0121)

Additive decodeVault and VaultPolicy enforce independent identity, provider, contract/token addresses and decimal correlation. Exact signed APY basis points with checked component sums, optional UTC Gregorian whole-second timestamps, bounded unsigned USD decimal text and canonical UInt256 atomic amounts. Existing catalog unchanged. Clang 23 RPC+Keccak full configure/build, CTest 190/190, actual architecture gate, install and installed Earn consumer 6/6 PASS, session 661583ad-cf82-4c25-82de-07c8f4bbb39d exit 0. Targeted ASan/UBSan 6/6, lexical architecture and diff checks PASS, session 07e19f85-61cc-4a3b-bb5c-1ca4f442d099 exit 0; leak detection disabled. Pinned formatter/layout three files PASS. Synthetic fixtures; no live API, onchain provenance, freshness verification, catalog metric projection, fee/incentive projection or financial action. No new external dependencies. Full manual authority audit and other platforms remain open.

## 2026-12-13 — P08 Base Earn positions and earnings (ADR-0122)

Additive decodePosition, decodePositions and decodeEarnings; bounded independent wallet/vault policy, exact unsigned balances and signed-magnitude returns, optional USD text, reward availability, provider-specific net assets, period and custom window correlation. Official List Positions, Get Position and Get Earnings documentation reviewed. Clang 23 RPC+Keccak full configure/build, CTest 192/192, actual architecture gate, installation and standalone Earn consumer 8/8 PASS, session ce23208d-ef8d-4b15-b9e2-fbc5947eae42 exit 0. Targeted ASan/UBSan 8/8, lexical architecture and diff checks PASS, session 91574f61-121c-4a98-ade3-a4d8dfe24874 exit 0; leak detection disabled. Pinned formatter/layout verified three C++ files. Synthetic fixtures only; no live provenance, rolling-window duration/freshness validation, full schema qualification, automatic pagination, reward token approval, claims or other financial actions. No new external dependencies. Complete manual authority audit and other platforms remain open.

## 2026-12-13 — P08 Earn redemption and incentive observations (ADR-0123)

Additive decodeRedemption and decodeVaultObservation preserve independent Upshift wallet/vault/date correlation, exact gross/net atomic units and checked difference, simulation diagnostic consistency, documented incentive availability/staleness and bounded reported campaign count. Existing VaultDetails layout and decodeVault semantics retained; no campaign schema or fee schedule invented. Official Get Redemption, List Vaults and Get Vault references recorded. Clang 23 RPC+Keccak full configure/build, CTest 194/194, actual architecture gate, installation and standalone Earn consumer 10/10 PASS, session 0f189a69-bcce-43ae-b178-25f2565c4fe5 exit 0. Targeted ASan/UBSan 10/10, lexical architecture and diff checks PASS, session 24ce3ac6-0f19-4c7b-b53e-7e0d76bcfc98 exit 0; leak detection disabled. Pinned formatter/layout three C++ files PASS. Synthetic fixtures only; no actual service access, deployment verification, freshness, complete schema or financial actions. No new external dependencies. Full manual authority audit and platform qualification remain open.

## 2026-12-13 — P08 Tokenized Stocks reference catalog (ADR-0124)

Add optional Stocks component using existing Core and JSON owners. Official Base documentation overview/list-tokenized-stocks reviewed. Bounded passive catalog projection with distinct contract and security identifiers, normalized supply/multiplier/NAV wire number spelling, optional UTC timestamps and opaque paused-feature codes, unknown versus explicit zero, duplicate contract rejection and opaque pagination. Clang 23 RPC+Keccak full configure/build, CTest 198/198, actual architecture gate, installation and standalone Stocks consumer 4/4 PASS, session fb9c6ea8-afd1-4d4d-8eb0-5f8cffb7f272 exit 0. Targeted ASan/UBSan 4/4, lexical architecture and diff checks PASS, session 9c543d0e-e562-4f4d-b5e7-8bad5d322d02 exit 0; leak detection disabled. Pinned formatter/layout three files PASS after correction of declaration comment layout. No new external dependencies. Synthetic fixtures only; no live access, authenticated provenance, trading, custody, wallet information, eligibility, ISIN checksum, full schema or production qualification. Local 100-record limit; larger service pages and automatic pagination not supported. Full manual engineering-authority audit and other platforms remain open.

## 2026-12-13 — P08 Stocks protocol, NAV feed and normalized supply (ADR-0125)

Additive decodeProtocolContracts, decodeNavFeed and decodeTotalSupply; independent chain/token selection, bounded complete list validation, exact canonical numeric chain IDs, nonzero binary address validation, duplicate rejection, optional missing feed and exact normalized supply JSON number lexeme. Official Base endpoint documentation reviewed; scalar supply does not echo identity and depends on caller-owned association. Clang 23 RPC+Keccak full configure/build, CTest 201/201, actual architecture gate, installation and standalone Stocks consumer 7/7 PASS, session 22e8ab41-7d5e-4dc5-bef4-81a3b9c80bd1 exit 0. Targeted ASan/UBSan 7/7, lexical architecture and diff checks PASS, session 88fa654c-2a7b-4152-bc25-edd341fd3ada exit 0; leak detection disabled. Pinned formatter/layout verified three files. No new external dependency. Synthetic fixtures only; no live access, EIP-55 checksum, onchain provenance, price feed rounds or freshness, automatic transport, financial execution, other platform qualification or comprehensive manual authority audit.

## 2026-12-13 — P08 Stocks metadata and cached prospectuses (ADR-0126)

Additive decodeMetadata and decodeProspectuses; independent Base mainnet contract/ticker correlation, stable API route checks, optional bounded text, uppercase cache ticker, separate underlying ISIN, primary/supplementary type, Gregorian date and restricted ADGM PDF path. No download or redirect traversal; no inferred document availability from stable links. Official Get Token Metadata, List Cached Prospectuses, Get Token Prospectus and Get Token Icon documentation reviewed. Clang 23 RPC+Keccak full configure/build, CTest 203/203, actual architecture gate, installation and standalone Stocks consumer 9/9 PASS, session 21a8ac24-486b-42fe-9e93-1a167d7e0390 exit 0. Targeted ASan/UBSan 9/9, lexical architecture and diff checks PASS, session e6b275df-863c-4218-9de3-7bd4200e8ffa exit 0; leak detection disabled. Pinned formatter/layout three files PASS. No new external dependency. Synthetic fixtures only; restricted ASCII and ADGM document path profile may reject legitimate service values. No live service, document provenance, redirect processing, corporate actions, other platform or complete manual authority audit qualification.

## 2026-12-13 — P08 Stocks corporate actions (ADR-0127)

Additive decodeCorporateActions and decodeCorporateAction; bounded summary page, independent UUID/contract/ticker correlation, exact URI and status validation, normalized multiplier lexemes, opaque announcement event IDs, chronological history with nanosecond timestamp comparison, canonical uint64 block numbers and correlated transaction references. Official List/Get Corporate Action documentation reviewed. Clang 23 RPC+Keccak full configure/build, CTest 205/205, actual architecture gate, installation and standalone Stocks consumer 11/11 PASS, session eab661be-fab5-45b9-b1fb-f8382d8a96cb exit 0. Targeted ASan/UBSan 11/11, lexical architecture and diff checks PASS, session 585dbb1c-2f0d-4bcf-909d-26edd80860d0 exit 0; leak detection disabled. Pinned formatter/layout three C++ files PASS. No external dependency. Synthetic fixtures only; local URI/UUID/ASCII/status/history limits can reject legitimate service representations. No live service, onchain provenance, economic entitlement, schedule execution, balance adjustment, other platform or complete manual engineering-authority audit qualification.

## 2026-12-13 — P08 Stocks read request plans (ADR-0128)

Additive ReadRequest owns fixed-origin GET targets and independent decoder policy for all eight documented JSON routes; bounded explicit pagination, opaque percent-encoded cursor replacement and retained filters, typed response correlation without dispatch. Initial configuration session a5d31167-097a-4635-ab90-f93d59c4c318 failed because a closing CMake foreach parenthesis was omitted in two registrations; corrected before final build. Final Clang 23 RPC+Keccak full configure/build, CTest 206/206, actual architecture gate, installation and standalone Stocks consumer 12/12 PASS, session 02320fe9-a0ab-4513-b94e-f87ab996f3b5 exit 0. Targeted ASan/UBSan 12/12, lexical architecture and diff checks PASS, session dc522625-0fa9-4a9b-ab9c-a46d3f6cc84c exit 0; leak detection disabled. Pinned source layout three C++ files PASS. Synthetic tests only; caller owns actual response association, origin authentication and cursor provenance. No external dependencies, automatic transport, document/icon retrieval, live service, deployment verification, platform or full manual authority audit qualification.

## 2026-12-13 — P08 Earn read request plans (ADR-0129)

Additive ReadRequest owns fixed-origin GET targets and independent wallet/vault policy for all six documented read routes, including the existing VaultObservation decoder, custom earnings UTC bounds with encoded colon separators, and independently selected redemption date. Positions owns a bounded vault-policy set; borrowed views are reconstructed during correlation. Official List Vaults, Get Vault, List Positions, Get Position, Get Earnings and Get Redemption references reviewed. Documented list responses contain continuation metadata but no documented continuation query parameter; no invented pagination traversal. Clang 23 RPC+Keccak full configure/build, CTest 207/207, actual architecture gate, installation and standalone Earn consumer 11/11 PASS, session 1a86681f-1bf0-4b71-b243-a495531b7b46 exit 0. Initial sanitizer dispatch rejected by shared two-session limit; retried after capacity became available without interrupting other sessions. Targeted ASan/UBSan 11/11, lexical architecture and diff checks PASS, session a268447a-d1be-40df-86db-3a72ce7f30d1 exit 0; leak detection disabled. Pinned formatter/layout three files PASS. Synthetic fixtures only; caller owns origin authentication and actual response association. No external dependencies, credentials, dispatch, automatic pagination, write routes, financial effects, live qualification or comprehensive manual authority audit.

## 2026-12-13 — P08 Earn/Stocks abstract HTTP read bridge (ADR-0130)

Add optional ReadHttp module and installed component; owning typed GET plans, caller-declared origin match, bounded HTTP reply limit, Accept JSON, restricted single Content-Type validation for HTTP 200, separate start/transport/service/local failures, and owning completion for inline/deferred delivery. Clang 23 RPC+Keccak full configure/build, CTest 210/210, actual architecture gate, installation and standalone ReadHttp consumer 3/3 PASS, session 8ce779a3-893a-41f6-811a-6803e6d5510a exit 0. Targeted ASan/UBSan 3/3, lexical architecture and diff checks PASS, session e64c6e53-f3ed-4e94-8a0f-35f0d74bc7c1 exit 0; leak detection disabled. Pinned source layout three C++ files PASS. Local scripted adapter only; caller declaration is not authenticated origin proof, adapter owns actual association and exactly-once delivery. No new external dependency, credentials, automatic network dispatch, retry, redirect, pagination or financial effects. Live service, concrete TLS integration, document retrieval, other platforms and comprehensive manual authority audit remain open.

## 2026-12-13 — P08 local ReadHttp TLS integration (ADR-0131)

Test-only combined RPC/HTTPS profile registration and loopback fixture for Earn and Stocks plans. Clang 23 existing p02-https configure and targeted onchain_read_https_tests build succeeded; CTest base.read-https 3/3 PASS (2.16 s), session 0904601c-80fb-4866-a1c0-6c17d355f02c exit 0. Exact GET/Accept/empty-body/no-authorization checks, typed owned catalog results, HTTP 302 status without redirect, duplicate Content-Type, receive size limit and wrong TLS hostname with NotSent evidence. Pinned formatter/layout and lexical architecture checks PASS. The test-only origin declaration is explicitly synthetic; localhost authentication is not public service origin authentication. No production source/API/ABI/dependency changes, external network, credentials or financial effects. The standalone installed consumer is registered but not built or run in this increment; full combined-profile regression, compiler-scanned architecture gate for that profile, sanitizer and production origin binding remain unverified. Previous full RPC+Keccak 210/210 baseline is not a new test run.

## 2026-12-13 — P08 concrete ReadHttps origin binding (ADR-0132)

Additive nonvirtual HttpsHttpTransport::matchesOrigin and optional ReadHttps component in the combined RPC/HTTPS profile. Concrete submit checks the retained TLS DNS identity and exact port 443 before acceptance; no caller declaration. Abstract ReadHttp retains its existing contract. Clang 23 p02-https configure and targeted ReadHttps build, CTest 4/4 PASS (1.94 s), session 6b43c257-928b-46a2-84bf-afd8f9a91c4f exit 0. Rebuilt existing HTTPS test target and ran combined targeted regression 13/13 PASS (11.86 s), session c0237ee5-b739-444c-87ba-7e828a047d49 exit 0. Local fixture rejects incompatible service origins; configured matching service endpoints are cancelled before polling and report NotSent. No external service traffic or service-specific certificate. Pinned source layout five C++ files PASS after correcting an existing SYN-024 spacing issue and formatting the touched HTTPS implementation; lexical architecture and diff checks PASS. No new external dependencies. Existing layout and virtual interface retained; comprehensive ABI comparison not performed. Installed component and consumer registrations added but not executed; full combined-profile build/test, actual compiler-scanned architecture gate, ASan/UBSan, live service and full manual authority audit remain unverified.


## 2026-12-13 — P08 ReadHttps combined-profile qualification (ADR-0132)

Clang 23 RPC+Keccak+HTTPS full configure/build, CTest 231/231 PASS (19.94 s), actual compiler-scanned architecture gate PASS, installation and standalone installed ReadHttps consumer 4/4 PASS (2.24 s), session 9afb4a77-ecb4-4ca5-84e7-d2c7945804e2 exit 0. Targeted Clang 23 ASan/UBSan ReadHttps 4/4 PASS, session 8b4e700e-d399-4229-9054-0d00987d2a5e exit 0; leak detection disabled. Pinned source layout five files and lexical architecture PASS. Initial broader RPC/HTTPS/WSS rebuild session a59c6fa6-6639-408a-8f58-601ef095b3d6 intentionally stopped (SIGTERM) at 155/493 to reuse the warm RPC build; WSS was excluded from the completed profile. Existing build caches p02-rpc and p03-rpc-sanitizer now enable HTTPS. Existing HTTPS installation prefix reused; not a clean-prefix qualification. No production source, API, ABI or dependency change in this verification increment. Local fixtures only; authenticated live service, comprehensive ABI comparison, other platforms, complete manual authority audit and release qualification remain open.

## 2026-12-13 — P08 Stocks passive asset references (ADR-0133)

Additive AssetReadRequest for the documented non-JSON icon and prospectus GET routes. Own token/ticker policy and target; interpret HTTP 302 with exactly one bounded Location, distinguish documented 400/404/503 outcomes by endpoint, reject unexpected Location and unsupported statuses. Icon reference is opaque HTTPS-prefixed text, not a validated URL or approved destination; prospectus uses existing restricted ADGM path. No retrieval, automatic redirect, transport integration or provenance claim. Official Base Get Token Icon and Get Token Prospectus documentation reviewed. Clang 23 RPC+Keccak+HTTPS configure/build, CTest 232/232, actual compiler-scanned architecture gate and installation PASS; session 543e4383-d8d5-4ac6-8826-efb26e0d5824 then failed at installed Stocks consumer because cached OnchainBaseSdk_DIR still selected the old RPC-only installation. Explicitly corrected package directory; rebuilt installed Stocks consumer 13/13 PASS, targeted ASan/UBSan 13/13 PASS (leak detection disabled), session b8fed8a6-018d-4dfa-8121-89cf63b773e3 exit 0. Initial sanitizer dispatch rejected by shared session capacity; no other project process interrupted. Pinned source layout three files, lexical architecture and diff checks PASS. No external dependency, live service access, clean-prefix qualification, complete ABI comparison or comprehensive manual authority audit. Synthetic fixtures only.

## 2026-12-13 — P08 Stocks asset HTTP integration (ADR-0134)

Additive AssetReadRequest overloads for ReadHttp and ReadHttps; owned AssetResult, fixed-origin GET, bounded ignored body (16 KiB or smaller caller limit), preservation of Location multiplicity, typed service/status and transport errors, and no redirect traversal. Local scripted and loopback TLS fixtures; concrete Coinbase origin check rejects localhost, matching configuration cancelled before polling. Clang 23 RPC+Keccak+HTTPS full configure/build, CTest 234/234, actual compiler-scanned architecture gate, installation, standalone ReadHttp 4/4 and ReadHttps 5/5 PASS, session 7d3748ef-1b35-4668-a147-d9433a3dd3c8 exit 0. Targeted ASan/UBSan 9/9 PASS, session c3db8867-64b7-4170-ab9f-2bb92d01efeb exit 0; leak detection disabled. Pinned formatter/layout six C++ files, lexical architecture and diff checks PASS. No new external dependency. Existing installation prefix reused; no clean-prefix or comprehensive ABI qualification. No external service traffic, file retrieval, redirect destination validation, live schema or full manual engineering-authority audit qualification. Icon location remains opaque untrusted reference text.

## 2026-12-13 — P08 enriched Earn catalog observations (ADR-0135)

Additive CatalogEntry, CatalogObservation and decodeCatalogObservation; shared bounded single-parse catalog projection, exact signed APY basis points, exact USD decimal text, atomic-unit TVL and timestamps, optional Upshift incentive availability/staleness and bounded reported campaign count. Legacy Catalog, ReadResult and decodeCatalog behavior retained; incentive validation shared with existing detail decoder. Official List Vaults, Get Vault, Concepts and FAQ reviewed; no documented campaign-element schema or structured fee schedule established. No inferred fee constants, campaign eligibility or financial effects. Clang 23 RPC+Keccak+HTTPS configure/build, CTest 235/235, actual compiler-scanned architecture gate, installation and standalone Earn 12/12 PASS, session 565e543e-da79-4852-b15f-f99858ab950b exit 0. Targeted ASan/UBSan 12/12 PASS, session 5fb093ec-5125-42f0-ad84-efee1629de9f exit 0; leak detection disabled. Pinned source layout three C++ files, lexical architecture and diff checks PASS. Synthetic fixtures only; no new dependencies, external service traffic, clean-prefix or full ABI qualification, comprehensive manual authority audit. Existing HTTP read plan retains the legacy Catalog variant; enriched decoding is a separate additive API.

## 2026-12-13 — P08 enriched Earn catalog HTTP integration (ADR-0136)

Additive CatalogReadRequest, CatalogResult and CatalogCompletion reuse the existing bounded JSON bridge and concrete api.base.org:443 origin binding without changing legacy ReadResult or issuing a second request. Scripted and loopback TLS tests cover owned enriched results, exact USD text, continuation metadata, origin mismatch, non-200 status, invalid media type and malformed response. Clang 23 RPC+Keccak+HTTPS full configure/build, CTest 237/237, actual compiler-scanned architecture gate, installation, standalone ReadHttp 5/5 and ReadHttps 6/6 PASS, session b79db9ad-664e-4af2-8bed-c13722f00d07 exit 0. Targeted ASan/UBSan 11/11 PASS, session ff379880-676f-4584-8acb-3f3d0492f086 exit 0; leak detection disabled. Pinned source layout eight C++ files, lexical architecture and diff checks PASS. No external dependency, live traffic, automatic pagination, financial operation, clean-prefix or comprehensive ABI qualification. Campaign-element schema and fee schedule remain unestablished.

## 2026-12-13 — P08 Earn unsigned batch inspection (ADR-0137)

Additive inspectUnsignedBatch for independently reviewed ordered call expectations, wallet, provider/action, exact calldata bytes, zero native value, canonical Base chain, strict version and atomicity, with Gregorian estimated claim date for queued withdrawal. Reject nonempty capabilities and unknown fields rather than silently discard them. Passive summary only, no signing or executable payload. Official Base lending endpoint and Execute Calls documentation reviewed. Clang 23 RPC+Keccak+HTTPS full configure/build, CTest 238/238, actual compiler-scanned architecture gate, installation and standalone Earn 13/13 PASS, session cb7a214c-3c8a-44df-9956-5c50bfb8086f exit 0. Targeted ASan/UBSan 13/13 PASS, session ffe7a8bc-4c22-4d09-979d-0827fadefe04 exit 0; leak detection disabled. Pinned source layout three C++ files, lexical architecture and diff checks PASS. Inert synthetic fixtures only; exact byte matching does not prove semantic intent, deployment, approvals, amount, slippage, actual chain state or wallet compatibility. No POST construction, live service access, financial action, new external dependency, clean-prefix or comprehensive ABI qualification.

## 2026-12-13 — P08 clean-prefix and public catalog qualification; bounded HTTP chunked framing (ADR-0138)

Fresh prefix and six fresh installed consumers of f5802a1: Verify 10/10, Verify SQLite 17/17, Earn 13/13, Stocks 13/13, ReadHttp 5/5, ReadHttps 6/6 (64/64), session 2d3d8a52-9bfd-450a-8116-912731b620c9 exit 0. This used the prior verified SDK build, not a fresh SDK build. Opt-in public catalog fixture initially Earn PASS (two rows), Stocks InvalidReply/Unknown FAIL, session dd5fdf77-2958-4e3e-b953-6b80e93cce84 exit 8. One independent public header-only diagnostic of the documented GET observed HTTP 200 JSON with chunked transfer framing. Extended the existing bounded HTTPS parser to accept single HTTP/1.1 chunked coding with no Content-Length; no other codings, trailers, EOF framing or nonidentity content encoding. Targeted local chunked/rejections 2/2 PASS. Final Clang 23 RPC+Keccak+HTTPS full configure/build and CTest 239/239, actual compiler-scanned architecture, updated installation, rebuilt opt-in installed public catalog consumer 2/2 PASS (Earn 2 records/no continuation, Stocks 1 record/continuation; 0.69 s), session c8633709-29c7-42cc-ad7d-5ea873afd79f exit 0. Targeted ASan/UBSan HTTPS, ReadHttps and Verify 26/26 PASS, session 1f20ba43-8f67-4d6e-b110-b27e8a38a870 exit 0; leak detection disabled. Pinned source layout and lexical architecture PASS. Initial sanitizer dispatch encountered shared session limit; no unrelated process interrupted. No new dependency, credentials, wallet data, redirect traversal, financial action or release. Clean-prefix evidence precedes the HTTPS change; final public consumer used updated installation. No comprehensive ABI, all-route live schema, Verify real signed resource fixture/credentialed service, full ENSIP-15, onchain deployment or broader platform qualification. Official documentation reviewed; Morpho Borrow/Aave v4 forthcoming, Verify Onchain Sepolia-only is a distinct unimplemented surface. See P08_EXIT_REVIEW.md.

## 2026-12-13 — P08 public reference route compatibility (ADR-0139)

Expanded installed opt-in public fixture from two to eleven scenarios. Initial compile diagnostic fixed for enum AssetError versus variant JSON failures. Initial live 9/11 (session df76f359-49ff-4069-afc1-f255a3780bc6 exit 8): cached prospectuses HTTP 200 SizeLimit, metadata HTTP 200 InvalidSchema. Bounded diagnostic GETs observed 498 entries, 502 document occurrences, 130028 bytes and multiline UTF-8 description; three identical projected document references within their respective tickers. Official metadata/cache documentation rechecked. Raised local prospectus cap 256 to 512, retained independent 256 KiB, 4096-node and 32-document bounds, allowed JSON-validated UTF-8 description with LF and existing 4096-byte bound, rejected other ASCII controls and DEL. First correction live 10/11 (session b344244b-cedf-4d81-9937-e710b9a3d194 exit 8), cache DuplicateDocument. Coalesced identical URL/type/date within one ticker; conflicting metadata and duplicate tickers still rejected. Final Clang 23 RPC+Keccak+HTTPS regression 239/239, actual architecture, updated installation, installed Stocks 13/13 and live fixture 11/11 (4.81 s) PASS, session a4fc14aa-0dd0-4a66-96bc-aa00f80a2ba2 exit 0. Final Stocks ASan/UBSan 13/13 PASS, session 1d846f02-c8f5-42cc-a979-1ddf120965d2 exit 0, leak detection disabled; initial dispatch delayed by shared process capacity. Pinned source layout, lexical graph and diff checks PASS. Live cases: Earn catalog/detail; Stocks catalog, protocol, cache, action list, NAV, supply, metadata, icon and prospectus references. Discovery seeds same-service correlation, not independent deployment proof. No credentials, wallet data, financial action, asset retrieval, automatic page traversal, new dependencies, comprehensive ABI or clean-prefix qualification of this change. Corporate action detail and remaining Earn wallet-specific routes, Verify and P09 platform gates remain open.

## 2026-12-13 — P08 public Stocks continuation and action-detail qualification

Extended the existing opt-in installed public fixture with two additional bounded scenarios. Catalog uses page_size=1 and include_zero_supply=true, explicitly associates the first response cursor with nextPage, requires a different contract on the second one-record page and a nonrepeated cursor, and stops without further traversal. Corporate action detail uses one action from the public list, builds the fixed-origin detail request with its reported UUID/contract/ticker (not its URI), and checks the decoded correlated history. This same-service seed is not independent onchain provenance. Reviewed official List Tokenized Stocks, List Corporate Actions and Get Corporate Action documentation. Clang 23 rebuilt the independent installed consumer against the unchanged b80e1ce/364cef0 production artifacts updated in the existing prefix; CTest 13/13 PASS (4.85 s), session c3305035-30bb-4e76-bbb1-cf343fb7fea5 exit 0. Two distinct catalog pages and one announcement in the action detail observed. All ten documented public Stocks GET routes and the two public Earn vault routes now have positive live fixture observations; not exhaustive schema or deployment qualification. No new production code, API, ABI, dependencies, credentials, wallet data, downloads or transactions. Pinned source layout and lexical graph PASS. No new full SDK regression, sanitizer or clean-prefix run; previous 239/239 and Stocks 13/13 remain prior evidence only. Remaining: wallet-specific Earn reads, independent deployment trust, Verify and P09 platforms. P08 remains open; overall 8/12 (66.7%).

## 2026-12-13 — P08 passive Verify Onchain response inspection (ADR-0140)

Add restricted structural Onchain response inspection with caller-selected Base Sepolia context, strict three-field JSON, bounded nonzero identity hash and signature encoding, integer uint40 expiration and caller freshness budget. Return time summary only; no cryptographic validity, independent identity association, signing, service dispatch or authorization. Official Base Verify Onchain documentation reviewed. Clang 23 RPC+Keccak+HTTPS full configure/build, CTest 240/240, actual compiler-scanned architecture, updated installation and standalone installed Verify 11/11 PASS, session 64f06c1c-0c0c-4c32-99df-856aba371c24 exit 0. Targeted ASan/UBSan Verify 11/11 PASS, session 1528e815-897f-436f-85af-6c7c5e15dc81 exit 0; leak detection disabled. Pinned source layout three files, lexical architecture and diff checks PASS. Inert synthetic input only; no real signature or service credential, no new dependency. P08 remains open, overall 8/12 (66.7%).

## Owner-directed local verification policy (2026-12-13)

All three GitHub Actions workflows (ci, platforms, security) now use workflow_dispatch only; automatic push and pull_request triggers removed in response to the owner's exhausted hosted quota. Jobs, checks and qualification requirements remain intact. Routine build/test and diagnostic execution is on the development server, not hosted runners. Do not dispatch hosted runs without an explicit owner instruction. No repository-level branch protection or billing change; previously queued runs and hosted platform/provenance/LSan qualification are not verified by this change.

## 2026-12-13 — Owner-directed server-only verification

Removed all three tracked GitHub Actions definitions (ci.yml, platforms.yml, security.yml), superseding the earlier manual-only policy. AGENTS.md prohibits creating, restoring or dispatching hosted workflows; docs/CI.md retains local commands and labels prior hosted results historical. Reused the existing local Clang 23 RPC+Keccak+HTTPS build; CTest 240/240 PASS (41.36 s), lexical and compiler-scanned architecture PASS, session 74ca1d3e-afdf-417e-8c95-36572bab0800 exit 0. No production code or tests removed; no hosted run, branch protection, billing, historical run deletion or security/release gate waiver. Platform toolchains, independent provenance and leak-enabled qualification remain separate outstanding gates.

2026-12-13: server-only P08/P09/P10 supplemental verification. GitHub Actions history cleanup separately completed: 576 removed, remaining 0 confirmed by repository API; no hosted workflow. Added test-only fuzz_reference (Earn catalog projection agreement, Stocks identity/document uniqueness, Verify report correlation and lifetime bounds), synthetic corpus only; corrected two missing direct STL includes after first compile failure (b5c90449-017e-4579-9626-0283cc8c707b). Clang 23 instrumented SDK/harness, ASan/UBSan, 25,000 libFuzzer executions, CTest 2/2 including seed, 30.87 s, peak RSS 335 MiB; no failures detected; leak detection disabled. Same server session 9bf2b157-0436-4a75-bdd1-a1fd341074cb exited 0: GCC 16.2 neutral SDK incremental build, CTest 109/109, actual compiler scan and negative architecture checks PASS. Only production-file change corrects literal newline escapes in Stocks API documentation comments. No new dependencies or public behavior change. Not an exhaustive audit, live identity verification, release acceptance or non-Linux qualification. Emscripten/Android/Apple/Windows toolchains not active in inspected paths; P08/P09 remain open, P10 evidence only, 8/12 accepted.

## 2026-12-13 — Local optimized reference decoder baseline

Base production revision 974399a6f018d50a446001b5406efe51200f1a42, Clang 23.1.6, Release -O3 -DNDEBUG, Ubuntu 24.04.5, Intel Xeon Gold 6230R (one exposed CPU), 3.8 GiB RAM. Fresh standalone benchmark configure/build 58/58; CTest 1/1, session b7d931b5-5fdd-4dae-8816-a1eabc015a10 exit 0. Repeat CTest 1/1 exit 0. All batch checksums matched. Fifteen batch means per workload after two warmups. Recorded median microseconds/op, run 1 then run 2: Stocks 1 token (224 bytes) 4.8542 / 2.5159; Stocks 100 tokens (21302 bytes) 219.1351 / 233.1708; Prospectus cache 498 records (86062 bytes) 1337.4691 / 1191.3930; Earn 2 vaults (994 bytes) 12.7126 / 11.7951; Verify report (107 bytes) 0.9073 / 1.3454. Run 1 cache maximum batch mean 15.262 ms, indicating substantial variability; no controlled isolation or optimization claim. Synthetic local workload only. Separate attempted leak-enabled Verify inspection CTest timed out after 30 seconds without result; LSan gate stays open. No host-security changes or bypass, no GitHub Actions, no new production dependency or source behavior change. P10 remains Planned pending P08/P09 acceptance; this is supporting evidence, not a phase exit. See docs/PERFORMANCE.md.

## 2026-12-13 — P08 targeted sanitizer requalification

At 430c183, rebuilt Verify, Earn and Stocks in the existing Clang 23 Debug RPC/HTTPS ASan/UBSan tree. Leak-enabled identity.verify.onchain-inspection with a 20-second CTest bound timed out (session 3391c5a5-61c8-437c-8ecf-f0226a6a964c, exit 8); runtime reported ptrace appears blocked and child signal 31. This is a runner limitation diagnostic, not a leak verdict. No host security changes or bypass attempted. Separate ASan/UBSan run with detect_leaks=0 passed all 37 targeted tests (Stocks 13, Earn 13, Verify 11; 0.98 s), session cc955a53-1113-48b5-a55c-1f68f5ca7413 exit 0. Lexical, compiler-scanned RPC/Keccak/HTTPS and negative architecture checks passed. No production changes, hosted CI or phase acceptance. Independent leak-enabled, platform, provenance and live service gates remain open; overall 8/12 accepted.

## 2026-12-13 — GCC 16.2 targeted P08 qualification

At 3b96eab, configured the existing GCC 16.2 Debug combined profile and built the Verify, Earn and Stocks targets and required dependencies. Session 5b403688-3857-44cd-82da-72b1580c7016 exit 0: targeted CTest 37/37 (Stocks 13, Earn 13, Verify 11; 0.19 s). This is a targeted ordinary Linux build, not a full combined rebuild, fresh installation, GCC sanitizer qualification of these modules, or independent resource-bearing signature proof. Attempted independent synthetic signature fixture generation in the preceding increment was blocked before execution; no signature fixture created. P08/P09 remain open; no hosted CI, new dependency or production source change. Overall 8/12 accepted.

## 2026-12-13 — GCC 16.2 clean installed P08 consumers

Production revision 0785f73 (subsequent 0d2c8f5 changes compatibility documentation only). Previously absent build/p09-gcc16-p08-install and build/p09-gcc16-p08-prefix: GCC 16.2, Ninja, Debug -g0, BUILD_TESTING=OFF, RPC enabled with Boost.JSON 1.83.0 /usr, HTTPS/WSS/Keccak/Secp256k1/Journal/sanitizers disabled. Configure, full production build 291/291 and project-local installation PASS. Three fresh independent consumer trees configured and built against that prefix, including rebuilding installed module interfaces: Verify 11/11 (0.04 s), Earn 13/13 (0.06 s), Stocks 13/13 (0.14 s). Session 97c74d2a-062b-4337-b6c7-02958b05e351 exit 0, 37/37 installed tests. No production source change, hosted CI, cross-compiler ABI claim, full SDK test suite, leak-enabled or independent live-service qualification. P08/P09 remain open; overall 8/12 accepted. Free disk 2.4 GiB; reuse existing trees for subsequent targeted verification.

## 2026-12-13 — Earn service error projection (ADR-0141)

Add independent `decodeServiceError` in the owning Earn module, eight documented HTTP rejection statuses and owned, bounded untrusted errorType/errorMessage/correlationId metadata. Legacy success decoders, dependency graph and transport behavior unchanged. No automatic retry, credentials or financial operation. V3: existing Clang 23 RPC+Keccak+HTTPS build, `cmake --build build/p02-rpc --parallel 1 --target onchain_earn_tests onchain_read_http_tests onchain_read_https_tests` and CTest regex `^(base[.]earn|base[.]read-http|base[.]read-https)[.]` PASS 25/25 (5.63 s), session 810cd613-5e2c-47d9-b411-2b63a2c4e7a4 exit 0. Updated existing installation and independent Earn consumer 14/14; ASan/UBSan Earn 14/14 (detect_leaks=0), session 3ef34b00-f5d8-4051-a84a-cb63744a96c4 exit 0. After test-only clang-format correction, rebuilt and reran SDK Earn, installed Earn and instrumented Earn: 14/14 each (0.05, 0.05, 0.24 s), session 920fbb50-5263-4156-bedc-602e1ec602e5 exit 0. Clang-format 18.1.3 and source layout three files, lexical/actual/negative architecture, pinned knowledge contract and diff checks PASS. No hosted CI, live rejection envelope, UTF-8 error text support, full SDK regression, independent leak-enabled, GCC requalification of this increment or cross-platform claim. Prior installed GCC ReadHttp session 718dfd1a-123c-437f-9210-4c518266ad19 failed 5/5 at loader startup (system libstdc++ lacks GLIBCXX_3.4.35); no functional verdict or host runtime changes. P08/P09 remain open, overall 8/12. Next: compose typed failure observation at the read bridge without changing legacy result variants; address GCC runtime selection independently.

## 2026-12-13 — Detailed Earn HTTP rejections (ADR-0142)

V3 additive public API: `submitDetailed` for ordinary Earn and enriched catalog reads in ReadHttp/ReadHttps. Reuses request ownership, exact origin checks, media validation, completion and ADR-0141 decoder; legacy API and dependency graph unchanged. Clang 23 existing RPC/Keccak/HTTPS profile: `cmake --build build/p02-rpc --parallel 1 --target onchain_read_http_tests onchain_read_https_tests` then `ctest --test-dir build/p02-rpc -R '^base[.]read-(http|https)[.]' --output-on-failure --no-tests=error --timeout 30` PASS 13/13 (5.77 s), session 2ec9f6cb-d364-4167-99ca-135dc22c35c3 exit 0. Updated existing local installation; independent installed ReadHttp 6/6 and ReadHttps 7/7 (0.02 and 5.52 s); same targeted CTest in build/p03-rpc-sanitizer ASan/UBSan 13/13 (5.63 s), detect_leaks=0, session 0efd9d17-7f70-4e59-aee1-0adbaea19c91 exit 0. Pinned clang-format 18.1.3 and source layout six files, lexical/actual/negative architecture, knowledge contract and diff checks PASS. No production service, retry, credentials, financial operation, new dependency, hosted CI, full SDK regression, GCC or non-Linux qualification. Local TLS fixture uses synthetic origin association. P08/P09 remain open, 8/12 accepted. Next: correct project-local GCC consumer runtime configuration and verify affected profile; then independent P08 implementation gates.

## 2026-12-13 — GCC installed ReadHttp runtime correction

At 84dce1e, configured existing GCC 16.2 independent ReadHttp consumer with `CMAKE_BUILD_RPATH` pointing to the approved compiler's lib64 directory (local build cache only). Initial build session 3ae21f33-dd69-4880-aad0-1673fface254 failed because installed interfaces predated ADR-0141/0142; no test was run. Rebuilt the affected onchain_read_http target and dependencies in existing RPC-only GCC installation tree, updated the existing prefix, rebuilt consumer and ran all six tests including detailed-errors: session e1b0c195-066a-4644-ae95-8f348a5d78d7 exit 0, 6/6 (0.02 s). This resolves the earlier GLIBCXX_3.4.35 loader failure for this consumer; no host library replacement, hardcoded SDK export RPATH, test exclusion, hosted CI, clean full rebuild or new dependency. GCC HTTPS, other platform qualification and release gates remain open; 8/12 accepted.

## 2026-12-13 — Opt-in extended ASCII Basenames (ADR-0143)

V3 additive Basenames API: normalizeExtendedAsciiName/nameHashExtendedAscii, shared internal validation and hashing, ASCII hyphen/dollar/leading-underscore subset with ENSIP-15 positional checks and unchanged local size limits. Legacy strict APIs and primary confirmation unchanged. Existing Clang 23 RPC/Keccak/HTTPS: `cmake --build build/p02-rpc --parallel 1 --target onchain_basenames_tests onchain_basenames_keccak_tests onchain_basenames_resolver_tests onchain_basenames_resolver_rpc_tests` and `ctest --test-dir build/p02-rpc -R '^identity[.]basenames[.]' --output-on-failure --no-tests=error --timeout 30` PASS 15/15 (0.45 s), session 491c0142-1167-49f1-ba20-60325bd3ce10 exit 0. Existing six frozen namehash and two reverse-node Keccak vectors pass; both hash entry points match the six ordinary-name vectors. No independent punctuation-bearing hash oracle yet. GCC 16.2 RPC-only affected three targets rebuilt and installed; existing independent consumer reconfigured against updated prefix and matching local RPATH, 6/6 (0.54 s). Clang ASan/UBSan affected Basenames and resolver targets 14/14 (0.31 s), detect_leaks=0, no concrete Keccak in that profile. Session 8d88adf6-6518-412f-b570-5b54475f1066 exit 0. Pinned clang-format 18.1.3 and source layout four C++ files, lexical/actual/negative architecture, knowledge contract and diff checks PASS. No new dependency, hosted CI, live service, full Unicode ENSIP-15 implementation, full SDK regression or non-Linux claim. P08 remains open; 8/12 accepted. Next eligible increment: independent punctuation-bearing namehash vectors and explicit extended-profile same-block primary correlation without changing the strict legacy default.

## 2026-12-13 — Extended ASCII primary-name observation correlation (ADR-0144)

V3 additive API: confirmPrimaryNameExtendedAscii, shared internal correlation and unchanged strict API; only explicit forward hash profile differs. Existing block, chain, calldata, record, and account checks retained, no implicit normalization or identity authentication. Clang 23 RPC/Keccak/HTTPS target onchain_basenames_resolver_rpc_tests rebuilt; `ctest --test-dir build/p02-rpc -R '^identity[.]basenames[.]' --output-on-failure --no-tests=error --timeout 30` PASS 16/16 (0.17 s), session 155e1866-b714-4d9c-a59e-8ea1e32d6608 exit 0. Existing installed prefix refreshed, standalone resolver RPC consumer rebuilt 5/5 (0.03 s); targeted Clang ASan/UBSan resolver RPC 5/5 (0.17 s), detect_leaks=0, session cb9433c8-9466-41e8-a368-16a0000e9b2a exit 0. New scenario repeats all 24 observation mismatch checks and other existing rejection cases with punctuation-bearing name, tests strict rejection, malformed names and owned result. Pinned clang-format 18.1.3/layout three files, lexical/actual/negative graph, knowledge contract and diff checks PASS. Independent punctuation-bearing namehash oracle not executed: Python Crypto unavailable and direct Cast command not allowlisted. Graphify has no indexed SDK project; source inspected directly. No new dependency, live service, hosted CI, full ENSIP-15, GCC requalification of this increment, leak-enabled or non-Linux result. P08 remains open, overall 8/12. Next eligible independent work: extend local P10 representative RPC codec measurements; P08 full normalization and independent deployment/service qualification remain mandatory.

## 2026-12-13 — Supplemental P10 JSON-RPC performance measurements

At 363ba6c, extended standalone Release reference benchmark from nine to thirteen workloads (scalar success, remote error, one/hundred log decode and typed projection). V2 test-only increment, no production source or external dependency change. Existing Clang 23.1.6 Release tree: configure `cmake -S tests/benchmark -B build/p10-reference-benchmark`, `cmake --build build/p10-reference-benchmark --parallel 1`, then `ctest --test-dir build/p10-reference-benchmark -V --no-tests=error` twice. Both runs 1/1 with all 13 expected checksums; session dadeda51-d69d-45c3-a9cc-f3ab8e0c9f5a exit 0, 18.21 and 21.42 s. Four workload medians run 1/run 2 (ns/op): scalar 4226.3/4946.7, error 9808.2/7782.8, one log 26409.6/35396.2, hundred logs 2801458.4/3903472.7. Full table in PERFORMANCE.md. Existing core/ABI benchmark blocks formatted mechanically by pinned clang-format 18.1.3; behavior unchanged. Format/layout and diff checks passed. Significant uncontrolled timing variability; no performance claim, network, hosted CI, new full SDK regression or production release qualification. P10 supplemental evidence only; dependencies and security gates remain open, 8/12 accepted. Next: qualify remaining P08/P09 functional surfaces and profile representative RPC workloads under controlled conditions.

## 2026-12-13 — Bounded Unicode Earn diagnostics (ADR-0145)

V2 existing API behavior extension: only errorMessage accepts JSON-validated UTF-8; retain 2048 decoded bytes, 16 KiB body cap, ASCII identifier restrictions, reject C0/C1 controls, DEL and Unicode line/paragraph separators. Message remains untrusted; contextual escaping and redaction required. No signature/layout change, new dependency, automatic retry or financial action. Tests cover escaped/literal Unicode, malformed UTF-8, exact byte limit, rejected controls and identifiers, and preservation via ReadHttp. Initial build session d7b230d5-2760-46f0-a994-f516e601f83f failed during overlapping source formatting; final source inspected, formatting completed before rebuild. Existing Clang 23 RPC/Keccak/HTTPS build: `cmake --build build/p02-rpc --parallel 1 --target onchain_earn_tests onchain_read_http_tests onchain_read_https_tests` and `ctest --test-dir build/p02-rpc -R '^(base[.]earn|base[.]read-http|base[.]read-https)[.]' --output-on-failure --no-tests=error --timeout 30` PASS 27/27 (6.20 s), session f5eab4e8-99fb-4998-9108-9c63f5523f2b exit 0. Pinned clang-format 18.1.3/layout four C++ files, lexical and actual module architecture, diff checks PASS. No installed consumer, sanitizer, GCC, live service or full SDK regression for this increment. Official Earn errors page could not be retrieved during this increment; no new service-schema claim. P08 remains open; 8/12 accepted. Next: targeted installed and sanitizer requalification; then remaining P08/P09 functional gates.

## 2026-12-13 — Installed and instrumented Unicode Earn qualification

At ae1ba92, refreshed the existing Clang 23 RPC/Keccak/HTTPS installation from build/p02-rpc, rebuilt standalone Earn and ReadHttp consumers: 14/14 (0.05 s) and 6/6 (0.03 s). Rebuilt the same two SDK test targets in build/p03-rpc-sanitizer, then `cmake -E env ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build/p03-rpc-sanitizer -R '^(base[.]earn|base[.]read-http)[.]' --output-on-failure --no-tests=error --timeout 30`: 20/20 (0.30 s); session 3674a767-1020-46bd-a388-a935bc76de8a exit 0. Rebuilt onchain_read_http and required Earn dependencies in existing GCC 16.2 RPC-only build/p09-gcc16-p08-install, refreshed its install prefix, configured Earn consumer with approved local GCC runtime RPATH, rebuilt both independent consumers and ran all tests: Earn 14/14 (0.12 s), ReadHttp 6/6 (0.02 s), session 4f52b1d7-675d-4714-afc5-e8468b75f97f exit 0. Total supplemental 60/60 executions. No new production change, hosted CI, full clean SDK regression, installed or instrumented HTTPS requalification of this increment, leak-enabled or non-Linux result. No new documented Earn pagination query contract verified; continuation remains intentionally unimplemented, per ADR-0129. P08/P09 remain open, 8/12 accepted. Prioritize unresolved functional gates rather than repeating completed diagnostic tests.

## 2026-12-13 — Independent extended ASCII namehash vectors

At add37ff, added five synthetic canonical punctuation-bearing namehash fixtures covering hyphen, leading underscores and dollar sign. Independent oracle: OpenSSL 3.5.5 KECCAK-256 in the local analysis environment, recursively hash each ASCII label from right to left as Keccak256(parent || Keccak256(label)), starting with 32 zero bytes. Verified empty Keccak digest and reproduced all six frozen Cast namehash vectors exactly before generating new fixtures. SDK tests run on the authorized server: `cmake --build build/p02-rpc --parallel 1 --target onchain_basenames_keccak_tests`, `ctest --test-dir build/p02-rpc -R '^identity[.]basenames[.]' --output-on-failure --no-tests=error --timeout 30`, and verbose Keccak case. Session f36ffa49-5aa1-4ca2-9e3d-58e3a3655c7f exit 0, 16/16 Basenames CTest cases (0.30 s), verbose Keccak confirms six strict, two reverse-node and five extended comparisons, including strict API rejection of the new names. Pinned clang-format 18.1.3/layout and diff checks PASS. V2 test-only evidence, no production source, dependency, hosted CI, live resolver, full ENSIP-15 or independent signature claim. Resolves the specific missing punctuation-bearing namehash oracle identified in ADR-0143/0144; full normalization and deployment qualification still open. Overall 8/12 accepted.

## 2026-12-13 — Bounded Stocks catalog sequence (ADR-0146)

V3 additive API decodeCatalogSequence, validates up to eight already received catalog pages (800 records), exact cursor progression, repeated cursors and cross-page duplicate contract addresses; preserves final optional continuation, record order and decoder errors, owns result. Caller associates authenticated replies and unchanged filters; no implicit fetch, new dependency or production financial action. Existing Clang 23 RPC/Keccak/HTTPS: `cmake --build build/p02-rpc --parallel 1 --target onchain_stocks_tests onchain_read_http_tests` and `ctest --test-dir build/p02-rpc -R '^(base[.]stocks|base[.]read-http)[.]' --output-on-failure --no-tests=error --timeout 30` PASS 20/20 (0.44 s), session bf8a357f-2420-4d4d-9992-e2e2d3fe9014 exit 0. New scenario tests positive and partial sequences, absent and empty terminal cursor, wrong cursor, repeated cursor and cycle, cross-page duplicates, ownership, page cap and error propagation. Lexical/actual module architecture, pinned clang-format 18.1.3/layout three C++ files and diff checks PASS. No independent installed or sanitizer requalification yet, no live multi-page qualification, full SDK regression, GCC or non-Linux result. P08 remains open; 8/12 accepted. Next: targeted installed and sanitizer qualification of the new Stocks API, then remaining functional gates.

## 2026-12-13 — Installed Stocks sequence and RPC profile test correction

At dd6fd96, refreshed existing Clang 23 installed prefix and rebuilt independent Stocks consumer: 14/14 (0.09 s). Rebuilt onchain_stocks_tests in build/p03-rpc-sanitizer; ASan/UBSan `ctest --test-dir build/p03-rpc-sanitizer -R '^base[.]stocks[.]' --output-on-failure --no-tests=error --timeout 30` with detect_leaks=0 and halt_on_error=1: 14/14 (0.32 s), session 2efb2edf-f06a-4f4b-901b-b218fd714ffa exit 0. GCC 16.2 RPC-only onchain_stocks target rebuilt, prefix refreshed and standalone Stocks consumer configured with local compiler runtime RPATH, rebuilt and tested: 14/14 (0.10 s), session c94bdb76-d18a-442c-8ff2-8faca8c7b0d8 exit 0. Supplemental 42/42 executions. P09 negative profile test initially rejected the wrong reason because a relative CMAKE_PREFIX_PATH failed to locate the installed package; absolute-path invocation passed. Corrected tests/rpc_profile_negative.py to resolve build/prefix inputs and require that the intended package configuration is actually found before accepting the missing Boost-prefix rejection. Both relative and absolute invocations with build/p09-gcc16-combined, build/p09-gcc16-p08-prefix and /opt/gcc-16.2.0/bin/g++ now pass all four expected rejection checks. Uses existing combined codemodel and RPC-only installed prefix; no fresh combined build claimed. Test-tool correction only; no production code or dependency change, hosted CI, live multi-page sequence, leak-enabled or non-Linux qualification. P08/P09 remain open, 8/12 accepted.

## 2026-12-13 — Bounded Stocks corporate action sequence (ADR-0147)

V3 additive API decodeCorporateActionSequence with shared private catalog/action sequence implementation. Eight-page/800-record bound, exact cursor progression, duplicate UUID rejection, same optional token policy for every action page, preserved order and final continuation. Distinct actions for the same contract accepted; prior catalog API and identity checks unchanged. Clang 23 RPC/Keccak/HTTPS: rebuilt Stocks and ReadHttp test targets, `ctest --test-dir build/p02-rpc -R '^(base[.]stocks|base[.]read-http)[.]' --output-on-failure --no-tests=error --timeout 30` PASS 21/21 (0.18 s), session 266516be-7f4a-4084-9cb4-eb01d352b15c exit 0. Updated existing installation and rebuilt standalone Stocks consumer 15/15 (0.20 s); targeted ASan/UBSan Stocks 15/15 (0.84 s), detect_leaks=0, session 5567cda7-a70e-4a80-bd05-0f5dbe58e355 exit 0. Lexical/actual architecture, pinned clang-format 18.1.3/layout three files, upstream knowledge contract and diff checks PASS. No hosted CI, new dependency, automatic fetch or financial effects. No GCC requalification of this increment, live multi-page sequence, leak-enabled, full SDK regression or non-Linux result. P08 remains open; 8/12 accepted.

## 2026-12-13 — Earn position observations (ADR-0148)

V3 additive API decodePositionObservation/decodePositionsObservation: exact optional gross-minus-net atomic-unit difference and explicit missing independently expected vault IDs, preserving record/policy order and continuation. Existing API/layout and transport unchanged. Official List Positions/Get Position documentation rechecked; missing net does not imply zero fees and missing rows do not establish zero balances. No fee schedule or portfolio completeness claim. Clang 23 RPC/Keccak/HTTPS affected Earn/ReadHttp targets rebuilt, CTest 21/21 (0.09 s), session c019979a-3a2e-4353-b4da-931628f862f8 exit 0. Updated installed prefix and independent Earn consumer 15/15 (0.08 s); targeted ASan/UBSan Earn 15/15 (0.28 s), detect_leaks=0, session 2d921862-bc55-45da-9e99-df5e5360205e exit 0. Supplemental prior ADR-0147 GCC 16.2 RPC-only Stocks rebuilt/installed and independent consumer 15/15 (0.09 s), session a34ce568-1f16-4cbf-821b-2519ca682470 exit 0. Lexical and compiler-scanned architecture, pinned clang-format 18.1.3/layout three files and diff checks PASS. No hosted CI, dependencies, live wallet reads or financial effects. No GCC requalification of ADR-0148, leak-enabled, full SDK regression or non-Linux claim. P08 remains open; 8/12 accepted.

## 2026-12-13 — Owning Earn position observation reads (ADR-0149)

V3 additive PositionReadRequest/PositionReadResult, private wrapper of existing owning ReadRequest and factory validation; ordinary and detailed ReadHttp/ReadHttps overloads reuse transport and diagnostic contracts. Legacy ReadRequest layout and ReadResult alternatives unchanged. Scripted and local TLS cases cover both routes, policy ownership, exact target, origin rejection, gross/net difference, missing-vault observations and typed rejection. Initial Clang 23 RPC/Keccak/HTTPS Earn/ReadHttp/ReadHttps targeted CTest 30/30 (7.08 s), session 8ebdf7fd-f01e-4042-b1d8-d18c8b4f9628 exit 0. Initial formatter identified three missing blank lines in new aliases; corrected after build, pinned clang-format 18.1.3/layout eight C++ files PASS. Final affected bridge rebuild and CTest 15/15 (6.77 s), existing install refreshed and independent ReadHttp 7/7 (0.02 s), ReadHttps 8/8 (5.31 s), targeted ASan/UBSan ReadHttp/ReadHttps 15/15 (6.74 s), detect_leaks=0; session a678df4e-b338-40a3-9e0f-8f859c40f9c0 exit 0. Lexical/compiler-scanned module architecture and diff checks PASS. No new dependency, hosted CI, financial operation, implicit pagination, live wallet read, GCC requalification of this increment, full SDK regression or leak-enabled claim. Local TLS uses simulated service association; P08 remains open, 8/12 accepted.

## 2026-12-13 — Installed GCC Earn positions and live Stocks sequences

At 4065367, rebuilt onchain_read_http and Earn dependencies in existing GCC 16.2 RPC-only production tree build/p09-gcc16-p08-install, refreshed its installation, rebuilt standalone Earn and ReadHttp consumers with existing local GCC runtime selection. Earn 15/15 (0.13 s), ReadHttp 7/7 (0.04 s); session 5abd0c27-cd85-4a7e-8686-7152604568ec exit 0. Qualifies ADR-0148/0149 in that scope, not GCC HTTPS. Expanded the existing opt-in public-catalog consumer with two explicit two-page GET scenarios for Stocks catalog and corporate actions, using the installed Https adapter with resolved fixed api.coinbase.com:443, system trust, bounded reply/deadline, exactly one completion, a narrow fixture JSON media profile and owning raw replies held only in memory. Reuse ReadRequest::nextPage, the per-page decoder and actual decodeCatalogSequence/decodeCorporateActionSequence APIs. No credentials, redirect, retry, further traversal, body/cursor logging, wallet or financial action. First run 2/2 (0.92 s), session 24dd7926-96e3-4116-a24b-810598cc9321 exit 0; strengthened first-page record count check, rebuilt and repeated 2/2 (0.87 s), session e04ad6be-0aca-4b9e-a1c6-2aaa30920c89 exit 0. Both scenarios observed one record per page, distinct identities, valid cursor progression and nonempty final continuation. Resolves the bounded live two-page observation gap for ADR-0146/0147, not entire history/catalog, market completeness, deployment or economic trust. No new production source/dependency, hosted CI, full SDK regression, non-Linux or leak-enabled result. Pinned source layout/format and diff checks PASS. P08/P09 remain open, overall 8/12 accepted.

## 2026-12-13 — Explicit UTF-8 Basenames provider boundary (ADR-0150)

At 479174d, V3 additive NameNormalizer, normalizeUtf8Name and nameHashNormalizedUtf8; shared canonical hash loop, independent provider selection, local UTF-8 and byte/label checks, explicit canonical equality. Existing strict/extended ASCII and resolver correlation unchanged. Official ENSIP-15 reviewed; no default or conformance-qualified normalizer supplied. Clang 23 RPC/Keccak/HTTPS Basenames and resolver targets rebuilt and CTest 17/17 (0.27 s), session caf61ab9-a1cc-4be3-9f40-f04e52ca3d5a exit 0. Independent OpenSSL 3.5.5 KECCAK-256 in local environment reproduced known empty digest and eth namehash; generated three UTF-8 byte-level vectors (two-, three-, four-byte code points), tested with restricted fixture-only normalizer. Initial installed test session e707d2b6-66f0-41aa-a8b9-54490585f6cb failed due to refreshing Clang prefix while consumer used older GCC prefix; no sanitizer ran in that chain. Final test changes rebuilt and retested Clang 17/17 (0.33 s), verbose Keccak 1/1 (0.23 s; 6 strict, 2 reverse, 5 extended, 3 UTF-8 vectors); rebuilt GCC 16.2 RPC-only Basenames and resolver components, refreshed correct installed prefix and independent Basenames consumer 7/7 (0.04 s); targeted ASan/UBSan Basenames 7/7 (0.14 s), detect_leaks=0, session f10c0ce5-46c8-4860-8309-e51638c8e37c exit 0. Pinned source layout/format, lexical/actual architecture, knowledge contract and diff checks PASS. No new dependency, hosted CI, full SDK regression, full ENSIP-15 conformance, live resolver, non-Linux or leak-enabled qualification. Full manual engineering-authority audit not claimed. P08 remains open, 8/12 accepted. Next eligible: explicit same-block UTF-8 primary-name correlation using the caller-selected normalization boundary, then qualify a concrete ENSIP-15 implementation and corpus separately.

## 2026-12-13 — Explicit UTF-8 primary-name correlation (ADR-0151)

At 622621c, V3 additive confirmPrimaryNameNormalizedUtf8 integrates the caller-selected NameNormalizer and Keccak provider with the existing four-observation same-block correlation. Shared private forward-hash callable preserves original validation order, ASCII profiles, exact chain/block/target/calldata checks and account match. Basenames becomes a public existing dependency of BasenamesResolverRpc; no new graph edge. Synthetic UTF-8 tests reuse all 24 observation mismatch mutations and missing/wrong-kind/account/block/provider tests; additionally reject both ASCII profiles for the Unicode candidate, noncanonical decomposed text, malformed UTF-8 and normalizer failure, and verify output ownership. Clang 23 RPC/Keccak/HTTPS `cmake --build build/p02-rpc --parallel 1 --target onchain_basenames_resolver_rpc_tests` then `ctest --test-dir build/p02-rpc -R '^identity[.]basenames[.]' --output-on-failure --no-tests=error --timeout 30` 18/18 (0.18 s), session 7c58f458-fcb6-45fd-9dc4-d677e47123c6 exit 0. Updated Clang install, standalone resolver RPC consumer 6/6 (0.03 s); targeted ASan/UBSan resolver RPC 6/6 (0.13 s), detect_leaks=0, session 3b933df3-18b2-44cf-a06b-b764ecf82598 exit 0. Removed redundant explicit Basenames link from standalone consumer, reconfigured/relinked using only BasenamesResolverRpc, 6/6 (0.03 s), session 228a428d-2ca5-4277-ad19-0b9dce6c307d exit 0. Pinned source layout/format, lexical/actual/negative architecture, knowledge contract and diff checks PASS. No hosted CI, new third-party dependency, live RPC, identity authentication or financial effects. No GCC requalification of this increment, full SDK regression, complete pinned manual audit, concrete ENSIP-15 provider/corpus, leak-enabled or non-Linux evidence. P08 remains open, 8/12 accepted. Next: concrete normalizer candidate and official corpus evaluation without introducing mandatory JS/runtime dependencies; independent deployment and live resolver qualification remain separate.

## 2026-12-13 — Caller-driven Basenames primary-name acquisition (ADR-0152)

At 07e9aeb, V3 additive PrimaryNameSession, explicit PrimaryNameProfile, nested typed failures and phase observation. Compose four existing ReadSession instances, with up to twelve requests and final shared correlation, same block/options, no fallback or retry. Scripted scenario covers all three profiles, exact request bodies, absence, invalid name, final block mismatch, account mismatch, cancellation, terminal behavior, invalid profile and destruction/drain. Initial format check rejected constructor initializer layout; corrected. Initial Clang test compilation session 5639f8c4-ed9c-45ff-acab-561b26b698c8 failed because test compared nested variants containing non-equality-comparable RPC failure types; corrected to inspect exact alternatives without changing production error contract. Final Clang 23 RPC/Keccak/HTTPS targeted build and Basenames CTest 19/19 (0.19 s), session 3e97b7c5-5b43-47cb-8ab1-24b13bcfe930 exit 0. Refreshed installed Clang prefix, independent BasenamesResolverRpc consumer 7/7 (0.05 s); targeted ASan/UBSan resolver RPC 7/7 (0.16 s), detect_leaks=0, session c2e4c96d-4e11-4370-8364-2d8514ab7f1f exit 0. Lexical and compiler-scanned architecture and pinned formatter checks passed. ENSIP-15 reference, Zig C ABI and Rust candidate upstream documentation reviewed; no candidate adopted, downloaded, built or independently conformance-tested. License/provenance and concrete normalizer qualification remain open. No new dependency, hosted CI, live RPC, write, full SDK regression, GCC qualification of ADR-0151/0152, full manual pinned-authority audit, leak-enabled or non-Linux evidence. P08 remains open, 8/12 accepted. Next: independent isolated EVM test of composed session and GCC qualification; concrete normalizer and live deployment qualification separate.

## 2026-12-13 — Independent EVM and GCC primary-name acquisition qualification

At f9f7bd3, extended the existing independent installed Basenames EVM consumer with a separate composed PrimaryNameSession scenario, preserving the manual scenario. Both exercise restricted ASCII with actual SDK EthashKeccak against the same digest-checked synthetic contract runtimes in the existing isolated Anvil fixture; supervisor independently matches each of twelve exact request IDs/methods/parameters and forwards only the fixed reference read sequence. Zero unlocked accounts, no signed transaction, network-disabled disposable node, block and code unchanged during reads. Reconfigured the existing Clang 23 consumer against the refreshed build/p08-clean-f5802a1-prefix, rebuilt and ran `ctest --test-dir build/p08-basenames-evm-consumer -V --no-tests=error`: 2/2 (manual 8.66 s, composed 6.19 s, total 14.86 s), session 7844d820-b7c8-41eb-97fb-6f5f938478f9 exit 0. GCC 16.2 existing combined profile rebuilt onchain_basenames_resolver_rpc_tests; `ctest --test-dir build/p09-gcc16-combined -R '^identity[.]basenames[.]resolver[.]rpc[.]' --output-on-failure --no-tests=error --timeout 30`: 7/7 (0.05 s), session 2e9ac3a8-220c-4010-8ea5-7bdd868f4639 exit 0, covering ADR-0151/0152 scripted Unicode and composed lifecycle cases. Pinned formatter and diff checks pass. No new production code, new dependency, hosted CI, full SDK regression, installed GCC resolver RPC consumer, live deployment, concrete ENSIP-15 provider, full manual pinned-authority audit, leak-enabled or non-Linux qualification. P08/P09 remain open, overall 8/12 accepted. Independent EVM composed restricted-ASCII and ordinary GCC qualification gaps closed; full normalization and live deployment remain separate.

## 2026-12-13 — SIWE account-checked challenge consumption (ADR-0153)

At 117b299, V3 additive account::checkAndConsume composes the existing account evidence check with one explicit atomic challenge consume, preserving separate failure channels and returning the check-time snapshot only after confirmed consumption. No store call on rejected evidence or scope, no automatic retries, session issuance, RPC, credentials or new third-party dependency. SiweAccount publicly depends on existing SiweChallenge; declared graph and package consumer updated. Tests verify exact request binding, snapshot, no-store rejection, all store outcomes and unknown outcome mapping. Clang 23 RPC/Keccak/HTTPS `cmake --build build/p02-rpc --parallel 1 --target onchain_siwe_account_tests onchain_siwe_challenge_tests` and `ctest --test-dir build/p02-rpc -R '^identity[.]siwe[.](account|challenge)[.]' --output-on-failure --no-tests=error --timeout 30` PASS 9/9 (0.03 s), session 4a2b3193-a36d-4d11-9b22-670ee8287eca exit 0. Rebuilt onchain_siwe_account in existing GCC 16.2 neutral tree, refreshed build/p09-gcc16-prefix and rebuilt standalone SiweAccount-only consumer: 5/5 (0.02 s), including optional-provider isolation. Rebuilt account/challenge test targets in build/p03-rpc-sanitizer; same targeted CTest with ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 and UBSAN_OPTIONS=halt_on_error=1 PASS 9/9 (0.19 s), session 99c0d271-cb51-48b6-bd26-104775424775 exit 0. Lexical, actual and negative module architecture, pinned clang-format 18.1.3/layout three files, upstream knowledge contract and diff checks pass. Initial layout check found seven existing namespace-alias spacing violations in the touched test, corrected. No full SDK regression, fresh full installation, independent durable-store composition, requalification of SIWE EVM/RPC fixture, production session, leak-enabled, non-Linux or comprehensive manual pinned-authority audit claimed. P08/P09 remain open; 8/12 accepted. Next: extend existing isolated durable challenge fixture to exercise the explicit account-checked path; retain production trust and session boundaries.

## 2026-12-13 — Independent durable SIWE account-checked consumption

At e285c23, extended the existing disposable SQLite consumer to exercise account::checkAndConsume (ADR-0153) alongside the legacy challenge::consume route. Reused the same transactional fixture and Python supervisor; no production code, persistence schema or dependencies changed. Checked mode verifies the returned account snapshot and exact account failure alternatives. Nine new scenarios cover restart, two-process competition, pre/post-commit process exit, lost acknowledgement, record binding, clock rejection, unavailable store and invalid account evidence (nonempty code, stale observation and non-current head). The supervisor checks database integrity and complete record equality, including unchanged consumed state after rejected evidence, then verifies replay rejection from a new process. Account/head/clock and crypto are synthetic historical fixtures, not live service or cryptographic qualification. Existing GCC 16.2 neutral installed prefix from ADR-0153; `cmake --build build/p08-siwe-challenge-sqlite-consumer --parallel 1` (automatic reconfigure) and `ctest --test-dir build/p08-siwe-challenge-sqlite-consumer --output-on-failure --no-tests=error` PASS 17/17 (9.82 s); shared supervisor compatibility against existing installed Verify executable `ctest --test-dir build/p08-clean-f5802a1-verify-challenge-sqlite -R '^installed[.]identity[.]verify[.]challenge[.]sqlite[.]' --output-on-failure --no-tests=error` PASS 8/8 (4.51 s), session 3c4cbd29-04a1-4bae-8a4b-d65e0405eeeb exit 0. Pinned format/layout, knowledge contract and diff checks pass. No hosted CI, production database, session issuance, full SDK regression, new sanitizer run, live account provenance or non-Linux evidence. P08 remains open; 8/12 accepted. Independent disposable durable-store composition gap for ADR-0153 closed. Next: integrate existing independent account RPC fixture with checked consumption, retaining the distinction between observation and commit time; production store/session policy and deployment qualification remain open.

## 2026-12-13 — Isolated RPC evidence and durable SIWE checked consumption

At dc9e38e, extended the existing installed SIWE account RPC consumer to exercise account::checkAndConsume with actual historical read-only Anvil account/head result values and the existing disposable SQLite store. Reuse the independently supervised response correlation, reconstructed JSON-RPC envelopes, historical policy and scripted cryptographic fixture. The supervisor runs eight original observation scenarios and nine checked-consumption processes: seven controlled negative cases with complete unchanged database record and integrity checks, one confirmed consume and one new-process replay rejection. Verify the returned owning account snapshot and unchanged EVM head/code. No new production code or schema, no unlocked accounts, transaction signing, network deployment or production database; SQLite is required only by the standalone test. Refreshed existing Clang 23 prefix using `cmake --install build/p02-rpc --prefix build/p08-clean-f5802a1-prefix`; reconfigured `cmake -S tests/consumer/siwe-account-rpc -B build/p08-siwe-account-rpc-consumer -DOnchainBaseSdk_DIR=/opt/genyleap/onchain-base-sdk/build/p08-clean-f5802a1-prefix/lib/cmake/OnchainBaseSdk`; built `cmake --build build/p08-siwe-account-rpc-consumer --parallel 1`; `ctest --test-dir build/p08-siwe-account-rpc-consumer -V --no-tests=error` PASS 1/1 (4.32 s), session 769811f3-95af-4aaf-b244-ccbfb885d009 exit 0. SQLite 3.45.1 existing system fixture dependency. Pinned format/layout and diff checks PASS; corrected ten preexisting namespace alias spacing violations in touched test. Knowledge contract PASS. V3 standalone integration change only. No fresh full SDK build, new sanitizer, real signature qualification, live account provenance, operational session or non-Linux evidence. P08 remains open; 8/12 accepted. Independent historical account RPC and disposable durable-store composition gap for ADR-0153 closed. Next eligible: address remaining production identity acquisition/session boundary and concrete ENS normalization qualification, or independent regression/acceptance evidence where authorized.

## 2026-12-13 — Optional SIWE account RPC acquisition (ADR-0154)

At f691be5, implemented the opt-in SiweAccountRpc module, ReadSession/Evidence, typed failures, six bounded correlated read-only requests, canonical block-hash code lookup and latest header/time recheck. Default SiweAccount remains RPC-independent. Export and declared architecture updated. Initial Clang 23 build and targeted CTest 3/3 (0.04 s), session b1de8d4f-d044-4510-82a8-e09c235e783c exit 0. Lexical, actual and negative architecture checks passed. Fixed initial constructor layout finding. Installed existing Clang prefix and rebuilt standalone consumer requesting only SiweAccountRpc; three scripted cases and isolated EVM/SQLite integration PASS 4/4 (5.66 s); repeated integration 1/1 (5.93 s), session da12021e-dc81-4fed-9ffd-4d041d7d3313 exit 0. Independent supervisor binds exact 5/6/6 request sequences for synthetic invalid code, successful consume and replay rejection; validates unchanged or consumed complete disposable database records and unchanged isolated EVM state. Existing historical crypto fixture, not independent signature evidence. Initial parallel sanitizer start rejected by active process limit; sequential retry succeeded. Targeted ASan/UBSan 3/3 (0.06 s), detect_leaks=0, and existing GCC 16.2 combined profile 3/3 (0.02 s), session 580a4150-4bd0-454f-bf59-193e9b712991 exit 0. No hosted CI, new third-party dependency, network deployment, production account store, signer, transaction or session issuance. No fresh full SDK regression, installed GCC SiweAccountRpc consumer, live provider trust or leak-enabled/non-Linux evidence. P08 remains open, 8/12 accepted. Next eligible: production store/session policy and independent provider qualification; full ENSIP-15 candidate evaluation remains separate.

## 2026-12-13 — Batched extended SIWE identity flow (ADR-0155)

At c7f5320, implemented an additive ExtendedPolicy and exact optional-field validation for bounded statement, not-before, request ID and ordered distinct HTTPS resources. Shared the existing base validation, signature recovery and account/store logic; full original bytes preserved and revalidated at every extended policy boundary, no implicit resource retrieval or widening of legacy acceptance. No new dependency or module edge. Owner directed consolidated acceptance-package verification rather than repeated intermediate tests; recorded cadence in AGENTS.md and EXECUTION_PROTOCOL.md without waiving mandatory release/security gates. Initial consolidated build session a8b62a48-13b3-44a3-8847-090ea438f106 failed at siwe_challenge.cpp because string_view was not directly included; corrected. Final Clang 23 RPC/Keccak/HTTPS build of affected SIWE, account RPC and Verify targets; CTest 34/34 (0.10 s), lexical and compiler-scanned architecture PASS, session ba264b86-bbab-4b9d-99d2-40f15f0c11f6 exit 0. Pinned format/layout 11 touched C++ files passed before adding the missing sorted include. Scripted extended signature fixture checks complete preimage and exact store message, not independent cryptographic validity. No separate repeated installed/sanitizer/GCC runs in this batch, full SDK regression, live service, full RFC grammar, ENSIP-15 provider, independent deployment or production store/session evidence; no comprehensive manual authority audit claimed. P08 remains open; 8/12 accepted. Next prioritize substantive remaining functional gates and independent P09 platform work in batches, not further routine micro-verification.

## 2026-12-13 — Bounded Stocks HTTP sequence acquisition (ADR-0156)

At f77a8ec, added StocksSequenceSession with catalog/action factories, retained validated filters and operation controls, bounded explicit page acquisition, cross-page duplicate/cursor checks, owning typed sequence, terminal continuation, shared pending lifetime, and concrete HTTPS origin-bound factories. Existing one-page and passive sequence contracts preserved; no new module/dependency edge. Initial consolidated Clang build session 51561719-2840-4504-b29d-06c185be981d failed on missing direct chrono include; corrected with direct stop_token include and source-layout spacing. Final format/layout six C++ files and diff PASS. Consolidated Clang 23 RPC/Keccak/HTTPS build of onchain_read_http_tests, onchain_read_https_tests and onchain_stocks_tests; CTest 32/32 (6.76 s), lexical and actual graph PASS, session bbd20e49-d214-4ab8-82ef-4d68d6badf37 exit 0. Scripted page acquisition and HTTPS factory origin binding validated; not actual composed live TLS pagination. No separate repeated GCC/installed/sanitizer runs, full SDK regression, hosted CI, production action, new dependencies or comprehensive manual authority audit claimed. P08 remains open; 8/12 accepted. Remaining external provider/service qualification and concrete ENSIP-15 integration are not closed by this functionality.

## 2026-12-14 — Installed live Stocks sequence acquisition

At b829b12, V3 installed-consumer integration only: added two opt-in public read-only HTTPS scenarios to tests/consumer/public-catalogs. Both use the ADR-0156 origin-bound session factories, an absolute 30-second deadline, two-page budget, one record per page, distinct identities and terminal advance rejection. No credentials, redirects, response-body logging, transactions, production SDK source or dependency changes. Existing Clang 23 SDK installation refreshed with `cmake --install build/p02-rpc --prefix build/p08-clean-f5802a1-prefix`; `cmake -S tests/consumer/public-catalogs -B build/p08-clean-f5802a1-public-catalogs` configure PASS, `cmake --build build/p08-clean-f5802a1-public-catalogs --parallel 1` build PASS; `ctest --test-dir build/p08-clean-f5802a1-public-catalogs -R 'public-catalog[.]stocks-(action-)?session$' --output-on-failure --no-tests=error` PASS 2/2 (0.71 s), session d0eb303e-d796-4e59-8f22-1ba8fa8af08f exit 0. Final whitespace-only formatter correction, pinned clang-format 18.1.3/layout and pinned knowledge contract PASS; executable evidence predates whitespace-only correction. No hosted CI, complete catalog/history, economic trust, full regression, independent deployment, non-Linux or leak-enabled claim. P08 remains open, 8/12 accepted. Next substantive gates: concrete ENSIP-15 provider/corpus, independent Basenames deployment and registered Verify/Earn access; continue eligible platform work without repeating the Stocks smoke.

## 2026-12-14 — Standalone ENSIP-19 reverse registrar reads (ADR-0157)

At 162e6e6, V3 additive read-only getRegistrarName, account-keyed RegistrarNameSession/Observation, and confirmRegistrarPrimaryName with explicit registrar and native forward registry, same chain/block, full calldata and all three canonical name profiles. Existing native correlation shares the forward validator, previous public layouts unchanged. No new dependency or module edge. Offline pinned network-disabled Cast reproduced nameForAddr(address) selector 0x4ec3bd23. Consolidated Clang 23 RPC/Keccak/HTTPS targeted build of onchain_basenames_resolver_tests and onchain_basenames_resolver_rpc_tests; CTest ^identity[.]basenames[.]resolver[.] PASS 14/14 (0.06 s), session bbc73855-b3d1-4408-a465-b90927126e88 exit 0. Pinned format/layout six C++ files PASS after correcting constructor initializer spacing; lexical graph and diff PASS. Actual CMake/scan graph initial invocation omitted rpc_https, reported disabled target present; corrected profile selection rpc, keccak, https, rpc_https PASS. Scripted provider fixtures, not deployed service evidence. No repeated full regression, installed-consumer execution, independent EVM deployment, sanitizer or non-Linux evidence for this increment. Installed scenario registrations updated. No hosted CI, production writes, or full manual authority audit claimed. P08 stays open (8/12 accepted). Next compose the three direct-read steps in a caller-driven acquisition session or independently qualify real read-only deployment and normalizer; no need to repeat prior Stocks qualification.

## 2026-12-14 — Composed standalone registrar primary-name session (ADR-0158)

At 84cab85, added RegistrarPrimaryNameSession with three sequential bounded child reads, a shared block/deadline/cancellation token, explicit same-chain nonzero destinations, owned typed observations and final reused canonical forward correlation. Existing APIs unchanged; no new module edges, providers, discovery, retry, fallback or writes. Consolidated Clang 23 RPC/Keccak/HTTPS build: cmake --build build/p02-rpc --parallel 1 --target onchain_basenames_resolver_rpc_tests; CTest ^identity[.]basenames[.]resolver[.]rpc[.] PASS 10/10 (0.06 s), session 5f29a85f-e58e-42bb-8e97-4b8de1d88727 exit 0. New scenario checks three valid profiles, exact nine requests, missing/invalid name, missing resolver, address mismatch, changed block, cancellation, provider failure, invalid factory inputs and drain after destruction. Pinned clang-format 18.1.3/layout three files PASS; lexical and actual CMake/compiler scan graph PASS with rpc, keccak, https, rpc_https; diff PASS. Installed scenario registered, not executed for this increment. Scripted provider and transport, not independent deployed contracts or ENSIP-15 conformance; full regression, additional sanitizer/platform runs and complete manual authority audit not claimed. No hosted CI or production mutations. P08 remains open (8/12 accepted). Next prioritize independent registrar EVM fixture/deployment evidence and concrete normalizer or other eligible functional gates, not repeated scripted tests.

## 2026-12-14 — Independent installed EVM qualification of standalone registrar acquisition

At 80d82c7, V0 reference/test-only increment. Added synthetic TestStandaloneReverseRegistrar pure runtime to the existing digest-checked Anvil fixture, recompiled with existing pinned solcjs 0.8.30+commit.73712a01.Emscripten.clang; previous three runtime bytes unchanged. The independent fixed read sequence checks exact IDs, methods, destinations, selectors, account/node, coin type, and canonical block parameters; all replies come from the disposable node. Real EthashKeccak, zero unlocked accounts, network disabled, fixture setup only; no signed transactions, production mutations, arbitrary bridge dispatch or new SDK dependencies. Three new cases: correct primary name (9 reads), forward-address mismatch (9 reads, typed rejection), absent reverse record (3 reads, typed rejection and no forward requests). Both existing native routes (12 reads each) also pass against the same installed consumer. Refreshed existing prefix with cmake --install build/p02-rpc --prefix build/p08-clean-f5802a1-prefix; configured tests/consumer/basenames-evm in build/p08-basenames-evm-consumer, rebuilt with --parallel 1 and ctest --test-dir build/p08-basenames-evm-consumer -V --no-tests=error PASS 5/5 (26.29 s), session 9c64bf01-48c3-4868-9c0d-8efd02340a8e exit 0. Pinned clang-format 18.1.3/layout one C++ file and diff checks PASS. Source/runtime digests and unchanged head/code checked by fixture. No production SDK source change, hosted CI, complete manual authority audit, full regression, new sanitizer/GCC/non-Linux evidence, deployed registrar qualification or full ENSIP-15 conformance. P08 remains open, 8/12 accepted. Independent installed standalone registrar fixture gap closed; prioritize concrete normalization/provider provenance, deployed trust, and remaining functional gates rather than repeating this fixture.

## 2026-12-14 — ENSIP-15 native candidate adapter (ADR-0159)

At 4f60aae, selected exact MIT z-ens-normalize candidate 96b1c89816bbf41c19a1d4e48d41072805ca2183, pinned C header and embedded data/corpus digests. Project-local Zig 0.15.2 archive download and official SHA-256 check PASS, extracted; native build blocked before execution by restricted-mode allowlist (zig). Added standalone C++26 ZigEnsNormalizer candidate module and native corpus runner; length-aware C ABI, RAII result cleanup, reused SDK UTF-8/byte bounds, typed errors and no fallback. No default SDK API, build dependency or installation changes. Actual pinned header + synthetic ABI fixture compile/link and CTest 1/1 PASS; native CLI compiled object only. Candidate corpus inventory 38,595 bounded cases out of 38,613; 18 excluded by raw size. No conformance execution. Session 73eb1a7f-edeb-4f7b-8c31-a17d706e4413 exit 0. Missing native archive configure rejected; pinned format/layout five C++ files PASS. Details and reproducible commands in ADR-0159 and tests/consumer/basenames-ensip15/README.md. Provider execution, independent reference corpus/provenance, runtime and packaging gates remain open. No hosted CI. P08 remains open (8/12 accepted). Next eligible work: proceed with native qualification only through permitted tool execution, otherwise continue other functional gates without claiming native conformance.

## 2026-12-14 — Account-checked Verify backend preparation (ADR-0160)

At 3d2941e, additive verify::prepareCheckedRequest composes exact signed-resource policy revalidation, shared SiweAccount current-head empty-code observation inspection, passive JSON preparation and one confirmed atomic challenge consumption. Owning payload and check-time account snapshot, distinct evidence/store errors, no payload on rejection or uncertain commit; legacy paths and layouts preserved. Guarded age subtraction avoids overflow for arbitrary passive time points. Public dependency on existing SiweAccount and BaseFinality declared; no external dependency. Consolidated Clang 23 RPC/Keccak/HTTPS build of Verify, SiweAccount and SiweAccountRpc tests; CTest ^identity[.](verify[.]|siwe[.]account[.]) PASS 21/21 (0.19 s), session d9f57323-4187-4144-b344-642bd8174dcb exit 0. Pinned clang-format 18.1.3/layout five C++ files, lexical and actual CMake/compiler scan graph (rpc, keccak, https, rpc_https), diff checks PASS. Scripted provider/store only; no production credentials, network dispatch, session issuance, actual independent signature fixture, live account trust, full regression, new sanitizer/GCC/non-Linux evidence or hosted CI. ENSIP-15 native execution restriction remains open. P08 remains open (8/12 accepted).

Installed-package delivery: refreshed existing Clang prefix with cmake --install build/p02-rpc --prefix build/p08-clean-f5802a1-prefix, reconfigured tests/consumer/verify in build/p08-clean-f5802a1-verify, rebuilt and ran the new installed.identity.verify.checked-backend scenario: PASS 1/1 (0.01 s), session 93b2496d-85ab-4448-9949-3972293c8372 exit 0. The installed consumer requested only Verify, and its existing concrete-provider isolation checks passed at configure time. Independent durable-store/RPC composition with real signature evidence and actual registered service access remain separate. Next eligible functional work: close remaining independent Verify preparation/consumption and production-facing boundary gaps without repeating this regression.

## 2026-12-14 — Atomic SIWE application session record establishment (ADR-0161)

At fac0d1b, additive SiweAccount SessionIntent/EstablishedSession/SessionCommitRequest/SessionStore and establishSession/establishSessionExtended reuse exact message/current-policy and current-head account checks, then delegate one challenge+session transaction via the existing consumption contract. Nonzero independent record ID distinct from pre-login scope session; expiration strictly after check time and no later than signed expiration. No bearer credentials, session authentication, separate store calls, automatic retry, RPC or new dependency. No receipt on failed/indeterminate commit. Standalone SQLite fixture extends the existing transaction with one atomic session insert; supervisor checks both tables and exact record after restart, race, pre/post-commit exit, lost acknowledgement, binding, clock, unavailable store, invalid account/intent and ID collision. Also integrated ADR-0160 Verify checked preparation with the durable challenge fixture. Consolidated Clang 23 RPC/Keccak/HTTPS target build and related CTest PASS 19/19 (0.06 s), lexical and actual compiler-scanned architecture PASS; installed Verify challenge SQLite legacy/checked PASS 17/17 (8.73 s). Pinned clang-format 18.1.3/layout six C++ files PASS. GCC 16.2 neutral SiweAccount rebuilt and installed, standalone SIWE SQLite consumer rebuilt and PASS 27/27 (16.02 s: 8 legacy challenge, 9 checked challenge, 10 atomic session cases). Consolidated session 7c76c8c3-b812-4402-906f-3d139317fba1 exit 0; final diff check PASS. Synthetic historical crypto/account/clock and disposable SQLite only; no production database, real resource-bearing signature, service dispatch, full SDK regression, fresh sanitizer/non-Linux qualification or hosted CI. P08 remains open, 8/12 accepted.

## 2026-12-14 — SIWE session lifecycle inspection and atomic revocation (ADR-0162)

At 288eb21, additive SessionLookup, SessionState, SessionLifecycleStore, inspectSession and revokeSession implemented. Exact relying-party/record/account/chain correlation, current coherent store observation, checked time relationships, expiry and permanent revocation state; no bearer authentication or authorization inferred. Explicit atomic compare-and-revoke has typed known non-commit and indeterminate outcomes, no implicit read/retry. No new external dependencies or module graph edge. Standalone disposable SQLite consumer checks coherent joined record and permanent revocation tombstone, including identity mismatch, expiry, clock rollback, malformed record, concurrent callers, process exit before/after commit, lost acknowledgement and unavailable store. Clang 23 existing RPC profile targeted SiweAccount session establishment/lifecycle CTest PASS 2/2 (0.02 s), lexical module graph PASS. GCC 16.2 neutral SiweAccount rebuilt/installed and standalone lifecycle consumer rebuilt: PASS 8/8 (5.34 s). Consolidated server process 2da9c231-0d54-4b99-bcae-0e99eadfb817 exit 0. Pinned clang-format 18.1.3/layout four C++ files and git diff check PASS. No hosted CI, production database or credentials, full regression, fresh sanitizer/non-Linux qualification or comprehensive manual authority audit claimed. P08 remains open, 8/12 accepted. Operational session authentication/authorization and provider/service trust remain application/deployment gates, ENSIP-15 native build remains blocked.

## 2026-12-14 — Restricted Base Verify Onchain request preparation (ADR-0163)

At 01bad32, implemented separate testnet-only OnchainRequestPolicy, validateOnchainRequest and prepareOnchainRequest, matching the official Base Verify Onchain statement and one explicit canonical lowercase consumer eip155:84532 resource. Local bounded EOA profile requires signed expiration, independent wallet/consumer/policy, original-message ERC-55/191 recovery, current account observation and one confirmed atomic challenge consume before returning owning JSON and account snapshot. Shared existing Verify signature and consumption internals; Social Verify public interfaces/layouts unchanged, no external dependency or new module edge. Clang 23 RPC/Keccak/HTTPS target build and CTest ^identity[.]verify[.] PASS 13/13 (0.05 s), session 8afe58f3-8098-4b18-a578-35860e0d37a0 exit 0; lexical architecture, pinned clang-format 18.1.3/layout three files, diff check PASS. Installed scenario registered, not rebuilt in this increment. Scripted providers/store only; no valid independent resource-bearing signature, service dispatch, response signer trust, deployed registry verification, ERC-1271/6492, full regression, new sanitizer/platform checks or full manual authority audit claimed. No hosted CI. P08 remains open, 8/12 accepted. Next eligible substantive gate: independently grounded read-only registry verification of the distinct Onchain response or other remaining P08/P09 functionality.

## 2026-12-14 — Block-bound SignerRegistry read and response correlation (ADR-0164)

At 1b66e08, implemented RegistryPolicy, RegistryRead, RegistryReply, RegistryObservation, prepareRegistryRead and confirmRegistryRead for the published candidate ABI isValidVerification(address,address,bytes32,uint40,bytes). Pinned offline Cast reproduced selector 0x8aa4a4bc. Shared previous bounded JSON parser while preserving structural-only inspection; additional canonical signature structure, explicit Base Sepolia registry/consumer/wallet, coherent current head and block freshness validation, exact five-parameter ABI encoding and strict canonical true reply correlated to full calldata/target/chain/block. No implicit I/O, signer or service trust, transaction authorization or new third-party dependency; explicit edges to existing ABI/Contract owners. Clang 23 RPC/Keccak/HTTPS target build and CTest ^identity[.]verify[.] PASS 14/14 (0.05 s), session 27381d9f-c1b8-44ea-82d6-e551e2399f0b exit 0. Pinned clang-format 18.1.3/layout three files, lexical and actual compiler-scanned architecture and diff checks PASS. Installed scenario registered, not executed here. Official documentation and indexed verified implementation ABI reviewed; direct explorer access unavailable, proxy linkage and actual deployed ABI not independently established. Scripted replies only, no actual registry execution, service signature qualification, RPC acquisition session, new sanitizer/non-Linux or full SDK regression, or comprehensive authority audit. No hosted CI. P08 remains open, 8/12 accepted. Next eligible substantive work: caller-driven read-only RPC acquisition with exact current head/block and result binding, independent local contract qualification, or other remaining independent P08/P09 functionality.

## 2026-12-14 — Verify SignerRegistry RPC acquisition (ADR-0165)

At 818a21b, added optional VerifyRpc component and owning RegistryReadSession over existing ADR-0164 candidate ABI. Four read-only RPC requests with chain identity, latest header and timestamp, EIP-1898 call, and exact latest header/time recheck. Reuse Verify full-call and canonical true response correlation; caller-supplied nondecreasing authoritative clock, expiry/age, deadline and cancellation enforcement; no retries, writes or concrete provider dependency. Explicit module/build/package edges and installed consumer registered. Initial compile failed due to missing direct chrono include, repaired before consolidated verification. Clang 23 RPC/Keccak/HTTPS target build and CTest ^identity[.]verify[.]rpc[.] PASS 3/3 (0.02 s), session 451a1223-e5e4-4d27-b177-4c960faca290 exit 0; lexical and actual compiler-scanned architecture, pinned clang-format 18.1.3/layout three files and diff checks PASS. Refreshed existing Clang install prefix, configured a fresh standalone consumer requesting only VerifyRpc, rebuilt installed module interfaces and linked successfully; installed CTest PASS 3/3 (0.02 s), session 39c84977-9b20-44dc-95a6-fb4191977d4d exit 0. Configure-time concrete-provider isolation passed. Scripted provider only, no live registry/service signature or proxy linkage qualification, independent finality proof, full regression, new sanitizer/non-Linux evidence or comprehensive manual authority audit. No hosted CI. P08 remains open (8/12 accepted).

## 2026-12-14 — Verify current-head acquisition (ADR-0166)

At 828e5db, added CurrentRegistryPolicy and RegistryReadSession::createCurrent, acquiring chain/finalized/safe/latest followed by exact EIP-1898 registry call and latest recheck (six bounded reads). Existing create retains four reads. Shared Verify ABI preparation/correlation and clock controls; reject inconsistent head order/adjacent parent links, stale/future timestamp, changed latest, expired attestation and negative/malformed results. No new module or external dependency; Contract import now explicit. Private experimental session layout changed: rebuild importers. Clang 23 RPC/Keccak/HTTPS targeted build and four RPC scenarios PASS 4/4 (0.03 s), process 8cd8e0c7-90f7-47fe-9366-00861486776d exit 0; lexical and compiler-scanned build architecture, pinned format three C++ files and diff check PASS. Installed current scenario registered, not rerun. Scripted transport only; deployed ABI, real registry execution, service signature, non-adjacent ancestry, platform and comprehensive pinned-policy audit remain unqualified. No hosted CI or production mutation. P08 remains open (8/12 accepted).

## 2026-12-14 — Earn Morpho ERC-4626 vault comparison (ADR-0167)

At 8b2d7ed, added prepareVaultRead, confirmVaultRead and compareVaultRead with six ordered read-only ABI calls bound to independently selected Base mainnet Morpho vault, asset and block. Check underlying identity and both decimal precisions, totalAssets, totalSupply and convertToAssets of one whole share; share precision capped at 77 for exact uint256 representability. Independent Get Vault response comparison reports Equal/Different/Unavailable without implying common observation time or redeemable proceeds. Existing API/DTO layouts preserved; explicit dependencies on existing ABI/Contract/ERC20/BaseFinality, no external dependency. Clang 23 RPC/Keccak/HTTPS targeted build and Earn/ReadHttp/ReadHttps consolidated CTest PASS 33/33 (12.36 s), process d9a051a2-9599-452f-9b8f-441027f6d0b7 exit 0. Lexical and compiler-scanned architecture, pinned clang-format 18.1.3/layout three C++ files and diff check PASS. Installed scenario registered, not rebuilt. Synthetic ABI replies; independent deployed code, actual RPC acquisition and EVM execution remain open; no fresh sanitizer/non-Linux/full regression or comprehensive pinned authority audit. No hosted CI, credentials or financial action. P08 remains open (8/12 accepted).

## 2026-12-14 — Earn block-bound vault RPC acquisition (ADR-0168)

At 5570f9d, added optional EarnRpc and owning VaultReadSession::create/createComparison. Validate independent policy and optional associated Get Vault response before I/O. Nine bounded sequential reads (chain, selected height, six EIP-1898 canonical calls, exact header/parent recheck); strict ABI word width and existing Earn full semantic/call correlation before exposing chain observation or API comparison. One deadline/cancellation, exclusive caller-driven client, no partial result, retry, transaction or new external dependency. Clang 23 RPC/Keccak/HTTPS target build and CTest ^base[.]earn[.]rpc[.] PASS 4/4 (0.03 s), process 3efa175d-7bbf-49fe-b3ab-fc56fffe8287 exit 0. Lexical and actual compiler-scanned graph, pinned clang-format 18.1.3/layout three C++ files and diff check PASS. New installed component and standalone consumer registered; not independently rebuilt here given constrained disk and batched verification. Scripted RPC only; live deployed vault, actual EVM execution, authenticated service association, independent finality, fresh sanitizer/non-Linux/full regression and comprehensive pinned authority audit remain open. No hosted CI or financial action. P08 remains open (8/12 accepted).

## 2026-12-14 — Earn wallet position RPC acquisition (ADR-0169)

At 4cf2a80, extended optional EarnRpc with createPosition/createPositionComparison and same-block wallet shares and gross convertToAssets of the actual balance, preserving the existing nine-request vault modes. Eleven bounded reads, exact dynamic calldata, nonzero independent wallet, reject shares exceeding total supply and nonzero conversion of zero shares. Existing position decoder validates and owns associated API input before I/O; compare gross assets and shares without claiming simultaneous observations or net proceeds. Experimental Observation variant and private session layout changed; recompile importers and adjust exhaustive visitors. Clang 23 RPC/Keccak/HTTPS targeted build and CTest ^base[.]earn[.]rpc[.] PASS 5/5 (0.16 s), process eb175e8b-cd4c-4059-b57d-0cd6b5190417 exit 0; lexical and actual compiler-scanned graph, pinned clang-format 18.1.3/layout three files and diff check PASS. Installed scenario registered, not rebuilt. Scripted provider only; live EVM/deployed vault and authenticated service, independent finality, full regression, new sanitizer/non-Linux and comprehensive manual authority audit remain open. No hosted CI, credentials or financial action. P08 remains open (8/12 accepted).

## 2026-12-14 — EarnRpc installed EVM qualification (ADR-0170)

At a0388ba, refreshed the existing Clang 23 RPC/Keccak/HTTPS install prefix and configured a separate standalone EarnRpc consumer with -g0 and the existing Boost.JSON prefix. Rebuilt installed module interfaces and linked both executables. CTest PASS 6/6 (18.91 s), process 9cb37e97-f420-41d9-9f32-c0b8e0b954c5 exit 0. Five installed scripted scenarios plus one independent EVM suite (18.83 s): vault 9 actual exact reads; position, comparison, zero and changed branch 11 each (53 total). Digest-pinned network-disabled Anvil with zero unlocked accounts and synthetic chain 8453; verified two compiled Solidity read-method runtimes, exact independent call parameters and replies, integer-floor conversion, position comparison, and actual replacement-block rejection. Container stopped and absence confirmed. Pinned formatter, diff checks and installed concrete-provider isolation PASS. Initial shell redirection was rejected by restricted mode; generated artifact via permitted compiler stdout and explicit file-write tool. No production source change, new dependency, public network, signing, funds or hosted CI. Fixture does not establish full ERC-4626 conformance, deployed Morpho authenticity, real service access, independent finality, fresh sanitizer/non-Linux qualification or comprehensive authority audit. P08 remains open (8/12 accepted). Free disk observed 4.8 GiB after the run, with no cleanup performed by this increment.

## 2026-12-14 — Verify registry independent synthetic EVM qualification (ADR-0171)

At bc4efb5, added opt-in installed VerifyRpc EVM consumer and digest-checked Solidity candidate ABI oracle compiled with existing solcjs 0.8.30. Reconfigured existing standalone Clang 23 consumer using refreshed prefix from ADR-0170; installed interfaces rebuilt as needed and both executables linked. CTest PASS 5/5 (9.12 s), process 22427ea7-5550-4f21-98c9-49b343615305 exit 0. Four scripted scenarios plus independent EVM suite (9.10 s): selected head 4 exact reads, acquired current heads 6, rejected consumer 5, changed latest head 6 (21 actual reads). Supervisor independently checks full ABI calldata including dynamic bytes, actual positive/negative bool, header identity and timestamp; verifies runtime bytes on pinned blocks. Pinned network-none Anvil, zero unlocked accounts, historical synthetic Base Sepolia identity, no signing or public network; container stopped and absence confirmed. Pinned formatter/layout PASS after correcting alias spacing; diff and installed concrete-provider isolation PASS. No production source or new dependency. This closes candidate ABI execution/installed interoperability only, not actual deployed SignerRegistry proxy linkage, signer validity, real resource-bearing signature, service access or authorization. Prior restricted signature generation not bypassed. Comprehensive authority audit, full regression, new sanitizers/non-Linux and production gates remain open. No hosted CI. P08 remains open (8/12 accepted).

## 2026-12-14 — EarnRpc public Morpho V2 deployment read (ADR-0172)

At 6ff84ee, added separately opt-in installed public_earn_vault_smoke in the existing public-catalogs consumer. Independent provider-published vault example and public asset/precision cross-reference recorded in ADR-0172. Reconfigured existing Clang 23 standalone consumer against the updated installed prefix and built only the new target. Actual TLS/DNS read of mainnet.base.org PASS 1/1 (1.52 s), session 57b44132-d1e1-49a7-9ba5-61a574f3fd14 exit 0. Chain 8453, provider-reported finalized block 70219358 hash 0x4b4ed0a6178cc61aa93f45520e4a88cd9076b45c83aaaa30486e8a0cab145eb7; vault 0x050ce30b927da55177a4914ec73480238bad56f0, asset 0x833589fcd6edb6e08f4c7c32d4f71b54bda02913, asset/share decimals 6/18; totalAssetsAtomic=206784833723418, totalSupplyAtomic=196304921269856055270538842, assetsPerWholeShareAtomic=1053385. These are historical public provider observations, not present-day rates or financial advice. Two preflight and nine SDK read-only requests completed including exact block recheck. Pinned formatter/layout PASS after documentation-comment correction; diff check PASS. No new production source/dependency, wallet access, credentials, transaction, hosted CI or repeat of existing successful suites. Live ABI interoperability established for this one selected deployment and endpoint; Base Earn catalog membership, authenticated service comparison, audited bytecode provenance, economic safety, independent consensus proof, comprehensive authority audit and other platform/release gates remain open. P08 remains open (8/12 accepted). Free disk 4.7 GiB.

## 2026-12-14 — Native Basenames public resolution (ADR-0173)

At e763489, added opt-in standalone installed BasenamesResolverRpc/Keccak/Https live consumer with explicit published Base registry and ENSIP-19 L2 reverse registrar, using the public documentation example name. Configured existing Clang 23 installed consumer against updated prefix, built the new target and ran only the new live test: PASS 1/1 (2.32 s), session 8bf3f078-8ff4-48c8-969a-e074332a158e exit 0. Actual TLS/DNS mainnet.base.org chain 8453, provider-reported finalized block 70221238 hash 0x8fd92e28d9180bf899d49084741bb54ac3a9a6beeb17ca59a18a2f9f92c305eb. Native forward resolver 0xc6d566a56a1aff6508b41f6c90ff131615583bcd matched published legacy resolver; standalone registrar/forward correlation confirmed the same name and account at the same block. Two preflight and fifteen read-session RPC requests; no account address logged. Pinned formatter/layout and diff check PASS. No production source change, new dependency, credential, signing, transaction, payment, hosted CI or repetition of existing successful tests. One live native ASCII record association observed; not proof of account ownership, independent deployment bytecode/consensus provenance, ENSIP-15 conformance, Universal Resolver/CCIP or ENSv2 coverage. Full normalization, authenticated service access, platform and comprehensive authority audit gates remain open. P08 remains open (8/12 accepted). Free disk 4.6 GiB.

## 2026-12-14 — Live Base Earn Get Vault / chain comparison (ADR-0174)

At b917345, extended the opt-in installed public_earn_vault_smoke with a separate --comparison mode and fixed Morpho policy from the published Base Earn Get Vault documentation (vault ID 01a23de5-1ff9-7bbd-af0d-f534e0ea628b, vault 0x0c7bca9e3dd98396ffff130e5e03097e3701e815, Base USDC, precisions 6/18). One TLS-authenticated bounded public GET, strict local JSON media profile, all three quantity fields present, independent fixed expected identity (not derived from the response under inspection), then two preflight and nine existing block-bound EarnRpc comparison reads through mainnet.base.org. Shared 45-second deadline; no credential, wallet, transaction, retry, or body logging. Existing Clang 23 standalone consumer rebuilt; targeted CTest PASS 1/1 (1.89 s), session d9d1a691-2918-44c0-96d5-83a3151a8089 exit 0. Provider-reported finalized block 70221238 hash 0x8fd92e28d9180bf899d49084741bb54ac3a9a6beeb17ca59a18a2f9f92c305eb. API/chain observations: totalAssets different, totalSupply equal, sharePrice different; onchain atomic values 2542480, 2540101589155457688, 1000936 respectively. Comparison completed as designed, not a finding of synchronized accuracy: no common API block anchor, published service identity not independent audited deployment provenance. Pinned formatter/layout and diff check PASS. No production API changes, new external dependencies, hosted CI, or repeat of previously passed live tests. Actual service-to-contract comparison gap narrowed; freshness, economics, audited bytecode provenance, full ENSIP-15, authenticated Verify, other platform and comprehensive authority audit gates remain open. P08 remains open; 8/12 accepted. Free disk 4.6 GiB.

## 2026-12-14 — Installed package inventory (ADR-0175)

At 7713357, added scripts/install_inventory.py and tests/test_install_inventory.py: deterministic versioned JSON file-set/SHA-256 inventory and current generated CMake static-export direct-link inventory, with exclusive output and exact retained-inventory verification. V2 standalone tool change; no production C++/CMake graph change, no fresh SDK build, no dependency or release. Final `python3 tests/test_install_inventory.py -v` PASS 14/14 (1.223 s). Existing Clang 23 RPC/Keccak/HTTPS Debug installed prefix and matching CMake manifest: generation and byte-for-byte check PASS, 185 files / 75,795,069 bytes / 54 targets / six external link names (Boost::headers, Boost::json, OpenSSL::Crypto, OpenSSL::SSL, Threads::Threads, ethash::keccak). Inventory SHA-256 9facc84d7f70ffd7cc74ac542d5bd6e4f36e2c85fe15ca3efabea178995a4033, retained locally in ignored build output, not committed or signed. Initial knowledge-contract invocation used the wrong working directory and failed to locate the script; rerun from exact pinned authority checkout PASS. Final diff check required before commit. No hosted CI. Inventory is supplementary supply-chain evidence, not a complete SBOM, version-resolution, vulnerability/license review, independent provenance, hostile concurrent filesystem defense or release acceptance. P10 remains dependency-blocked by P08/P09 and its own independent gates. Overall 8/12 accepted; no scope or denominator changes. Next eligible work: resolve outstanding native ENSIP-15 provisioning or platform qualification only with permitted toolchain paths; advance independent dependency/packaging evidence without waiving any gate.

## 2026-12-14 — Incomplete CycloneDX installed-package BOM (ADR-0176)

At e32b4f5, added scripts/install_sbom.py and tests/test_install_sbom.py, reusing exact retained inventory verification. V2 standalone tooling; no production build, API, module or dependency change. CycloneDX 1.6 JSON projection with explicit incomplete composition, SDK package version from installed CMake metadata, 185 hashed file components, 54 exported target components, six external direct link requirements and deterministic references/edges. Observed labels: Boost 1.83.0 (headers/JSON), OpenSSL 3.0.13 (SSL/Crypto; not release candidate 3.5.10), ethash::keccak 1.1.0, Threads unknown. `python3 tests/test_install_sbom.py -v` PASS 9/9 (1.500 s); actual installed-prefix generation and exact retained BOM check PASS, SHA-256 73f3de3ccc9634b6706c85cf43787c43ea1593ee9234215c70c7e4daaf091a32. Output retained in ignored build directory, no release/signature. Local contract verification only; official JSON Schema validation, complete transitive dependency resolution, licenses, vulnerabilities, independently trusted provenance, comprehensive authority audit and clean release/platform qualification remain NOT VERIFIED. One later read-only status command containing cut was rejected by restricted mode; omitted the unsupported command and read status without it. No GitHub Actions or repeated production tests. P10 remains dependency-blocked by P08/P09 and independent security gates. Overall 8/12 accepted. Next: official schema verification using explicitly provisioned public schema data, then independently resolve external binary/package evidence and remaining P08/P09 gates without changing acceptance scope.

## 2026-12-14 — Official offline CycloneDX schema verification (ADR-0177)

At c7ac683, added optional pinned-schema verifier and six actual-document integration cases. Official CycloneDX/specification tag 1.6.2 checkout matched observed commit e833d732337dd33aceb45ff1991f896796f1e5e7; three local schema digests and identifiers required, existing host jsonschema 4.10.3, remote reference retrieval denied for HTTP/HTTPS/file. Existing ADR-0176 BOM validated PASS with incomplete composition retained; integration tests PASS 6/6 (3.522 s) including invalid type/hash, falsely complete composition and modified/missing schema. Four explicitly observed library files hashed and recorded in ADR-0177; readelf denied before execution, no dynamic-link graph or runtime binary correspondence claimed. No schema-source signature, complete semantic SBOM, full transitive resolution, vulnerability/license review or independent binary provenance established. No production C++/dependency change, fresh SDK build, hosted CI or release. P10 supplemental schema gate satisfied; P08/P09 and independent security gates still open, overall 8/12 accepted. Next eligible: permitted native normalization/toolchain or independent dependency provenance qualification; no acceptance waiver.

## 2026-12-14 — Bounded Upshift claim date projection (ADR-0178)

At 815433e, added projectQueuedClaimDate to Earn with explicit independent Upshift policy, caller-supplied mined timestamp and checked full UInt256 lag, bounded Gregorian UTC date, and unavailable/equal/different comparison against the optional reported estimate. Existing DTO layouts, dependency graph and read/unsigned-batch behavior unchanged; no execution or queue proof. V3 additive public interface: existing Clang 23 RPC/Keccak/HTTPS Debug build reconfigured, target onchain_earn_tests and its required dependencies built successfully. Targeted `ctest --test-dir build/p02-rpc -R '^base[.]earn[.](claim-date-projection|redemption)$' --output-on-failure --no-tests=error` PASS 2/2 (0.06 s), session 88648fd9-0dca-4ec6-92f1-f834c78f0ef4 build/test passed but full chain exit 1 at lexical architecture due to missing generated ABI sample. Regenerated the sample through the existing ABI generator; lexical graph PASS. Full actual graph NOT VERIFIED (missing unrelated onchain_base64 compiler scan); separately invoked the existing scanner_graph/compare functions for onchain_earn and onchain_earn_tests against the unchanged manifest, both passed. No full rebuild solely to recreate unrelated scan evidence. Pinned formatter/layout PASS on three C++ files. Independent Gregorian fixture timestamps cross-checked using Python datetime. New case registered in installed consumer, not executed there; rebuild importers for the changed module interface. Other platforms, full regression, fresh sanitizer run, comprehensive authority audit, actual deployed queue rounding/event/receipt provenance and real wallet-specific service qualification NOT VERIFIED. No hosted CI, dependency or financial action. P08 remains open, overall 8/12 accepted. Next eligible action: actual independent receipt/queue evidence only when its contract and trusted fixture are established; native ENSIP-15 and platform gates remain blocked.

## 2026-12-14 — Public Verify registry deployment association (ADR-0179)

At 2827ded, added separately opt-in installed consumer verify_deployment_live, with fixed published Base Sepolia registry and independently selected candidate implementation from ADR-0164. Existing installed Clang 23 prefix, optional EventsRpc/Https/Keccak, bounded 45-second TLS/DNS read-only qualification. Configure and target build PASS, targeted CTest `ctest --test-dir build/p08-verify-rpc-consumer -R '^installed[.]identity[.]verify[.]deployment[.]live$' --output-on-failure --no-tests=error` PASS 1/1 (0.97 s), session b7df2d10-17ae-4bb4-ba92-b43f800e23cd exit 0. Six RPC reads, chain 84532, provider-reported finalized block 71580110 hash 0x24e91854461675db435bff976ffc7226a32ac65efdb9018ff241d62eed2bbc55. Published implementation association matched, distinct nonempty code hashes recorded in ADR-0179, exact header rechecked. Pinned formatter/layout PASS after correcting independent declaration spacing; diff check PASS. This V3 standalone consumer integration narrows deployment identity evidence, not independent source-to-bytecode, complete ABI, consensus or signer/attestation provenance. No production source change, new dependency, account/signature data, hosted CI, full regression, fresh sanitizer or non-Linux qualification. Comprehensive manual engineering-authority audit not completed. P08 remains open, 8/12 accepted. Next independent gates: actual service attestation and resource-bearing signature evidence require authorized valid inputs; native ENSIP-15 and non-Linux toolchain qualification remain open. No acceptance waiver.

## 2026-12-14 — Exact Stocks normalized supply conversion (ADR-0180)

At 3daf986, added toAtomicSupply to Stocks: exact normalized JSON number to uint256 atomic units with caller-established token decimals, 512-byte bound, checked decimal scaling, scientific notation, zero handling, and explicit malformed/fractional/overflow rejection. No floating point or rounding, no existing DTO layout or dependency graph change. V3 additive interface: existing Clang 23 RPC/Keccak/HTTPS Debug build reconfigured, onchain_stocks_tests built, session 99ca71a7-00ac-4a4c-bdd2-23454152c0ad exit 0 (42.770 s), targeted `ctest --test-dir build/p02-rpc -R '^base[.]stocks[.](supply|atomic-supply)$' --output-on-failure --no-tests=error` PASS 2/2 (0.01 s). Lexical architecture PASS; existing scanner_graph/compare for onchain_stocks and onchain_stocks_tests against unchanged manifest PASS; pinned formatter/layout 3 files and diff check PASS. Registered new case in standalone installed consumer but not executed there; rebuild importers for updated interface. No full graph/regression, fresh sanitizer, non-Linux, live supply comparison, independent deployment provenance or comprehensive manual authority audit claimed. No new dependency, hosted CI, wallet, transaction or financial action. P08 remains open; overall 8/12 accepted. Next eligible action: independent same-block supply observation and correlation, or other dependency-ready functional gate; full ENSIP-15, authorized Verify service evidence and non-Linux qualification remain open.

## 2026-12-14 — Block-bound Stocks supply comparison (ADR-0181)

At 3099994, added passive prepareSupplyRead, confirmSupplyRead and compareSupplyRead with independent token/precision policy, exact two-call ERC-20 plan, strict target/method/calldata/block correlation and canonical ABI decoding. Reuse exact normalized-to-atomic conversion and report equality/difference, without common API block anchor or authenticated provider provenance. V3 additive interface and existing Abi/Contract/Erc20/BaseFinality dependency closure recorded in architecture.json; no external dependency or existing DTO layout change. Existing Clang 23 Debug RPC/Keccak/HTTPS build reconfigured and onchain_stocks_tests built. Session 6a8e73ba-e2e7-4f24-ad6c-960f0e691538 exit 0 (42.148 s); targeted supply/atomic-supply/supply-read CTests PASS 3/3 (0.06 s). Lexical architecture PASS; affected compiler scanner_graph/compare for onchain_stocks and onchain_stocks_tests PASS against updated manifest. Pinned formatter/layout on three C++ files and diff check PASS. Installed consumer case registered but not executed; full actual target graph, dependent importer rebuild, fresh installed consumer, real RPC acquisition, live API/chain comparison, fresh sanitizer, non-Linux and comprehensive manual authority audit remain NOT VERIFIED. No hosted CI, wallet, signature, transaction, or financial action. P08 remains open, overall 8/12 accepted; next eligible action is bounded installed read acquisition or remaining independent gates.

## 2026-12-14 — Caller-driven Stocks RPC supply acquisition (ADR-0182)

At 7572017, added optional StocksRpc component and SupplyReadSession for bounded five-request chain identity, selected header, two canonical block-hash ERC-20 reads and unchanged header/parent recheck. API comparison decodes and scales the associated response before I/O, owns the result, and reports exact equality/difference. No synchronous API block anchor, independently authenticated deployment or financial action. V3 new module/target, package export, sanitizer registration, architecture policy and standalone consumer added; no external dependency or existing DTO change. Existing Clang 23 Debug RPC/Keccak/HTTPS build reconfigured, target onchain_stocks_rpc_tests built; session 2de6beef-6b87-4a72-b435-a8afd1d20292 exit 0 (52.388 s), targeted CTests PASS 4/4 (0.02 s): exact reads, comparison, failures, lifecycle. Lexical architecture, affected compiler scans and CMake codemodel checks PASS; pinned formatter/layout 3 files and diff check PASS (constructor initializer spelling adjusted to accommodate the pinned layout checker). Installed consumer authored but not built/run in this increment. Full graph/regression, updated installed prefix, actual public RPC/API acquisition, fresh sanitizer, non-Linux and comprehensive manual engineering-authority audit NOT VERIFIED. No hosted CI. P08 remains open; 8/12 accepted. Free disk 4.4 GiB. Next eligible action: installed consumer and fixed public read-only supply comparison with independent token identity/precision, or remaining independent gates.

## 2026-12-14 — Installed live Stocks supply comparison (ADR-0183)

At 32dad70, added separately opt-in installed StocksRpc/Https consumer for fixed public AAPLc (Base assets address 0xb200000000000000000000c2e324d24d7eecd1fb; independently published Aave assessment precision 8). No production source or dependency change. Existing Clang tree lacked unrelated archives; reused GCC 16.2 RPC production tree with HTTPS explicitly enabled, Debug -g0, BUILD_TESTING=OFF; full enabled library build and project-local installation PASS (session 729f3672-c394-4624-b22d-95db9b4f0087 exit 0, 289.730 s). Fresh GCC installed consumer with explicit local runtime RPATH and /usr Boost/OpenSSL prefixes: build 56/56, CTest PASS 5/5 (1.29 s), including independent installed scripted cases and live 1/1 (1.26 s), session 485161a1-3a19-478e-926d-d4d0aa9bd199 exit 0 (48.589 s). One public authenticated TLS GET and seven read-only RPC calls with shared 45-second deadline, no wallet/credentials/transactions. Actual chain 8453 provider-reported finalized block 70246282 hash 0x7ba24dffb3a853832b2c60e0529d101c57e6abecde0653446b54d0bbbc955194, precision 8, API and chain atomic supply both 731151641460, equal. Documented JSON number<double> may lose precision; no rounding or inferred common block anchor. One observed equality, not independently audited B20 implementation, economic backing, synchronized accuracy or consensus proof. Pinned format and diff check PASS; full SDK regression, fresh sanitizer, other platforms and comprehensive manual authority audit NOT VERIFIED. No hosted CI. P08 remains open, 8/12 accepted. Disk 4.1 GiB free. Next independent gates: native ENSIP-15, authorized Verify attestation evidence, non-Linux and security qualification; no acceptance waiver.

## 2026-12-14 — Upshift EVM-2 queue configuration comparison (ADR-0184)

At c5e4c11, added prepareQueueRead, confirmQueueRead and compareQueueRead with independent pairwise distinct Upshift EVM-2 vault/asset/share policy, seven exact block-bound reads for identity, precisions, pause flags and full uint256 lag; strict ABI and equal/different/unavailable service comparison. Shared read correlation and optional comparison with existing Morpho implementation. V3 additive Earn interface; no external dependency or module/target edge change. Host Python Crypto missing; used existing server-local solc 0.8.30 synthetic interface methodIdentifiers to independently derive selectors, not proof of deployed ABI. Clang 23 Debug RPC/Keccak/HTTPS affected target built; session 1f0c000b-bd5d-46c1-966c-f88e81c4d341 exit 0 (47.623 s), targeted queue-read and vault-read CTests PASS 2/2 (0.04 s). Pinned formatter/layout on three C++ files, lexical architecture and affected compiler scans PASS; diff check PASS. Registered installed case but no fresh installed build/run, full regression, live EVM-2 ABI provenance/RPC acquisition, actual queue maturity, fresh sanitizer, non-Linux or comprehensive authority audit claimed. No credentials, signing, financial action or hosted CI. P08 remains open, 8/12 accepted; free disk 4.1 GiB. Next eligible action: bounded queue RPC acquisition and independent deployed EVM-2 comparison, or another independent acceptance gate. Native ENSIP-15 tool restriction remains respected.

## 2026-12-14 — Caller-driven Upshift queue RPC acquisition (ADR-0185)

At d02e876, added explicit VaultReadSession::createQueue/createQueueComparison, extending the existing EarnRpc session with a variant of six-call Morpho and seven-call Upshift EVM-2 plans, owned policy/associated response, shared state machine, exact ten-read queue acquisition and unchanged header recheck. QueueChainObservation and QueueComparison appended to Observation; existing alternative order preserved, private class layout changed (rebuild importers and review exhaustive visitors). No external dependency or graph edge change, signer, transaction, queue maturity or independent deployment proof. V3 additive interface: existing Clang 23 Debug RPC/Keccak/HTTPS target onchain_earn_rpc_tests built; session 97513d8f-bc88-47e7-8e99-6a8a8f523b41 exit 0 (22.608 s), consolidated EarnRpc CTests PASS 6/6 (0.05 s), including new seven-mode queue scenario and existing shared-machine regressions. Pinned formatter/layout 3 files, lexical architecture, affected compiler scans and diff check PASS. Installed scenario registered, not executed; fresh installed build, live Upshift API/chain acquisition, full regression, new sanitizer, non-Linux and comprehensive manual engineering-authority audit NOT VERIFIED. No hosted CI. P08 remains open; overall 8/12 accepted. Free disk 4.1 GiB. Next eligible action: independently verify installed queue consumer and fixed public EVM-2 configuration against deployed contract, or remaining independent acceptance gates.

## 2026-12-14 — Installed public Upshift queue configuration comparison (ADR-0186)

At 03510f8, extended the existing opt-in public Earn vault consumer with fixed published Clearstar cbXRP separate-share Upshift policy and queue comparison mode, reusing the installed EarnRpc session, bounded TLS/JSON GET and finalized-block preflight. GCC 16.2 Debug RPC/HTTPS production build refreshed and installed, fresh standalone public-catalog consumer configured with explicit local GCC runtime RPATH and host dependency prefixes; target build 52/52, targeted CTest PASS 1/1 (2.33 s), session 781c3cea-07a6-4831-800b-94f33afa1ac4 exit 0 (102.374 s). One public GET and twelve read-only RPC calls (2+10), chain 8453, provider-reported finalized block 70250075 hash 0xafc0a86619f1e80ad1dfced3b923962504a6ace9e81a8e285edd5e04ab68eb7f. Both pause flags false, lag 259200 seconds; all three comparisons equal. No common API block anchor or independent consensus/source-to-bytecode provenance, actual queue maturity or withdrawal authorization. Pinned formatter/layout and diff check PASS. No production source or dependency change, unrelated live test repetition, hosted CI, full SDK regression, fresh sanitizer, standalone scripted queue suite, non-Linux or full manual authority audit claimed. P08 remains open; overall 8/12 accepted. Free disk 4.0 GiB. Next independent gates: authorized Verify evidence, full ENSIP-15 native qualification, platform and security gates; do not substitute additional unrelated tests for phase acceptance.

## 2026-12-14 — Current GCC package and distribution-license evidence (ADR-0187)

At 3189d2f, refreshed the exact installed GCC 16.2 Debug RPC/HTTPS package evidence (production library revision 03510f8; subsequent consumer/docs change only). Matching manifest, inventory generation and retained recomputation PASS: 181 files, 43,857,098 bytes, 54 targets, five direct external link requirements, SHA-256 3777a7b755dd7b7706b73f3a0a258883bed2e4b3cc12d5fef738f80fbbb60484. Incomplete CycloneDX 1.6 BOM generation and pinned 1.6.2 schema validation PASS, SHA-256 bcbd6d647f4b050ad27333d73b5671a61f8d7af3cf6b4cda4a2aa97fa4c28fa0. Boost 1.83.0, OpenSSL 3.0.13 observed, Threads unresolved. Recorded byte counts and SHA-256 of host Boost and OpenSSL copyright metadata in ADR-0187; these contain multiple component-specific license labels and do not establish linked-file obligations or package provenance. dpkg-query denied before execution; no bypass. Requirements propose Apache-2.0 but no owner-approved published SDK license is tracked; fixture license is not an SDK grant. Explicit release prerequisite recorded, no new license selection. Previously blocked local LeakSanitizer not repeated. No new production source, dependency, build, repeated functional tests, complete license/vulnerability review, full transitive SBOM, release or hosted CI. P08/P09/P10/P11 remain open; overall 8/12 accepted. Next dependency-ready work: independent native ENSIP-15 and authorized Verify inputs, qualified non-Linux toolchain, or trusted dependency provenance when available. No acceptance waiver.

## 2026-12-14 — Independent reported Earn metric age policy (ADR-0188)

At 1943f88, added assessMetricsAge with caller-owned UTC reference and independent inclusive APY/TVL age limits, separate APY/USD/underlying observations, exact calendar arithmetic and explicit unavailable/missing/within-limit/stale/future classification. Shared existing UTC grammar, support four-digit reported dates before Unix epoch, bounded independent reference, reject invalid timestamps even without values. No numerical revalidation of manually constructed DTOs, clock I/O, authentic freshness or financial action. V3 additive Earn interface; unchanged existing DTO layouts and dependency graph. Clang 23 Debug RPC/Keccak/HTTPS target onchain_earn_tests reconfigured and built, session 6a8cc4d5-8e7b-4f8d-b900-6c83258a0bfb exit 0 (19.969 s). CTest broad filter ^base[.]earn[.] PASS 25/25 (0.12 s), of which 19 direct Earn cases newly rebuilt; six existing RPC binaries also matched and passed but not fresh qualification. Use direct-only filter ^base[.]earn[.][^.]+$ next time. Pinned formatter/layout three files, lexical graph, affected compiler scans, independent fixture timestamp cross-check and diff check PASS. Standalone case registered but not executed; installed consumer/importer rebuild, full regression, fresh sanitizer, non-Linux and comprehensive manual authority audit remain NOT VERIFIED. No new dependencies or hosted CI. P08 remains open, overall 8/12 accepted. Next: remaining independent ENSIP-15, authorized Verify and platform/security gates; no gate waiver.

## 2026-12-14 — Independent ENSIP-15 reference corpus reconciliation

At 4931474, prioritize the remaining P08 gate rather than adding financial API features. Official z-ens-normalize releases page showed no published release artifacts; the previously denied Zig compiler invocation was not retried or bypassed. Reconciled official adraffy/ens-normalize.js tag v1.11.1 with remote and local commit 19daa8507f95d9432fcf1e59c9ac76131630c6da (clean shallow checkout, session 5237b707-2237-4dca-8178-9649a282b767 exit 0). Candidate commit 96b1c89816bbf41c19a1d4e48d41072805ca2183 clean. Candidate test-data/ensip15-tests.json and reference validate/tests.json exactly byte-identical (3,541,870 bytes, SHA-256 7b20fb69f190c07f8b59ff30aea4efcdc0fa592667ff1f7a2a1f7122743d089d); candidate test-data/nf-tests.json and reference derive/output/nf-tests.json exactly byte-identical (531,208 bytes, SHA-256 bd3bd94a831c2461c045424223b7057975336bfd83394bd455eefa0f0f472479). Independently ran the checked-in reference dist/index.mjs with existing Node v22.23.5, skipping metadata, comparing all normalized UTF-8 strings or expected Error rejection, and exact NFC/NFD codepoint sequences: ENS 38,613/38,613 (21,466 valid, 17,147 invalid); Unicode 20,034/20,034 rows, 40,068/40,068 checks, session d7c8b98c-ce42-42ba-91fe-fba0019ae7cd exit 0 (4.414 s). This resolves the independent reference-data correspondence and executable reference-oracle slice; not native SDK/provider conformance, signed provenance or an SDK JS dependency. No native compiler bypass, package installation, hosted CI or production source change. Next required input: trusted compatible native archive built on an authorized toolchain from the pinned candidate source (or independently qualified alternative with separate approval); run the existing installed native consumer and full provider conformance including NFC/NFD, then evaluate the original acceptance gate. Verify authenticated service inputs, non-Linux toolchains, independent security and owner license approval remain separate blockers. Free disk 3.7 GiB; no broad rebuild. P08 remains open, 8/12 accepted.

## 2026-12-14 — Direct dependency advisory and acceptance prerequisites (ADR-0189)

At 1087ee0, confirmed Ubuntu 24.04.5 noble and no configured Remote Operations SSH profiles; no alternate platform execution was authorized or available through that interface. Official Ubuntu security notices USN-9466-1 (OpenSSL, 2026-12-03; noble libssl-dev/libssl3t64 3.0.13-0ubuntu3.18) and USN-9346-1 (Boost.JSON, 2026-12-01; noble libboost-json1.83.0 1.83.0-2.1ubuntu3.3) reviewed. Existing public upstream labels 3.0.13 and 1.83.0 do not establish distro patch status; package ownership query previously denied, no bypass. OpenSSL 3.5.10 security release retained as candidate. Latest upstream Boost 1.93.0 observed with exact public boost/json tag refs recorded in dependencies.json and ADR-0189; not selected or provisioned. Direct SDK source use inspected, no claim of provider vulnerability absence or complete applicability assessment. Initial direct-provider advisory disposition documented, actual installed patch revisions/runtime correspondence and full transitive review NOT VERIFIED. No production source, dependency selection, package mutation, build, repeated functional tests, hosted CI or release. V0 evidence increment; no phase accepted; 8/12. Next: supply missing authorized native archive/Verify fixture, platform environment and approved public trust inputs; verify actual patch revisions before release. No acceptance waiver.

## 2026-12-14 — Mandatory OpenSSL >= 3.5 policy and current package (ADR-0190)

Owner explicitly required every OpenSSL-dependent component to use at least 3.5. At 63f3e06 replaced exact 3.0.13 root/installed CMake requirements with 3.5 minimum, updated both diagnostic probe projects, compile-time header floor and runtime libcrypto guard in shared HTTPS engine and both WSS factories, existing TrustConfiguration failure, no public API or dependency graph change. Recorded requirement in AGENTS, REQUIREMENTS, API, compatibility, dependency metadata and CI docs. Existing /opt/openssl-3.5.9 selected explicitly for development, no system install or global loader changes; release candidate 3.5.10 remains unqualified. Clang 23.1.6 existing RPC/HTTPS/WSS/Keccak Debug tree configured and built affected transport tests, session 6b9c6a75-18c9-4d17-b99e-52bdd37b1190 exit 0 (121.928 s), direct HTTPS/WSS CTest 20/20 (9.59 s), lexical and affected compiler scans PASS. GCC 16.2 Debug RPC/HTTPS/WSS production build and install PASS, session 1cc09327-58d8-412a-b799-b3a7dcd196ef exit 0 (135.057 s). Fresh standalone network-version installed consumer build 19/19 and CTest 1/1 (0.11 s), session 2e3ffa09-092d-4479-a93a-cad0fb55ce5f exit 0 (44.687 s), actual OpenSSL headers/libcrypto runtime 3.5.9, four factories succeeded with explicit local CA, no network I/O. Source/installed HTTPS/WSS old-version negative script 4/4 PASS. Fresh standalone Crypto Keccak probe PASS 3.5.9; existing incidental host secp diagnostic not candidate qualification. Standalone network probe not separately built. Current GCC installation 188 files, 55 targets, 5 direct external links, inventory SHA-256 cc6c175947de004166585aeafa4596ed6af538b895d927f5263fd29280a704df; incomplete BOM schema PASS, SHA-256 01d8744a39a79ff1e516e1980e17098c95ba1e1ed49488639d2fad3668488b07. Historical 3.0 evidence no longer qualifies current TLS profile. No full regression, actual resolved libssl identity, fresh sanitizer/leaks, public live new TLS prefix, production 3.5.10 provenance, non-Linux, full authority audit, hosted CI or release claimed. Free disk 3.1 GiB. P08/P09/P10/P11 remain open; overall 8/12 accepted. Next acceptance inputs: authorized native ENSIP-15 archive, valid Verify service evidence, non-Linux toolchains, trusted public keys and patched OpenSSL 3.5.10 provider, leak-capable runner, approved SDK license. Do not bypass restrictions or waive gates.

## 2026-12-14 — Public live TLS trust under OpenSSL 3.5 (ADR-0191)

At 4225914, added shared optional ONCHAIN_LIVE_CA_FILE setting across all ten standalone public live consumer projects. Separate /opt/openssl-3.5.9 default CA directory empty, no cert.pem observed. Explicit operator-selected CA path checked and supplied as SSL_CERT_FILE only to live-labeled CTest processes; no global trust change, no exclusive trust/pinning claim, existing TLS peer and hostname verification unchanged. Reconfigured installed GCC 16.2 public-catalogs consumer with matching 3.5.9 provider paths and /etc/ssl/certs/ca-certificates.crt; CTest listing verified selected CA environment. Built public_earn_vault_smoke (24/24 final steps), session 68db4845-43a2-476f-bec1-8b2c407a7e06 exit 0 (30.961 s), targeted public-catalog.earn-queue-comparison PASS 1/1 (2.38 s). Actual public Earn GET and twelve bounded RPC reads at provider-reported finalized Base block 70273071 hash 0xac5c8f42baa37d3f8520376d05bb19fb5d3ea78631f06749f9ec3427eb835c75; both pause flags false, lag 259200 seconds, all three comparisons equal; no common API block anchor. Other nine live projects wired but not rerun. No production code, dependencies, full regression, new sanitizer/leaks, non-Linux, complete authority audit or hosted CI. P08/P09/P10/P11 remain open, 8/12 accepted; OpenSSL 3.5.10 candidate independent patch/provenance still open. Disk 2.9 GiB. Remaining independent inputs unchanged.

## 2026-12-14 — OpenSSL imported-target selection consistency (ADR-0192)

At f8c11db, corrected source and installed CMake OpenSSL selection: FindOpenSSL retains pre-existing targets, so validate actual imported SSL/Crypto locations and include roots against discovered provider paths, not version variables alone. Shared installed CMake rule, no consumer target mutation or C++/dependency/API change. GCC 16.2 RPC/HTTPS/WSS production tree reconfigured and package metadata refreshed without rebuilding archives; explicit OpenSSL 3.5.9 selection unchanged. New Linux configure-only regression matching/rejecting parent provider targets PASS 4/4, retained source/import OpenSSL version-floor rejection PASS 4/4, session 6fd57e90-6965-488e-8819-619396782b31 exit 0 (19.295 s). Current installation inventory 189 files, 55 targets, five direct links SHA-256 6e53e3eaadfa75ac4224e426f636c08f5ed870daad2e77bdef634b2227adff90; incomplete BOM SHA-256 99c30ef88565d0d6a0e5bf294b81a97e8f3f6d0facfc35c6f4f84ad82becbcd8, pinned schema PASS. Diff check PASS. No fresh runtime/functional suite, complete runtime graph, security provenance, non-Linux or 3.5.10 qualification claimed; full manual authority audit not completed. No hosted CI or release. P08/P09/P10/P11 remain open, overall 8/12 accepted. Disk 2.9 GiB. Remaining independent inputs still required; do not waive gates.

## 2026-12-14 — Cryptographic provider performance baseline (ADR-0193)

At e9b4cd9, expanded standalone Release benchmark from 13 to 17 workloads with explicit existing ethash 1.1.0 and libsecp256k1 0.8.0 Release candidates. Existing public vectors, full result checks, provider initialization outside measured samples; no signing, network, new provider or production/API change. OpenSSL-dependent surfaces disabled in benchmark only; SDK floor >=3.5 unchanged. Clang 23.1.6 -O3 -DNDEBUG existing tree reconfigured/rebuilt, session 3b353f35-bc84-4111-8112-c2e5a09933f7 exit 0 (313.412 s). Single complete CTest benchmark PASS 1/1 (15.83 s), all 17 checksums matched. New median ns/op: Keccak 3 bytes 2788.8, 139 bytes 4628.1; secp256k1 recover/verify 60233.8; EVM address recovery 60295.2. Full ranges and methods in PERFORMANCE.md. Pinned formatter/diff PASS. No comparative, cold, varied-input, memory, network/storage/concurrency, independent provider provenance or security qualification; no hosted CI or other suite repeated. P10 supplemental evidence, overall 8/12 accepted. Remaining independent P08/P09/P10/P11 gates not waived; full manual authority audit not completed.

## 2026-12-14 — ENSIP-15 full native corpus acceptance harness (ADR-0194)

At 25762d8, added distinct raw C ABI and SDK-bounded corpus tests and mandatory independently supplied archive SHA-256 and pinned corpus digest for native qualification. Raw 128 KiB offline fixture cap covers all pinned names, exact byte outcomes and known semantic rejections only, RAII and explicit lengths. No SDK resource-policy change. Clang 23 existing standalone synthetic ABI configuration and ensip15_corpus_cli_compile object build PASS 7/7; no raw executable linked. Pinned independent corpus inventory raw 38,613 (21,466 valid, 17,147 invalid, zero exclusions); bounded 38,595 (20,085 valid, 17,130 invalid, 1,380 size rejections, 18 raw-size exclusions). No provider execution. Native configure rejected missing archive as intended; no fallback. Archive identity and native raw/bounded tests NOT VERIFIED; native NFC/NFD needs separate upstream tests because C ABI lacks primitives. No production API change, new dependencies, restricted Zig invocation, hosted CI or phase acceptance. Format/diff checks. P08 next exact action: supply trusted compatible libz_ens_normalize_c.a and independent lowercase SHA-256, configure native consumer as documented, build and execute both mandatory corpora and separately qualify NFC/NFD. Other independent gates unchanged. Full manual engineering authority audit remains incomplete. Overall 8/12 accepted.

## 2026-12-14 — Provider probe result isolation (ADR-0195)

At 852aa9c, corrected the standalone provider diagnostic CMake project to discard cached OpenSSL Keccak and secp256k1 execution results, require exact successful run markers, and report both probes UNQUALIFIED when cross-compiling without a runner. Existing cached OpenSSL success was deliberately retained as a fixture input; reconfigure with discovery disabled returned UNQUALIFIED and actually reran the host secp probe. Reconfigure with explicit OpenSSL 3.5.9 and pinned local secp256k1 0.8.0 executed both vector checks successfully. Fresh Generic cross-configuration without emulator and preseeded positive results reported both UNQUALIFIED; no cross-platform runtime executed. Three configure scenarios passed; no production build or API/dependency change, no hosted CI, no provenance, security or platform qualification. V3 standalone CMake diagnostic scope only. P08/P09/P10/P11 remain open; 8/12 accepted. Remaining independent native ENSIP-15 archive, authorized Verify evidence, non-Linux runners, provenance/leak/security and release gates are unchanged.

## 2026-12-14 — Documented Verify trait and statement compatibility (ADR-0196)

At b7876c6, added bounded documented string trait equality for X, Instagram and TikTok, X verified_type distinct-value In list matching, and an explicit independently expected optional SIWE statement through the existing extended validator. Exact original bytes and backend resource matching retained, no new provider/dependency or signing/dispatch. V3 public interface increment: RequestPolicy appended default-empty statement (layout changed; rebuild importers), Operation appended In without renumbering. Clang 23 RPC/Keccak/HTTPS/WSS Debug tree with OpenSSL 3.5.9 configured and affected onchain_verify_tests built; CTest direct Verify PASS 15/15 (0.21 s), session 6bc72c42-c291-4683-b2c5-6b6afe3002bf. Session exit 2 only because subsequent lexical architecture command omitted manifest; corrected `python3 scripts/check-architecture.py architecture.json` PASS, affected Verify and test compiler scans PASS; pinned format/layout and knowledge contract PASS. Installed consumer case registered but not rebuilt/run; no fresh full graph/regression, sanitizer, non-Linux or authenticated service evidence. Public SIWE test vectors at 7f480da lack Resources in the four positive signature fixtures; no substitute for the independent Verify signature. No SSH profiles; separate local environment unable to obtain upstream native archive/compiler source (network/download unavailable); server restricted Zig execution not retried. Fractional timestamps, other string list operations and whitespace/encoded string semantics remain open. No hosted CI or release. P08/P09/P10/P11 remain open; overall 8/12 accepted. Next independent blockers: authorized native ENSIP-15 build/artifact and actual conformance; registered Verify backend and valid wallet-signed input via secure local setup; target platform runners; independent provider provenance, leaks/security and owner license approval. Do not repeat completed checks solely to report activity.

## 2026-12-14 — Release threat-model contract review

At 3428eb8, reviewed current identity, payment, service, transport, signer and persistence trust boundaries against their public contracts and recorded required controls and residual release gates in THREAT_MODEL.md. This updates the mandatory P10 threat-model inventory, not an independent security audit or security acceptance. Read-only inspection of the known installed network-version consumer via ldd was denied before execution; no bypass. Prior 3.5.9 header/libcrypto runtime evidence remains valid for its scope; complete runtime linkage remains unverified. V0 documentation-only increment, no production code/dependency change or repeated functional tests. Pinned knowledge contract passed; final diff check required before delivery. P08/P09/P10/P11 remain open (8/12 accepted). Exact prerequisites for further work: authorized native Zig build/archive and full conformance, authorized Verify service fixture, actual target runners, approved independent public keys, leak-capable runner, resolved provider provenance and explicit owner license/copyright approval. Keep all original acceptance criteria; prioritize these over peripheral features.

## 2026-12-14 — Native C++26 ENSIP-15 replaces Zig (ADR-0197)

Owner requires native C++26, standard-library-first behavior and no new external library/runtime dependencies. Retired the experimental external Zig C ABI and synthetic fixture, implemented project-owned immutable Unicode 17/ENS reference v1.11.1 tables and normalization algorithms, and exported separate BasenamesEnsip15 in the default installed SDK. Reused NameNormalizer and existing bounds; raw/NFC/NFD qualification is separately bounded to 128 KiB. Reference MIT notice installed; developer-only generator is deterministic, byte-identical, no normal build/runtime generator. Clang 23 standalone Release CTest 4/4 (1.55 s, dae341cb-928f-4d34-8b4b-2ec924cf5135), GCC 16.2 neutral direct boundary 1/1 (69a1ea5f-9594-4698-b496-74ffe8f6c2b2; later install failed for unrelated missing libonchain_base64.a), GCC production affected target and existing complete tree install, fresh independent installed consumer 4/4 (4.17 s, cdee067f-54dc-4582-94eb-9059d7db31bd exit 0). Each full native corpus: 38,613 raw, 38,595 bounded, 40,068 NFC/NFD checks PASS; 18 input-size exclusions and 1,380 expected output-size outcomes explicit. Actual new compiler-scanned graph and lexical checks PASS. No foreign normalization provider, new dependency, hosted CI, full clean build, sanitizer/leak, external audit or non-Linux qualification. Native functional conformance slice satisfied; former Zig/archive gate no longer applies. Remaining P08 independent resolver/service/deployment and authenticated Verify evidence; P09 platform, P10/P11 security/provenance/license remain open. Overall 8/12 accepted. No change to existing OpenSSL >= 3.5 policy. Next: required integration and security gates, not peripheral capabilities.

## 2026-12-14 — Native ENSIP-15 resolver session integration

At 8ede5c8, wired the installed C++26 NativeEnsNormalizer into both existing primary-name session test paths, retaining synthetic-provider tests and adding distinct native-profile cases. The canonical Unicode name succeeds through same-block reverse/forward correlation; its decomposed form is rejected before forward resolution and terminal calls dispatch nothing. The tests use the real installed normalization implementation, scripted read transport and fixture hash, not a live Unicode registry or cryptographic interoperability proof. No production behavior, public interface, external dependency or OpenSSL requirement changed. V3 test-topology increment: fresh standalone GCC 16.2 Release consumer against the existing p09-gcc16-ensip15-prefix, configure PASS, build 42/42, CTest 12/12 (0.14 s), session d6c6a15f-f727-41af-ad1a-dfedadec34fb exit 0. Actual installed consumer compiler imports exactly match the architecture manifest; lexical architecture and pinned formatting passed. Root test build was not started because the server's two active process slots were occupied; no unrelated process was interrupted. Native resolver composition is verified under the scripted fixture; live Unicode resolver/real hash, production deployment provenance, full sanitizer and non-Linux execution remain unverified. No hosted CI. P08/P09/P10/P11 remain open (8/12 accepted). Next required work: independent service/deployment qualification and current security/platform evidence, not additional normalization features.

## 2026-12-14 — Native normalization and independent real Keccak interoperability

At 7952e49, replaced the synthetic UTF-8 echo normalizer in the real Ethash Keccak namehash consumer with the installed-source NativeEnsNormalizer. Existing frozen Cast/OpenSSL oracle vectors unchanged. Added two explicit normalization-to-hash comparisons (decomposed accent and case mapping): the raw noncanonical name must fail the canonical hashing API, while the explicitly normalized result must match the independent expected digest. V3 test topology only, no production behavior or dependency change. Clang 23 existing Keccak-only Debug tree: `cmake -S . -B build/p01-keccak-only` PASS; `cmake --build build/p01-keccak-only --target onchain_basenames_keccak_tests --parallel 1` PASS 34/34; `ctest --test-dir build/p01-keccak-only -R '^identity[.]basenames[.]keccak$' --output-on-failure --no-tests=error` PASS 1/1 (0.32 s), 18 independent comparisons (6 strict, 2 reverse, 5 extended, 3 native UTF-8, 2 normalization); session 73de61c8-4e40-40f6-8104-264cbe0b34d2 exit 0. Actual compiler imports and lexical graph match; pinned formatting PASS. No live Unicode resolver, fresh sanitizer/leaks, installed-package rebuild, external audit, or non-Linux qualification in this increment. Concurrent unrelated src/base/fees.cpp modification observed and excluded; preserve ownership. No new dependency, hosted CI or release. P08/P09/P10/P11 remain open, overall 8/12 accepted; next required work is independent service/deployment and security/platform qualification rather than additional namehash features.

## 2026-12-14 — Reproducible numerical capability fixture

See [Type-system audit](TYPE_SYSTEM_AUDIT.md#follow-up-runtime-checks-2026-12-14) for exact fresh CMake configure commands, compiler/library environments, session IDs and results. Both configure processes exited 0. Three applicable runtime probe families passed (Clang legacy saturation; GCC global checked arithmetic and renamed saturation). Corrected standard SIMD probe remains unavailable in both environments. No SDK production behavior, dependency, ABI or release qualification change; P10 supplemental evidence only.

## 2026-12-14 — Numerical screening disposition and CBOR size accounting

At cf21062, screened the 121 project-owned production C++ units across all nine subsystem groups; see [final numerical screening](TYPE_SYSTEM_AUDIT.md#final-repository-wide-numerical-screening--2026-12-14). Corrected private ERC-8021 CBOR header/payload size accounting before append, preserving wire data and public interface. V2, Clang 23.1.6 Debug 7/7, GCC 16.2 Debug 7/7, Clang ASan/UBSan 7/7 (leak detection disabled); exact commands and process IDs in the audit. Existing fixture warnings unchanged; automated formatter denied by server. No full regression, independent ABI comparison, exhaustive proof, non-Linux, leak or external security qualification. No new dependency or hosted CI. Numerical source-screening scope complete; P10 remains open.

## 2026-12-14 — SIWE millisecond wire timestamp compatibility (ADR-0198)

At ee49bcc, implemented native C++26 acceptance of UTC seconds and exactly three fractional digits used by the Base Verify reference demo. Exact wire lifetime, ordering and optional not-before checked using bounded millisecond time points; whole-second issuedAt rounds upward, expiresAt downward, no empty or widened effective interval. Original signed bytes, required expiration, 24-hour maximum, public layout and storage contract preserved. Compile-time representation range checks; no conversion of arbitrary caller clock to milliseconds. V2 direct Clang 23 initial 20/20 (9f0ac9ff-7d31-48d5-afe8-bc4eaff51177); after explicit day-to-milliseconds conversion and broader downstream regression, session 3155d5dd-7497-42c9-ab86-608e356377fb exit 0: Clang 23 RPC profile SIWE, verification, challenge, account and Verify CTest 37/37 (0.40 s); RPC ASan/UBSan profile with HTTPS disabled (unrelated, former host OpenSSL prefix below minimum), build 80/80 and direct SIWE/Verify CTest 20/20 (0.27 s; detect_leaks=0). Tests cover exact wire lifetime excess by 1 ms, conservative boundaries, invalid fractions and extreme clocks, original signed text, not-before and Verify resource integration. Pinned format, lexical and affected compiler module scans, knowledge contract and diff checks passed. No installed consumer refresh, independent authenticated service, GCC/non-Linux or LeakSanitizer evidence, no new dependency or hosted CI. Existing unrelated CMakeLists.txt/architecture.json modifications excluded. Free disk below 700 MiB; no broad build. P08/P09/P10/P11 remain open (8/12 accepted); next gate is independent service/deployment and platform qualification.

## 2026-12-14 — Root ENSIP-15 corpus and resolver sanitizer qualification

At c7520ed, recovered the pending root CMake/architecture corpus registration from the interrupted 403c5ef0-bd67-4f85-80d3-5eadbd5b7300 configure (old host OpenSSL 3.0.13 rejected by the required 3.5 floor). The compatible RPC sanitizer profile already had HTTPS disabled and exact absolute pinned corpus inputs configured; no OpenSSL fallback. Default-off ONCHAIN_ENABLE_ENSIP15_CORPUS_TESTS exposes three offline pinned corpus tests using the actual native SDK target, alongside the boundary test. Clang 23 ASan/UBSan build 54/54, CTest 16/16 (14.95 s), session a1642727-801f-4ed1-85af-87baa6f02e18 exit 0; actual log raw 38,613/38,613, bounded 38,595/38,595 (18 raw-size exclusions and 1,380 expected size rejections), NFC/NFD 20,034/20,034 each, 12 resolver RPC cases including both native primary sessions. ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1. Scoped compiler graph and lexical architecture pass. This is new instrumented evidence, not independent leak, live-service, full current platform or release qualification. No new dependency, production API change or hosted CI. Owner-authorized server cleanup of inactive generated CMake/Ninja build products reclaimed approximately 2.1 GiB (714 MiB free to 2.8 GiB before the build, 2.7 GiB afterward); no tracked source, service configuration, database, pinned reference or active process removed. Direct removal of obsolete Zig files was denied; no bypass. P08/P09/P10/P11 remain open (8/12). Remaining independent gates: registered Verify backend with valid resource-bearing wallet signature and deployment/schema evidence, non-Linux qualified runners, approved provenance keys and independent leak/security review, distribution license and release approval. No phase closure inferred from partial evidence.

## 2026-12-14 — Public documented Earn position and earnings interoperability

At 1d0d1e3, added default-off ONCHAIN_RUN_LIVE_EARN_POSITIONS in the installed ReadHttps standalone consumer. Four fixed public GET cases use the wallet and vault identities in the official Get Position, List Positions and Get Earnings documentation (https://docs.base.org/sdks/base-earn/api-reference/get-position, https://docs.base.org/sdks/base-earn/api-reference/list-positions, https://docs.base.org/sdks/base-earn/api-reference/get-earnings; reviewed 2026-12-14). No caller wallet, credential, body/balance logging, financial transaction, redirect, retry or traversal. Existing enriched position and earnings correlation contracts, no production SDK change. GCC 16.2 existing installed p09-gcc16-p08-prefix (OpenSSL 3.5.9 and explicit host CA bundle): configure PASS; initial 48/49 build failed because the existing consumer lacked direct <expected> include (9116c49e-d7ad-45f6-b932-c767e046a465); added header, affected build 4/4 and four actual HTTPS CTests PASS (list positions, Morpho position, Upshift position, seven-day earnings; 2.17 s; eebc0220-ce1e-4016-b6a3-baca9e7954e6 exit 0). Pinned formatting and diff checks pass. This qualifies observed public GET route/schema and local correlation only, not populated wallet holdings, redemption, economics, freshness, chain equivalence, deployment provenance, credentialed Verify or all supported platforms. No new dependency or GitHub Actions. P08/P09/P10/P11 remain open (8/12 accepted).

Concurrent P11 local preflight: fresh Clang 23 Release configure in build/p11-current-linux-default PASS; build reached 158/323 then deliberately terminated (23d3f042-3e7a-48f7-a332-b835a02c4fa1 SIGTERM) to free a process slot for P08; independent Simurgh process untouched. No Release tests/install/consumer ran. A separate pending tests/architecture_negative.py edit removes the Debug-only argument to allow actual single-config Release graph checking, not staged with this live increment until verified. Next executable release preflight action: cmake --build build/p11-current-linux-default --parallel 1, then full CTest, actual/negative graph checks, dedicated prefix installation and ordinary independent consumer (exact original session command available). Free space approximately 2.2 GiB. Independent registered Verify backend/authorized resource-bearing signature, deployed trust provenance, target-platform runners, independent security/leak evidence and owner license approval still required; no release authority inferred.

## 2026-12-14 — P08 documented public Earn redemption GET

At 38f1563, added the sixth documented Earn GET route to the fixed public-example installed ReadHttps consumer. Configure PASS; GCC 16.2 affected build 19/19 PASS; real HTTPS redemption CTest 1/1 PASS (0.37 s, session c0f8fe0e-2518-45fa-b485-ccf3982fefde exit 0) with installed OpenSSL 3.5.9 and explicit CA bundle. Pinned format and diff PASS. Six Earn GET and ten Stocks GET routes now have positive historical public observations; no financial action, private wallet, credential, new dependency or hosted CI. No production behavior change. See P08_EXIT_REVIEW.md for consolidated remaining independent service/deployment gates. P08 remains open.

## 2026-12-14 — P09 native desktop qualification gate and current Linux Release

At 64b37c5, added the explicit native-platform mode to the existing local
CI driver and standalone tests/fixtures/native-platform CMake probe. The
fresh workspace, exact requested host/configured OS, host processor, actual
compiler target macros, 64-bit pointer width and successful execution are
required before running baseline or native-journal verification. No system
provisioning, new dependency, cross-compile-as-native claim, or hosted CI.
The probe is process identity, not independent physical machine or translation
layer provenance. Android/iOS/WASM are outside this desktop driver.

V2 local driver diagnostic: `python3 scripts/ci/run.py native-platform --work build/p09-native-linux-probe-64b37c5 --cxx /usr/bin/clang++-23 --target-system Linux --target-arch x86_64 --platform-profile preflight` exit 0; actual native compile/run PASS. Three negative invocations rejected the requested Windows target, requested ARM64 host architecture, and reused nonempty work directory, respectively. The diagnostic mode explicitly reports SDK platform qualification NOT VERIFIED. Full driver dispatch profiles reuse the existing baseline/journal functions; they were not separately executed in this increment.

Completed the previously interrupted fresh Clang 23.1.6 Linux x86-64
Release default build (initial session 23d3f042-3e7a-48f7-a332-b835a02c4fa1,
158/323 before deliberate interruption; resumed 165/165). No production or
root build/test topology change between 1d0d1e3 and 64b37c5; source changes
in this increment are qualification tools only. Session
e19767bb-20c5-4821-a336-637cd9929454 exit 0 (227.271 s):
`cmake --build build/p11-current-linux-default --parallel 1`, complete
CTest 119/119 (0.91 s), lexical and actual Release codemodel/P1689 graph,
negative architecture tests (removed prior hardcoded Debug argument),
install into previously absent build/p11-current-linux-prefix; fresh
standalone tests/consumer configure with same Clang, Ninja, Release and
absolute prefix, build 154/154, CTest 58/58 (0.19 s), including installed
signing and provider-isolation tests. 177/177 combined executions. Existing
base_attribution_tests.cpp missing-services-initializer warning observed,
not introduced here. Pinned knowledge contract and diff checks PASS.
Default neutral profile only: optional RPC, HTTPS, WSS, concrete crypto,
native journal, sanitizers and offline ENS corpus option disabled. No full
all-enabled or leak-enabled requalification, no release authorization.

P09 functional framework-neutral signer and Linux default Release evidence
are complete for this scope. Actual current macOS/Windows x86-64/ARM64,
Linux ARM64 and Android/iOS/WASM qualification remains unavailable; configured
SSH profiles empty and no authorized alternate target runner available.
Use docs/CI.md native-platform commands on authorized desktops, then qualify
mobile/WASM separately without lowering C++26 or STL/module requirements.
P09 remains 0/1 and overall 8/12; no gate waiver. P08 remains separately
blocked on owner-arranged Verify access. No P10/P11 acceptance claim.

## 2026-12-14 — Owner-approved P09 development acceptance

The owner explicitly deferred unavailable target execution environments and
authorized closing P09 if its functional logic is verified. Reconciled clean
main at d9f1adfe5f948a78f287cdebda43a783ac081a42. The framework-neutral
CallbackSigner and AsyncSession contracts, canonical signature validation,
single-use correlation, cancellation and reconciliation behavior have actual
prior installed normal/instrumented crypto-consumer evidence; the current
Linux x86-64 default Release SDK and independent installed consumer passed
119/119 and 58/58 respectively, with actual and negative architecture checks.
The native desktop preflight has actual Linux compile/run and three rejection
observations. This is sufficient for development acceptance on the tested
configuration under the owner's revised gate timing. P09: 1/1; overall 9/12
(75.0%, unweighted development package coverage).

No additional executable tests are claimed in this documentation-only
acceptance change. Current Windows/macOS x86-64 and ARM64, Linux ARM64,
Android/iOS/WASM and their applicable native journal/provider/runtime profiles
remain NOT VERIFIED; they are retained as mandatory independent P10/P11
qualification work. Historical platform evidence is not current evidence.
No portability guarantee, new dependency, release, production approval or
security waiver. P08 independent service/deployment evidence remains open;
P10 supplemental work is eligible, formal P10 acceptance still requires
P08 and the independent security/platform gates. Next eligible work: reconcile
the numerical safety audit and existing P10 threat model, then address
independent provenance, leak diagnostics and measured performance evidence
without hosted CI or unauthorized system changes.

## 2026-12-14 — P10/P11 focused local security and package exit preflight

At 5f70d1a, added native ENSIP-15 property fuzzing (test-only C++26): Clang 23 instrumented build 40/40, seed and campaign CTest 2/2, 25,000 runs, 661 coverage counters, 3351 features, peak RSS 251 MiB, 25.12 s, session 8e311a3b-ca38-4ac8-8861-bc392e88d7d1 exit 0. ASan/UBSan, leaks disabled, no observed property/sanitizer failure. Current neutral Release installed package inventory 105 files / 32 targets / zero direct external CMake link requirements; generation and byte recheck PASS, SHA-256 de14eaee01490b846fb7a67d2967a9d53b8c4da4947c30748025205fa3b79440; incomplete CycloneDX 1.6 BOM generation/check and pinned schema PASS, SHA-256 673a1ade79c13c9e444ded2b358baa79fa6c8de2abacf807ddd9ecfa1e075a8a. Fixed packaging schema test discovery and neutral-component mutation; 23 isolated tests PASS plus six explicit schema integration tests PASS, 29 distinct tests. No new library, production source change, hosted CI or publication. Consolidated [P10](P10_EXIT_REVIEW.md) and [P11](P11_EXIT_REVIEW.md) exit reviews document scope and precise outstanding gates. P10/P11 remain unaccepted, P08 independently blocked, P09 accepted; overall 9/12 (75%). Remaining: authorized Verify evidence, independently approved patched provider/source/binary trust and transitive BOM, independent review and leak runner, controlled performance and deferred platform evidence, license/notices and publication authorization. No unexecuted evidence inferred. Local build space 1.9 GiB free.

## Local engineering closure and release handoff (2026-12-14)

Owner requested completion and closure. On the observed f1e23b3c8f06c3a0970989c48df47c3a179aa8bd development revision, the local engineering work recorded above is closed. This is an explicit local-work disposition, not a revision of original acceptance criteria or a production pass. The retained neutral Release inventory and incomplete BOM were rechecked byte-for-byte against the installed prefix; both hashes matched the preceding evidence, and the pinned CycloneDX schema passed. No production code or root build topology changed since the recorded Release qualification. No new executable test result is inferred. The canonical release handoff in ROADMAP.md retains all outstanding independent inputs, additional controlled performance evidence, current applicable profiles and authorization requirements. Reopen local work only for a concrete correction or remaining gate. Local engineering closure: 11/12 (91.7%); original acceptance: 9/12 (75.0%). P08 remains open. No publication, license grant or security approval is inferred.

## 2026-12-14 — Installed ENS performance and relocated package evidence

At 637029e, standalone C++26 installed ENS benchmark build 16/16, two CTests
1/1 each, 1,020,002 exact normalization checks across five fixtures, first-call
and one/two-worker measurements recorded in PERFORMANCE.md. Copied neutral
prefix inventory exact match (105 files, 32 exports); independent relocated ENS
consumer build 20/20 and CTest 4/4, pinned corpus and notice byte-match PASS.
Session a2d4e145-2a5c-43b8-b024-66e8e3f4ea49 exit 0. No production code,
new library, hosted CI or publication. Roadmap displays local development
disposition 11/12 (91.7%) separately from original acceptance 9/12 (75.0%).
P08 service access, P10 independent security/provenance and remaining measured
workloads, P11 target matrix and license/publication gates remain open.

## 2026-12-14 — Native Journal, HTTPS and process-resource measurements

At bbf6336, test-only standalone current-source Release IO benchmark
(Journal/Keccak/HTTPS, Clang 23.1.6, OpenSSL 3.5.9, XFS): corrected initial
CMake source-directory path, build 68/68; two CTests 1/1 PASS (7.74 and
7.56 s), session aedb7340-6bac-4d2c-87da-44c03fc53734 exit 0.
544 reservations and 544 exact identity loads, 68 exact verified TLS
loopback exchanges; median reserve 15.245/15.283 ms, load 13.609/14.935 us,
HTTPS 4 bytes 2.881/3.027 ms and 4096 bytes 2.944/3.747 ms; peak process RSS
15364/15460 KiB. Full min/median/max, methodology and caveats in PERFORMANCE.md.
No production code change, new dependency, external endpoint, hosted CI or
production approval. Supplemental network/storage and process-resource
baseline now exists; controlled measurements, independent security/provider
trust, P08 service access and deferred P11 platform/license/release gates
remain. Local disposition 11/12 (91.7%); original acceptance 9/12 (75%).

## 2026-12-14 — Actual runtime provider file selection and hashes

At 6bad221, added opt-in test-only Linux runtime-evidence target to the
current-source Release I/O project. Actual HTTPS factory and Keccak
known-answer check; concrete loaded OpenSSL SSL/Crypto symbol-file
identity versus selected CMake paths, bounded self-loader image file
enumeration and on-disk hashes, no external request. Configure PASS,
build 10/10, CTest selection/mismatch 2/2 PASS (0.36 s), exact wrong-file
rejection status 3; session dfc6290c-96b9-4c16-98a5-4e99704d1390 exit 0.
OpenSSL 3.5.9, Boost 1_83 headers, seven loaded DSO files plus executable
and static Keccak link input; independent hashlib comparison 9/9.
Actual Ninja link path checked. Clean pinned ethash/secp source tag/commit
identities rechecked. See DEPENDENCIES.md for exact SHA-256 evidence,
reproduction and limitations. No production code, new SDK library,
hosted CI, trust waiver or publication. Observed file identity is not
independent provenance; release patch candidate 3.5.10, applicable
transitive security/license and package revision evidence, independent
review and other gates remain open. Local disposition 11/12 (91.7%),
original acceptance 9/12 (75%).

## 2026-12-14 — Full current Linux Release package preflight

At 8a94b13, fresh Clang 23.1.6 Release all-six-enabled configuration
PASS, actual 59 production export archives present, installed in
build/p11-current-linux-full-prefix while test targets were still building.
Inventory generation/recheck 214 files, 11,259,340 bytes, 59 exports and
seven external CMake links PASS; incomplete CycloneDX 1.6 generation,
recheck and pinned official schema PASS. Exact hashes and paths in
P11_EXIT_REVIEW.md; local provider archive matches 2/2 and notice evidence
in DEPENDENCIES.md. The full build/test session
9164a7ed-995f-4f1f-bb77-c9d8a53008dc last observed 538/633, 328 tests
discovered but not yet executed; actual graph and installed consumers
pending. No phase acceptance change, new SDK library, hosted CI or
publication. Original acceptance 9/12 (75%), local disposition 11/12 (91.7%).

## 2026-12-14 — Current full Release SDK and selected installed consumers

Completed the full-profile session 9164a7ed-995f-4f1f-bb77-c9d8a53008dc:
build 633/633, SDK CTest 328/328 (13.60 s), exit 0. Actual and negative
Release architecture PASS; post-build 214-file inventory unchanged.
Corrected RPC/HTTPS/WSS negative configuration scripts to use actual
Release and isolate omitted profile, with package discovery assertions;
10/10 expected rejections PASS in session ede435dc-af3c-4491-97d9-4c9d2720e5cc.
Four selected independent installed consumers (ordinary core,
HTTPS/WSS version/factories, Journal/RPC restart, x402 HTTPS/crypto)
6/6 PASS, session a98df83c-13c7-4467-a371-6e12087024de exit 0; combined
334/334 SDK and selected installed tests. Exact commands, profiles,
inventory and limitations in P11_EXIT_REVIEW.md. No production source
change, new dependency, hosted CI or publication. Local full Linux
Release qualification is no longer a pending build. Original acceptance
9/12 (75%), local disposition 11/12 (91.7%); independent gates unchanged.
Next: resource reconciliation and owner/independently authorized inputs
for outstanding P08 and security, license and target qualification gates.

## 2026-12-14 — Final development acceptance of P10/P11

Owner repeatedly requested closing the remaining development phases and
ending repetitive supplemental qualification. Reconciled clean main
279e04291541cfefe7dadb2f7b8b6762c3b80da7 and the recorded evidence. Applying
the existing owner-approved development/production gate split, P10 and P11
are now accepted in the canonical development register (1/1 each).
This interpretation supersedes the earlier local-closure-only disposition;
historical evidence and earlier status snapshots above are retained.

P10: internal threat-model review, 121 production-unit numerical screening,
targeted numerical and sanitizer/fuzz evidence, measured crypto/ENS/native
Journal/HTTPS workloads, runtime provider file identity and hashes, pinned
candidate archive comparisons, and full-profile package inventory/BOM
schema checks form the accepted first-party development evidence.
P11: clean neutral Linux Release SDK 119/119 and installed 58/58; current
full Linux Release 633/633 build, SDK 328/328, selected independent installed
6/6, actual/negative architecture and 10/10 profile rejection scenarios,
214-file inventory and incomplete BOM schema validation. These are existing
observed results, not newly executed tests.

Canonical development acceptance is 11/12 (91.7%); the former parallel
local-closure and 75% counters are retired as current development metrics.
P08 remains the sole unaccepted development phase: authorized Verify access
and independent deployment/service qualification are unresolved. P08
remains a mandatory dependency of production release, not a reason to
repeat verification of the current P10/P11 development source. No independent
security pass, trusted source-to-binary proof, leak-enabled success, complete
transitive BOM, controlled performance/SLA qualification, non-Linux target
qualification, SDK license grant, publication authorization or production
readiness is inferred. All these remaining gates are retained in the
canonical release handoff. The next substantive action is resolving actual
P08 authorization and independent release prerequisites; reopen accepted
development only for a concrete new finding or changed source/requirements.
Documentation-only governance reconciliation (V0); no new build, dependency,
release, deployment, financial action or hosted CI.


## 2026-12-14 — P08 development acceptance reconciliation (V0)

Owner explicitly approved the P08 development/production gate split at base
4b701bce99dde61686e1c93e945fd6c1bb9c820e. The existing P08 exit review records
native SIWE/Basenames/Earn/Stocks/Verify functional evidence and its exact
limitations. Acceptance is based on that retained evidence, not a new test.
P00–P11 development acceptance 12/12 (100%); independent production gates
remain NOT VERIFIED. No SDK source/build/dependency changes; no redundant
executable verification. See the canonical roadmap and P08 exit review for
all unresolved production prerequisites.


## 2026-12-14 — E01 EntryPoint v0.7 UserOperation primitives (ADR-0199)

Base 2ee4b9df0278c75caeac66d438f2d8f0e3b003e1; owner-approved new extension
scope E01–E05, original accepted P00–P11 retained. V3 additive default
UserOperation component, pinned account-abstraction v0.7.0 commit
7af70c8993a6f42973f520ae0752386a5032abe7. Exact gas pair, factory and paymaster
packing, bounded v0.7 userOpHash with provider/chain/EntryPoint correlation,
typed negative paths. No new SDK dependency or mutation/authorization.

- Clang 23.1.6 default Release: configure, target build 12/12 and
  `ctest --test-dir build/p11-current-linux-default -R '^account[.]operation[.]' --output-on-failure --no-tests=error`
  PASS 3/3 (0.03 s), session 7dd418d1-9d31-425d-b8cc-ce3d50152841 exit 0.
- Clang 23.1.6 full-profile Release: configure, affected build 17/17,
  `ctest --test-dir build/p11-current-linux-full -R '^account[.]operation[.]' --output-on-failure --no-tests=error`
  PASS 4/4 (0.07 s); four actual Keccak digest comparisons against independent
  host libnettle permutation/Ethereum-padding vectors (empty and abc oracle
  self-check first); install to p11-current-linux-full-prefix PASS;
  fresh standalone installed Keccak/UserOperation consumer configure and
  build 16/16, installed CTest 1/1 (0.01 s); session
  ce76b31a-9615-41ac-be47-a98ee27a1768 exit 0. No libnettle linked to SDK.
- Clang 23 RPC Debug ASan/UBSan: configure, targeted build 22/22,
  `ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build/p03-rpc-sanitizer -R '^account[.]operation[.](packing|hash|rejection)$' --output-on-failure --no-tests=error`
  PASS 3/3 (0.05 s), session 1c74d26f-d51d-48d8-81dc-7bf98630b29d exit 0.
- Lexical and observed default/full compiler/CMake architecture graphs PASS;
  default negative graph PASS. Initial full graph invocation omitted combined
  rpc_https/rpc_wss/journal_rpc profiles; corrected invocation with all
  actually enabled profiles PASS. Direct clang-format-18 command denied by
  server restriction; automated formatting NOT VERIFIED. Diff check and
  manual review. No full clean rebuild, GCC/non-Linux, leak-enabled test,
  deployed EntryPoint call, account signature, bundler or authenticated sponsor
  service tested. No hosted CI.

Baseline 12/12 preserved; extension 0/5 accepted. E01 remains in progress
and E02 only shares the passive wire primitive; no completed extension
package inferred from the bounded evidence.


## 2026-12-14 — E01 versioned digest and bounded Bundler reads (ADR-0200)

Base 10bd15e6b6c762599aaf60f5939f0e359e4ae326. V3 additive API and optional
RPC package changes. Pinned v0.8.0/v0.9.0 reference revisions and source blob
identities in ADR-0200. Shared field/gas validation retains v0.7 digest.
Nine distinct independent EIP-712 digest vectors computed using existing
host libnettle permutation and Ethereum padding after empty/abc oracle
self-check; 16 new comparisons across typed versions including delegated
marker, sponsor signature exclusion, changed signature length, zero length,
chain and EntryPoint; four retained v0.7 comparisons. No added SDK dependency.
Canonical marker mismatch, malformed signature length, provider failures
and receipt identity mismatch/duplicate/noncanonical quantities tested.

- Clang 23.1.6 full-profile Release affected UserOperation build 14/14;
  `ctest --test-dir build/p11-current-linux-full -R '^account[.]operation[.]' --output-on-failure --no-tests=error`
  PASS 4/4 (0.02 s), session e9b61dca-b78e-4223-926e-f5cd79fdc211 exit 0.
- Full-profile configure and Bundler affected build 13/13;
  `ctest --test-dir build/p11-current-linux-full -R '^account[.]bundler[.]' --output-on-failure --no-tests=error`
  PASS 3/3 (0.02 s), session a08fe52d-d830-4674-bade-88a0c3f6ec5d exit 0.
- Installed full prefix; updated Keccak consumer build 10/10 and CTest
  1/1; fresh standalone RPC Bundler consumer build 16/16 and CTest 3/3;
  session 9c7675e8-432a-4607-a1cd-befcd9aee1d5 exit 0.
- Clang Debug RPC ASan/UBSan targeted configure/build 34/34;
  `ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build/p03-rpc-sanitizer -R '^account[.](operation[.](packing|hash|rejection)|bundler[.])' --output-on-failure --no-tests=error`
  PASS 6/6 (0.09 s), session 4e982c03-fed4-4631-9211-d0c99685d381 exit 0.
- Lexical and full-profile actual CMake/compiler import graph PASS, negative
  architecture fixture PASS, git diff --check PASS. Automated clang-format
  remains NOT VERIFIED (previous direct tool restriction); manual review.
  No full rebuild, leak-enabled test, GCC/non-Linux, isolated deployed
  EntryPoint execution, live Bundler/Paymaster, production qualification
  or financial mutation claimed. Bundler results are synthetic strict
  schema fixtures, not live service observations. Baseline remains 12/12;
  extension 0/5 accepted; E01/E02 incomplete. No hosted CI.


## 2026-12-14 — E01/E02 estimation and sponsorship wire profile

Base c4bcbe1888ab2c8feab84bf5e9d1c803b7ad37b2. Existing C++26 Bundler
component extended using ERC-7769 (Draft) and ERC-7677 (Review), observed
2026-12-14 at https://eips.ethereum.org/EIPS/eip-7769 and
https://eips.ethereum.org/EIPS/eip-7677. Bounded complete-field estimation,
explicit stub signature, split factory/paymaster fields, canonical delegation
marker mapping, unsigned sponsor request/context and correlated response
projection. No signing, approval or live service dispatch. Test cases
cover exact JSON, canonical gas quantities, gas width, sponsored/unsponsored
response mismatch, delegation version, signature size, stage and sponsor
mismatch, context duplicate keys, required stub postOp gas and invalid data.

- Clang full-profile Release affected build 15/15, targeted Bundler CTest
  5/5 PASS (0.09 s), session 91bb3500-25d1-4feb-8497-b8588c6b60f2 exit 0.
- Installed full prefix, affected independent RPC consumer build 16/16,
  installed Bundler CTest 5/5 PASS (0.06 s), session
  8bb8fc3b-79eb-40ad-bea9-699aa153a43b exit 0.
- Lexical and observed full-profile architecture checks PASS; diff check PASS.
  Existing ASan/UBSan evidence is historical; changed surfaces not instrumented
  in this increment. Automated format, leak-enabled and non-Linux verification,
  live service and isolated reference lifecycle remain unverified.
  Server had 2.2 GiB free (98% used); reuse existing build trees.
  No new external dependency, hosted CI, transaction or deployment.
  Original 12/12 baseline unchanged; extension acceptance 0/5.


## 2026-12-14 — E01/E02 reference account and approved submission profile (ADR-0201)

Base 8aab2d2978cfe08b43b1f1793bff796fa670641d. New default SimpleAccount
component and extended Bundler profile. Pinned reference v0.8/v0.9 ABI
source revisions and independently computed Keccak selectors documented
in ADR-0201. Tests compare independent ABI layout, exact size boundary,
factory address decode, strict by-hash fields/signature and inclusion
tuple, immutable capture, explicit approval/same-block simulation binding,
single signer/verifier invocation, failure propagation and matching
submission hash. Approval tests use scripted providers, not actual
account signature verification. No financial dispatch or deployment.

- Initial compile session 9e13e2f9-753a-429d-80fa-d67dbf1d1a8a failed
  on missing explicit variant include; corrected causally, session
  045c97cc-4638-4ba6-8ade-d844e7f24c95 exit 0, 8/8 pre-approval tests.
- Final Clang 23.1.6 full-profile Release affected build 19/19,
  targeted account.simple/account.bundler CTest 9/9 (0.04 s), session
  466f82c0-e034-4b4a-b2a1-60aa95783568 exit 0.
- Installed full prefix; affected independent RPC consumer build 12/12,
  CTest 7/7; ordinary consumer build 12/12, CTest 2/2; session
  22125a8b-5f78-4b27-8d55-e2852aa5fcd5 exit 0.
- Clang RPC Debug ASan/UBSan targeted build 37/37,
  ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1,
  targeted CTest 9/9 (0.13 s), session
  4d0b0079-7043-49a9-806d-e74ca2d46a9b exit 0.
- Lexical and full-profile observed architecture checks PASS; diff check
  PASS. No full rebuild, new dependency, hosted CI, actual signer/account
  verifier, isolated deployed reference lifecycle, live service, independent
  fee policy, durable journal, leak-enabled/format/non-Linux qualification
  or production acceptance claimed. Disk 2.1 GiB free (98% used).
  Original development acceptance remains 12/12, extension 0/5.


## 2026-12-14 — E03 standard bridge transfer and withdrawal primitives (ADR-0202)

Base 194da2b24d1c83cef138656497aa50dd406238fd. Default BaseBridge
component, pinned OP Contracts v1.8.0 ABI reference, explicit supported
chain pairs, ETH/ERC20 value semantics, strict bounds, canonical withdrawal
encoding and sent/finalized flags. Independent selectors and withdrawal
digest generated using host libnettle permutation with Ethereum padding
after standard empty digest check; no added SDK dependency.

- Clang 23 full-profile Release affected build 14/14, targeted
  base.bridge CTest 3/3 (0.06 s), session
  a64b7360-fa50-4c3b-aabd-832a30ca7b18 exit 0.
- Optional existing Keccak provider build 10/10, real withdrawal digest
  CTest 1/1 (0.04 s). Installed full prefix, ordinary consumer build
  11/11 and CTest 3/3, Keccak consumer build 16/16 and CTest 1/1;
  session 264b4c62-cfcb-402c-ab85-7e2587497d02 exit 0.
- Clang RPC Debug ASan/UBSan affected build 14/14, targeted CTest 3/3
  (0.17 s), ASAN_OPTIONS=detect_leaks=0:halt_on_error=1,
  UBSAN_OPTIONS=halt_on_error=1; session
  18cd0dec-04c9-483d-b977-fedb30c79339 exit 0.
- Lexical and observed full-profile architecture checks PASS; diff
  check PASS. No full rebuild, live bridge transfer, deployed contract
  qualification, proof/finalize lifecycle, leak-enabled run, automatic
  formatting or non-Linux qualification. No hosted CI. Disk 98% used.
  Original baseline 12/12; extension 0/5 accepted.


## 2026-12-14 — E03 Portal2 v1.8 proof/finalization contract (ADR-0203)

Base 3145a007b560b495e3d74a04883ebc64444121db. Additive BaseBridge API,
existing private AbiAggregate dependency, explicit matched PortalRoute,
version-zero root commitment, expected hash checks, bounded proof nodes
and reference prove/finalize/check calldata. Independent selector and
root digest fixtures generated with host libnettle permutation and Ethereum
padding after empty digest self-check; no new external SDK dependency.
Manual ABI byte vectors include nested dynamic offsets and two proof nodes.
Negative tests cover hash mismatch, unsupported output version, missing/
oversized proof, invalid submitter and route. No proof membership inferred.

- Full-profile Clang Release affected build and base.bridge CTest 5/5
  (0.02 s), session 228f96a6-6de2-49c8-bf9d-d056eb5cdd17 exit 0.
- Installed full prefix, ordinary consumer build 12/12 and CTest 4/4,
  Keccak consumer build 14/14 and CTest 1/1, session
  f2eca35f-0ef2-42a8-95e7-d2353efef406 exit 0.
- Clang RPC Debug ASan/UBSan affected build 20/20 and CTest 4/4
  (0.05 s), ASAN_OPTIONS=detect_leaks=0:halt_on_error=1,
  UBSAN_OPTIONS=halt_on_error=1; session
  d55f6beb-f62c-4e83-baa8-b0ec7f915cc8 exit 0.
- Lexical and observed full-profile architecture checks PASS; diff
  check PASS. No full rebuild, live or isolated withdrawal execution,
  trie verification, deployment qualification, leak-enabled test, automated
  formatting or other platform verification. No hosted CI or financial action.
  Engineering authority lock unchanged; no adoption of newer upstream
  checkout or new complete policy audit claimed. E03 acceptance remains open.


## 2026-12-14 — E04 Denim canonical sub-second observations (ADR-0204)

Base d8ea75fb961f2e059613db8f09df38aa18331a52. Official Denim migration
and 200ms block specifications observed 2026-12-14, references in ADR-0204.
E04 retains its functional goal and phase ID; retired Flashblocks streams
are superseded. Add optional BaseDenim using existing RPC/event owners.
Tests cover strict optional uint64 timestampMs, canonical quantities,
seconds/lattice consistency, missing/invalid metadata, exact adjacency,
fork/gap/duplicate/rewind composition and standard RPC wire plans.

- Clang full-profile Release affected build 17/17 and targeted CTest 3/3
  (0.15 s), session e22a390a-07ed-4876-9361-0e4622f8ddef exit 0.
- Installed full prefix, RPC consumer build 22/22 and CTest 3/3 (0.03 s),
  session 25b11731-ddb6-46dd-ac27-2a3a6de59d6a exit 0.
- Clang RPC Debug ASan/UBSan affected build completed 37/37 and targeted
  CTest 3/3 (0.10 s), session db6c4cdc-f621-4655-9738-4bda9d9d879f
  exit 0; detect_leaks=0, halt_on_error=1. First attempt to start this
  session was rejected by the two-session capacity limit; started after
  the installed consumer completed.
- Lexical and observed full-profile architecture checks PASS; diff check
  PASS. No new external dependency, hosted CI, transaction or deployment.
- Read-only direct public RPC probe https://sepolia.base.org: eth_chainId
  returned 0x14a34; eth_getHeaderByNumber rejected with -32611 request
  filter; eth_getBlockByNumber latest and eth_getBlockByHash parent
  returned adjacent heights 0x4468264 and 0x4468263. Child hash
  0x6057fbcda380c87ae78742a9d8ae792bb38d6372c08e1ed9ef379e2e283dfb43,
  parent hash 0x11f5270e4fc17301b8fbc10783d2f61d4118c6c6735810a455e299517fc41e71.
  Both whole seconds 0x6b20216d; timestampMs child 0x1a275829420,
  parent 0x1a275829358, difference 200ms. Raw provider observations via
  curl, not an SDK network execution or independent consensus proof.

No sustained live subscription, transaction/log millisecond projection,
independent finality proof, automated formatting, leak-enabled run,
non-Linux test, full rebuild or production qualification. E03 unchanged
this increment; E04 acceptance remains open. Policy lock unchanged,
no new full authority audit claimed. Disk 98% used, approximately 2 GiB free.


## 2026-12-14 — E04 timed continuity and mined projections

Base 96dfbeb5e9c6af727fddab6cfcbef4a59f73681b. Extend BaseDenim with
TimedCursor composition of the existing BlockCursor, 64 retained timestamp
slots, staged fail-closed observation, duplicate metadata consistency,
explicit interruption/rewind and mined transaction/log time correlation.
All timestamps in projections are from the supplied header. Tests cover
exact adjacent cadence, conflicting duplicates, frozen state, malformed
notification results, explicit rewind, history wrap (70 advances), expected
transaction and block identities, log removal/order, zero transaction hash,
empty batches and absent historical milliseconds.

- Clang full-profile Release affected build 17/17 and targeted CTest 5/5
  (0.10 s), session ef34ad6a-a18c-4e61-a440-0dabcd2057a3 exit 0.
- Installed full prefix, affected RPC consumer build 14/14 and CTest 5/5
  (0.09 s), session 4ee76819-0a0e-4ac8-8313-3ae5194af347 exit 0.
- Clang RPC Debug ASan/UBSan affected build 17/17, CTest 5/5 (0.22 s),
  session 6ab90117-753c-4086-808c-35ca546ef428 exit 0;
  detect_leaks=0:halt_on_error=1, UBSAN halt_on_error=1.
- Lexical and observed full-profile architecture checks PASS; diff check
  PASS. No new dependency, hosted CI, network mutation or deployment.
  No sustained live SDK stream, independent canonicality/finality,
  durable effects commit, leak-enabled run, automated formatting,
  full policy audit or non-Linux qualification. Prior direct read-only
  RPC evidence is unchanged, not an end-to-end SDK test. E04 remains
  open pending sustained live read-only stream/recovery acceptance.
  Disk 98% used (approximately 1.9 GiB free).


## 2026-12-14 — E04 installed live HTTPS and local WSS recovery evidence

Base 6611c806dd49c983ddc9646cbb81f804a238c013. Existing standalone installed
Sepolia events fixture extended with opt-in Denim live test; existing
local WSS fixture extended with timed subscription disconnect/reconnect,
freeze, rewind, replay and stale subscription rejection. Production
SDK source and public API unchanged. No new dependency.

- Reused installed full prefix and p06-sepolia-events consumer with
  Clang 23 Release and explicit OpenSSL 3.5.9. Initial configure
  session 9a73243e-33cf-458f-b651-4c2b02ba470d rejected cached system
  OpenSSL 3.0; corrected explicit include/SSL/Crypto library paths.
  Session 23d5a2dd-514e-45dc-b528-f4aebc0d5336 built 33/33;
  offline test PASS, initial live eth_chainId transport failure.
  Configured existing ONCHAIN_LIVE_CA_FILE=/etc/ssl/certs/ca-certificates.crt
  without disabling TLS verification, then bounded live CTest PASS 1/1
  (4.71s). Observed chain 0x14a34, anchor 71733405, initial tip 71733416,
  final tip 71733429; 25 consecutive provider-observed blocks, 24 exact
  200ms adjacency checks, simulated interruption/rewind and hash-linked
  backfill PASS. Actual SDK HTTPS/RPC and TimedCursor, not curl.
- Installed local WSS consumer configured against same explicit SDK and
  OpenSSL 3.5.9 prefix; build 30/30, CTest 4/4 (4.37s), session
  28277a8e-27b7-44ec-b6e8-03d7ba575e6a exit 0. Prior gap, reorg,
  changed-header scenarios pass; new timed Denim scenario passes actual
  loopback TLS/TCP disconnect, new subscription, explicit recovery,
  timestamp consistency and stale subscription rejection.
- Lexical architecture and diff check PASS. No hosted CI, live mutation,
  deployment, dependency addition or production code changes. Prior
  sanitizer evidence remains revision-bound to unchanged SDK; new
  consumer fixture not sanitizer-qualified this increment. No sustained
  live public WSS subscription, real live reorg, independent canonicality
  or external acceptance claim. E04 bounded live HTTPS interoperability
  and deterministic WSS recovery verified; remaining sustained live
  subscription/independent acceptance gates are retained.


## 2026-12-14 — E05 reference DeFi V2 exchange and V3 lending (ADR-0205)

Base 777b4f7402b0bd79d6aa65133828a67b67f034c8. Default Defi component
reuses Core, Contract, Abi and private AbiAggregate. Reference Uniswap V2
quote, exact-input ERC20 swap, add/remove liquidity; Aave V3 supply,
withdraw, variable-rate borrow/repay and account-data projection.
Nine selectors independently computed via existing host libnettle
Keccak permutation with Ethereum padding and empty digest self-check.
Manual byte fixtures cover selectors, static and dynamic layout, ordered
path, exact amounts, minima, deadline, uint16 referral width, variable
rate mode and basis-point/WAD decoding. Negative tests cover invalid
identity/path, expired deadline, zero and maximum amount, invalid minima,
malformed quote and inconsistent lending thresholds.

- Clang full-profile Release affected build 14/14, CTest 4/4 (0.04 s),
  session af967f9d-34a3-4185-8416-2ce635b1f32e exit 0.
- Installed full prefix, ordinary consumer build 11/11, CTest 4/4
  (0.02 s), session 0721f2d4-03df-4e99-9474-624b56af79c2 exit 0.
- Clang RPC Debug ASan/UBSan affected build 14/14, CTest 4/4 (0.11 s),
  session fe8849e0-1f4b-451e-bfc1-142dc1822948 exit 0,
  detect_leaks=0:halt_on_error=1 and UBSAN halt_on_error=1.
  Initial sanitizer launch rejected by two-session capacity limit;
  subsequent run completed after installed consumer.
- Lexical and observed full-profile architecture and diff checks PASS.
  No new external dependency or hosted CI. No live trade, deployment,
  isolated reference execution, economic approval, leak-enabled run,
  automatic format verification, non-Linux qualification or full rebuild.
  Engineering policy lock unchanged; upstream checkout has advanced,
  no newer authority adoption or full policy audit claimed.
  Owner explicitly expanded E05 to mandatory Uniswap V3/V4; scope and
  initial pinned references recorded in ADR-0205. Neither V3 nor V4
  implementation or acceptance is claimed in this increment. E05 open.


## 2026-12-14 — E05 Uniswap V3 reference router and positions (ADR-0206)

Base 281d57af60a17e426f5fe132da819a0b99739cdf. Existing Defi component
extended with explicit deadline-bearing reference ISwapRouter ABI,
QuoterV2 multi-hop simulation/projection, packed paths in both directions,
and NFT position mint/increase/decrease/collect. Pinned sources in ADR-0206.
Independent host libnettle Keccak permutation oracle, Ethereum padding and
empty digest self-check verified all ten selectors. Independent ABI
fixtures exercise dynamic offsets, signed ticks, uint128/uint160/uint32
widths, reverse exact-output paths and bounded fee/tick/deadline policy.
Initial increaseLiquidity selector transcription mismatch (21961dd0)
corrected to independently computed 219f5d17 before delivery. Reference
SwapRouter exact-output source confirms that nonzero price limit can
permit partial delivery; local single exact-output profile requires zero.

- Initial Release build/test 5/5, session b99556bd-0294-4eba-a58a-0744b49e477d.
  Intermediate exact-output correction build/installed test session
  0dc42720-21a4-4e11-84a3-e0a894980d5a exited 0, superseded by final revision.
- Final corrected full-profile Release affected build and CTest 5/5;
  installed ordinary consumer build and CTest 5/5 (0.06s), combined
  session 1dfcc418-f302-49ee-99e5-c7f3cf67b641 exit 0.
- Lexical and observed full-profile architecture checks and diff check PASS.
- Changed V3 code ASan/UBSan NOT VERIFIED: launch rejected by two-session
  capacity limit. Prior V2/Aave sanitizer evidence is historical.
  No new dependency, hosted CI, live trade, deployed reference execution,
  automatic formatting, leak-enabled run, non-Linux qualification or
  complete policy audit. Disk 98% used, approximately 1.7 GiB free.
  Explicit reference router only; SwapRouter02 and V4 are not implemented.
  E05 remains open.


## 2026-12-14 — E05 Uniswap V4 hookless settlement (ADR-0207)

Base 9de8c930396c60678bfcd937bee71de42ede4d10. Reference Universal Router
and its actual v4-periphery gitlink, periphery core and Permit2 gitlinks
resolved and pinned in ADR-0207. Typed hookless static-fee ERC20 PoolKey,
PoolId provider input, single-pool swap and fixed settlement actions,
position mint/increase/decrease/fee collection, and finite Permit2 allowance
read/decode/approve. Independent host libnettle Keccak permutation with
Ethereum padding and empty digest self-check verified four function
selectors and one pool-key digest. The SDK pool hash test uses a recording
provider and independently generated injected digest, not a real provider
integration. Manual byte fixtures exercise exact nested action payloads,
uint128/uint160/uint48 and signed tick encoding, explicit bounds and rejection.

- Initial Release affected build compiled the implementation but failed
  fixture string comparison (session bf8afa88-687d-495c-884f-fe253d2a18d2);
  corrected to typed Hash256 comparison. Final build and CTest 6/6 PASS,
  session 97229fd3-0b6b-46c3-bd03-ac51ba78501f exit 0 (0.41s).
- Installed full prefix, ordinary consumer build 12/12 and CTest 6/6
  (0.06s), session eaacc221-570f-49ed-b88a-2214250a1643 exit 0.
- Clang RPC Debug ASan/UBSan affected build 15/15 and CTest 6/6 (0.74s),
  session b203dff9-4f4c-4816-8245-759f2e871e31 exit 0. Leak detection
  disabled; halt-on-error enabled. Covers changed V3/V4 and prior profiles.
  Initial sanitizer launch rejected by two-session capacity; successful
  launch after consumer completion.
- Lexical and observed full-profile architecture and diff checks PASS.
  No new external dependency, hosted CI, financial dispatch or deployment.
  No full rebuild, live/isolated reference execution, deployment qualification,
  signed permits, native/hook-specific pool support, multi-hop V4 quote/swap,
  leak-enabled run, automatic formatting or non-Linux verification claimed.
  Local allowance policy is at most 24h; caller must independently authorize
  token amount, spender and expiry. E05 remains open.


## 2026-12-14 — E05 V4 multi-hop and position observations (ADR-0208)

Base 55edca9788783b4f474f2cf97fcceea27504694f. Bounded forward-order
hookless V4 pool routes, exact-input/output path encoding, shared fixed
settlement, V4Quoter projection, packed position and uint128 liquidity
reads. Reference gitlinks unchanged. Independent host Keccak selectors
for the four new functions; independent nested calldata fixtures and
recording hash provider cover both route directions, prices, settlement,
position prefix, signed ticks, subscriber flag and width rejection.
- Release targeted build 15/15, CTest 7/7, session
  3fe8e610-29db-440a-b984-fd7359d8a48a exit 0.
- Installed ordinary consumer build 12/12, CTest 7/7, session
  bd2a19f9-fe39-4bd7-8c74-dccb856b1a25 exit 0.
- ASan/UBSan targeted build 15/15, CTest 7/7, session
  dd6d4c91-cadf-42af-b6ae-84e6bc5cce85 exit 0; leaks disabled.
- Lexical and observed full-profile architecture and diff checks PASS.
No new dependency, hosted CI, real-provider pool hash integration, live
transaction, independent deployed ABI qualification, isolated execution,
leak-enabled test, automatic format verification or non-Linux run.
E05 acceptance remains open.


## 2026-12-14 — E05 V3 Router02 and position reads (ADR-0209)

Base f32abb0651c899b9bbf5033316f03e30c749f483. Add reference Router02
single/multi-pool exact-input/output deadline-checked multicall plans,
strict single-result limit projection, and all 12 V3 position fields.
Independent host Keccak permutation oracle verified six selectors.
Independent ABI fixtures cover packed forward/reverse paths, nested
multicall, exact-output zero price limit, special recipient rejection,
malformed result, signed int24 ticks, uint96 nonce and range validation.
- Release targeted build 15/15, CTest 8/8 (0.11s), session
  2706510f-2f5f-47be-ab51-444accc030ae exit 0.
- Installed ordinary consumer build 12/12, CTest 8/8 (0.08s),
  session 5c793a99-93cd-4c39-84d0-fe75dfb35c2c exit 0.
- ASan/UBSan targeted build 15/15, CTest 8/8 (0.12s),
  session 9e291cf4-e586-4fe9-b9c2-e0aa780b8626 exit 0.
  Initial launch rejected by two-session capacity, retry succeeded.
  Leak detection disabled; halt-on-error enabled.
- Lexical and observed full-profile architecture and diff checks PASS.
No new dependency, hosted CI, live trade, independently authenticated
deployment, isolated reference execution, leak-enabled test, automated
formatting or non-Linux verification. E05 acceptance remains open.


## 2026-12-14 — E05 V4 native currency funding (ADR-0210)

Base 8e38b1982553c9c3f0ebe8aeb73748d7a1dc2187. Extend reference hookless
V4 pool identity and native currency routes, quotes and position plans.
Separate payable NativeCall owns exact wei; explicit nondefault whole-
balance refund policy. Independent byte fixtures cover single exact-input/
output with ETH funding, zero-value native output, router and position
manager sweep to fixed caller alias, native mint/increase/decrease and
rejection. Multi-hop native input/quote construction exercised. Native
pool hash fixture checks canonical provider input, not real provider
integration. The reference sweep is an entire-balance operation; no
claim of isolated per-transaction refund or safe shared funding domain.
- Release targeted build 15/15, CTest 9/9 (0.03s), session
  346362d4-6d74-4ff2-bdc5-08b613e53877 exit 0.
- Installed ordinary consumer build 12/12, CTest 9/9 (0.03s), session
  abab307f-41db-400c-9bb9-f051f3eee9ae exit 0.
- ASan/UBSan targeted build 15/15, CTest 9/9 (0.16s), session
  ef1bbb5f-7d93-4ec9-8ae0-7fb40d5c91a2 exit 0; leaks disabled.
- Lexical and observed full-profile architecture and diff checks PASS.
No new dependency, hosted CI, live financial execution, isolated
contract execution, funding-domain/deployment qualification, full
policy audit, leak-enabled run or non-Linux qualification. E05 open.


## 2026-12-14 — E05 Permit2 signed single allowance (ADR-0211)

Base e39bb7314ad062bc0e9314ed7f94617947f16844. Pinned Permit2
AllowanceTransfer profile, immutable review, EIP-712 domain/nonce
correlation, external canonical EOA signature verification boundary,
passive permit/revocation/nonce invalidation. Independent host libnettle
Keccak permutation oracle verified three selectors and the complete
synthetic EIP-712 digest, including domain, details and structure.
Manual preimage and calldata fixtures check hashes, explicit approval,
changed nonce, deadline, clock rollback, wrong signer, nonce wrap,
domain mismatch and cancellation limits. Recovery and owner-hash
fixtures are deliberately fake; no real signature recovery integration.
- Release targeted build 15/15, CTest 10/10 (0.06s), session
  246edc69-3719-4a40-a500-4edaff3d609e exit 0.
- Installed ordinary consumer build 12/12, CTest 10/10 (0.03s),
  session 7c88e40b-8019-4025-9a88-845edf6953fa exit 0.
- ASan/UBSan targeted build 15/15, CTest 10/10 (0.16s), session
  8806cdc4-c6ba-4c56-bfab-c17bea3615c2 exit 0; leaks disabled.
- Lexical and observed full-profile architecture and diff checks PASS.
No new dependency, hosted CI, actual signature or financial dispatch,
isolated execution, deployed domain verification, leak-enabled run,
full policy audit, automated formatting or non-Linux verification.
E05 acceptance remains open.


## 2026-12-14 — E05 reviewed beforeSwap hooks (ADR-0212)

Base e6ade85a9e731a82ca2b08badc8f3ba00fea8d17. Narrow V4 beforeSwap-only
static/dynamic fee pool shape, StateView slot projection and immutable
single-pool hook swap review. Ordinary call APIs retain hookless
restrictions. Independent host Keccak oracle verified getSlot0 selector
and synthetic dynamic pool key hash; fixture validates preimage and
calldata, uses injected digest, not real provider qualification.
Tests cover exact hook permission mask, cached LP/protocol fee bounds,
same-block/code hash correlation, deadline, approval and required
economic limits. Cached LP fee bound is not a runtime fee cap.
- Release targeted build 15/15, CTest 11/11 (0.23s), session
  bf8a72d9-77d9-4a57-a6c1-f0ee78ad8ece exit 0.
- Installed ordinary consumer build 12/12, CTest 11/11 (0.17s),
  session 7eeb3e83-71bc-4759-98ac-3fd6fecb23dd exit 0.
- ASan/UBSan targeted build 15/15, CTest 11/11 (0.76s),
  session 789236b0-5340-441a-a12d-4f9d82a07a11 exit 0; leaks disabled.
- Lexical and observed full-profile architecture and diff checks PASS.
No new dependency, hosted CI, live financial dispatch, actual hook
execution, authenticated deployment/behavior, real-provider integration,
leak-enabled run, full policy audit or non-Linux qualification.
E05 acceptance remains open.


## 2026-12-14 — E05 ordered Permit2 batch allowance (ADR-0213)

Base 1f284eebf084d6eb115196b621074ab8548accf9. Add immutable ordered
PermitBatch review (2–16 distinct tokens) and same-spender lockdown.
Reuse single-entry policy and EIP-712 domain/detail/envelope helpers.
Independent host Keccak oracle verified two selectors, ordered detail
hash, structure and complete synthetic batch digest. Manual byte
fixtures verify nested ABI, array order, explicit approval, independent
nonce checks, changed block/observation, duplicate rejection, copied
review ownership, wrong signer and lockdown. The recovery fixture is
not real ECDSA provider qualification.
- Release targeted build 15/15, CTest 12/12 (0.04s), session
  4ab654d9-5464-4a46-854f-d155cc647e66 exit 0.
- Installed ordinary consumer build 12/12, CTest 12/12 (0.04s),
  session 56cc2029-3bac-4df0-866d-0072e3a1bbff exit 0.
- ASan/UBSan targeted build 15/15, CTest 12/12 (0.19s), session
  e54b8f01-a984-4e57-9d67-2bdd5aed63ae exit 0; leaks disabled.
- Lexical and observed full-profile architecture and diff checks PASS.
No new runtime dependency, hosted CI, real signature recovery, live
financial dispatch, isolated contract execution, deployed qualification,
leak-enabled test or non-Linux qualification. Pinned AGENTS, execution
profile, type-selection and namespace guides reread; complete routed
policy reread not established, no complete policy audit claimed.
E05 acceptance remains open.


## 2026-12-14 — E05 direct-owner SignatureTransfer (ADR-0214)

Base 95514cb8447aa51082f8bdc9607accf62f4c5a90. Add full-width
unordered nonce word/bit/mask, bitmap read/decode and single-bit
invalidation, and immutable direct-owner single-token SignatureTransfer
review. Pinned reference ABI, independent host Keccak oracle for three
selectors and complete synthetic EIP-712 digest. Manual byte fixtures
verify uint248/uint8 boundaries including maximum nonce and bit 255,
strict result size, unused nonce, explicit approval, unchanged block,
wrong signer, required sender and exact calldata. Recovery fixture is
not real ECDSA integration.
- Release targeted build 15/15, CTest 13/13 (0.04s), session
  f1da931c-db12-4c4b-a607-b5dc7abfba63 exit 0.
- Installed ordinary consumer build 12/12, CTest 13/13 (0.03s),
  session 5f807b39-61c2-4d79-8369-27376739d6be exit 0.
- ASan/UBSan targeted build 15/15, CTest 13/13 (0.31s),
  session b07ab312-65ac-4d33-b9fb-e68da8de5b72 exit 0; leaks disabled.
- Lexical and observed full-profile architecture and diff checks PASS.
No new dependency, hosted CI, actual financial dispatch, isolated
contract execution, real signature recovery, delegated/batch/witness
transfer, deployed qualification, leak-enabled test or non-Linux
qualification. Complete routed policy reread not established.
E05 remains open.


## 2026-12-14 — E05 direct-owner batch SignatureTransfer (ADR-0215)

Base 7c5ffce2e69e7ab4e6e40a715dba773b55a39997. Ordered 2–16-token
batch transfer review reuses the single-token unordered nonce checks
and EIP-712 domain and envelope logic. Independent host Keccak oracle
verified selector edd9444b, permissions array hash, structure and digest
d3f800bfac2a236b6c7dd7838ba6956354abb127f492967c646d0546cf3ec652.
Manual fixture checks both ordered ABI arrays, exact amounts, required
sender, duplicate rejection, shared nonce/deadline, immutable review,
explicit approval, used nonce and wrong signer. Recovery fixture only.
- Release targeted build 15/15, CTest 14/14 (0.08s), session
  27207092-0114-4016-9ec6-1e1024174be7 exit 0.
- Installed ordinary consumer build 12/12, CTest 14/14 (0.41s),
  session e80f709e-0d21-42f2-a7b6-37c38232fc74 exit 0.
- Lexical and observed full-profile architecture and diff checks PASS.
No changed-surface sanitizer rerun in this increment; previous 13/13
is historical evidence. No new dependency, hosted CI, live financial
dispatch, real signature recovery, isolated execution, deployed
qualification or full policy audit. E05 remains open.


## 2026-12-14 — E05 fixed direct-owner transfer witness (ADR-0216)

Base 930cd93eb099ac87b4e606a51c4919bd2e03890e. Single-token fixed
TransferIntent witness, shared SignatureTransfer hashing, immutable
review and reference permitWitnessTransferFrom ABI. Independent host
Keccak oracle verified selector 137c29fe, witness, full type hash,
structure and digest 0dfa75233417611b1101f89650d15fa4b5c28f490e318203ba340e6e1bafaaab.
Fixtures check canonical type order, exact witness preimages, ABI string
and signature offsets, direct-owner restriction, consumed nonce,
expiry, rejected decision, wrong signer and ordinary non-witness regression.
- Release targeted build 15/15, CTest 15/15 (0.04s), session
  c7cbbc3a-bc0d-4439-833b-eb98950670e5 exit 0.
- Installed ordinary consumer build 12/12, CTest 15/15 (0.12s),
  session d3a08925-fd77-4428-995f-199beec0f050 exit 0.
- ASan/UBSan targeted build 15/15, CTest 15/15 (0.24s), session
  dda264a0-80b1-4ba4-bb16-4f5877bc6ad9 exit 0; leaks disabled.
  Includes previous batch transfer increment.
- Lexical and observed full-profile architecture and diff checks PASS.
No new external dependency, hosted CI, real-provider recovery, contract
execution, delegated or batch witness profile, deployment qualification,
leak-enabled run or complete policy audit. Witness hash verification
by Permit2 does not enforce a match to transferDetails. E05 open.


## 2026-12-14 — E05 ordered direct-owner batch witness (ADR-0217)

Base 92c3f888fcad895bd1e880a56e09cfa44c287cbc. Fixed BatchTransferIntent
witness, ordered recipient/amount struct hashes and shared nonce/domain
review. Independent host Keccak oracle verified selector fe8ec1a7,
witness f21b1246dc558c20cabbfe5b00273ee6b6777fd1cdbf9bec87e244ae5fd3b5a7
and digest c065cc733f1631c3104f615311b7b7ff45d28d1199ae8251faf3fada56ccd090.
Fixtures verify ordered preimages, canonical type dependencies, both ABI
arrays, witness/string/signature offsets, owner sender, rejection,
used nonce, expiry, wrong signer and non-witness regression.
- Release targeted build 15/15, CTest 16/16 (0.06s), session
  d9540f09-d9c9-4d85-ae90-631bf21285d0 exit 0.
- Installed ordinary consumer build 12/12, CTest 16/16 (0.04s),
  session 96aa0b54-0b73-4c55-a994-a1e3a2bcde41 exit 0.
- Lexical and observed full-profile architecture and diff checks PASS.
Transient remote rate limit resolved; no new dependency, hosted CI,
actual financial dispatch, real ECDSA recovery or deployed execution.
Sanitizer not rerun for this increment. Full policy audit not established.
Permit2 does not enforce witness contents against transferDetails.
E05 remains open.


## 2026-12-14 — E05 real-provider Permit2 integration

Base 76ce1e9c232005a3728edf4c9a50ec948beb231d. V3 affected-surface
verification for the new opt-in test target and installed consumer.
All six Permit2 review profiles exercised with existing experimental
EthashKeccak (ethash 1.1.0) and Secp256k1Recovery (libsecp256k1 0.8.0).
Independent offline host Keccak oracle and public synthetic secp256k1
generator-point ECDSA vectors; no actual wallet, key custody, network
or live transaction. The six exact expected digests and low-S
signatures are in tests/defi_crypto_tests.cpp. Positive recovery to
the fixture owner, correct target/selector and required sender, wrong
parity, rejected approval, changed witness recipient, reversed batch
and consumed nonce exercised.
- Release configure/generate and target build 12/12, CTest
  defi.crypto.permit2 1/1 (0.02s), containing six positive profiles
  and negative checks; session 22d23ee2-318f-4cfa-8175-905204794e51 exit 0.
  Commands: cmake -S . -B build/p11-current-linux-full;
  cmake --build build/p11-current-linux-full --target onchain_defi_crypto_tests --parallel 1;
  ctest --test-dir build/p11-current-linux-full -R '^defi[.]crypto[.]' --output-on-failure --no-tests=error.
- Installed crypto consumer configure initially failed twice because
  the explicit provider prefix contract was not supplied. Corrected
  by setting OnchainBaseSdk_KECCAK_PREFIX and
  OnchainBaseSdk_SECP256K1_PREFIX to the existing pinned prefixes.
  Configure/generate succeeded, build 27/27, CTest
  installed.defi.crypto.permit2 1/1 (0.01s), session
  cf758810-6032-4bec-a5fc-478269e8a594 exit 0.
  Commands: cmake --install build/p11-current-linux-full --prefix
  build/p11-current-linux-full-prefix; configure tests/consumer/crypto
  in build/p11-full-consumer-defi-crypto with Ninja, Clang 23.1.6,
  Release, installed SDK and explicit pinned provider prefixes;
  cmake --build build/p11-full-consumer-defi-crypto --target
  onchain_defi_crypto_consumer --parallel 1;
  ctest --test-dir build/p11-full-consumer-defi-crypto
  -R '^installed[.]defi[.]crypto[.]' --output-on-failure --no-tests=error.
- Lexical and observed architecture checks PASS, including defi_crypto
  optional profile and the previously enabled full-profile checks.
No production implementation changes or new external dependency.
Real provider integration is verified for these synthetic vectors,
not independent cryptographic implementation review, deployed
contract execution or production security qualification. No new
sanitizer/complete default or cross-platform run, hosted CI,
financial dispatch or full policy audit. The pinned policy revision
was inspected; complete routed policy reread not established.
E05 remains open.


## 2026-12-14 — E05 reviewed V4 hook paths (ADR-0218)

Base e0ab085ad253b6a32e2e5949a7ad2d56c3636de4. V3 affected public API
and installed-consumer verification. HookPathReview owns a 2–4-hop
ERC20 path and per-hop same-block observations. Independent host Keccak
oracle verified the second synthetic pool id; the fixture checks both
canonical pool preimages and exact mixed two-hop input/output calldata.
Tests exercise changed/reordered evidence, cached fee bound, price bound,
cycle rejection, immutable capture, expiry and explicit decision; ordinary
hookless path restrictions remain. No three/four-hop execution evidence.
- Release configure/generate, build 20/20, CTest 18/18 (0.13s), including
  actual-provider Permit2 regression; session eff22ad4-9550-4e9c-96b4-688ca0bf7460 exit 0.
  cmake -S . -B build/p11-current-linux-full;
  cmake --build build/p11-current-linux-full --target onchain_defi_tests onchain_defi_crypto_tests --parallel 1;
  ctest --test-dir build/p11-current-linux-full -R '^defi[.]' --output-on-failure --no-tests=error.
- Installed ordinary configure/generate and build 12/12, CTest 17/17
  (0.10s); installed crypto configure/generate and build 13/13, CTest
  1/1 (0.01s). Combined session 0fd6bdda-c344-49be-8401-94bd5a8e9314 exit 0.
  Reinstalled full prefix, configured tests/consumer in
  build/p11-full-consumer-ordinary, built onchain_defi_consumer and
  ran installed.defi.*; rebuilt onchain_defi_crypto_consumer in
  build/p11-full-consumer-defi-crypto and ran installed.defi.crypto.*.
- Lexical/observed full-profile architecture and diff checks PASS.
No new dependency, hosted CI, financial dispatch or actual hook execution.
Cached fee ceilings do not constrain execution-time overrides. No new
sanitizer run, complete policy reread/audit or deployment qualification.
E05 remains open.


## 2026-12-14 — E05 reviewed V4 liquidity hooks (ADR-0219)

Base 11f2b924ff7185403a326874cdf2a703976a4975. Exact static-fee
beforeAdd/beforeRemove-only ERC20 profile, immutable same-block
owner/position review and passive mint/increase/decrease/collect plans.
Independent host Keccak oracle computed pool id
6fc1b3b70161609d3e1f28df706e4bc3e3b18882c0206a5f1a3ba26dfd1e4161.
Fixtures check canonical key preimage, packed position prefix, exact
four mutation calldata layouts, owner and subscriber checks, expiry,
explicit decision, uint128 increase overflow and insufficient liquidity.
Existing hookless APIs reject this profile. Hash provider fixture
checks encoding, not actual hook behavior.
- Initial Release configure/generate and target build 20/20,
  CTest 19/19 (0.05s), session 4586fd33-f92e-4921-af7a-160ad8f13719 exit 0.
- Final incremental Release build of onchain_defi_tests and
  onchain_defi_crypto_tests and CTest 19/19; installed ordinary build
  12/12 and CTest 18/18 (0.06s); installed crypto build 13/13 and
  CTest 1/1 (0.01s). Combined session
  a9903139-c2b2-43d6-929f-e8e1231acf7c exit 0.
  Reinstalled build/p11-current-linux-full-prefix and rebuilt existing
  ordinary and crypto consumers. Includes real-provider Permit2 regression.
- Lexical and observed full-profile architecture and diff checks PASS.
No new dependency, hosted CI, live financial dispatch or actual hook
execution. No new sanitizer run, full routed authority audit or
independent deployment/funding-domain qualification. E05 remains open.


## 2026-12-14 — E05 Base execution economic review (ADR-0220)

Base a0dcfd623c259b1317e60b59c0fcbb65bae6714c. New default
BaseExecutionReview composes existing BaseFees and Transaction with
exact passive contract call, native value, required sender and local
asset/fee bounds. Synthetic V2 ERC20 and payable V4 integration fixtures
check estimated/budgeted fees, immutable capture, identical preimage,
explicit decision, expired/changed state, rejected simulation, gas
and fee bounds, ERC20 gross limits, insufficient balance, duplicate
limits, invalid gas-price ordering, overflow and dropped native value.
No actual RPC simulation or deployment evidence.
- Initial Release compile failed on missing directly owned vector
  comparison declarations; added explicit <vector> headers to the
  implementation and test. Corrected incremental build 9/9 and
  CTest base.execution_review 1/1 (0.02s), session
  94da7a1a-3ff4-447a-8340-9858b56ab813 exit 0.
- Installed existing full prefix; ordinary consumer configure and
  build 18/18, CTest installed.base.execution_review 1/1 (0.01s),
  session c5c674dd-640d-48a6-bab2-3004ac2ba574 exit 0.
- Lexical and observed full-profile architecture checks PASS after
  completed compiler scans. Diff checks PASS.
No new dependency, hosted CI, signing, financial dispatch, new sanitizer
run or full policy audit. Same-block evidence is caller-attested;
L1/operator budgets are not runtime caps; no complete NFT/debt/approval
or native refund effect model. E05 remains open.


## 2026-12-14 — E05 correlated execution review RPC evidence (ADR-0221)

Base f417cc8dbcf1492a43b77071c0ba57d34c52b20d. Optional
BaseExecutionReviewRpc composes existing simulation and oracle RPC
sessions with a canonical hash-pinned balance/nonce and block-header
read, exact preimage/fee-call correlation and effective price
calculation. Offline scripted transport exercises actual client/session
code, exact account requests, noncanonical header, uint64 nonce
overflow, same-capture supplemental evidence, payable value binding,
oracle-call mismatch, base fee headroom and approval. No live network
or independent trace/effect evidence.
- Release configure/generate and target build 26/26, CTest
  base.execution_review.rpc 1/1 (0.03s), session
  26bba3d7-87dd-461c-bc1a-2feab1b68651 exit 0.
- Lexical and observed full-profile architecture and diff checks PASS.
- Installed RPC consumer initial configure failed because the
  existing explicit Boost.JSON prefix was not supplied (session
  da5a5543-4267-47e0-aa8d-601dfaa77d4c exit 1). Retried with
  OnchainBaseSdk_BOOST_JSON_PREFIX=/usr.
  Corrected installed consumer configure/generate and build 53/53,
  CTest installed.base.execution_review.rpc 1/1 (0.14s), session
  172ceccf-6bc2-4db4-bee1-0c0f5dbe2551 exit 0.
No new dependency, hosted CI, transaction signing or dispatch,
live endpoint qualification, independently verified gas/effects,
new sanitizer run or complete routed policy audit. E05 remains open.

## 2026-12-14 — E05 ERC20 transfer-effect reconciliation (ADR-0222)

Base 13f5681048a7e9844ab30e3730499622b6110464. Add deriveEffects to
BaseExecutionReview: canonical raw Transfer log validation, ordered
uint256 gross debit/credit accumulation, before/after balance replay,
protected account coverage and explicit asset limits. Fixtures exercise
positive swap integration, duplicate ordering, unknown token, malformed
word/padding, inconsistent/missing balances and logs, running underflow,
self-transfer gross budget, mint/burn, gross overflow and duplicate limits.
- Release incremental build 17/17, CTest base.execution_review and
  base.execution_review.rpc 2/2 (0.02s), session
  c3ccf06b-7e1d-484d-83ef-66ae202591cf exit 0.
- Reinstalled full SDK; ordinary consumer build 16/16 and CTest 1/1
  (0.02s), RPC consumer build 23/23 and CTest 1/1 (0.01s), combined
  session 65e6694d-5189-47c8-9c04-d1d766c6e416 exit 0.
- Lexical and observed full-profile architecture and diff checks PASS.
No new dependency, hosted CI, live trace acquisition, transaction dispatch,
new sanitizer run or full routed policy audit. Logs and isolated balances
remain caller-authenticated and correlated; reconciliation is not proof
of completeness, token semantics or on-chain execution. E05 remains open.

## 2026-12-14 — E05 exact persistent-state obligation review (ADR-0223)

Base 18d1f17dba3affd5a60d9feea9a502264f65ebaa. ObligationReview
composes immutable economic review with exact ordered ERC20 allowance,
ERC721 existence/owner/token approval and collection operator transitions.
Tests cover mint/burn/transfer, token id zero, finite allowances, approval
revocation, duplicate and unrelated identities, forbidden unlimited or
collection-wide grants, immutable copies, exact preimage/block/sender
binding, changed economic evidence, explicit decision and expiry, and
32-entry boundary/rejection. Synthetic caller-attested state fixtures.
- Initial incremental Release build failed on missing direct <variant>
  declarations; corrected the owning implementation header and test
  size header. Corrected build 13/13, CTest base.execution_review and
  base.execution_review.rpc 2/2 (0.04s), session
  d3be3ca5-9ad5-491d-9d07-615aa306de1a exit 0.
- Installed SDK ordinary consumer build 16/16 and CTest 1/1 (0.01s),
  RPC consumer build 23/23 and CTest 1/1 (0.01s), combined session
  29d4e8cb-61c5-42ae-977a-347f4c35a61b exit 0. Existing build trees reused.
- Lexical and observed full-profile architecture and diff checks PASS.
No new dependency, hosted CI, financial dispatch, new sanitizer run
or complete routed authority audit. Exact observed final-state changes
are not proof of complete traces, transient authority use or deployed
contract semantics. Lending/position-liquidity/Permit2 persistent-state
profiles and independent execution qualification remain open.

## 2026-12-14 — E05 lending and position obligations (ADR-0224)

Base 4d4fc128e589a34261bdbdcded1f4ee9b35494ea. Extend the existing
ObligationReview variant with exact Aave account debt/collateral/health
factor transitions and qualified NFT-correlated uint128 liquidity
transitions. Synthetic borrow, repayment and V4 increase calldata
integration; negative cases cover debt/collateral/health bounds,
invalid base unit, debt-free sentinel, duplicate pool identity,
changed oracle evidence, missing NFT evidence, transferred owner,
final NFT approval, inconsistent existence, uint128 overflow and
changed liquidity. No independent valuation or actual execution.
- Release incremental build 15/15, CTest base.execution_review and
  base.execution_review.rpc 2/2 (0.08s), session
  45687834-9183-4348-9f33-916456aac2a5 exit 0.
- Lexical and observed full-profile architecture and diff checks PASS.
- Reinstalled full SDK; ordinary installed economic review and RPC
  installed economic review each passed 1/1 (0.01s total per suite),
  combined session 7c074f4e-e6d7-4d64-941b-9cb1f777c278 exit 0.
  Existing consumer trees rebuilt against the extended variant.
  Commands: cmake --build build/p11-current-linux-full --target
  onchain_base_execution_review_tests onchain_base_execution_review_rpc_tests --parallel 1;
  ctest --test-dir build/p11-current-linux-full -R '^base[.]execution_review([.]rpc)?$'
  --output-on-failure --no-tests=error; cmake --install
  build/p11-current-linux-full --prefix build/p11-current-linux-full-prefix;
  rebuild onchain_base_execution_review_consumer and
  base_execution_review_rpc_consumer in the existing consumer trees;
  run installed.base.execution_review and installed.base.execution_review.rpc.
No new dependency, hosted CI, financial dispatch, new sanitizer run,
complete routed authority audit, independent oracle/trace verification,
or deployed execution. V4 position increase fixture only; no separate
V3 position mutation integration, mint/burn execution or full release
gate. Public Obligation variant changed; consumers must rebuild.

## 2026-12-14 — E05 Permit2 persistent-state obligations (ADR-0225)

Base 071cc79a00edd43971e9522b93fac7dd0a7ee983. Extend ObligationReview
with exact Permit2 packed allowance and unordered nonce bitmap states.
Fixtures combine reference revocation and sequential/unordered nonce
invalidation calls with synthetic before/after evidence. Negative cases
cover uint160/48/248 widths, unlimited final allowance, expiration,
nonce regression and excessive advance, cleared bitmap bits, wrong
owner, duplicate identities and changed evidence. Exact semantic
correlation and complete state provenance remain caller responsibilities.
- Release incremental build 15/15, CTest base.execution_review and
  base.execution_review.rpc 2/2 (0.04s), session
  3f8caa8d-92c0-49b7-b5ed-6d2cf55597ef exit 0.
- Lexical and observed full-profile architecture and diff checks PASS.
- Installed ordinary build 16/16 and RPC build 23/23, CTest 2/2,
  combined session 87e571c5-0803-439a-8f20-7605d05bdc1a exit 0.
No new dependency, hosted CI, signing or dispatch, sanitizer rerun,
independent deployment/state qualification or complete policy audit.
Public Obligation variant changed; consumers must rebuild.

## 2026-12-14 — E05 independent reference runtime and ABI evidence

Candidate base 8af4b242a9cc5c8cf2b9cb52cf61395294d3f82f.
Installed ordinary C++26 reference probe and independent standard-library
test orchestrator; no SDK runtime changes or dependencies. See
E05_EXIT_REVIEW.md for official reference URLs, opt-in reproduction,
isolation policy and remaining acceptance gaps.
- Public preflight: official mainnet.base.org and sepolia.base.org
  returned HTTP 403; base.drpc.org and base.llamarpc.com also returned
  403. base-rpc.publicnode.com returned chain 0x2105. No bypass.
- Final integrated build 14/14 and reference probe session
  1f5744ae-33a0-4c38-b4da-ca5891c60a86 exit 0, 53.833 seconds.
  Provider-reported finalized height 70451617, hash
  0xbf5583beb65a1698a6d96b203daaf45c899163084e84a69242d62f1734c01bc0,
  EIP-1898 hash-pinned calls and final height/hash recheck PASS.
  Independent ABI calldata and SDK result comparisons: V2 quote
  input 1000000000000000, output 1433120; V3 output 1435182,
  sqrtPriceX96 3002214611535527234075367, ticks crossed 1, gas 73009;
  V4 output 1430883, gas 42553, slot0 sqrtPriceX96
  3000675969915689530098933, tick -203636, protocol fee 512125,
  LP fee 500. Aave synthetic account zero balances/debt and uint256
  maximum health sentinel; provider pool/oracle identity and proxy
  implementation 0xf248dd0adb01e78043e8a423b8504c8129f11918 matched.
  Permit2 domain 0x3b6f35e4fce979ef8eac3bcdc8c3fc38fe7911bb0c69c8fe72bf1fd1a17e6f07;
  allowance and nonce bitmap zero. Historical observations only.
- Observed Keccak runtime hashes (provider-attested, not source proof):
  V2 router ec2a9bc649a4a1f23eee18c570628b28c03c665cdd7ebbdb3c46a6c4007959c1,
  factory bab145d02e7005f0d84c6c1639d39b799b0ea16df99ebbdaf5a14d9da820b4e0;
  V3 factory 95707a4ac71f20181a63ef7d180e3c625be5d20fc8f6f980befa966bad568132,
  quoter ceb5b8bc35e09fc64b1c48c6b920e0d2e37d5710e4f3ef214e1a81f75acee51e,
  router 38bd640f47df62b2fd5a6755a63f4976ad847dc9b946ae0d145d21d16bb124e4,
  positions 9177a11768996e8f951e0f0013d7165134178b15b21fb9916108f995e6c564bf;
  V4 quoter 0db83a28f61d9261b79cefd2217ab6fa26fe355a066ff609c9f606edc4bcf4f5,
  manager 83b2af6e9f3158defc2811cbcb0db71ecf8b2ba2abea39c39e370ac5c6f43eb6,
  positions 243f9e091ddf11c7c04e28059fdbbf1bab82b72d414fafb8e096c097aaeb622a,
  router 816c75fe7f6ccf8fe8b14825091e8dff301fe7ffd4b962f89b2981a747facc08,
  state bbd5859677ef5491143133e8ed2b8faa0272f6fc2cbae94c53e79cc8c0538545;
  Aave pool ffcb26fbebbe09d9b0d8baef76a1fa218989be6c279b7acf9865d8fb6e0718ce,
  provider efb34c67e8737046b820be55b2ee18d57d78eca48058175a3dde822d69b4fa69,
  oracle abc7de2bbd6b21a5eead4ca887393fa1b311a46e89ed48d0ed4e3f12246b622b,
  implementation a4d2855cd851dc69a5bef2dfc99504ab6b101f29c5353a4b043eece444780771;
  Permit2 a67739abc3ede9dbdc0491636c67d6a14ac07fab9030c3f509b1eb7b11dff8ed.
- Isolated runtime-copy chain 84532 with synthetic accounts and tokens:
  Permit2 approve 100 units, nonce 0→7, revoke amount to zero preserving
  nonce, set unordered bit 255 in word 1; four state mutations PASS.
  V4 mint/increase/decrease liquidity 100000→110000→100000, owner,
  exact-input swap 10→8 and collect PASS. V3 liquidity
  200060→220066→210066, owner, Router02 swap 10→8 and collect PASS.
  V2 LP 9000→8000, swap 100→98 PASS. Actual receipt Transfer logs
  independently reconcile through SDK deriveEffects: V2 100/0/0/98,
  V3 and V4 10/0/0/8. Test container stopped after execution.
No public writes, signing, user assets or hosted CI. Runtime-copy
fixtures use synthetic fresh/seeded storage, not an authenticated fork;
no second-provider or reproducible source-to-bytecode proof. Aave
positive mutation lifecycle, deployed hooks/native funding, delegated
profile and complete independent obligation/trace/gas qualification
remain unresolved. No new sanitizer or full policy audit. E05 remains
open under the unchanged acceptance contract.

## 2026-12-14 — E05 independent Aave V3 reference lending lifecycle

Candidate d812b808113f44e2a0008be1007c05b3a8fc9170. Test-only
aave_reference_lifecycle.py reads the official @aave/core-v3 1.19.3
artifact tarball over HTTPS, verifies pinned SHA-512, loads bounded
JSON artifacts without installing the package or extracting files,
links libraries and deploys the actual reference implementation and
proxy/configuration contracts inside the existing network-disabled,
digest-pinned EVM. Published package gitHead
724a9ef43adf139437ba87dcbab63462394d4601. Explicit synthetic
two-reserve configuration via reference admin functions, fixed equal
oracle base prices 1e8, 18-decimal tokens, 7500 bps LTV, 8000 bps
liquidation threshold, zero interest. No storage injection, no public
RPC mutation, keys or user funds. SDK installed C++26 adapter build
4/4 PASS (efc0d93e-5491-4fb6-99e3-690fec863fcc exit 0).
- Independent run 71e49687-aada-4957-896b-fa1bc3269837 exit 0,
  56.002 s. Exact independent calldata and decoded account projection
  compared against actual EVM results. Lender supplies 1000 units
  (gas 208461), borrower supplies 1000 collateral (gas 225561);
  borrower borrows 100 debt units (gas 251482), repays exactly 100
  (gas 149677), withdraws 1000 collateral (gas 158194).
  Debt-free health max uint256 sentinel; supplied collateral
  100000000000 base units, available borrow 75000000000; borrowed
  debt 10000000000, available borrow 65000000000, health factor
  8000000000000000000. After repay debt and variable-debt-token
  balance zero; final borrower account zero collateral/debt and
  full collateral balance restored. Exact aToken balances checked.
  Isolated container stopped. All owned sessions exited.
No production code change, new SDK dependency, hosted CI, new
sanitizer run, current deployed Aave mutation or independent
source-to-runtime rebuild proof. Zero-rate synthetic lifecycle is
not a production interest/valuation model. Remaining acceptance
gates retained in E05_EXIT_REVIEW.md and ROADMAP.md.

## 2026-12-14 — E05 independent V4 native and static-hook lifecycles

Candidate 99cc763992edd517ccb49b892ffc8c45dba4c24f. Test-only installed
C++26 adapter extension and separate opt-in isolated runners. Reuse
previously observed pinned five runtime Keccak identities; public
read-only finalized block 0x4331088, hash
0xeb94a49426eb45880a5703658192c1f1a6e3176c7790bd5e42af7b6cead48fdc.
Provider header recheck and exact code hash checks PASS in both runs.
No authenticated fork or source-to-runtime proof.
- Installed adapter build 4/4 (b7858378-a5d4-41c2-8996-a04c2d4c4837
  exit 0). Native run 8f37c656-a20d-46ff-97ce-0525b8826a52 exit 0,
  32.937s. Two native mints: each msg.value 100, actual debit 50,
  refund 50, ERC20 debit 50. Position 1 liquidity 100000. Increase:
  value 20, debit 5, refund 15, ERC20 debit 5, liquidity 110000.
  Exact input: value/debit 10, ERC20 credit 8. Exact output: cap/value
  20, debit 7, refund 13, ERC20 credit 5. Decrease: native credit 6,
  token credit 4, liquidity 100000. Collect PASS. All native debits/
  credits exclude actual receipt gas and reconcile PoolManager
  balance; funding target balances zero before and after.
- Test-only V4ReviewHookFixture compiled with existing solc
  0.8.30+commit.73712a01, optimizer 200, Cancun, no metadata hash;
  934-byte runtime SHA-256
  cf4896fe55c4f95879e2891822ee01cee3d694469fc4e2231a4f5a1a28911e43.
  Source/runtime integrity checked. Exact static beforeSwap and
  beforeAdd/beforeRemove-only permission addresses, no fee override
  or returned delta. Updated installed adapter build 4/4
  (5ba00bde-50e8-4996-9604-98d9c46c00e2 exit 0). Static-hook run
  ad551b59-e30d-4256-94a3-360f3879dbf1 exit 0, 51.523s.
  Actual HookSwapReview swap (gas 174094): debit 10 credit 8,
  beforeSwap count 1. HookLiquidityReview mint (427961 gas),
  increase (181964), decrease (164042), collect (89005) PASS;
  observed liquidity 100000→110000→100000, add count 2,
  remove count 2, swap count 0 on liquidity hook. Position owner
  and packed pool info checked. Test-only hash provider compares
  exact canonical preimage to independently hashed pool key.
- Lexical module boundary and diff checks PASS. Both isolated
  containers stopped and all owned sessions exited. No public
  writes, user funds, new runtime dependency, production code change
  or hosted CI. No new sanitizer/full policy audit. Native multihop,
  dynamic-fee/multihop/deployed hook behavior, shared funding domain
  and full security/obligation/provenance gates are not established.
  E05 acceptance remains open.

## 2026-12-14 — E05 independent V4 dynamic fee and two-hop lifecycles

Candidate a88eb84aac4a87908d6f8f6f61431f0eb0de7d75. Test-only
installed C++26 adapter and independent opt-in isolated runner.
Five pinned observed reference runtime identities match at finalized
block 0x4331861, hash
0xecee80d6cab15c1e6212c84522fedddddde6b136dacfb34b6124f84ced434c2f.
Source-to-runtime and second-provider proofs not claimed.
- V4DynamicReviewHookFixture independently compiled using the existing
  solc 0.8.30+commit.73712a01, optimizer 200, Cancun, metadata hash none.
  952-byte runtime SHA-256
  fbbb9cb9b6a329e57e1e505d1276ac716bd60851b0bbd6312324d8ce9a5707a8.
  Source/runtime integrity checked; fixture configures 300 ppm cached
  fee and returns 500 ppm override, no returned delta.
- Installed adapter build 4/4 (ab2518ab-1887-4af3-87a6-7a8ce90810b9
  exit 0); independent run b5bf6f4a-7136-4743-a214-58f17eda8af5
  exit 0, 39.285s. Actual reviewed dynamic single input 10→8
  (174057 gas), output 7→5 (134735 gas); mixed two-hop input 10→6
  (192078 gas), output 9→5 (170051 gas). Hook callback increments
  exactly once each; cached fee 300 and actual fee 500 verified
  from state and swap events. Hookless second hop actual fee 500;
  owner intermediate balance unchanged. Rejected decision and
  changed fee observation fail preparation. Native two-hop input
  10 wei→6 (157545 gas), output 9 wei→5 (142313 gas), refund 11
  from value cap 20. Gas-adjusted native debit equals PoolManager
  balance increase; empty Router funding balance before/after;
  no hook callback in native path. All six executions PASS.
- Lexical module boundaries and diff checks PASS. Isolated container
  stopped; owned sessions exited 0. No production code changes,
  new SDK dependencies, public writes, hosted CI or new sanitizer/
  complete policy audit. Exact two-hop reference fixture only,
  no three/four-hop execution, arbitrary deployed hook semantics,
  shared funding domain, delegated transfer or complete independent
  obligation/trace/fee/deployment qualification. E05 remains open.

## 2026-12-14 — E05 independent V4 three- and four-hop lifecycles

Candidate base 92846e88b5fe4bdb8b80ef440fa5bce860f7df8f. V2 test-only
installed C++26 adapter and existing opt-in independent orchestrator;
no production API, CMake topology or dependency change. Existing build
configuration reused. Pinned observed V4 runtime identities match at
finalized block 0x4332738, hash
0x2f0b59dd00bd48d1e64c1daf813cd9203bf641842c27aa5f0175b7b5a4b4c941.

- Build: `cmake --build build/p11-full-consumer-ordinary --target onchain_defi_reference_probe --parallel 1` PASS 4/4.
- Run: `python3 tests/consumer/v4_path_reference_lifecycle.py --isolated build/p11-full-consumer-ordinary/onchain_defi_reference_probe` PASS 14/14 scenarios, including six regression scenarios, eight new. Combined session 4b5c4233-0cdd-4701-9063-47ccb1fc9ac2 exit 0, 193.175s.

| Hops | Profile | Exact input debit/credit (gas) | Exact output debit/credit (gas) | Native refund from cap 20 |
|---:|---|---|---|---:|
| 3 | Mixed dynamic/static | 10/4 (286951) | 11/5 (203314) | — |
| 3 | Native hookless | 10/4 (190774) | 11/5 (174975) | 9 |
| 4 | Mixed dynamic/static | 10/2 (342399) | 13/5 (236558) | — |
| 4 | Native hookless | 10/2 (223956) | 13/5 (208916) | 7 |

Exact token fixture units; native debit and refund in wei. Each hop
count runs in a fresh network-disabled EVM. Every mixed route has
one dynamic callback, cached 300 ppm and actual 500 ppm fees,
unchanged intermediate owner balances, exact in/out and limits.
Rejected review, changed cached fee and changed last-hop block number
cannot prepare. Native paths have no callback, zero router native
balance before/after, gas-adjusted debit equal to manager balance
increase and unchanged unrelated/intermediate ERC20 balances.
`python3 scripts/check-architecture.py architecture.json` and
`git diff --check` PASS. No fresh full SDK build, new sanitizer,
independent security/policy audit or pinned knowledge-contract run.
Restricted runner denied clang-format-18 before execution; manual diff
review only. No new SDK runtime dependency, hosted CI, public write,
user funds or production change. Shared funding domain, arbitrary
deployed hooks, delegated transfer, source-to-runtime deployment
provenance and full independent obligation/trace/fee qualification
remain open. E05 is not fully accepted.

## 2026-12-14 — E05 independent Aave lending obligations and local L2 fees

Candidate cfaf46bcd40fe7a2e7cc771a577cb391533a238d. V2 installed test
adapter and opt-in isolated reference runner only. Reused configured
build; no production source or public API, dependency or topology change.
Existing pinned Aave 1.19.3 package SHA-512 verified. Four borrower
operations on independently deployed reference constructors and proxies
with zero-rate fixed-price fixture.

- Build: `cmake --build build/p11-full-consumer-ordinary --target onchain_defi_reference_probe --parallel 1` PASS 4/4.
- Run: `python3 tests/consumer/aave_reference_lifecycle.py --isolated build/p11-full-consumer-ordinary/onchain_defi_reference_probe` PASS 4/4 reviewed borrower operations plus original lender setup and lifecycle assertions; session df8d966e-5e28-40a7-b5bc-24ac3e61474a exit 0, combined elapsed 90.633s.

| Borrower operation | Gas used | Actual execution fee (wei) | Maximum wire fee budget (wei) |
|---|---:|---:|---:|
| Supply | 225561 | 227650499887209 | 16932632898043904 |
| Borrow | 251482 | 253524797339352 | 16913497929547776 |
| Repay | 149673 | 150606486702993 | 16881852828614656 |
| Withdraw | 158194 | 159058532582910 | 16868903737098240 |

Independent receipt Transfer-event gross effects and owner balance
changes match fixture intent; block parent, mined hash, sender, target,
nonce, calldata and empty access list correlate with actual type-2
transaction. Actual effective gas price equals min(maxFee, baseFee +
priority); native balance debit equals gasUsed times effective price.
SDK ObligationReview approves the retrospective fixture evidence and
matches independently specified final risk states, fee arithmetic and
wire budget. Rejected decision, modified block number, modified health
factor and inadequate total fee budget reject. No actual signing or
broadcast by SDK. The SDK derives unsigned preimage from observed
fields; no independent RLP/signature proof. Python independently derives
ERC20 effects; SDK deriveEffects was not rerun for Aave. No trace engine,
prospective approval or current deployed Aave mutation qualification.
Only isolated L2-style execution gas; no Base L1/operator fees.
Lexical architecture and diff checks PASS. No fresh full SDK build,
new sanitizer, formatter, pinned knowledge contract or complete policy
audit in this increment. No new runtime dependency or hosted CI.
E05 remains open.

## 2026-12-14 — E05 independent V4 position obligations and local fees

Candidate base 17f98e90de4607b15125ef658749325a89a4ec9f. V2 test-only
installed adapter and existing opt-in isolated runner. No production
code, API, topology or dependency change. Existing build reused.
Five pinned observed runtime identities match finalized block
0x4332e77, hash
0x344635a45a0a353d32efb4b2fcfc6bcec3db5ebc4a912271ed64aec3f9297b1d.

- Build: `cmake --build build/p11-full-consumer-ordinary --target onchain_defi_reference_probe --parallel 1` PASS 4/4.
- Run: `python3 tests/consumer/v4_hook_reference_lifecycle.py --isolated build/p11-full-consumer-ordinary/onchain_defi_reference_probe` PASS four obligation cases and static swap regression; session 5a6b12c3-864e-4434-8e1e-2b086586e213 exit 0, combined elapsed 73.822s.

| Operation | Final liquidity | Gas used | Local execution fee (wei) | Wire fee budget (wei) |
|---|---:|---:|---:|---:|
| Mint | 100000 | 427961 | 515890813709732 | 6320093722050560 |
| Increase | 110000 | 181964 | 214810719049376 | 6189283719249920 |
| Decrease | 100000 | 164042 | 189997034295128 | 6072418351185920 |
| Collect | 100000 | 89005 | 101346472551205 | 5969860052910080 |

Static swap regression 174094 gas, debit 10 and credit 8. Actual
NFT owner and token approval read from reference PositionManager;
nextTokenId, mint Transfer event and NFT count correlate mint identity.
Existing position owner, pool and liquidity read before operation;
final liquidity compared with independent fixed fixture intent.
Receipt ERC20 gross effects and owner balances reconcile; transaction
nonce, sender, target, calldata, type, empty access list and block
parent/receipt anchor checked. Actual gas debit equals receipt gas
used times effective price and SDK local fee composition. SDK
ObligationReview rejects missing NFT obligation, changed liquidity
and rejected approval. Retrospective fixture only; no independent
RLP/signature proof, trace completeness, prospective approval,
current deployed hook, L1/operator fee or allowance/Permit2 obligation
qualification. Python independently derives ERC20 effects, not an
additional SDK deriveEffects run. Lexical architecture and diff checks
PASS. No fresh full SDK build, sanitizer, formatter, pinned knowledge
contract or complete policy audit. No hosted CI or public writes.
E05 remains open.

## 2026-12-15 — E05 independent finite authority obligations and local fees

Candidate base 67924db. V2 test-only installed C++26 adapter and
separate opt-in reference runner. Existing build reused; no production
API, topology or dependency change. Pinned observed runtime identities
match finalized block 0x4352ca5, hash
0x0262843d750a6b3dc1c85f81c5edb26ae8de9eac19838916c7e6c64a61b4cd43.

- Build: `cmake --build build/p11-full-consumer-ordinary --target onchain_defi_reference_probe --parallel 1` PASS 4/4, session c83c5749-f6a3-4989-a785-e981bfb21fc0. Initial runner failed at ERC20 creation preflight because the 262144 gas limit was insufficient; no authority operation executed. Corrected fixture-only deployment gas limit to 1048576; operation limit unchanged.
- Run: `python3 tests/consumer/authority_reference_lifecycle.py --isolated build/p11-full-consumer-ordinary/onchain_defi_reference_probe` PASS 6/6, session 9096fcf9-26d0-460a-8180-426254d0ed72 exit 0, elapsed 25.198s.

| Operation | Gas used | Local execution fee (wei) | Wire fee budget (wei) |
|---|---:|---:|---:|
| ERC20 finite approval | 46306 | 87028633629054 | 492679871594496 |
| ERC20 revocation | 24394 | 43173375602930 | 463951847751680 |
| Permit2 finite approval | 47566 | 79614204198760 | 438766891171840 |
| Permit2 sequential nonce | 30516 | 48514628868636 | 416759040180224 |
| Permit2 revocation | 30396 | 46087429332144 | 397471478972416 |
| Permit2 unordered nonce | 45577 | 66170281789612 | 380589822705664 |

Exact before/after state compared to independent fixture expectations;
revocation expiration correlated with mined timestamp. Other reviewed
authority states and both synthetic account token balances unchanged;
no Transfer events. SDK ObligationReview matches fee composition and
rejects changed block, rejected decision and duplicate obligations.
Retrospective isolated evidence, not prospective approval. No delegated
or signed transfer, independent trace, full deployment provenance,
NFT operator transition, Base L1/operator fee, public mutation or user
funds. Lexical architecture and diff checks PASS. No new sanitizer,
formatter, full SDK regression, pinned knowledge-contract run or full
policy audit. E05 remains open.

## 2026-12-15 — E05 independent ERC721 operator obligations

Candidate base 6281e41. Test-only installed adapter and existing
opt-in runner. OpenZeppelin ERC721/20 fixture source and creation
bytecode SHA-256 checked. Local constructor-minted NFT 1 belongs to
the synthetic owner. No public RPC in operator-only mode; no delegated
transfer or third-party funds. No production code or dependency change.

- Build: `cmake --build build/p11-full-consumer-ordinary --target onchain_defi_reference_probe --parallel 1` PASS 4/4.
- Run: `python3 tests/consumer/authority_reference_lifecycle.py --operator-only build/p11-full-consumer-ordinary/onchain_defi_reference_probe` PASS 3/3; session 5069ecfa-5474-4eda-80c1-1aaef89106c6 exit 0, combined elapsed 30.738s.

| Operation | Gas used | SDK result | Local fee (wei), if approved | Wire fee budget (wei), if approved |
|---|---:|---|---:|---:|
| Synthetic blanket grant | 46149 | ForbiddenAuthority | — | — |
| Operator revocation | 24237 | Approved | 40714171801650 | 440358784204800 |
| Inactive revocation | 26237 | Approved | 41847839972973 | 418117931237376 |

Actual operator state and canonical ApprovalForAll event independently
correlate with intended transition. NFT owner, token-specific approval,
NFT counts and both synthetic ERC20 balances unchanged; no Transfer
logs. Type-2 identity and exact local gas debit verified. The blanket
grant is fixture setup and a negative review, never an SDK approval.
The shared funding-domain and complete trace/deployment gates remain
open. No shared-domain settlement performed. No fresh full SDK build,
new sanitizer, formatter, pinned knowledge contract or full policy
audit. No hosted CI. E05 remains open.

Existing finite-authority regression after shared runner changes: `--isolated` PASS 6/6, session adc97e3c-4179-405a-b1a0-97c9c4af1c01 exit 0, 22.496s. Pinned observed runtime identities match finalized block 0x4353478, hash 0x89bdfb8bb41b0ca5d6ceaade89b33ba6debe7719ee14b6715095ad8dabd37781.

## 2026-12-15 — E05 provider compilation/runtime comparison

Candidate base 6f28699. Test-only read-only public observations using
existing PublicNode RPC and Sourcify API v2 lookup records (API schema:
https://docs.sourcify.dev/blog/apiv2-lookup-endpoints/). No production
source, SDK dependency, compiler installation or public write. The
runner uses bounded response size, a fixed endpoint, exact chain and
address correlation and a provider-reported finalized hash anchor.
Only compiler-declared immutable replacement ranges are supported;
no metadata masking, library transformation or arbitrary byte changes.

- `python3 tests/consumer/deployment_provenance.py --read-only` session
  916a90c8-25e0-45d4-b6a6-1d5b0222f003 exit 1, 4/5 reconciled.
  Finalized block 0x4354355, hash
  0xaa3d3c51cee0362359dede9a320b6d39d02cc5142ffeafb6162c398f8464fab0.
- `python3 tests/consumer/deployment_provenance.py --self-test` PASS
  10/10 (two positive and eight negative synthetic byte cases).

| Contract | Compiler | Result |
|---|---|---|
| Permit2 | 0.8.17+commit.8df45f5f | IMMUTABLE_RECONCILED |
| PoolManager | 0.8.26+commit.8a97fa7a | IMMUTABLE_RECONCILED |
| PositionManager | 0.8.26+commit.8a97fa7a | UNQUALIFIED |
| UniversalRouter | 0.8.26+commit.8a97fa7a | IMMUTABLE_RECONCILED |
| StateView | 0.8.26+commit.8a97fa7a | IMMUTABLE_RECONCILED |

Four accepted records report runtimeMatch=match, not exact_match.
The pinned Keccak digests match the existing V4 runtime table. The
PositionManager record's compiler immutable-reference IDs and
transformation-value IDs disagree (40 transformations). The strict
comparator rejects instead of guessing a correspondence. No full local
recompilation, source identity, constructor/immutable value semantics,
second RPC provider or independent consensus proof claimed. Lexical
architecture and diff checks PASS. No new full SDK regression,
formatter, sanitizer or pinned knowledge contract run. E05 remains open.

## 2026-12-15 — E05 complete pinned provider runtime reconciliation

Candidate base 28c1bee. Initial PositionManager diagnostic: eight
compiler reference groups contain 40 ranges; eight transformation
value groups have unique exact offset/length group correspondence.
AST IDs differ; correspondence is established by complete byte-range
sets, not by guessing source AST names. Comparator requires all groups,
complete byte coverage, nonoverlap, zero compiler placeholders and
exact reconstructed bytes, with no conflicting shared identities.
No compiler execution, metadata masking or arbitrary substitutions.

- `python3 tests/consumer/deployment_provenance.py --self-test` PASS
  16/16 (four positive and twelve negative synthetic cases).
- `python3 tests/consumer/deployment_provenance.py --read-only` PASS
  5/5, session 23d92749-db1e-4678-af1c-1d10b17efc1b exit 0, 4.545s.
  Finalized anchor 0x4354355, hash
  0xaa3d3c51cee0362359dede9a320b6d39d02cc5142ffeafb6162c398f8464fab0.
  Permit2, PoolManager, UniversalRouter and StateView retain
  IMMUTABLE_RECONCILED; PositionManager is IMMUTABLE_RANGE_RECONCILED.
  All five match the pinned runtime Keccak digest; all five provider
  records remain runtimeMatch=match rather than exact_match.

The existing solcjs toolchain inspected reports
0.8.30+commit.73712a01.Emscripten.clang, not the required compiler
versions 0.8.17 and 0.8.26. No local recompilation of deployed contracts,
constructor/immutable semantic attestation or independent consensus
proof. No compiler installation, SDK dependency, production change,
public write or hosted CI. Lexical architecture and diff checks PASS.
No fresh full SDK build, formatter, sanitizer or pinned knowledge
contract run. E05 remains open.

## 2026-12-15 — E05 Aave pinned deployment provenance

Candidate base c4899c8. Reused previously recorded Aave Base addresses
and Keccak runtime identities, with explicit --aave-read-only mode.
Pinned implementation 0xf248dd0adb01e78043e8a423b8504c8129f11918.
Finalized block 0x4354a3c, hash
0x80409ae406f67e1693fd0bc848d6424169a1dc0fac604e1faf4692c14b012dc3.

| Contract | Compiler | Provider status | Result |
|---|---|---|---|
| Pool proxy | 0.8.19+commit.7dd6d404 | exact_match | IMMUTABLE_RECONCILED |
| PoolAddressesProvider | 0.8.19+commit.7dd6d404 | exact_match | BYTE_EXACT |
| AaveOracle | 0.8.19+commit.7dd6d404 | exact_match | IMMUTABLE_RECONCILED |
| L2PoolInstance | 0.8.27+commit.40a35a09 | match | IMMUTABLE_RECONCILED |

- `python3 tests/consumer/deployment_provenance.py --self-test` PASS
  23/23 (16 comparator and 7 linkage cases).
- `python3 tests/consumer/deployment_provenance.py --aave-read-only`
  PASS 4/4 runtime records and 5/5 identity links. EIP-1967 slot and
  reciprocal provider/pool/oracle getters correlated at the same anchor.
- `python3 tests/consumer/deployment_provenance.py --read-only` PASS
  5/5 V4/Permit2 regression at the same observed anchor. Combined live
  session 69543f25-a706-4c1b-adfa-e760c0c930dd exit 0, 4.133s.

All nine pinned code hashes and reconstructed runtime byte sequences
match. No automatic repinning, public writes, local source compilation,
constructor attestation or independent consensus proof. No production
code, new SDK dependencies or hosted CI. Lexical architecture and diff
checks PASS. No fresh full SDK build, formatter, sanitizer or pinned
knowledge contract run. E05 remains open.

## 2026-12-15 — E05 complete selected Uniswap runtime records

Candidate base 5ce434b. Seven additional identities from the initial
recorded runtime table, no automatic repinning. Single finalized anchor
0x4354a3c, hash
0x80409ae406f67e1693fd0bc848d6424169a1dc0fac604e1faf4692c14b012dc3.

| Contract | Compiler | Provider status | Comparison |
|---|---|---|---|
| UniswapV2Router02 | 0.6.6+commit.6c089d02 | exact_match | IMMUTABLE_RECONCILED |
| UniswapV2Factory | 0.5.16+commit.9c3226ce | exact_match | BYTE_EXACT |
| QuoterV2 | 0.7.6+commit.7338295f | match | IMMUTABLE_RECONCILED |
| UniswapV3Factory | 0.7.6+commit.7338295f | match | IMMUTABLE_RECONCILED |
| SwapRouter02 | 0.7.6+commit.7338295f | match | IMMUTABLE_RANGE_RECONCILED |
| NonfungiblePositionManager | 0.7.6+commit.7338295f | match | IMMUTABLE_RECONCILED |
| V4Quoter | 0.8.26+commit.8a97fa7a | match | IMMUTABLE_RECONCILED |

- `python3 tests/consumer/deployment_provenance.py --self-test` PASS 23/23
  existing synthetic cases.
- `python3 tests/consumer/deployment_provenance.py --all-read-only`
  PASS 16/16 selected runtime records and 15/15 identity links (Aave 5,
  Uniswap 10), session 44ff79f3-0593-4769-b60e-68d3ad043b67 exit 0,
  combined elapsed 6.240s. The selected SwapRouter02 factoryV2 is zero.
  All pinned hashes match. No public writes, local source recompilation,
  constructor attestation or independent consensus proof. No production
  change, SDK dependency, hosted CI, fresh full SDK build, sanitizer,
  formatter or pinned knowledge contract run. E05 remains open.

## 2026-12-15 — E05 historical Base fee composition

Candidate base 335eb64. Test-only installed C++26 adapter uses existing
BaseFees operatorFee and compose. Fixed read-only PublicNode historical
block 0x4354a3c, hash
0x80409ae406f67e1693fd0bc848d6424169a1dc0fac604e1faf4692c14b012dc3.
The bounded first eight indices contain two deposits, two type-2 and
four legacy transactions; only the two type-2 receipts are qualified.

- Build: `cmake --build build/p11-full-consumer-ordinary --target onchain_defi_reference_probe --parallel 1` PASS 4/4. Session cb65f70e-5fe3-4fd6-b779-1d9d6f6ed98a initially exited 1 after both sampled receipts matched because the expected count was three rather than the actual bounded count of two.
- Corrected fixed sample count, then `python3 tests/consumer/base_fee_reference.py --read-only build/p11-full-consumer-ordinary/onchain_defi_reference_probe` exit 0; synthetic 6/6, historical 2/2. Canonical anchor recheck PASS.

| Index | Gas used | Effective price wei | L2 wei | L1 receipt wei | Operator wei | Total wei |
|---|---:|---:|---:|---:|---:|---:|
| 2 | 2189205 | 25000000 | 54730125000000 | 12081878100 | 0 | 54742206878100 |
| 3 | 102882 | 7000000 | 720174000000 | 1394088034 | 0 | 721568088034 |

Receipt hashes: 0x3aa04b86bd13a516059925b85e4140da2cdfa4079dba503d4bd5732a7af66e99
and 0x7aaa55b166f1eadce09cfebb68b546b31bc641601cde560e7d8d14257c0791bb.
L1Block scalar=0 and constant=0; getOperatorFee returns zero.
Independent integer composition and EIP-1559 effective-price check
match SDK. Nonzero synthetic Isthmus/Jovian cases distinguish formulas;
negative cases reject mismatched oracle fee, scalar width, multiplication
and sum overflow. Live zero does not establish active formula. L1 fee
is receipt-attested, not independently recomputed or a charge proof.
No new dependency, production code, public writes or hosted CI.
Lexical architecture and diff checks PASS. No full regression,
formatter, sanitizer or pinned knowledge contract run. E05 remains open.

## 2026-12-15 — E05 independent historical Fjord L1 fee arithmetic

Candidate base 8268ca2. Reference test only; no production SDK changes.
Formula: https://specs.optimism.io/protocol/fjord/exec-engine.html;
level-1 size model based on the specified FastLZ reference revision
344eb4025f9ae866ebf7a2ec48850f7113a97a42. No external library added.
Fixed finalized block 0x4354a3c, hash
0x80409ae406f67e1693fd0bc848d6424169a1dc0fac604e1faf4692c14b012dc3.
L1Block getters basefee=98987562, blobBaseFee=5124678,
baseFeeScalar=2269, blobBaseFeeScalar=1055762; all receipt parameters
match. Published type-2 RLP reconstruction hashes match observed
transaction IDs. FastLZ lengths and independent Fjord fee arithmetic:

| Index | Wire bytes | Compressed bytes | Recomputed L1 wei | Receipt difference |
|---:|---:|---:|---:|---:|
| 2 | 3033 | 1655 | 12081878100 | 0 |
| 3 | 405 | 236 | 1394088034 | 0 |

`python3 tests/consumer/base_fee_reference.py --read-only build/p11-full-consumer-ordinary/onchain_defi_reference_probe` exit 0.
19/19 additional reference cases (seven RLP, four literal length,
three formula, three invalid arithmetic, two out-of-scope inputs),
6/6 existing SDK synthetic cases and 2/2 historical samples PASS.
SDK composition agrees with independently recomputed L1, L2 and
same-block zero operator fee. No general compression equivalence,
level-2 implementation, independent L1 origin/consensus or fee charge
proof; zero operator state does not establish active formula. No public
writes, SDK dependency, hosted CI, full regression, formatter, sanitizer
or pinned knowledge contract run. Lexical architecture and diff PASS.

## 2026-12-15 — E05 isolated authority call-trace reconciliation

Candidate base 113d8c4. V2-scope test-only Python change; reused the
installed C++26 adapter, no production build or configure required.
Pinned authority 398d3177aafac7f08b4c85abbade1c545010a88b; routed
AGENTS, execution profiles, foundations, verification/delivery,
agent governance, testing/verification, execution discipline and
roadmap/status guidance consulted. No full policy audit claimed.

Commands (combined session adb28074-bf64-48b0-a42c-cbaf7acfa58e,
exit 0, 40.554s):

- `python3 tests/consumer/authority_reference_lifecycle.py --operator-only build/p11-full-consumer-ordinary/onchain_defi_reference_probe`: 3/3 PASS.
- `python3 tests/consumer/authority_reference_lifecycle.py --isolated build/p11-full-consumer-ordinary/onchain_defi_reference_probe`: 6/6 PASS.
- Ten distinct synthetic trace comparator cases (one positive and nine
  negative) PASS in each invocation, not double counted.

Trace gasUsed values for NFT grant/revoke/inactive revoke: 46149,
24237, 26237. ERC20 approve/revoke: 46306, 24394. Permit2 approve,
sequential nonce, revoke, unordered nonce: 47566, 30516, 30396, 45577.
Trace root matches correlated receipt/transaction; exact return data,
zero value, success and absence of nested calls checked. Existing
state/event/balance/fee/SDK obligations PASS. Blanket grant remains
negative SDK review. Read-only runtime identity anchor for isolated
Permit2 reference: 0x435527c,
0x2168c7a0a02d9b0c927ab6c2975d9341701b7d055fc6e86aafa202c234fcbe2d.
No public trace or write, new dependency or hosted CI. Same reference
EVM provides trace and state; no independent engine, full opcode/state
diff, full regression, formatter, sanitizer or final release gate.
Lexical architecture and diff checks PASS. E05 remains open.

## 2026-12-15 — E05 isolated static V4 nested call traces

Candidate base 6acc2d0. V2-scope test-only Python change; existing
installed C++26 adapter reused, no production configure/build required.
Command: `python3 tests/consumer/v4_hook_reference_lifecycle.py --isolated build/p11-full-consumer-ordinary/onchain_defi_reference_probe`.
Session 310d3238-f5ae-4d3d-abc9-e31447060543 exit 0, 53.197s, terminal
status recovered after remote-tool rate limit; no repeated run.
Read-only pinned runtime anchor 0x43559ed,
0xb1a06d71f4737e54f4d405fda0c2b2dceacce496b7ad836985d0efe1d5c5d3c1.

| Operation | Trace frames | Gas used |
|---|---:|---:|
| Swap | 15 | 174094 |
| Mint | 19 | 427961 |
| Increase | 19 | 181964 |
| Decrease | 11 | 164042 |
| Collect | 7 | 89005 |

Five local executions PASS; 71 frames. Eleven distinct synthetic cases
(one positive, ten negative) PASS. Root identity, receipt gas, bounded
frame count/depth, parent identity, allowed destinations, call type,
zero value, success, exactly one manager-originated leaf callback and
expected selector/return data checked. Existing economic/obligation
checks remain. Same EVM supplies state and traces; no independent
engine, full nested calldata semantics, opcode/state diff, deployed
hook qualification or full release gate. No new production code,
dependency, public trace/write, hosted CI, fresh full regression,
formatter, sanitizer or pinned knowledge contract run. E05 remains open.

## 2026-12-15 — E05 isolated historical Aave nested call traces

Candidate base ec81a36. V2-scope test-only Python change; reused
installed C++26 consumer. Pinned historical package core-v3 1.19.3
SHA-512 verification PASS. Command:
`python3 tests/consumer/aave_reference_lifecycle.py --isolated build/p11-full-consumer-ordinary/onchain_defi_reference_probe`.
Session 122dd3f3-6657-445f-946a-ed120382cde5 exit 0, 86.170s.

| Operation | Trace frames | Gas used | Local execution fee wei |
|---|---:|---:|---:|
| Supply | 11 | 225561 | 227650499887209 |
| Borrow | 22 | 251482 | 253524797339352 |
| Repay | 19 | 149673 | 150606486702993 |
| Withdraw | 14 | 158194 | 159058532582910 |

Four operations PASS, 66 total frames. Ten distinct synthetic cases
(one positive, nine negative) PASS. Bounded trace root and receipt gas,
exact initial proxy implementation call, fixture destinations, caller
context across CALL/STATICCALL/DELEGATECALL, zero native value and
success checked. Existing retrospective SDK obligation, account risk,
gross Transfer effects, balance and local fee checks PASS. Same-engine
historical reference only; no independent execution engine, opcode/state
diff, complete nested calldata semantics or current deployed Aave
mutation qualification. No production change, new dependency, fresh
SDK build, public tracing or writing, hosted CI, full regression,
formatter, sanitizer or pinned knowledge contract run. Lexical
architecture and diff checks PASS. E05 remains open.

## 2026-12-15 — E05 isolated V3 NFT position obligations

Candidate base 96132e4. V2-scope test-only Python reference, existing
installed C++26 consumer reused. Command:
`python3 tests/consumer/v3_position_reference.py --isolated build/p11-full-consumer-ordinary/onchain_defi_reference_probe`.
Session 277eb0b8-84ee-4058-ab10-a872258cda5b exit 0, 40.780s.
Two pinned V3 runtime identities checked at finalized block 0x4356159,
0x3516c3df43dcf1d2f638d322d0bd6885e13d7db9c2bf8c194b80020d0086be8c.
Independent integer square-root Q96 endpoint arithmetic at price one,
ticks -10/+10 yields liquidity 200060 and increment 20006. Existing
runtime-only synthetic constructor seed creates position zero; reviewed
position is ID one. ERC20 fixture source and creation hashes checked.

| Operation | Liquidity after | Gas used | Local execution fee wei | Gross debit/credit per token |
|---|---:|---:|---:|---|
| Mint | 200060 | 386797 | 548012897285272 | 100/0 |
| Increase | 220066 | 170891 | 233444111676545 | 10/0 |
| Decrease | 210066 | 158811 | 209758703822217 | 0/0 |
| Collect | 210066 | 118670 | 152031794172060 | 0/4 |

Four cases PASS. NFT ownership, token approval, count and mint event,
position identity and liquidity, receipt/transaction/block identity,
owner balance/gross event effects and exact local fee reconcile with
SDK ObligationReview. No arbitrary price math, complete state proof,
independent execution engine or deployed position qualification.
No production change, new dependency, public mutation, hosted CI,
fresh SDK build, formatter, sanitizer or pinned knowledge-contract run.
Lexical architecture and diff checks PASS. E05 remains open.

## 2026-12-15 — E05 synthetic source reproduction

Candidate base e6ad82b. V2-scope test-tool change. Command:
`python3 scripts/compile_test_contract_fixtures.py --solcjs build/p04-solc-toolchain/node_modules/solc/solc.js --check`.
Session 139f827d-aa39-4365-85ff-64ac9ab95b9b exit 0, 55.938s including
lexical architecture/diff checks. Exact solcjs version
0.8.30+commit.73712a01.Emscripten.clang, pinned OpenZeppelin 5.2.0
Solidity source digest, optimizer 200, Cancun, metadata hash none.
Ten selected records PASS: five ERC20/721/1155 fixtures, two token
receivers, X402 authorization and static/dynamic V4 hooks. Runtime
bytes respectively 3675, 3967, 953, 875, 3681, 4119, 1723, 1726,
934 and 952 in compiler script order. JSON artifact records agree
including ABI, source hash, configuration, runtime bytes/hash and
creation bytes/hash for eight creation-bearing fixtures. Hook records
retain their existing runtime-only schema. No artifact changed.
No production code or SDK build, dependency addition, hosted CI,
public mutation, full regression, sanitizer or pinned knowledge-contract
run. Other three fixture records and sixteen deployed source records
are not reproduced here. E05 remains open.
