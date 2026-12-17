# Execution checkpoint

Mission: approved onchain-base-sdk P00–P11.
Authority: 398d3177aafac7f08b4c85abbade1c545010a88b; see [policy lock](../policy.lock.json). Execution Level: HIGH. Current state: P00–P11 development accepted (12/12, 100%); owner subsequently authorized ecosystem extension E01–E05 (0/5 accepted, E01 in progress). Independent production release gates remain open. Latest recovery record is at the end of this document.
Historical checkpoint under authority efea260e0e1412bf476f5b90ec66551ec159e6af (retained evidence): P07 dependency-ready after P05 functional development acceptance on 2026-12-13; P00/P01/P02/P03/P04/P05/P06 verified (7/12, 58.3%), separate production security/release gates. Historical increment evidence follows; latest checkpoint is at the end of this document. See P04_EXIT_REVIEW.md. See P03_EXIT_REVIEW.md. P04 passive Contract, ERC-20, ERC-721 and ERC-1155 preparation delivered locally (ADR-0052/0053; prior combined normal and ASan/UBSan 71/71 each, installed consumer 19/19, NFT selectors independently confirmed). ABI JSON generator, strict result decoders and stateful token integration delivered locally (ADR-0054/0055/0056/0057): Clang 23 compiled generated module fixture, generated calldata/preflight and strict result-decoder tests PASS, Python parser 22/22, combined normal and ASan/UBSan CTest 73/73 each, default no-provider ASan/UBSan 45/45, installed generator CLI PASS and independent installed consumer 20/20, clang-format 18 and lexical/actual/negative graph checks PASS. LeakSanitizer remains disabled by runner limitation. Isolated local EVM selector/result smoke passed normal and ASan/UBSan 1/1 each using the pinned network-none Anvil fixture (ADR-0055). Stateful ERC-721/1155 token semantics against deployed Solidity fixtures passed normal 1/1 and ASan/UBSan 1/1 (ADR-0057), including authorization/insufficient-balance reverts, accepting/rejecting receiver callbacks, event-topic checks and revert log rollback. Exact local CI baseline passed 45/45 with installed ordinary/codegen consumer 20/20; journal-native script passed 46/46, installed journal 1/1 and ordinary/codegen consumer 20/20. OpenZeppelin 5.2.0 ERC-721/1155 independent implementation interoperability passed normal and ASan/UBSan 1/1 each with bindings generated from the respective ABI. This is bounded integration coverage, not full EIP conformance. ERC-20 independent OpenZeppelin fixture delivered; both NFT profiles passed final normal and consumer/generated-binding ASan/UBSan 1/1 each. P04 exit accepted; P05 in progress. Exact fee composition implemented in BaseFees (ADR-0058), server baseline and ASan/UBSan 47/47 each, installed independent consumer 22/22, architecture gates PASS. Passive GasPriceOracle bindings implemented (ADR-0059), server SDK baseline and ASan/UBSan 50/50 each, installed consumer 25/25, architecture and packaging PASS. Block-pinned BaseOracleRpc implemented (ADR-0060); combined Crypto/RPC/Journal SDK normal and ASan/UBSan 81/81, installed RPC consumer 19/19, architecture gates PASS. Deployed Base Sepolia read-only oracle qualification PASS: offline/live 2/2, three methods and repeated L1 read at finalized block 70692443; full network 108/108, default 50/50 and architecture gates PASS. Passive BaseFinality implemented (ADR-0061); default SDK normal and ASan/UBSan 52/52 each, installed consumer 27/27, architecture and packaging PASS. BaseFinalityRpc implemented (ADR-0062); combined Crypto/RPC/Journal SDK normal and ASan/UBSan 86/86 each, installed RPC consumer 22/22, architecture and packaging PASS. Installed live Base Sepolia finality qualification PASS: offline/live 2/2, historical canonical Finalized and synthetic mismatch Noncanonical; network regression 113/113 and architecture gates PASS. ERC-8021 compact BaseAttribution schemas 0/1 delivered (ADR-0063); default SDK normal and ASan/UBSan 55/55 each, installed consumer 30/30 and architecture/packaging PASS. Bounded ERC-8021 schema 2 structured attribution implemented (ADR-0064); default SDK normal and ASan/UBSan 58/58 each, installed consumer 33/33 and architecture/packaging PASS. Explicit BaseAttributionTransaction delivered (ADR-0065); default SDK normal and ASan/UBSan 61/61 each, installed consumer 36/36 and architecture/packaging PASS. ERC-8021 isolated third-party Python dependency installation denied by restricted command policy; interoperability remains open. BaseReceiptRpc type-2 fee observation delivered (ADR-0066); combined SDK normal and ASan/UBSan 97/97 each, installed RPC consumer 24/24 and architecture/packaging PASS. Installed read-only Base Sepolia receipt qualification PASS: offline/live 2/2, finalized block 70721952, exact gas/price/L1 fee and block identity recheck, network regression 124/124 and architecture PASS. Explicit Isthmus/Jovian operator fee arithmetic delivered (ADR-0067); default SDK normal and ASan/UBSan 62/62 each, installed consumer 37/37, architecture and packaging PASS. Supplemental combined Crypto/RPC/Journal regression at d14f5d3: automatic configure, build and CTest 98/98 normal (f5ab409a-72ce-4b57-a3c5-59dad8f049ac) and 98/98 ASan/UBSan (97b0f441-4f27-4e34-a46b-fee88c35da79, detect_leaks=0), both exit 0. Additive receipt operator parameter projection implemented (ADR-0068): unchanged FeeObservation and decodeFees; new owning ExtendedFeeObservation and optional typed pair, strict bounded optional string projection, absent versus explicit zero, partial/wrong-kind/overflow/duplicate rejection. Combined Crypto/RPC/Journal configure/build and CTest 99/99 normal (6e81bca6-3036-47ef-9896-79d08e7b66f7) and 99/99 ASan/UBSan (cb4aaaa3-a9db-421b-a868-54f6ef059e1c, detect_leaks=0), both exit 0. Installed RPC consumer 25/25, installation, lexical/actual/negative graph PASS (cb7c1e88-21d8-4b0c-ad30-1a5c62183c57, exit 0). Formatter command denied by restricted server policy; no hosted CI or formatter pass claimed. Same-block live receipt/operator comparison implemented in installed Base Sepolia consumer: explicit Jovian fixture formula, canonical L1Block scalar/constant getters, exact ABI word decoding, block/chain/target/calldata correlation and GasPriceOracle fee equality. Receipt absent pair independently corroborated by zero state and zero oracle fee at finalized block 70733210; computed total 2131590000933 wei, offline/live 2/2 (34547b74-8148-498f-a9ad-5a2952e9e353); network regression 126/126. Actual/negative architecture PASS after including rpc_https/rpc_wss profiles. No production API change. Nonzero offline vector distinguishes formulas; nonzero live or independent EVM execution remains open. ERC-8021 immutable draft pin 457532f5c064a4619868ee5e4950f0cc32a7917e and Ox published vectors bc7121d8daaefdb99dd572cdb6265a2dc21e2a33 verified (ADR-0069): normal and ASan/UBSan 63/63 each, installed consumer 38/38, lexical/actual/negative architecture PASS. P05 nonzero operator qualification PASS: installed BaseFees consumer compares both formulas for nine protocol-width input tuples to independent deployed EVM arithmetic and Python integer reference, 18/18 results per run; normal and SDK/consumer ASan/UBSan CTest 1/1 each (46eb85f5-ba90-4674-94f2-8b81251aadb6, exit 0, detect_leaks=0). No production source/API change; nonzero public-chain OP Stack oracle and refund accounting remain unverified. P05 exit review retains executable third-party attribution interoperability blocker. Checked existing local Ox/viem and Python cbor2/cbor/eth_abi/web3 availability; no usable external ERC-8021 implementation located in inspected dependency paths. No dependency installation attempted. P05 remains open. P06 combined real-node and persistent SQLite effect/checkpoint integration PASS: installed normal and SDK/consumer ASan/UBSan 1/1 each, 17 actual SDK RPC reads, four atomic commits, three SQLite reopen/reloads, dropped read reply and lost rollback commit acknowledgement, old effect removed and replacement effect applied once. Session a8fd922e-acff-45e1-ad73-85684f06a132 exit 0. Test-only adapter, no production API change. Actual isolated Anvil WebSocket subscription/termination/re-subscription evidence added: Cast inside network-none node, both receipt transaction/block hashes matched, timeout exit 124 for each client; normal and SDK/consumer ASan/UBSan CTest 1/1 each (a8097420-58dd-4b50-922f-5048094d9ce4, exit 0). P06 direct SDK WssTransport fault/replay through explicit test-only TLS bridge to actual isolated Anvil WebSocket service PASS. Normal configure/build/CTest 1/1 (28.73 s), installed instrumented P06 SDK/consumer configure/build/CTest 1/1 (31.97 s, detect_leaks=0), session d0eb0087-3425-4c81-8921-dc52cfef6561 exit 0. 17 actual node WS RPC reads through SDK WSS, actual abrupt peer TCP close after eth_chainId, InvalidReply and Unknown delivery, four atomic commits, three SQLite reloads and lost rollback acknowledgement, reorg and duplicate suppression. No production code or dependency change. Bridge terminates TLS and Cast owns upstream plain-WS connection; direct persistent native SDK subscription to Anvil is not established. P06 functional exit accepted; independent production gates remain. P09 initial optional Qt external signer adapter delivered in adapters/qt (ADR-0070). Standalone Linux Qt 6.12.1/Clang 23.1.6 configure/build and CTest 12/12 normal and 12/12 SDK/adapter/provider ASan/UBSan (detect_leaks=0); provider-free neutral SDK prefix configure/build PASS; exact P1689 adapter imports and root lexical graph PASS. No Qt requirement in SDK root, no private key custody or broadcast. P09 remains in progress, 0/1; overall 6/12 (50%). Qt WASM kit present but Emscripten, Android SDK/NDK and Apple toolchain not found in inspected paths. P09 caller-driven asynchronous Qt AsyncSession delivered (ADR-0071), single-use owning approval, pre/post block/digest checks, caller-unique non-null UUID, terminal cancellation before handoff vs unknown outcome after handoff, exact correlated response and recovered address, no external signer invocation on completion. Actual Qt event-loop delivery tests and synchronous regressions: normal 29/29 (0.17 s), SDK/adapter/provider ASan/UBSan 29/29 (0.44 s, detect_leaks=0), neutral configure/build PASS, session 8711a65c-b696-424f-8fe6-36ca60764717 exit 0. Owner corrected scope: remove Qt adapter and migrate its useful synchronous/async functionality to existing framework-neutral TransactionSigning (ADR-0072); no separate adapter package. Qt-specific evidence above is historical and superseded. Current migration PASS: neutral SDK 63/63 normal and installed 38/38 (7bb50cc5-8400-4440-8478-e0bf540d68f6), combined SDK 100/100 and installed real-provider consumer 30/30 including 29 signer cases (fc923786-6180-46a2-a9b6-e661cbe2b4d4), neutral ASan/UBSan 63/63 (cf83c6ec-dd56-43bf-b873-8b7298da2b8b, detect_leaks=0), all sessions exit 0; lexical/actual/negative architecture PASS. GCC 16.2.0 Linux x86_64 fresh configure and targeted TransactionSigning/test build PASS, transaction.signing_digest 1/1 (9ad34819-71a7-4b94-a90c-21b7645984b5, exit 0); compiler scan imports match existing module boundary. No full GCC SDK or platform claim. Instrumented real-provider installation first failed after successful targeted build because the old build tree lacked libonchain_abi.a (6910d60e-cb33-478f-b4b7-a5ee706dff80, exit 1); full combined rebuild/CTest/install and fresh instrumented real-provider consumer configure/build/CTest PASS in 1dff4a59-cace-438b-9777-cddbbf5a1a3a, exit 0: SDK 100/100 (7.95 s), consumer 30/30 (0.69 s), detect_leaks=0. Full GCC 16.2 default SDK and installed consumer verified (V4 default-profile toolchain gate, no production or dependency changes). Fixed missing direct <variant> includes in five test translation units; initial build failed in oracle then ERC-20/ERC-721. Full SDK CTest 63/63 and lexical graph PASS; initial actual graph check lacked CMake File API query, corrected using repository CI query procedure and reconfigured. Final configure/build/CTest 63/63, actual/negative graph, install and independent consumer configure/build/CTest 38/38 PASS (9e5bd6a7-3156-472a-96bb-9c9d1f98566f exit 0). Clang default regression 63/63 (033da917-cb1c-4226-9a73-4aac076cf5be exit 0). Formatter restricted; knowledge contract passed on current local authority checkout f12b1f912c5ec5a9aca4e78cb8fd1a8b63d76dcf, not the pinned revision. P09 remains open. GCC 16.2 combined Crypto/RPC/POSIX Journal fresh Debug configure/full build and CTest 100/100 (2.89 s) PASS, session 477f6c90-0986-464a-b5a4-3ba02490cefa exit 1 only because initial architecture invocation omitted journal_rpc profile; corrected actual/negative graph, install and all five standalone consumer configure/build/CTest chains PASS in 2d28dbdc-0c9c-43e4-80f6-a6fa0d79f35d exit 0: Crypto 30/30, RPC 25/25, RPC client 8/8, Journal 1/1, Journal/RPC 1/1 (65/65). No production/test/build-definition or dependency edits. Existing fixture warnings noted. Knowledge contract PASS on current local authority checkout f12b1f912c5ec5a9aca4e78cb8fd1a8b63d76dcf, not pinned checkout. P09 remains open. GCC HTTPS/WSS qualification started at cc95ffd51d53df0ab0cb47c37cc610b8c9446b9b (session 7f897754-edf9-487b-8373-f74c5ffb1114). Reused verified combined GCC Debug tree, enabled HTTPS/WSS and existing system Boost/OpenSSL prefixes; configure PASS, HTTPS and WSS interfaces built, HTTPS static archive linked. On resume, both GCC cc1plus processes (WSS implementation and HTTPS test) had remained active for over 65 minutes with about 13 minutes CPU time each, no new build output; runner had approximately 3.8 GiB RAM, 1 GiB swap used, and root filesystem at 99% usage with 1.5 GiB free. One unrelated process listing timed out. To protect the constrained shared server, explicitly terminated only owned session 7f897754-edf9-487b-8373-f74c5ffb1114 via SIGTERM; Ninja reported interrupted, session failed (no numeric exit code), and its shell and both observed compiler PIDs were confirmed absent. Post-stop filesystem 98% used, 1.9 GiB available on /opt, /tmp and /home (same volume). No files deleted, no changes to production/build definitions, no verified full network build/CTest/actual or negative graph/install. Resource constraint is observed; compiler defect or exact cause of slow compile not established. On next resume, filesystem capacity had recovered to 6.0 GiB free (93% used), available memory about 2 GiB before build; no old owned compiler session remained. Reused existing tree with --parallel 1 (session 61c1736d-75c0-481c-abd2-6b3af5202b0b); this runs full build, CTest, actual/negative graph and install in sequence. Independently observed another project compiling on the same host; did not interrupt or modify it. Read this session before any further build. No generated files manually deleted. Run cmake --build build/p09-gcc16-combined --parallel 1, then ctest --test-dir build/p09-gcc16-combined --output-on-failure --no-tests=error, then actual and negative graph checks with all nine profiles (rpc, keccak, secp256k1, journal, journal_rpc, https, rpc_https, wss, rpc_wss), then cmake --install build/p09-gcc16-combined --prefix build/p09-gcc16-network-prefix. Session 61c1736d-75c0-481c-abd2-6b3af5202b0b completed exit 0: full enabled SDK CTest 131/131 (23.56 s), actual/negative graph and installation PASS. Disk 5.6 GiB available, RAM about 2.1 GiB available before next build. Started independent network consumer chain d953c0c4-594c-4c3a-a229-009f3cbfa4cf: tests/consumer/{https,wss,rpc-https,rpc-wss,events-wss} in distinct build/p09-gcc16-<profile>-consumer trees with matching GCC 16.2 compiler/runtime, installed network prefix, existing system Boost/OpenSSL prefixes and Boost JSON prefix for RPC consumers; --parallel 1. All five standalone network consumers configure/build/CTest PASS: HTTPS 6/6 (6.54 s), WSS 10/10 (7.15 s), RPC/HTTPS 5/5 (1.71 s), RPC/WSS 10/10 (4.51 s), Events/WSS 3/3 (17.24 s: gap, reorg, changed-header), total 34/34, session d953c0c4-594c-4c3a-a229-009f3cbfa4cf exit 0. Next increment started at 27327b6ef9618c6585343c960809ac32ef6f3cbf: GCC ASan/UBSan default neutral Debug qualification in build/p09-gcc16-neutral-sanitizer, session 9dc942a3-a2ec-4503-a4a1-d2a37c89665d. Existing GCC runtime libraries present; disk 4.9 GiB free and RAM about 2 GiB available before start. Fresh configure with matching GCC compiler/RPATH, ONCHAIN_ENABLE_SANITIZERS=ON, CMake File API query, --parallel 1, ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 CTest and actual/negative graph. Session 9dc942a3-a2ec-4503-a4a1-d2a37c89665d exit 0: configure/full build/CTest PASS 63/63 (2.47 s), actual/negative graph PASS. Existing attribution test missing-field warnings only. Installed instrumented SDK and separately instrumented neutral consumer fresh configure/build/CTest PASS 38/38 (1.34 s), session f9e9c882-253c-4765-a55a-3ce17e9a6ad0 exit 0. ASan/UBSan detect_leaks=0; optional-profile GCC instrumentation and leak-enabled qualification still open. Knowledge contract PASS on available authority checkout f12b1f912c5ec5a9aca4e78cb8fd1a8b63d76dcf, not independently executed at the pin. No Windows MinGW, Android SDK/NDK, or Emscripten found in inspected standard paths; Apple native execution unavailable on Linux. No source or dependency changes. Next increment started at 015deb79d80bcb4de19c0cb0c91a26c61002aae0: GCC 16.2 instrumented existing pinned ethash (83bd5ad51acf7d7fdba215347cc805d51a194d2b) and secp256k1 (6e2c8bc4ecdc6e71dbe7a368f360d8d453ce435d) C providers, then SDK combined Crypto/RPC/Journal ASan/UBSan profile. Session 633c140a-fc4b-4813-a1b5-41a02c7f30a0, read before any duplicate build. Reuses neutral instrumented SDK tree, retains separate installed neutral prefix; new provider build/p09-gcc16-ethash-sanitizer and build/p09-gcc16-secp-sanitizer, matching GCC C compiler and -fsanitize=address,undefined -fno-omit-frame-pointer, static RelWithDebInfo, optional upstream tests disabled as in prior Clang provider build. Session 633c140a-fc4b-4813-a1b5-41a02c7f30a0 exit 0: both C providers configure/build/install PASS, combined SDK configure/build/CTest 100/100 (6.00 s), actual/negative graph and installation PASS. Existing transaction_rpc_tests.cpp:884 structured-binding copy warning. Disk 4.3 GiB free at start; --parallel 1; no downloads or dependency version change, upstream sources clean. Independent instrumented Crypto consumer initial configure failed closed because invocation used OnchainBaseSdk_SECP_PREFIX rather than OnchainBaseSdk_SECP256K1_PREFIX (ad93b7af-6af5-43f6-a4a9-28f66161a57a exit 1); corrected cache argument only, configure/build/CTest PASS 30/30 (0.40 s) including 29 signer cases (9818c447-baa6-44e7-8383-ca0d41cb0ec9 exit 0). SDK/providers/consumer ASan/UBSan, detect_leaks=0; Boost.JSON system binary not separately instrumented. Independent instrumented RPC, RPC client, Journal and Journal/RPC consumer chain d23651b8-cb2a-43b8-af2e-3b79223305e9 exit 0: fresh configure/build/CTest PASS RPC 25/25 (0.74 s), RPC client 8/8 (0.20 s), Journal 1/1 (0.65 s), Journal/RPC 1/1 (0.06 s), same GCC/flags/prefix, --parallel 1. Combined SDK 100/100 and installed consumers 65/65, total 165/165. Next increment started at d7799e3612bbec225bfb2296457ee3d152b456f1. Disk 3.5 GiB free, 96% used; RAM about 2.1 GiB available. Enable HTTPS only before heavier WSS to bound disk/memory demand; reuse combined sanitizer SDK tree, existing GCC-instrumented C providers and system Boost/OpenSSL. Session bb244585-3ea8-4740-ab43-dfab29372202: reconfigure build/p09-gcc16-neutral-sanitizer with HTTPS ON, WSS still OFF, --parallel 1, ASan/UBSan detect_leaks=0, full CTest and actual/negative graph with rpc, keccak, secp256k1, journal, journal_rpc, https, rpc_https, install to build/p09-gcc16-https-sanitizer-prefix. Session bb244585-3ea8-4740-ab43-dfab29372202 exit 0: configure/build/CTest 111/111 (12.82 s), actual/negative graph and installation PASS. SDK/C providers instrumented; system Boost.JSON/OpenSSL binaries not separately instrumented, detect_leaks=0. Disk 3.3 GiB free (96% used) and RAM about 2.1 GiB available before next build. Started independent HTTPS/RPC-HTTPS instrumented consumer chain 86a69f91-6811-47d0-a706-962d335701f2 with installed HTTPS sanitizer prefix, matching GCC/flags and system Boost/OpenSSL; Session 86a69f91-6811-47d0-a706-962d335701f2 exit 0: independent HTTPS configure/build/CTest PASS 6/6 (8.56 s) and RPC/HTTPS 5/5 (6.90 s); total 11/11, SDK 111/111. Next increment started at b2b420e381bc443e53fa179230f61b40149acf5d. Disk 3.1 GiB free (97% used), RAM about 2 GiB available. To bound disk and memory use, reconfigured existing combined sanitizer SDK tree with WSS ON and started only target onchain_wss --parallel 1, session 1a4af408-ac02-464d-bd39-1072d2ed3b11; configure PASS, module dependency scans and interface build PASS, implementation compile produced no new output for over 77 minutes; multiple resource inspection commands timed out. Terminated only owned session 1a4af408-ac02-464d-bd39-1072d2ed3b11 via SIGTERM; Ninja reported interrupted, no numeric exit code. After termination host responsiveness recovered, shell and cc1plus absent, disk 3.1 GiB free (97% used), available RAM 1992 MiB, swap used 706 MiB. No proven compiler or SDK defect; no files removed. To reduce debug-information cost without disabling sanitizers, started separate fresh minimal WSS-only Debug build with CMAKE_CXX_FLAGS_DEBUG=-g1, GCC 16.2, matching RPATH, ASan/UBSan ON, system Boost/OpenSSL prefixes, File API query and --target onchain_wss --parallel 1: build/p09-gcc16-wss-sanitizer-minimal, session a9b02d06-8fca-4ee6-abdd-7440b834b351. This is a bounded diagnostic retry, not full combined-profile qualification. Session a9b02d06-8fca-4ee6-abdd-7440b834b351 exit 0: target onchain_wss 15/15 configure/build PASS, 70 MiB static archive, tree 186 MiB, free disk 2.9 GiB and available RAM 2049 MiB. Started full WSS-only build/CTest ASan/UBSan detect_leaks=0, actual/negative graph --profile wss, install build/p09-gcc16-wss-sanitizer-minimal-prefix, session 7b25601e-228f-4946-8a86-c2d0d2d6bd45. Session 7b25601e-228f-4946-8a86-c2d0d2d6bd45 exit 0: full build 185/185, CTest 73/73 (25.70 s), actual/negative graph --profile wss and install PASS. Existing attribution fixture missing-field warnings. Build tree 693 MiB, installed prefix 96 MiB; free disk 2.4 GiB (98% used), RAM 2058 MiB available. Independent instrumented tests/consumer/wss started with matching GCC, -g1, runtime, installed prefix and system Boost/OpenSSL, session 5e612a11-5572-4e74-8ba5-893a0c52151f. Owner requested stop and server cleanup. WSS consumer session 5e612a11-5572-4e74-8ba5-893a0c52151f terminated by SIGTERM after imported BMIs, Ninja interrupted, no CTest result. No active owned SDK build. Cleaned 26 explicitly selected P09 generated build trees using their CMake clean targets (session 8309b67c-0ee1-414d-8098-9e80885f9120 exit 0); SDK build directory 6.7 to 3.2 GiB, host free disk 2.3 to 5.5 GiB (98% to 94% used). Verified installed WSS archives, SDK LastTest.log and exact pinned provider/authority commits preserved. No source, provider checkout, installed prefix or other-project data deleted. Owner resumed execution on 2026-12-12 following separately authorized host cleanup; verified clean main at e61068e matching origin, 13 GiB free (85% used), 1816 MiB available RAM, retained 70 MiB installed WSS archive and exact pinned authority. Fresh independent WSS consumer retry in build/p09-gcc16-wss-sanitizer-consumer-resume, session c86a5406-5580-4b1b-998a-7ae5a1dbb6ff, same GCC 16.2 Debug -g1, RPATH, ASan/UBSan flags and explicit prefixes, --parallel 1. Session c86a5406-5580-4b1b-998a-7ae5a1dbb6ff exit 0: independent WSS consumer full build 13/13 and CTest 10/10 (8.27 s); WSS-only SDK and installed consumer 83/83 total. Fresh all-enabled GCC ASan/UBSan Debug -g1 qualification started in build/p09-gcc16-all-sanitizer, session ce94f94d-4834-48d9-a55c-3f212744ff57, explicit pinned instrumented crypto provider prefixes and system Boost/OpenSSL, parallel 1, SDK CTest with detect_leaks=0, actual/negative graph all nine optional profiles and install to build/p09-gcc16-all-sanitizer-prefix. All-enabled session ce94f94d-4834-48d9-a55c-3f212744ff57 reached 310/326, including compiled WSS library and WSS fixture, then produced no new output for 57 minutes while compiling rpc_wss_tests.cpp; host 1 CPU, 605691904 bytes available RAM, resource commands timed out, free disk 10.8 GiB. Terminated only owned session by SIGTERM, Ninja interrupted, no numeric exit code or CTest result from that session. Host responsive afterward, no cc1plus, available RAM 1957 MiB, disk 11 GiB. Exact cause or compiler defect not established. Reused same all-enabled tree and flags; targeted Codegen/Transport completion followed by CTest excluding exactly ^rpc[.]wss[.] in session 52d77404-f8f5-49ac-b0ff-00b2ca914dd0 exit 0: 121/121 (23.56 s), ASan/UBSan detect_leaks=0. No SDK feature or sanitizer disabled; ten RPC/WSS cases not executed. Targeted retry of onchain_rpc_wss_tests in unchanged configuration, session caa6e39c-a7de-4a69-b3fc-c53895797137, again showed prolonged compilation: cc1plus elapsed 14:05, CPU 6:49, RSS 1466064 KiB, sampled D/R states, approximately 600 MiB available RAM and 996 MiB swap used. CPU time increased; no compiler hang or defect established. Terminated only owned retry via SIGTERM; no CTest result. Host recovered to 1977 MiB available RAM. Local-only CMake project include build/p09-gcc16-all-sanitizer/host-gcc-memory.cmake adds --param=ggc-min-expand=10 and --param=ggc-min-heapsize=32768 specifically to onchain_rpc_wss_tests using deferred target_compile_options. Existing ASan/UBSan and -g1 retained; CMake also generates matching synthetic BMIs. Configure PASS; targeted retry session 1bbdcdfa-e013-46ae-b031-52e0d909c7af completed RPC/WSS and full build, ASan/UBSan CTest 131/131 (27.48 s), then actual graph failed on five CMake-generated BMI variant dependencies (exit 1; install not reached). Target-local memory tuning retained; no controlled performance comparison. V3 verifier correction: scripts/check-build-architecture.py checks synthetic interface ownership, exact original module sources, paired original edges, dependency parity, equivalent P1689 scan signatures and synthetic cycles; existing standard-library leaf rule retained and extra variants require matching interface sources. tests/architecture_negative.py verifies valid variant and rejects extra dependencies, mismatched sources/imports, missing original edges, unknown ownership and cycles. Actual nine-profile codemodel/P1689 and negative tests PASS; unchanged manifest, no source/CMake target edits. cmake --install build/p09-gcc16-all-sanitizer --prefix build/p09-gcc16-all-sanitizer-prefix PASS. Fresh independent RPC/WSS consumer session 55ef65fd-3582-47fd-95a7-0cc5d408c9c2 in build/p09-gcc16-all-sanitizer-rpc-wss-consumer with GCC 16.2 Debug -g1, matching ASan/UBSan, memory parameters, installed prefix, lib64 RPATH and explicit system Boost/OpenSSL prefixes, parallel 1: configure and initial scans PASS, reached 17/19, then owner explicitly stopped session via SIGTERM (Ninja interrupted, no CTest result). Owner resumed; clean main at d0ca3de matching origin, installed prefix and existing consumer tree retained. Ninja dry-run confirmed only two remaining steps (fixture compile and link), matching cached flags. Revalidated corrected actual/negative architecture checker on retained ordinary all-enabled GCC, neutral GCC and WSS-only sanitizer scan evidence, all PASS without rebuilding those trees. Waited for concurrent independent project build to finish without modifying it; host then had 1980 MiB available RAM, no cc1plus. Resumed unchanged RPC/WSS consumer build, parallel 1, followed by its ten CTests and on success fresh Events/WSS consumer configure/build/three CTests from same installed prefix (ONCHAIN_FIXTURE_SANITIZERS=ON, matching GCC 16.2 Debug -g1, memory parameters, system Boost/OpenSSL prefixes, lib64 RPATH, detect_leaks=0). Session 36121208-30bf-4aed-97d0-258e2edbc7b2 exit 0: RPC/WSS remaining compile/link 2/2 PASS, installed CTest 10/10 (6.63 s); fresh Events/WSS configure and full build 28/28 PASS, installed CTest 3/3 (17.76 s). All-enabled SDK and these two independent consumers 144/144 total, no ASan/UBSan diagnostics reported; detect_leaks=0 and system OpenSSL not separately instrumented. Linux combined graph/install and RPC/WSS plus Events/WSS consumer qualification complete. Host 2121 MiB available RAM and 11 GiB free disk. Located existing Emscripten candidate files outside SDK tree (compiler wrapper, Clang symlink, toolchain file); direct compiler version invocation rejected by restricted command policy. No WASM configure/build/runtime evidence yet; no modification of external toolchain. Android SDK/NDK absent at inspected standard paths; native OS gates remain open. Next: qualify actual supported cross-platform toolchains where authorized and available; do not infer portability from Linux. Exact pinned authority knowledge contract now PASS at efea260e0e1412bf476f5b90ec66551ec159e6af in clean detached worktree build/p09-pinned-authority; original authority main checkout untouched. Full combined Linux WSS ASan/UBSan SDK and RPC/WSS plus Events/WSS consumers passed; native OS qualification remains open. Independently qualify supported target OSes when actual toolchains/runners are available. Do not infer unsupported-platform success. No production changes, no new dependencies; preserve P05 executable attribution blocker and independent platform/release gates. See P09_EXIT_REVIEW.md. Owner directs server-side development verification without waiting for GitHub Actions; no workflow removal or production gate waiver. Hosted CI requalification remains pending: runs 48934060937/48934060907/48934060963, 48935360756/48935360718/48935360813, 48937397303/48937397347/48937397328 and 48939580448/48939580424/48939580380 concluded failure with null job step/log records; cause (including any quota/runner issue) is unconfirmed; P05/P09 dependency-ready, P06 independently in progress on main. Desktop qualification and native journal portability at 02640c5 passed all six hosted environments.

Current platform evidence (exact revisions): 52e2ee7 split the native journal into a common implementation, private module partition and CMake-selected POSIX/Windows adapters (ADR-0040). Hosted 48870677726 passed Windows x64 and arm64 baseline and journal profiles, independent installed consumers and architecture tests; macOS x64/arm64 failed on GCC 15.3 imported Node equality before journal execution. Hosted 48870677657 passed Linux baseline and journal/RPC sanitizer jobs, with formatting-only failure. Formatting fix 2268599 was pushed; hosted 48872257586 formatting and baseline passed. Current ABI Aggregate candidate explicitly binds std::operator== for variant in the owning interface; local Clang 23.1.6 build session d504a020-a1ee-4bcd-b827-a2ccadc48198 exited 0; 29/29 CTest, lexical and actual graph passed; independent installed consumer build c9b0badd-578b-457e-9460-8ead8822f937 exited 0 and 4/4 CTest passed. New hosted macOS qualification and physical power-loss tests remain outstanding. Historical candidate evidence above; merged to main at 02640c5. Hosted runs 48876965749 and 48876965575 passed all platform/baseline/formatter/journal gates at that exact revision. Security run 48876965501 passed diagnostics, RPC and HTTPS; provenance failed closed for missing independently approved trusted keys. No production release claim.

Current P06 increment: BlockLogCursor composes the existing continuity contract with complete fixed-filter log identity batches, owned and bounded (64 blocks, 1024 logs each), exact retained replay, typed fail-closed errors and explicit rewind. Local Linux build session 092fd3d2-381b-439c-8b26-11f886e0f36f exited 0; CTest 31/31, lexical/actual/negative architecture PASS, install PASS. Installed ordinary consumer session 7116f29f-d431-47eb-b9f5-ad69d3c1d8c0 exited 0, CTest 6/6. Targeted ASan/UBSan build session 6ff093af-958c-4e45-ba40-2c3accf388da exited 0, event CTest 4/4 with detect_leaks=0; initial default leak-enabled invocation timed out. Hosted qualification of the replay increment at 42d9bda: Linux 48881064328 and candidate platforms 48881064389 passed all jobs; security 48881064340 passed diagnostics/RPC/HTTPS and failed provenance only. Current P06 projection increment: shared strict RPC object/array projections for required string/boolean fields, preserving existing projectStrings behavior. Local RPC build session df49da2b-10a9-4b29-9d99-c8259012c94d exited 0, CTest 47/47, lexical/actual/negative graph PASS. Installed codec consumer 6f43f366-07ed-4caa-8c86-80579f250ca7 exited 0, 9/9; targeted ASan/UBSan afdf9d54-354c-442f-af40-0dba8a3789dd exited 0, codec 9/9 (detect_leaks=0). Hosted 64451cb: candidate platforms 48909607787 passed, Linux 48909607776 baseline/journal passed with formatting-only failure, security 48909607711 diagnostics/RPC/HTTPS passed with provenance-only failure. Exact hosted formatting corrected in dfac9b1. Current P06 typed RPC adapter: optional EventsRpc composes Events, Core and RpcCodec, validates canonical quantities, exact hashes, removed flag and ordered single-block batches. Local RPC build 01d540b4-c4a7-492c-8a2c-723f84919a45 and final targeted rebuild 81bea2de-7ec8-4cf5-b1c6-9ce6eb3436d6 exited 0, CTest 50/50, lexical/actual/negative graph and profile tests PASS; installed consumer 12/12; targeted ASan/UBSan event RPC 3/3 with leaks off. Read-only block-hash-pinned RPC orchestration implemented in BlockReadSession (ADR-0043): local build c42dabd7-bdb0-4a04-9963-3d064178cffc and final targeted rebuild e50a7790-5dd4-4a23-a98c-6124ead8f615 passed; full RPC CTest 52/52, installed 14/14, targeted ASan/UBSan 5/5 with leaks off; lexical/actual/negative graph and profile tests passed. Initial compile required direct chrono include, repaired. Hosted runs at dfac9b1 and 1b1d016 report all workflows failed; at 1b1d016 jobs have no step records and baseline log fetch returned BlobNotFound. Cause unconfirmed; not valid hosted compiler/test evidence. Prior 64451cb hosted RPC diagnostics passed; new formatter/leak/platform qualification remains outstanding. Subscription lifecycle increment implemented in RpcCodec (ADR-0044): dedicated single-subscription state, correlated typed acknowledgements, bounded FIFO during unsubscribe, explicit abandonment and terminal failures. Server local RPC build 9d730abf-fb1f-4824-a897-ff2b7852eb93 passed 53/53; installed consumer e606def0-855f-492f-872d-76ac757f6841 passed 15/15; combined journal/RPC 83f90a04-f76b-4252-8933-de6cee1b8baa passed 55/55, lexical/actual/negative graph and profile negatives PASS. ASan/UBSan build 4fcc52fd-c4f0-4de9-bb6c-0a5134ca9b5d passed targeted 15/15 with detect_leaks=0; explicit leak-enabled subscription test timed out with blocked ptrace/seccomp and child signal 31. Hosted runs at 32ce4c7 all failed; no steps for Linux run 48911803463; quota exhaustion not established. Owner authorized continuing verification on server. Native desktop requalification and formatter remain open (local formatter command not allowlisted). Docker image inventory had no isolated EVM node candidate; no installation or network write. Actual TLS/WebSocket loopback subscription composition verified on server: targeted build f9c11ac7-9de2-4ca3-9028-a159913135fb exited 0, 10/10 RPC/WSS; complete network build a23743ed-1c52-4e1a-a491-2c35f5b3c510 and CTest cf33375a-4530-41f2-ada4-21eb1081564e exited 0, 84/84; network actual/negative graph and install passed; installed RPC/WSS consumer 2520a1e7-b9d5-4beb-ba0d-2fef0461793e exited 0, CTest 10/10. Includes real loopback TLS, FIFO interleaving and cancellation during unsubscribe with terminal abandonment. Hosted 26af2ea workflows 48913360718, 48913360837, 48913361028 failed; cause remains unconfirmed. P06 interruption/recovery increment: BlockLogCursor interrupt freezes advancement, planRecovery validates a descending attested path and returns highest common retained header with rollback count without changing state; distinguish incomplete and exhausted history. Scripted fresh subscription/typed header and replacement batch composition rejects old connection ID and requires explicit rewind. Combined build sessions 7f946ee3-04c0-4d8e-b796-463f39623d76 and 1f38ef3a-e678-457b-a9b5-7af4d912fde3 exited 0, CTest 57/57; lexical/actual/negative architecture and install PASS. Fresh installed ordinary 050b8e7e-d607-4be8-ade6-9fd8037e6dcd passed 7/7; fresh installed RPC c218eb6c-9bef-4e71-b1ad-3f456b806e45 passed 16/16 after correcting the consumer's explicit Boost prefix parameter (initial configure failed as intended). Targeted ASan/UBSan aa057de7-f82d-46fb-996f-72999e3a10c1 passed 11/11 with leaks off. Bounded checkpoint snapshot/restore increment (ADR-0046): owns retained typed batches, validates explicit chain and full continuity through existing rules; restore starts interrupted; snapshot only from healthy cursor. Combined build 36565bf0-4c39-48da-97bb-efbe3247c3ab exited 0, CTest 58/58, lexical/actual/negative graph and install PASS; installed ordinary 4ba71926-26cf-456f-8f92-524b36bdf3d3 exited 0, 8/8; instrumented 203ae3ff-e175-48b1-8df3-d3bf6a2f7a9f exited 0, targeted Events/EventsRpc 12/12 (detect_leaks=0); installed RPC rebuild da75bbe7-1729-4414-b58a-d02e6ab9c654 exited 0, 16/16. Atomic effects/checkpoint adapter contract implemented (ADR-0047): ReplayCommitter stages cursor and complete expected/replacement snapshots, commits through a dedicated CheckpointStore, publishes only confirmed commits; conflict/unknown require authoritative reload, definitive noncommit preserves prior state. Combined build e6ceaa5f-a927-4685-84d4-e7bfea2dad0f exited 0, CTest 59/59, lexical/actual/negative graph and install PASS; installed ordinary 711b99e1-b66f-4cee-832e-87b8447b035a exited 0, 9/9; installed RPC 9180aa73-8e1a-4941-b581-82dcbe715b79 exited 0, 16/16; instrumented 1361b14e-9ae5-4c9c-9bce-555be8d60963 exited 0, targeted Events 13/13 (detect_leaks=0). In-memory model only, no durable adapter evidence. Versioned bounded checkpoint serialization implemented (ADR-0048): exact OBEC v1 bytes, explicit chain/stream binding, canonical cursor validation, bounded counts and exact input consumption. Combined build 1c7a69c5-10c5-421a-b442-9f7e9b54a5eb exited 0, CTest 60/60, lexical/actual/negative graph and install PASS; installed ordinary f7880663-0298-496c-93a6-48d707ca0c83 exited 0, 10/10; instrumented 4e41b703-725a-4f5e-9d08-9f8b3e674e6b exited 0, targeted Events 14/14 with detect_leaks=0; installed RPC 224fe2d7-6114-490e-b93d-b7d727f94928 exited 0, 16/16. Isolated installed SQLite 3.45.1 fixture delivered (ADR-0049, tests/consumer/events-sqlite). Fresh disposable database per scenario; exact checkpoint/effect compare, BEGIN IMMEDIATE, DELETE journal and synchronous FULL; actual process exit before/after advance and rollback commit, lost advance/rollback acknowledgement, stale checkpoint conflict. Ordinary build acf8bd03-ba37-4aa5-af34-e7536c2e3f41 exited 0; initial deprecated CMake target warning corrected to SQLite3::SQLite3; final build 3c824c7d-2fc0-44af-adfd-9b74a5793e58 exited 0, final ordinary CTest 8/8. Full combined instrumented build 2debebf4-0503-4c36-9064-622ed759e39e exited 0, CTest 60/60 with detect_leaks=0, install PASS. Fresh instrumented installed fixture 688922c6-dfeb-4f20-b04a-e1d2ebdfa8e5 exited 0, 8/8 with detect_leaks=0. /tmp reported XFS; system SQLite not itself instrumented or release-qualified. No SDK dependency or production store claim. Installed Events/WSS connection replacement/replay loopback fixture implemented (ADR-0050, tests/consumer/events-wss). Actual peer TCP loss, terminal old connection, fresh TLS/subscription, separately transported chain/hash/logs/height-recheck read requests, explicit recovery/replay and stale subscription rejection. Full network build 52c1c754-e721-4739-87d5-0cb4e9fdf1f5 exited 0; initial short-command CTest timed out at test 56 without a completed result, full process session d0cd2845-1181-442f-84d7-0ac4d9d2e0ec exited 0, CTest 89/89; lexical/actual/negative graph and install PASS. Fresh installed fixture configure PASS, build c4ba769c-e1b0-4ed7-a8d8-f312d380915b exited 0, CTest 0036062b-ba92-46ca-a3ed-2e2e25028298 exited 0, 3/3. Added fixture to hosted HTTPS diagnostics with fixture instrumentation; runner Python AST check PASS, hosted execution not yet verified. No production source/module graph change. Full enabled SDK sanitizer build 8e9a7d05-db47-4997-a6cc-cf318087ba64 exited 0, CTest 3d7cfe28-a389-4265-90db-de61abebb141 exited 0, 91/91 with detect_leaks=0; install to build/p06-network-sanitizer-prefix PASS. Installed read-only Base Sepolia Events fixture (ADR-0051): configure PASS, initial build ad02246a-e0e3-4041-a832-d1c01f31a68d failed on explicit Hash256 construction in offline fixture, corrected incremental build PASS, offline CTest 1/1. Live CTest 081b86eb-0349-41a0-8a42-1ed8a9e36658 exited 0, 1/1: chain 84532, parent 70600462 (130 logs), finalized tip 70600463 (16 logs), checkpoint restored and duplicates verified. Read-only, no state changes. Hosted 38558f4 runs 48919509329, 48919509072, 48919509048 all failed, cause not established. Fresh installed Events/WSS sanitizer configure PASS; build b55f52e4-13a7-4e82-95b9-ac5256da7f8e exited 0, CTest 3e7a2a60-676e-42ed-be5c-ca384627c823 exited 0, 3/3 with detect_leaks=0. P06 exit review recorded in docs/P06_EXIT_REVIEW.md. Rechecked PATH for anvil/geth/evm/cast/hardhat/podman/reth/op-geth (absent), Docker image inventory has no local EVM candidate. Supplemental P06 checkpoint property testing: fresh standalone fuzz configure PASS; build fuzz_events 13879c2a-1fea-4a57-bd4d-07ea4158ac6c exited 0; targeted CTest 6306fa6c-d9ee-4b93-9359-971e00958a10 exited 0, 2/2 including seed setup, 25,000 executions with ASan/UBSan and detect_leaks=0. No production changes. Owner explicitly authorized isolated Anvil provisioning on 2026-12-12. Official Foundry v1.7.1 Linux amd64 archive downloaded (session 1d141c84-8a09-4360-9548-fc8c08e8ac63 exited 0), exact SHA-256 matched release sidecar and GitHub asset digest; three attestations exist, cryptographic verification remains unavailable with installed gh. Official digest-pinned Docker image pulled (a48ffc8a-3acd-445c-a69d-6f575e9f9e59 exited 0), Anvil version/commit verified. Temporary nonroot container with network none, no published ports, readonly rootfs, dropped capabilities and resource limits; local chain 31337, real node snapshot/mine/revert/replacement and test-only 1 wei transaction receipt/nonce rollback smoke passed via Cast. Container stopped and removed; cached image retained. See LOCAL_EVM.md. Installed local EVM Events fixture delivered: fresh normal build aeaa0c53-e8d9-4839-9448-849f78893b46 exited 0; CTest faf00e57-be52-4a3c-a9a0-c5910e253058 exited 0, 1/1 in 10.43 s. Fresh instrumented SDK/fixture build da8ad101-a579-441b-b6be-da1e56fe6755 exited 0; CTest 7cbc1d91-8522-42ec-b028-15480347c130 exited 0, 1/1 in 8.64 s (detect_leaks=0). Each uses a unique network-disabled Anvil 1.7.1 node, actual nonempty logs on original/replacement branch at height 2, 17 read RPCs, one dropped reply, explicit checkpoint recovery and duplicate replay. Cast stdio bridge is test-only, no production SDK change. P03 isolated installed lifecycle fixture delivered: fresh combined build 555095de-386f-4aaa-a5ac-29176416015e exited 0, 62/62 CTest, lexical/actual/negative graph and install PASS. Installed fixture initial build 0b0bdf31-142e-4cb7-ba63-e4631c72d094 failed direct TransactionHash equality; corrected underlying value comparison, incremental build PASS. CTest 4235c22b-79aa-43b6-bfc5-c552fda56691 exited 0, 2/2; actual acknowledged and dropped-acknowledgement cases, 18 SDK RPCs and exactly one send each, real EIP-1559 signature and receipt, reopened journal, nonce 1->0, explicit reorg and duplicate blocked. Shared isolated node/bridge extraction, installed Events regression 9372c7f7-25c4-4e41-899b-8b744b5819b5 exited 0, 1/1. Combined ASan/UBSan build 88548fab-4246-4168-91c2-61e25d182e71 exited 0, 62/62 and install PASS; instrumented installed fixture build 147a831f-165f-4bd6-8dad-530c8a82c240 exited 0, CTest 63b69f25-ce6b-406a-b44d-b02bf5080d58 exited 0, 2/2 with detect_leaks=0. P03 development exit accepted under existing gate split; 4/12. Next: P04 ERC-721/1155 preparation and strict decoders using the delivered Contract/ABI boundary, then binding generator and isolated contract integration. P06 combined durable effect/reorg and actual node connection interruption remain open; P05/P09 ready, P07/P08/P10/P11 dependency-blocked. No host-wide installation, public write, acceptance waiver or release.
Delivery: owner authorizes each verified coherent stage commit/push to origin/main. No force-push, deployment, publication or real-money transactions. Reconcile local/remote HEAD on resume.
Evidence: docs/VERIFICATION.md, docs/NAMESPACE_AUDIT.md, ADR-0002 through ADR-0036, docs/DEPENDENCIES.md, dependencies.json, docs/FUZZING.md, docs/P01_EXIT_REVIEW.md, docs/P02_EXIT_REVIEW.md and docs/CI.md.
Active process: none. Block cursor final session 754ffa0c-2e1a-4a71-8257-df84b3a5e4a6 exited 0: installed 4/4, neutral ASan/UBSan 28/28 (leaks off), combined journal/RPC 46/46 and actual combined graph PASS. Initial ba45e794-cce3-4a7f-9f96-78c3a0bf1077 failed missing direct optional header in test; fixed and rerun 4e059046-794f-4f85-91f9-967782c5363c exited 0: neutral 28/28 and lexical/actual/negative graph PASS. P06 queue final session ffcc4dbd-e7a3-4f1d-aa67-74951da1bd1d exited 0: installed codec 8/8, installed RPC client 8/8, ASan/UBSan 42/42 (leaks off), neutral 26/26, actual/negative graph and profile rejection PASS. Initial 08e640d2-2b5a-4f31-98f0-70cccccebd46 exited 0: RPC 42/42, lexical/actual graph PASS. Combined journal/RPC final session 59eb4ecf-bad5-4aae-b162-9ad3cb9c7047 exited 0: installed combined 1/1, ASan/UBSan 43/43 (leaks off), neutral 26/26, actual/negative graph and diff check PASS. Initial 358df4c3-3eed-41a4-a3b4-05666c01e759 exited 0: 43/43 and lexical/actual graph PASS. Linux journal final session c306451a-eb81-43c6-981f-57e5107ea85c exited 0: installed journal 1/1, ordinary 2/2, ASan/UBSan 27/27 (leaks off), neutral 26/26, actual/negative architecture and diff check PASS. Initial a75dbac2-45b0-4d85-8477-c78640a73c5e exited 0: 27/27 and lexical/actual graph, diff check PASS. Restart observation final session 76822eb7-9aa6-4d86-a721-2b84049e8c08 exited 0: installed RPC 8/8, RPC ASan/UBSan 41/41 (leaks off), neutral 26/26, actual/negative architecture and profile rejection PASS. Initial fd5684e4-c6fe-4ba6-ae05-0cb5b51b0194 exited 0: RPC 41/41, lexical/actual graph and diff check PASS. Journal final session 2dfb244a-5987-4504-9c17-14f251ffeeda exited 0: installed RPC 7/7, RPC ASan/UBSan 40/40 (leaks off), neutral 26/26, installed ordinary 2/2 and actual/negative architecture PASS. Initial f6938a13-c43f-4d89-88c6-59c2cc7d7fa3 exited 0: RPC 40/40, lexical/actual graph PASS. Recovery record final session 49bc00fb-684b-4efe-baae-3db8954bf17d exited 0: installed neutral 2/2, neutral ASan/UBSan 26/26 (leaks off), combined crypto 28/28, actual graph and installed real-provider fixture 1/1. Initial 6bad2731-adfa-4b15-b7ce-e53c455eb29d exited 0: neutral 26/26, lexical/actual graph PASS. Reconciliation application final session ccbc4322-dd25-4586-a642-5bc7fdb2254e exited 0: installed RPC 7/7, RPC ASan/UBSan 40/40 (leaks off), neutral 26/26, installed ordinary 2/2 and actual/negative architecture PASS. Initial 69d51420-b1e8-43d0-a962-928fbda4a926 exited 0: RPC 40/40, lexical/actual graph PASS. RPC observations final session 880af51e-eea0-4c84-b745-81788d75b2a7 exited 0: installed codec 7/7, installed RPC client 7/7, RPC ASan/UBSan 40/40 (leaks off), neutral 26/26, actual/negative architecture and profile rejection PASS. Initial de186e04-6e33-4a25-8a22-bce1687f46c1 exited 0: RPC 40/40, lexical/actual graph PASS, git diff --check PASS. RPC submission final session eb077fe9-0ab1-40b1-82f5-e93eb296c5d3 exited 0: RPC 38/38, installed 6/6, RPC ASan/UBSan 38/38 (leaks off), neutral 26/26 and actual graph PASS. Initial cfa30c43-a4f6-494d-9020-bdc6c33bc27f exited 0: 37/37 and lexical/actual graph PASS. All-profile sanitizer/installed smoke session 9048868a-f1ea-482e-b2b6-2a0c7c63a4d7 exited 0: 68/68 and installed offline/live 2/2. Graph/consumer instrumentation session 7c64903a-604f-4a24-b98d-cf3c19ab601a failed missing CMake File API index; requested codemodel and regenerated. Final session 59ad9f89-7d68-420c-a898-cfbde6ec5441 exited 0: all-profile actual graph PASS, instrumented offline 1/1 and opt-in live/offline 2/2. RPC simulation final 89637b85-3065-4d20-b7d5-aa9600cf3929 exited 0: installed RPC 5/5, ordinary 2/2, RPC ASan/UBSan 37/37 (leaks off). Disabled baseline/graph/profile session fb45c4e2-8d33-4554-9d6a-f2ca37225b46 exited 0: neutral 26/26, lexical/actual enabled and disabled graph, negative architecture and optional profile rejection PASS. Initial 2554c5bd-b0fc-49d8-bca2-4ae7c3c4a055 exited 0: 37/37, lexical/actual/negative graph PASS. Strengthened cancellation/deadline and response controls; 476c2f83-165b-42d3-8297-4aa274c6c68c failed missing direct chrono include, fixed; fb2bdd6e-b55b-48fc-a764-a7d657a251cb neutral RPC 37/37 PASS, installed prefix succeeded but consumer cache pointed at older HTTPS prefix; reconfigured explicit package directory. Submission tracker final session bee6d254-1ae5-4a4c-b958-e662bbb9116e exited 0: neutral 26/26, installed 2/2 and ASan/UBSan 26/26 (leaks off). Initial b323c359-462e-4f88-a9b5-3978b720827c exited 0: 26/26, lexical/actual/negative graph PASS. Signed envelope final session 5670755a-1512-435c-a47a-5e0f46f4e842 exited 0: neutral 26/26, installed 2/2, neutral ASan/UBSan 26/26 (leaks off), combined crypto 28/28 and actual graph, installed real-provider fixture 1/1. Initial ac994c43-bdc4-45ae-bbe8-642fc003a61b exited 0: 26/26 and lexical/actual/negative graph PASS. Combined experimental crypto and installed signer fixture session e8063c5c-52c4-4542-b23c-9d1b8d9f86bd exited 0: 28/28, actual graph PASS, installed combined crypto 1/1. Prior signer neutral session ba071ae2-87f9-4868-82a7-3a4c8a4ee476 PASS 26/26 and lexical/actual/negative graph; ca21fe6f-8459-4096-aa2c-3cd9e4fd8ad2 PASS installed 2/2 and neutral ASan/UBSan 26/26 (leaks off). Approval final local verification 35430621-9118-4407-85d6-76a205d18a52 exited 0: neutral 26/26, installed 2/2, neutral ASan/UBSan 26/26 (leaks off). Prior approval neutral session a22fde11-835c-497c-94dd-1d0f49824429 exited 0, 26/26 and lexical/actual/negative graph PASS. Snapshot final verification 6a54c472-c636-4497-9058-da015cf8efa9 exited 0: neutral 26/26, installed 2/2, neutral ASan/UBSan 26/26 (leaks off). Previous session 3830cb55-3407-4625-b1a9-9fcd10c72a3a exited 0: Keccak profile 27/27 and actual graph, installed 2/2, neutral ASan/UBSan 26/26 (leaks off). Prior signing digest neutral session 45d55002-5f35-44fb-bbdf-f4aafda4eadc exited 0: 26/26, actual and negative graph PASS. Initial e16223e9-3021-43b1-aa04-9ef8579973a3 failed because Hash256 has no default constructor; fixed SigningDigest to require explicit value initialization. Previous preparation installed consumer and neutral ASan/UBSan session b3fc8846-d528-4f88-8d4f-551a63c589a7 exited 0.
Accepted development: P00/P01 and P02 canonical exit package. Core/RLP/ABI, experimental secp256k1/Keccak, Transport, JSON-RPC codec/client, HTTPS, opt-in resolution, WSS one-shot and sequential persistent session, explicit bounded router and loopback tests. Last local SDK network 61/61, combined ASan/UBSan 63/63 (local leaks off; system Boost/OpenSSL not separately instrumented), installed WSS 10/10, RPC/WSS 8/8, ordinary 1/1, actual/negative architecture, prefix/format gates. Public Base Sepolia smoke now successful through installed SDK twice: https://sepolia.base.org, verified TLS and system resolution, chainId=0x14a34 (84532), zero-address balanceWei=0x3aee78335bd33f42dd at latest as observed, not a proof or fixed block snapshot. Final normal installed offline/live 2/2, separately instrumented installed offline 1/1, wrong-chain gate prevents balance lookup, exact quantity parsing, no automatic retry, credentials or transaction. Sessions f3487816-f856-4621-8bac-aa253820746d and 5bed629d-02cb-4b9b-9918-51c11faa657f exited 0. New smoke is opt-in live, default and hosted CI offline. No production source/API/ABI change. Prior P01 80,000 and RPC 50,000 local fuzz runs, Keccak replay 4,012 checks recorded. Heavy builds sequential only.
Hosted 5843eff: baseline 48791275708 PASS; security 48791275717 failed overall, provenance 150004689131 FAIL; diagnostics 150004689304, RPC 150004688729 and network 150004689293 PASS (leak-enabled 61/61, HTTPS 6/6, WSS 10/10, RPC/WSS 8/8, RPC/HTTPS 5/5, ordinary 1/1). Hosted P02 exit revision 8144ffd: baseline 48793062051 PASS; security 48793062024 completed FAIL due to provenance 150010918508. Diagnostics 150010918668, RPC 150010918921 and network 150010918919 PASS. Network log shows 61/61, installed HTTPS 6/6, WSS 10/10, RPC/WSS 8/8, RPC/HTTPS 5/5, Sepolia offline 1/1 and ordinary 1/1.
Release/security gates: independent trusted public keys missing; exact Boost 1.83.0/OpenSSL 3.0.13 distribution candidates only, maintained provider provenance/build/qualification, external audit and other platforms open. No system install or policy change. Native resolver/exceptional resource/shutdown bounds, independent DNS wire/IPv6, exhaustive per-stage controls and protocol fault coverage unqualified. No automatic subscription orchestration, concurrent send/read, WSS DNS or live WSS provider. Public Base endpoints do not support WSS; P06 retains subscription, event/reorg, bounded queue and replay scope. No independent binary ABI comparison. Carry all unresolved security/release gates to P10/P11.
P03 initial unsigned type-2 preparation implemented in src/evm/transaction.cppm and transaction.cpp with Core/RLP reuse, 64 KiB calldata cap, empty access list, tests/transaction_tests.cpp, CMake install/export and ordinary consumer wiring. ADR-0021 accepted for bounded development. Initial increment: session e1bcb0da-328b-4fa0-ac54-e76487a3565a exited 0, configure/build PASS, ordinary CTest 25/25, actual CMake/P1689 and negative architecture PASS; lexical architecture and git diff --check PASS. Installed consumer configure/build/import 1/1 and neutral ASan/UBSan configure/build/CTest 25/25 passed (leak detection off), session b3fc8846-d528-4f88-8d4f-551a63c589a7 exited 0. Final source/build diff inspected; git diff --check PASS. Hosted baseline and formatter run 48799283860 PASS at f87f830 (25/25 plus installed 1/1); main fast-forward and remote HEAD confirmed. Main requalification 48799739589 PASS; 48799739697 FAIL overall solely provenance; all three diagnostics jobs PASS. Second increment: accepted ADR-0022, src/evm/signing.cppm and signing.cpp, scripted tests/signing_tests.cpp, target/install/manifest and independent installed consumer wiring. Lexical and actual graph PASS; hosted 48801236354 baseline 26/26 plus installed 2/2 and formatting PASS. Fast-forward delivered to main dfe896c; main baseline 48801548582 PASS, security 48801548895 FAIL overall solely provenance; all three diagnostics jobs PASS. Third increment: PreparedTransaction snapshot implemented in existing signing module, ADR-0023 accepted for bounded development; neutral build/CTest 26/26 and lexical/actual/negative graph PASS in c574cb85-663c-49e4-95f0-72e34612795e. Strengthened exact provider input assertion afterward. Active sequential final verification session 6a54c472-c636-4497-9058-da015cf8efa9: rebuild/CTest, installed consumer, neutral ASan/UBSan. Final local suite PASS; hosted 48803762592 baseline 26/26 plus installed 2/2 and formatting PASS; main fast-forward confirmed at 87bb14f. Fourth increment: simulation evidence and explicit approval types bound to exact immutable capture and caller-observed block, accepted ADR-0024; neutral verification a22fde11-835c-497c-94dd-1d0f49824429 PASS. Added identical-byte independent capture rejection and wrong-current-chain revalidation; final sequential local verification 35430621-9118-4407-85d6-76a205d18a52 PASS. Hosted approval 48805940342 baseline 26/26 and installed 2/2, formatting PASS at 3cc7a74; main fast-forward confirmed. Main baseline 48806270246 PASS, security 48806270228 pending. Fifth increment on verify/p03-signer: explicit external Signer interface, VerifiedSignature request with rehash and recovered-address binding, scripted tests, real adapter fixture in installed crypto consumer. Neutral and installed/ASan local PASS; combined crypto and installed real fixture PASS. Hosted signer 48807464966 baseline and formatter PASS; fast-forward to main 454b2cb confirmed. Sixth increment on verify/p03-envelope: SignedTransaction immutable type-2 wire assembly from VerifiedSignature, nonce and distinct TransactionHash, direct private RLP edge in signing module, scripted exact wire/failure tests and real-provider hash fixture. Initial neutral verification ac994c43-bdc4-45ae-bbe8-642fc003a61b PASS; additional odd parity and maximum uint64 nonce exact wire tests passed neutral 26/26. Final sequential session 5670755a-1512-435c-a47a-5e0f46f4e842 PASS. Hosted envelope 48809354328 baseline and formatter PASS; fast-forward to main f84445b confirmed. Seventh increment on verify/p03-reconciliation: caller-driven SubmissionTracker with explicit authorization, same-block approval check, one local attempt, conservative delivery, receipt identity and observed reorg transitions, ADR-0027 proposed. Initial neutral verification b323c359-462e-4f88-a9b5-3978b720827c PASS; strengthened wrong-chain/undecided authorization, invalid receipt status and repeated reorg coverage. Final sequential session bee6d254-1ae5-4a4c-b958-e662bbb9116e PASS. Hosted tracker run 48810821501 baseline and formatter PASS; fast-forward to main 24a0aa2 confirmed. Eighth increment on verify/p03-rpc-simulation: new opt-in TransactionRpc module with caller-driven SimulationSession using actual RpcClient, strict chainId gate and EIP-1898 block hash eth_call, bounded output and owning callback state; CMake optional export, manifest and installed tests. Initial RPC profile verification 2554c5bd-b0fc-49d8-bca2-4ae7c3c4a055 PASS (37/37, graph gates). Final strengthened RPC 37/37 PASS; explicit installed package selection and fresh RPC ASan/UBSan session 89637b85-3065-4d20-b7d5-aa9600cf3929 PASS; neutral and profile session fb45c4e2-8d33-4554-9d6a-f2ca37225b46 PASS. Hosted RPC simulation 48815373733 baseline/formatter PASS at f68beb5; main fast-forward and remote HEAD confirmed. Ninth increment on verify/p03-sepolia-simulation: isolated installed consumer uses real Keccak, explicit TLS/DNS public Base Sepolia, validates chain and finalized block number/hash, and runs a block-pinned identity-precompile eth_call with synthetic zero sender and zero value, fixed output. Live opt-in OFF by default. All-profile sanitizer/installed smoke 9048868a-f1ea-482e-b2b6-2a0c7c63a4d7 PASS, final graph/fully instrumented consumer 59ad9f89-7d68-420c-a898-cfbde6ec5441 PASS. Public endpoint twice returned exact 0x0012abff, chain 84532 and finalized height 70402679, hash 0xdb1353020ea2e7e587ca6c60c1e0e7f6c93bf07fa331143c03af211f17139e84. Main RPC simulation baseline 48815714651 PASS; security 48815714654 FAIL solely provenance; all diagnostics PASS, RPC 37/37 and network 66/66. Hosted Sepolia smoke 48817294163 baseline/formatter PASS; fast-forward to main 007c7bd confirmed. Formatted consumer rebuild and offline 1/1 PASS (4f413d43-4373-4100-8402-7f62a3dfe0fb). Tenth increment on verify/p03-rpc-submission: explicit SubmissionSession over existing Client and SubmissionTracker, exact chain gate, fresh caller-attested block and authorization before write, conservative delivery, matching acknowledged hash only, callback abandonment ownership. Scripted transport only, initial session cfa30c43-a4f6-494d-9020-bdc6c33bc27f PASS. Split simulation/submission CTest cases; added cancellation and malformed-chain tests. Final session eb077fe9-0ab1-40b1-82f5-e93eb296c5d3 PASS. Main Sepolia smoke baseline 48817592939 PASS; security 48817592941 FAIL solely provenance, all three diagnostics PASS. Hosted RPC submission 48819456668 baseline/formatter PASS at 0654644; main fast-forward and remote HEAD confirmed. Eleventh increment on verify/p03-rpc-observations: strict bounded codec projection, read-only ReconciliationSession queries exact signed hash receipt and original sender nonce at caller-selected canonical block, checks chain, receipt sender/hash/status and both block identities, returns passive observations only. Initial session de186e04-6e33-4a25-8a22-bce1687f46c1 PASS. Final session 880af51e-eea0-4c84-b745-81788d75b2a7 PASS; explicit installed codec package path avoids old HTTPS prefix. Main submission baseline 48819736618 PASS; security 48819736621 FAIL solely provenance, all three diagnostics PASS. Hosted observations 48821602077 baseline/formatter PASS at b285fdc; main fast-forward and remote HEAD confirmed. Twelfth increment on verify/p03-reconciliation-application: identity-checked applyReconciliation, explicit optional replacement observation, atomic tracker reconciliation with staged existing transition rules; numerical nonce comparison never permits retry. Initial session 69d51420-b1e8-43d0-a962-928fbda4a926 PASS. Final sequential session ccbc4322-dd25-4586-a642-5bc7fdb2254e PASS. Main observations baseline 48821832133 PASS; security 48821831988 FAIL solely provenance, three diagnostic jobs PASS. Hosted atomic application 48823481227 baseline/formatter PASS at 4db80fc; main fast-forward and remote HEAD confirmed. Thirteenth increment on verify/p03-recovery-record: versioned fixed-size RecoveryRecord of signed identity only with exact canonical bytes and explicit Keccak checksum, no approval/wire or dispatch authority. Initial neutral session 6bad2731-adfa-4b15-b7ce-e53c455eb29d PASS. Sequential installed/ASan/combined crypto session 49bc00fb-684b-4efe-baae-3db8954bf17d PASS. Hosted recovery record 48825090018 baseline/formatter PASS at e76924f; main fast-forward and remote HEAD confirmed. Fourteenth increment on verify/p03-journal-reservation: AttemptJournal contract and optional JournaledSubmissionSession, no RPC until explicit durable reservation success, terminal failure/unknown commit and no implicit release; scripted tests added. Initial start_process rejected: both shared process slots occupied by unrelated workloads. On resume, a slot became available; initial RPC build/test/graph session f6938a13-c43f-4d89-88c6-59c2cc7d7fa3 started. Main recovery record baseline 48825395039 PASS; security 48825392857 FAIL solely provenance, three diagnostic jobs PASS. Initial session PASS. Final sequential session 2dfb244a-5987-4504-9c17-14f251ffeeda PASS. Hosted journal run 48828010969 baseline/formatter PASS at 55a1b7b; main fast-forward and remote HEAD confirmed. Fifteenth increment on verify/p03-recovery-observation: RecoveryObservationSession owns passive decoded record identity and shares existing read-only observation engine; existing ReconciliationSession layout and public signatures retained. Standalone restart fixture has no signer or signed envelope. Initial RPC session fd5684e4-c6fe-4ba6-ae05-0cb5b51b0194 PASS. Final session 76822eb7-9aa6-4d86-a721-2b84049e8c08 PASS. Main journal baseline 48828315309 PASS; security 48828315687 FAIL solely provenance, all diagnostics PASS. Hosted restart 48830573139 baseline/formatter PASS at ad3142f; main fast-forward and remote HEAD confirmed. Sixteenth increment on verify/p03-linux-journal: opt-in LinuxJournal module/target, private directory descriptor, exclusive chain/sender/nonce reservation, file and directory fsync, bounded verified load, no automatic unlink or retry. Independent installed and CI journal profile added; initial session a75dbac2-45b0-4d85-8477-c78640a73c5e PASS. Final sequential session c306451a-eb81-43c6-981f-57e5107ea85c PASS. Main restart baseline 48830820117 PASS; security 48830820447 FAIL solely provenance, three diagnostics PASS. Hosted Linux journal run 48837558351 baseline/formatter/journal PASS at a336978; main fast-forward and exact remote HEAD confirmed. Seventeenth increment on verify/p03-journal-recovery-integration: combined actual Linux filesystem journal and scripted RPC fixture, subprocess SIGKILL after mock write dispatch, parent opens journal and reads receipt/nonce from passive record, duplicate rejected before RPC. Independent combined profile and installed consumer; no production changes. Initial session 358df4c3-3eed-41a4-a3b4-05666c01e759 PASS. Final sequential session 59eb4ecf-bad5-4aae-b162-9ad3cb9c7047 PASS. Main Linux journal baseline 48837889378 PASS; security 48837889320 FAIL solely provenance, three diagnostics PASS. Hosted combined restart run 48841808377 baseline/formatter/journal PASS at c6f2f36; main fast-forward and exact remote HEAD confirmed. Exit review recorded in P03_EXIT_REVIEW.md; isolated local-chain write/reorg integration remains unverified and blocks P03 acceptance. Checked standard paths for Anvil/Geth/evm; absent. No installation or network write authorized. P03 exit review delivered at f23dd24 (V0 diff check and main push). First P06 increment on verify/p06-notification-queue: owning bounded NotificationQueue in existing RpcCodec, 64 items / 1 MiB logical byte budget, FIFO, sticky terminal admission fault and no silent eviction; reuse subscription ID validation. Initial session 08e640d2-2b5a-4f31-98f0-70cccccebd46 PASS. Final sequential session ffcc4dbd-e7a3-4f1d-aa67-74951da1bd1d PASS. Hosted queue run 48844310001 baseline/formatter/journal PASS at 05097fa; main fast-forward and remote HEAD confirmed. Main baseline 48845298498 PASS; security 48845298425 FAIL solely provenance, three diagnostics PASS. Second P06 increment on verify/p06-event-position: Core-only default Events module/target, explicit chain/block/log identities and bounded in-memory continuity cursor, exact duplicate detection, gap/fork/conflicting-header sticky failure, explicit caller-attested retained ancestor rewind. Initial session 4e059046-794f-4f85-91f9-967782c5363c PASS after direct optional header fix. Final sequential session 754ffa0c-2e1a-4a71-8257-df84b3a5e4a6 PASS. Next: push verify/p06-event-position, hosted baseline/formatter/journal-RPC qualification and delivery; typed log parsing, replay and WSS orchestration remain open. Retain P03 gate. Process exit and simulated partial record are not power-loss fault-injection qualification. Durable journal and RPC receipt/nonce reconciliation remain open. No signing or broadcast. Main tracker baseline 48811138364 PASS; security 48811138391 FAIL solely provenance, all diagnostics PASS. Actual network or node simulation, submission integration and durable reconciliation remain open. No local policy change, system installation or bypass. Do not stage scripts/ci/__pycache__. Signer boundary and lifecycle orchestration follow. P06 also dependency-ready; prioritize P03 per canonical order. No live signing/submission, real-money operations, deployment or release without separate authorization.

## 2026-12-13 — Installed ERC-8021 interoperability bridge

V3 standalone installed-consumer integration; no SDK production or architecture manifest changes. Base revision 58700cbd1ec10733bfb028ea737464bc7084dc8e. New tests/consumer/base-attribution-interop CMake, C++ bridge, Node ESM runner and instructions. Four fixed shared-profile cases (compact, custom registry, compact 255-byte limit, structured with application/wallet/services/registry/single-key metadata), explicit four-byte prefix, malformed hex/truncation/wrong prefix/unknown-case rejection. The pinned Ox Attribution.ts API was read at bc7121d8daaefdb99dd572cdb6265a2dc21e2a33; no external source executed. node --check tests/consumer/base-attribution-interop/interop.mjs PASS. Fresh configure: cmake -S tests/consumer/base-attribution-interop -B build/p05-attribution-interop -G Ninja -DCMAKE_CXX_COMPILER=/opt/gcc-16.2.0/bin/g++ -DCMAKE_BUILD_TYPE=Debug -DCMAKE_CXX_FLAGS_DEBUG=-g1 -DCMAKE_BUILD_RPATH=/opt/gcc-16.2.0/lib64 -DCMAKE_PREFIX_PATH=<SDK root>/build/p09-gcc16-all-sanitizer-prefix '-DCMAKE_CXX_FLAGS=-fsanitize=address,undefined -fno-omit-frame-pointer' PASS; initial build failed due missing direct standard-library headers in new fixture (session 0342c7b4-e604-483e-b1e0-e30ccf6760b2). Added direct expected/vector includes; cmake --build build/p05-attribution-interop --parallel 1 PASS 4/4; ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build/p05-attribution-interop --output-on-failure --no-tests=error PASS 1/1 (0.05 s), session f2f4c865-ae0f-4990-8588-73de574f7ae1 exit 0. External CTest deliberately not registered without explicit approved Ox checkout and built module. Node 22 available; inspected npm cache has no Ox/viem/cbor-x entries. System libcbor runtime library present but not an independent ERC-8021 implementation; no new package installed or policy bypass. External runtime interoperability remains NOT VERIFIED. Next action: obtain approved pinned executable Ox entry and build provenance, run both CTests; P05 remains incomplete and P07/P08 dependency-blocked. Other independent eligible P09 platform qualification remains open.

## 2026-12-13 — P05 executable reference acceptance

V3 external installed-consumer integration at SDK base 7233f7170520874c4995d1df4df948f4abd60a03. Owner explicitly approved isolated test dependency retrieval/build; no system installation. git clone --no-checkout https://github.com/wevm/ox.git build/p05-ox-reference and git -C build/p05-ox-reference checkout --detach bc7121d8daaefdb99dd572cdb6265a2dc21e2a33 PASS (session 97d2ed2e-e666-475f-a5fc-8205bc2c819d exit 0, clean tracked source, Attribution.ts blob 0ecf04c6003b900a4a1aa2fde15093f7c39123fa). npm install --prefix build/p05-ox-toolchain --ignore-scripts --no-audit --no-fund --save-exact typescript@5.8.3 PASS (session f25d60c0-d403-47c3-8c95-7912649b0b63 exit 0, one package; package-lock integrity equals pinned Ox pnpm-lock entry). node --check tests/consumer/base-attribution-interop/build-reference.mjs and node tests/consumer/base-attribution-interop/build-reference.mjs build/p05-ox-reference build/p05-ox-toolchain PASS, 15 tracked runtime modules emitted, no source edits, no external runtime imports, no upstream lifecycle scripts. Reconfigure existing instrumented consumer: cmake -S tests/consumer/base-attribution-interop -B build/p05-attribution-interop -DONCHAIN_OX_CHECKOUT=<SDK root>/build/p05-ox-reference -DONCHAIN_OX_MODULE=<SDK root>/build/p05-ox-reference/interop-dist/src/erc8021/Attribution.js PASS; cmake --build build/p05-attribution-interop --parallel 1 PASS; ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build/p05-attribution-interop -V --no-tests=error PASS 2/2 (0.28 s), bridge 0.06 s, external 0.22 s, compact/custom/compact-limit/structured both directions 8/8, compact wire equality. SDK production/API/ABI unchanged; no controlled full-upstream Ox suite, exhaustive ERC conformance, leak qualification or trusted-key provenance claim. Existing public fee/finality/receipt and local nonzero fee evidence plus actual bounded external ERC-8021 satisfy P05 functional exit. 7/12 (58.3%); P07/P08 ready; P09 independent platform work open. Next dependency-ready increment P07: inspect existing transaction/contract/approval owners and pin current x402 protocol and exact payment scheme specifications before implementation. No real-money transaction or implicit financial action authorized. All independent production/release gates retained.

## 2026-12-13 — P07 canonical decimal raw-unit conversion

Active V3 increment at base 1cb396d4bed91ea896ee88f8f016ca5e382ae87e. P05 is delivered; P07 is dependency-ready and selected. Add UInt256::fromDecimal/toDecimal and DecimalError in existing Core (ADR-0073), no new module edge, dependency, object layout, network operation or approval authority. SDK-only exact conversion, not x402 protocol conformance. GCC 16.2 neutral configure (cmake -S . -B build/p09-gcc16-neutral), target build (cmake --build build/p09-gcc16-neutral --target onchain_core_tests --parallel 1), ctest --test-dir build/p09-gcc16-neutral -R '^core\\.' --output-on-failure --no-tests=error PASS 5/5, including maximum/overflow, malformed input, 256 low-byte vectors, 32 byte-position round trips and fixed decimal/hex golden values. Lexical architecture and pinned knowledge contract PASS. Formatter command clang-format-18 denied by restricted server policy; no formatter claim. Full neutral GCC build, all CTest and installation session 4cd0368d-a6f2-41b7-865c-84889ac2c6cb started; read its actual status before duplicating. Next: actual/negative graph on completed neutral tree, independent installed consumer and targeted instrumented Core regression, review diff, update evidence, commit/push if verified. P07 remains 0/1; overall 7/12 (58.3%). No other phase or release gate accepted.

Final increment verification: V3 additive Core API; base 1cb396d4bed91ea896ee88f8f016ca5e382ae87e. Existing neutral GCC 16.2 configure PASS (cmake -S . -B build/p09-gcc16-neutral), targeted Core build and CTest 5/5 PASS. Full cmake --build build/p09-gcc16-neutral --parallel 1 PASS 177/177; ctest --test-dir build/p09-gcc16-neutral --output-on-failure --no-tests=error PASS 64/64 (0.97 s); cmake --install build/p09-gcc16-neutral --prefix build/p09-gcc16-prefix PASS, session 4cd0368d-a6f2-41b7-865c-84889ac2c6cb exit 0. Lexical check (python3 scripts/check-architecture.py architecture.json), actual graph (python3 scripts/check-build-architecture.py architecture.json build/p09-gcc16-neutral --config Debug), and negative graph (python3 tests/architecture_negative.py build/p09-gcc16-neutral) PASS. Independent installed GCC consumer: cmake -S tests/consumer -B build/p09-gcc16-consumer; cmake --build build/p09-gcc16-consumer --target onchain_consumer --parallel 1; ctest --test-dir build/p09-gcc16-consumer -R '^installed\\.core$' --output-on-failure --no-tests=error PASS 1/1, session b6a2ffc6-4c80-4b5c-b32b-0189cb9ca333 exit 0. Clang 23 neutral instrumented Core: cmake -S . -B build/neutral-sanitizer; cmake --build build/neutral-sanitizer --target onchain_core_tests --parallel 1; ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build/neutral-sanitizer -R '^core\\.' --output-on-failure --no-tests=error PASS 5/5 (0.11 s). Pinned authority knowledge contract PASS. New source warning-free in observed builds; pre-existing attribution aggregate initializer warnings in full GCC build. Formatter restricted by server command policy; automated formatting, full optional-profile rebuild, full installed suite, leak-enabled diagnostics and other platforms NOT VERIFIED for this increment. No x402 conformance or phase acceptance claim.
Next eligible P07 slice: versioned passive payment requirements validation against the pinned x402 v2 core specification and exact EVM scheme. Observed x402-foundation/x402 main SHA 5a7491165101cfeb52125fed3e7dd364978ed236; GitHub file excerpts retrieved at that exact ref (core spec blob 7f324a6d9af1a2403387dc64e65ad9555d2dd1fc; EVM exact scheme blob cda2ed42b0169e8db05969c193a8012f74fb0b20). Read complete applicable protocol sections before implementation; do not infer full support from excerpts. P07 remains 0/1 and overall 7/12 (58.3%).

## 2026-12-13 — P07 x402 exact requirement validation

V3 additive default X402 module at SDK base d2c0b91ac1a5f22300041adad87913285ddc51ab; pinned x402 core and EIP-3009 exact EVM reference 5a7491165101cfeb52125fed3e7dd364978ed236. New module imports only Core; CMake target/export, consumer and architecture manifest wired. GCC 16.2 configure (cmake -S . -B build/p09-gcc16-neutral) PASS; initial targeted build compiled library but failed at test due missing direct <array> for imported defaulted equality; added direct header and reran affected build. cmake --build build/p09-gcc16-neutral --target onchain_x402_tests --parallel 1 and ctest --test-dir build/p09-gcc16-neutral -R '^payment\\.x402\\.' --output-on-failure --no-tests=error PASS 4/4. Full build --parallel 1 and ctest --test-dir build/p09-gcc16-neutral --output-on-failure --no-tests=error PASS 68/68 (1.03 s). Lexical (python3 scripts/check-architecture.py architecture.json), actual (python3 scripts/check-build-architecture.py architecture.json build/p09-gcc16-neutral --config Debug), negative (python3 tests/architecture_negative.py build/p09-gcc16-neutral) PASS. Installation (cmake --install build/p09-gcc16-neutral --prefix build/p09-gcc16-prefix), independent consumer configure (cmake -S tests/consumer -B build/p09-gcc16-consumer), cmake --build build/p09-gcc16-consumer --target onchain_x402_consumer --parallel 1 and ctest --test-dir build/p09-gcc16-consumer -R '^installed\\.payment\\.x402\\.' --output-on-failure --no-tests=error PASS 4/4. Clang 23 targeted ASan/UBSan: cmake -S . -B build/neutral-sanitizer; cmake --build build/neutral-sanitizer --target onchain_x402_tests --parallel 1; ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build/neutral-sanitizer -R '^payment\\.x402\\.' --output-on-failure --no-tests=error PASS 4/4 (0.03 s). No new dependency, network write, signature, or settlement. Full instrumented/optional profile rebuild and full independent installed suite not run; leak-enabled diagnostics and formatter not verified.
Next eligible slice: bounded JSON PaymentRequired wire projection, explicitly reject duplicate keys, unsupported extensions and unknown semantics; reuse existing approved JSON dependency boundary if appropriate and preserve provider-neutral X402 module. Independently verify against pinned x402 schema. No actual payment, signing or settlement. P07 remains 0/1; overall 7/12 (58.3%).

## 2026-12-13 — P07 shared JSON and PaymentRequired wire validation

V3 active increment at SDK base 3f3e422eceefb94b88f2abbc7d3c193a1798d6a5 (ADR-0075). Extract existing bounded Boost.JSON 1.83.0 parser into onchain.encoding.json; keep RpcCodec public interface and error classification. Add onchain.payment.x402.json PaymentRequired projection with one exact EIP-3009 option, bounded complete JSON, closed field set, no nonempty extensions; existing X402 policy reused. Both new components presently in the experimental RPC build/export profile; no new provider or system install. Pinned x402 section 5.1 reviewed at 5a7491165101cfeb52125fed3e7dd364978ed236. Clang 23 p02-rpc targeted codec build and ctest -R '^rpc\\.codec\\.' PASS 10/10 (session 51a3e015-e8f5-4da1-b3ee-6ecb9b65a9f7 exit 0); Clang targeted X402 JSON build and ctest -R '^payment\\.x402\\.json\\.' PASS 3/3. Full Clang RPC build + full CTest + actual/negative graph still running in session d76a28c9-4411-4a6d-8d02-6f664ed4be89; targeted Clang RPC/X402 ASan/UBSan session 4f80bb10-a981-4fc4-b706-5aa56d992483 started, leaks disabled. Poll actual outcomes before making claims. GCC 16.2 neutral reconfigure/full build/CTest 68/68 and actual graph PASS; local installation and independent ordinary consumer X402 4/4 PASS with explicit absence checks for Json and X402Json. Lexical graph, pinned knowledge contract, git diff --check PASS. Next verify full RPC build, install to build/p02-rpc-prefix, independent installed RPC/X402Json consumer and final source review, record actual outcomes before commit/push. No x402 signature or settlement, no complete P07 acceptance. Overall 7/12 (58.3%).

Targeted Clang 23 ASan/UBSan RPC and X402Json build 38/38, CTest 13/13 (0.54 s) PASS, session 4f80bb10-a981-4fc4-b706-5aa56d992483 exit 0. Review confirms moved Handler/error classifier code identical modulo provider namespace alias and RPC serializer/public definitions unchanged byte-for-byte. GCC 16.2 combined-profile targeted RPC/X402Json build/CTest session 18c800a4-cc79-488f-b38a-e9a7ea4c5d5a started; no full combined-profile claim. Added independent X402Json-only installed consumer source; execute after RPC installation. Full Clang RPC session still active.

GCC 16.2 combined-profile targeted RPC/X402Json build 41/41 and CTest 13/13 (0.25 s) PASS, session 18c800a4-cc79-488f-b38a-e9a7ea4c5d5a exit 0. Clang RPC production libraries linked and installed to build/p02-rpc-prefix; standalone X402Json-only consumer configure PASS. Installed consumer verification session 2e0ce8c8-d729-4f6d-9793-cfd1e3c5cdef started; inspect actual exit status. Full Clang RPC suite remains active; no claim before completion.

Full Clang 23 RPC profile: cmake -S . -B build/p02-rpc; cmake --build build/p02-rpc --parallel 1; ctest --test-dir build/p02-rpc --output-on-failure --no-tests=error PASS 104/104 (2.55 s); python3 scripts/check-build-architecture.py architecture.json build/p02-rpc --config Debug --profile rpc and python3 tests/architecture_negative.py build/p02-rpc --profile rpc PASS, session d76a28c9-4411-4a6d-8d02-6f664ed4be89 exit 0. Pre-existing attribution aggregate initializer warning observed, no new source warning recorded. Installed X402Json-only 3/3 and installed RPC/X402Json 13/13 PASS. No system install.
Explicit RPC/JSON provider missing-prefix and disabled-profile negative checks PASS after correcting first-target diagnostic assumption. Full bounded increment verification complete; see VERIFICATION.md. Next P07: passive canonical Base64 codec and HTTP PaymentRequired header decoding with pinned HTTP transport spec at 5a7491165101cfeb52125fed3e7dd364978ed236 (specs/transports-v2/http.md). Existing message Transport returns only body bytes, and HTTPS classifies non-2xx as rejection; do not silently repurpose it for HTTP 402. Establish an explicit HTTP status/header contract in a separately reviewed slice. P07 stays 0/1, overall 7/12 (58.3%). No actual payment or release qualification.

## 2026-12-13 — P07 canonical Base64 and passive HTTP 402 header projection

V3 additive Base64 and X402Http at SDK base 3885327befbc6e5bf21d14d6f7b67e7ee4e78778. References RFC 4648 and pinned x402 HTTP spec 5a7491165101cfeb52125fed3e7dd364978ed236. Default Base64 has no third-party dependencies; X402Http is opt-in via existing JSON provider profile. Strict canonical padded standard alphabet, size budgets, case-insensitive HTTP field matching, duplicate rejection, caller-provided parsed status/headers. Existing message Transport unchanged. GCC 16.2 neutral configure (cmake -S . -B build/p09-gcc16-neutral), full build (cmake --build build/p09-gcc16-neutral --parallel 1), ctest --test-dir build/p09-gcc16-neutral --output-on-failure --no-tests=error PASS 71/71; actual graph (python3 scripts/check-build-architecture.py architecture.json build/p09-gcc16-neutral --config Debug), negative graph (python3 tests/architecture_negative.py build/p09-gcc16-neutral), local install (cmake --install build/p09-gcc16-neutral --prefix build/p09-gcc16-prefix), independent ordinary consumer configure/build (cmake -S tests/consumer -B build/p09-gcc16-consumer; cmake --build build/p09-gcc16-consumer --target onchain_base64_consumer --parallel 1) and ctest --test-dir build/p09-gcc16-consumer -R '^installed\\.base64\\.' --output-on-failure --no-tests=error PASS 3/3; session 4ddb21df-6158-470f-b371-9a6bb09aa13f exit 0. Clang 23 RPC profile configure (cmake -S . -B build/p02-rpc), full build (cmake --build build/p02-rpc --parallel 1), ctest --test-dir build/p02-rpc --output-on-failure --no-tests=error PASS 110/110; actual graph (python3 scripts/check-build-architecture.py architecture.json build/p02-rpc --config Debug --profile rpc) and negative (python3 tests/architecture_negative.py build/p02-rpc --profile rpc) PASS. Local install (cmake --install build/p02-rpc --prefix build/p02-rpc-prefix), standalone X402Http-only consumer configure with Clang 23, Ninja Debug, explicit installed package and Boost prefix /usr, cmake --build build/p07-x402-http-consumer --parallel 1 and ctest --test-dir build/p07-x402-http-consumer --output-on-failure --no-tests=error PASS 3/3; session 0a170e02-9817-4476-8f29-48c85fd31407 exit 0. Clang instrumented configure (cmake -S . -B build/p03-rpc-sanitizer), target build (cmake --build build/p03-rpc-sanitizer --target onchain_base64_tests onchain_x402_http_tests --parallel 1), ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build/p03-rpc-sanitizer -R '^(base64\\.|payment\\.x402\\.http\\.)' --output-on-failure --no-tests=error PASS 6/6; session 2891af0f-9c4e-4a58-87d0-aafd6282fe34 exit 0. GCC combined-profile configure (cmake -S . -B build/p09-gcc16-combined), target build (cmake --build build/p09-gcc16-combined --target onchain_base64_tests onchain_x402_http_tests --parallel 1), ctest --test-dir build/p09-gcc16-combined -R '^(base64\\.|payment\\.x402\\.http\\.)' --output-on-failure --no-tests=error PASS 6/6; session c6b791a4-15ef-4efd-9778-035ee51a9bee exit 0. RPC profile negative, lexical graph, pinned knowledge contract and diff check PASS. Full combined profile, complete installed suites, automated formatter, leak-enabled diagnostics and non-Linux targets not verified in this increment. No raw HTTP parser, HTTP network adapter, signing, settlement or production acceptance.
Next eligible increment: explicitly model bounded HTTP response status/headers and a provider-neutral HTTP exchange contract separate from existing JSON-RPC body-only Transport; assess reuse of HTTPS adapter without changing its existing semantics. Preserve duplicate field occurrences, cancellation, deadlines and delivery evidence. No real payment or signing. P07 remains 0/1; overall 7/12 (58.3%).

## 2026-12-13 — P07 independent HTTP exchange contract

V3 additive HTTP module and package component at SDK base 9b7cc350b15c9ee195f2854994778f34f4ab5de8. Provider-neutral owning GET/POST request and final response, separate from body-only Transport; preserve status and individual initial header occurrences. Existing RPC/HTTPS implementation unchanged. Initial GCC and Clang builds failed because the implementation lacked a direct chrono header for time-point comparison (sessions 69f0463f-e344-41fe-a9dd-eb67b3bb7fe5 and ad990e63-b1b0-4453-a6e3-140738ccd09b, exit 1); corrected direct standard headers and reran builds. GCC 16.2 neutral configure (cmake -S . -B build/p09-gcc16-neutral), full build (cmake --build build/p09-gcc16-neutral --parallel 1), ctest --test-dir build/p09-gcc16-neutral --output-on-failure --no-tests=error PASS 75/75; actual graph (python3 scripts/check-build-architecture.py architecture.json build/p09-gcc16-neutral --config Debug) and negative graph (python3 tests/architecture_negative.py build/p09-gcc16-neutral) PASS. Local install (cmake --install build/p09-gcc16-neutral --prefix build/p09-gcc16-prefix), ordinary consumer configure/build (cmake -S tests/consumer -B build/p09-gcc16-consumer; cmake --build build/p09-gcc16-consumer --target onchain_http_consumer --parallel 1) and ctest --test-dir build/p09-gcc16-consumer -R '^installed\\.transport\\.http\\.' --output-on-failure --no-tests=error PASS 4/4, session 82151763-4e96-4242-b9fb-429c0c0b6627 exit 0. Clang instrumented configure (cmake -S . -B build/p03-rpc-sanitizer), target build (cmake --build build/p03-rpc-sanitizer --target onchain_http_tests --parallel 1), ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build/p03-rpc-sanitizer -R '^transport\\.http\\.' --output-on-failure --no-tests=error PASS 4/4, session 8340db4f-8caf-4568-bc4d-92b4e97d6543 exit 0. Clang 23 RPC configure (cmake -S . -B build/p02-rpc), full build (cmake --build build/p02-rpc --parallel 1), ctest --test-dir build/p02-rpc --output-on-failure --no-tests=error PASS 114/114; actual graph (python3 scripts/check-build-architecture.py architecture.json build/p02-rpc --config Debug --profile rpc) and negative graph (python3 tests/architecture_negative.py build/p02-rpc --profile rpc) PASS, session 58d0f047-4177-47c6-acaf-bf66522972d2 exit 0. Lexical graph, pinned knowledge contract and diff check PASS. No concrete HTTP network adapter or x402 bridge, no live network verification or payment. Complete combined optional profile, full installed suite, formatter, leak-enabled sanitizer and non-Linux platform verification not performed.
Next eligible increment: integrate a bounded HTTP response-to-X402Http projection preserving initial header duplicates, and review shared TLS/I/O ownership before implementing an optional concrete HTTPS adapter. Preserve RPC semantics. P07 remains 0/1; overall 7/12 (58.3%). No real payment, signature or settlement.

## 2026-12-13 — P07 typed HTTP response-to-x402 bridge

Clang 23 full RPC 115/115; installed X402Http-only 4/4; actual/negative and lexical architecture, pinned knowledge and missing-prefix rejection PASS. See exact commands and session evidence in VERIFICATION.md. GCC 16.2 combined-profile configure (cmake -S . -B build/p09-gcc16-combined), targeted build (cmake --build build/p09-gcc16-combined --target onchain_x402_http_tests --parallel 1), ctest --test-dir build/p09-gcc16-combined -R '^payment\\.x402\\.http\\.' --output-on-failure --no-tests=error PASS 4/4. Clang 23 instrumented configure (cmake -S . -B build/p03-rpc-sanitizer), targeted build (cmake --build build/p03-rpc-sanitizer --target onchain_x402_http_tests --parallel 1), ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build/p03-rpc-sanitizer -R '^payment\\.x402\\.http\\.' --output-on-failure --no-tests=error PASS 4/4; sequential session cea17d9f-cff2-47f1-a836-36945af05535 exit 0. Full neutral and full combined profile, formatter, leak-enabled sanitizer and non-Linux platform verification not rerun in this increment. No new concrete network adapter, authenticated network traffic, signature or payment.
Next eligible increment: extract reusable private HTTPS exchange machinery under the existing optional provider, preserving RPC public API and completion semantics; add separate concrete HTTP adapter retaining initial response fields and status. ADR-0078 records the design review and local fixture requirements. P07 remains 0/1; overall 7/12 (58.3%). No production or payment acceptance.

## 2026-12-13 — P07 shared HTTPS engine and HTTP adapter (active)

Base 62ab47292438a2ce82e7373a921e23072f260a97, ADR-0079. Implemented but not yet verified: same optional Https provider, shared private Exchange/Engine with typed operation variant, additive HttpsOrigin and HttpsHttpTransport. Retain RPC fixed POST and body-only/status mapping; HTTP final status/fields/body, strict explicit-length/bodyless framing, 32 KiB raw header cap, no transfer codings or trailers. Provider groups repeated names but preserves occurrences and same-name order. Added local HTTPS fixture cases http-status, http-rejections and http-controls. Lexical architecture, pinned knowledge contract and diff check PASS. Initially unable to start build due to two other active sessions; did not interrupt them. Clang HTTPS+RPC targeted configure PASS; session 51f33dbd-53be-4b78-8c34-19fd391e3f8b running: cmake -S . -B build/p02-https && cmake --build build/p02-https --target onchain_https_tests onchain_rpc_https_tests --parallel 1 && ctest --test-dir build/p02-https -R '^(https\\.|rpc\\.https\\.)' --output-on-failure --no-tests=error. Poll actual outcome, repair causal failures, verify affected graph and installed consumer, record evidence before staging/pushing. No production release or payment. P07 0/1; overall 7/12 (58.3%).

Clang 23 targeted HTTPS/RPC 14/14 PASS (session 51f33dbd-53be-4b78-8c34-19fd391e3f8b exit 0); GCC 16.2 full HTTPS-only 84/84, actual and negative graph PASS. Full Clang combined graph unavailable due missing scans in targeted tree. GCC 16.2 installed Https-only consumer configure/build succeeded but first run 0/9 failed at loader startup because the local build lacked GCC 16.2 runtime RPATH (GLIBCXX_3.4.35 not found; session caf24752-04dc-4de4-85a0-8bf77d562633 exit 8). Existing GCC neutral cache uses /opt/gcc-16.2.0/lib64; corrected only this consumer build with `cmake -S tests/consumer/https -B build/p07-gcc16-https-consumer -DCMAKE_BUILD_RPATH=/opt/gcc-16.2.0/lib64`, `cmake --build build/p07-gcc16-https-consumer --parallel 1`, `ctest --test-dir build/p07-gcc16-https-consumer --output-on-failure --no-tests=error` PASS 9/9 (12.20 s). Restored neutral configuration using `cmake -S . -B build/p09-gcc16-neutral -DONCHAIN_ENABLE_EXPERIMENTAL_HTTPS=OFF -DONCHAIN_HTTPS_BOOST_PREFIX= -DONCHAIN_HTTPS_OPENSSL_PREFIX=` PASS. Session 28b594e9-3386-4511-8095-5ad28dde0058 exit 0. No source workaround or system runtime changes. Full Clang combined suite/graph, ASan/UBSan and leak-enabled tests of changed HTTPS engine, new adapter DNS-specific fixture, formatter, non-Linux qualification, and end-to-end TLS-to-X402 decoding not verified in this increment. No public traffic, signer, payment or production qualification.
Next eligible increment: local authenticated TLS-to-X402Http fixture exercising the pinned PaymentRequired example and duplicate-header rejection end-to-end; targeted sanitizer and independent full-profile verification as resources permit, then explicit EIP-3009 authorization preparation/approval without real payment. P07 remains 0/1; overall 7/12 (58.3%).

## 2026-12-13 — P07 local TLS-to-x402 projection qualification (active)

Base a908a14a1ebdc98bf56b2f64b0de47a5bc6d2763; ADR-0080. Added combined optional profile and installed consumer tests using shared pinned offline PaymentRequired example and existing loopback TLS fixture. No production code changed. Positive numeric and resolved-localhost route, owned response after teardown, negative duplicate/missing header, wrong status, amount ceiling and wrong TLS identity. Lexical graph and diff check PASS. Full Clang RPC+HTTPS build/CTest, actual/negative graph and installed consumer session 340b1c4f-3654-45d1-a508-6fa861fcb591 active; temporarily enabled HTTPS in build/p02-rpc. Clang ASan/UBSan targeted HTTPS/RPC/X402 tests session fc8a043e-14e2-485d-a746-ca4a686ad249 active; temporarily enabled HTTPS in build/p03-rpc-sanitizer; command restores sanitizer RPC-only config after tests. Poll final outcomes, fix any causal failure, restore normal RPC-only cache after installed verification, record results and commit/push verified increment. No real payment; P07 0/1, overall 7/12.

V3 integration tests and installed consumer, base a908a14a1ebdc98bf56b2f64b0de47a5bc6d2763. No production implementation changes. Shared pinned PaymentRequired fixture, local numeric and resolved-localhost TLS, duplicate/missing header and policy rejection, wrong hostname before write, response ownership after teardown. Clang 23 RPC+HTTPS configure (cmake -S . -B build/p02-rpc -DONCHAIN_ENABLE_EXPERIMENTAL_HTTPS=ON -DONCHAIN_HTTPS_BOOST_PREFIX=/usr -DONCHAIN_HTTPS_OPENSSL_PREFIX=/usr), full build (cmake --build build/p02-rpc --parallel 1), ctest --test-dir build/p02-rpc --output-on-failure --no-tests=error PASS 132/132; actual graph (python3 scripts/check-build-architecture.py architecture.json build/p02-rpc --config Debug --profile rpc --profile https --profile rpc_https) and negative graph (python3 tests/architecture_negative.py build/p02-rpc --profile rpc --profile https --profile rpc_https) PASS. Install to build/p07-x402-https-prefix and independent consumer configure using tests/consumer/x402-https, build/p07-x402-https-consumer, Ninja Debug Clang 23 and explicit Boost.JSON, HTTPS Boost/OpenSSL prefixes /usr; cmake --build build/p07-x402-https-consumer --parallel 1; ctest --test-dir build/p07-x402-https-consumer --output-on-failure --no-tests=error PASS 3/3, session 340b1c4f-3654-45d1-a508-6fa861fcb591 exit 0. Clang 23 instrumented build/p03-rpc-sanitizer temporarily enabled HTTPS with same explicit prefixes; cmake --build build/p03-rpc-sanitizer --target onchain_https_tests onchain_rpc_https_tests onchain_x402_https_tests onchain_x402_http_tests --parallel 1; ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build/p03-rpc-sanitizer -R '^(https\\.|rpc\\.https\\.|payment\\.x402\\.(https|http)\\.)' --output-on-failure --no-tests=error PASS 21/21 (22.24 s), session fc8a043e-14e2-485d-a746-ca4a686ad249 exit 0. Both build caches restored to RPC-only (HTTPS OFF, explicit HTTPS prefixes cleared). Lexical graph, pinned knowledge contract, diff check PASS. GCC integration fixture, full all-optional profile, leak-enabled/TSan diagnostics and non-Linux qualification not run; no production origin/resource binding, deployed token verification, signature, facilitator, payment or release acceptance.
Next eligible increment: design and implement passive EIP-3009 authorization preparation with explicit independently supplied payer, nonce, validity and policy constraints; review existing EIP-712 and signer boundaries first. No real payment, implicit signing or settlement. P07 remains 0/1; overall 7/12 (58.3%).

## 2026-12-13 — P07 passive EIP-3009 preparation

Base d296dcee57f3d6c2e0c9df000a139a64127506fc. ADR-0081. GCC 16.2 neutral full build and CTest 78/78; actual and negative graph checks PASS; installed authorization consumer 3/3, session 2948164a-fbde-4315-9629-c9d0b8d81f66 exit 0. Clang 23 ASan/UBSan targeted authorization 3/3, session 6f01fe04-e503-4cb4-b9fd-9b852da7be40 exit 0 (detect_leaks=0). Lexical graph, pinned knowledge contract and diff check PASS. Exact commands: cmake -S . -B build/p09-gcc16-neutral; cmake --build build/p09-gcc16-neutral --parallel 1; ctest --test-dir build/p09-gcc16-neutral --output-on-failure --no-tests=error; python3 scripts/check-build-architecture.py architecture.json build/p09-gcc16-neutral --config Debug; python3 tests/architecture_negative.py build/p09-gcc16-neutral; cmake --install build/p09-gcc16-neutral --prefix build/p09-gcc16-prefix; cmake -S tests/consumer -B build/p09-gcc16-consumer; cmake --build build/p09-gcc16-consumer --target onchain_x402_authorization_consumer --parallel 1; ctest --test-dir build/p09-gcc16-consumer -R '^installed\.payment\.x402\.authorization\.' --output-on-failure --no-tests=error. Sanitizer: cmake -S . -B build/p03-rpc-sanitizer; cmake --build build/p03-rpc-sanitizer --target onchain_x402_authorization_tests --parallel 1; ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build/p03-rpc-sanitizer -R '^payment\.x402\.authorization\.' --output-on-failure --no-tests=error. Full optional profiles, formatter, leak-enabled/TSan and non-Linux not verified. No digest, signing, approval, nonce uniqueness or chain observation established.
Next eligible increment: independently verify the pinned EIP-712 typed-data reference and implement provider-neutral digest preparation for the exact authorization profile, without signing or payment; preserve distinct transaction signer contracts. P07 remains 0/1; overall 7/12 (58.3%).

## 2026-12-13 — P07 passive authorization digest

V3 additive default module and component at base facf922834173ccb5270c6d4e6813548160405cd. No signer, approval or payment. Independent synthetic vector checked against the existing EthashKeccak provider; Python Crypto package unavailable, so a standalone reference Keccak-f calculation in the local analysis environment was checked against known empty/abc and ERC-3009 domain/transfer type hashes. No package installed and no reference implementation added to SDK. GCC 16.2 neutral configure/build (cmake -S . -B build/p09-gcc16-neutral; cmake --build build/p09-gcc16-neutral --parallel 1), ctest --test-dir build/p09-gcc16-neutral --output-on-failure --no-tests=error PASS 80/80; actual graph (python3 scripts/check-build-architecture.py architecture.json build/p09-gcc16-neutral --config Debug) and negative graph (python3 tests/architecture_negative.py build/p09-gcc16-neutral) PASS. Install to build/p09-gcc16-prefix, cmake -S tests/consumer -B build/p09-gcc16-consumer; cmake --build build/p09-gcc16-consumer --target onchain_x402_digest_consumer --parallel 1; ctest --test-dir build/p09-gcc16-consumer -R '^installed\\.payment\\.x402\\.digest\\.' --output-on-failure --no-tests=error PASS 2/2; session d153aa61-3a9b-42e8-9dde-11f5037e8ebd exit 0. Temporarily enabled Keccak in same neutral tree (cmake -S . -B build/p09-gcc16-neutral -DONCHAIN_ENABLE_EXPERIMENTAL_KECCAK=ON -DONCHAIN_KECCAK_PREFIX=/opt/genyleap/onchain-base-sdk/build/ethash-v1.1.0-prefix); full build and CTest PASS 82/82, actual/negative graph with --profile keccak PASS, install to build/p07-digest-keccak-prefix and independent tests/consumer/keccak configure with GCC 16.2, explicit provider prefix and local GCC runtime RPATH, build target onchain_x402_digest_keccak_consumer and ctest --test-dir build/p07-digest-keccak-consumer -R '^installed\\.payment\\.x402\\.digest\\.keccak$' --output-on-failure --no-tests=error PASS 1/1. Restored neutral Keccak OFF and prefix cleared, session 1fb5dadc-67da-445c-8a79-9fc688abbc17 exit 0. Clang 23 RPC sanitizer tree temporarily enabled Keccak with same prefix, cmake --build build/p03-rpc-sanitizer --target onchain_x402_digest_tests onchain_x402_digest_keccak_tests --parallel 1; ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build/p03-rpc-sanitizer -R '^payment\\.x402\\.digest\\.' --output-on-failure --no-tests=error PASS 3/3, Keccak OFF and prefix cleared afterward; session 5f2b293a-afc6-4f86-81c2-4bd45507a394 exit 0. Lexical graph, pinned knowledge contract and diff check PASS. Full combined optional suite, full installed suites, formatter, leak-enabled and TSan tests, non-Linux qualification not verified. Digest does not bind resource identity or independent policy, and is not approval or evidence of current deployed domain/nonce state. No real payment or signing.
Next eligible increment: design an explicit caller-attested approval and current-policy/time revalidation boundary that binds the immutable authorization, resource and digest to independent chain/domain/nonce evidence. Keep transaction signer separate; no live signing or settlement. P07 remains 0/1; overall 7/12 (58.3%).

## 2026-12-13 — P07 explicit local authorization review and approval

V3 additive default module/component at base 70d08bfb7625b9fc0c2fa7e8bbf29dc471c69645. GCC 16.2 neutral configure/build: cmake -S . -B build/p09-gcc16-neutral; cmake --build build/p09-gcc16-neutral --parallel 1; ctest --test-dir build/p09-gcc16-neutral --output-on-failure --no-tests=error PASS 83/83. Actual graph (python3 scripts/check-build-architecture.py architecture.json build/p09-gcc16-neutral --config Debug) and negative graph (python3 tests/architecture_negative.py build/p09-gcc16-neutral) PASS. Install (cmake --install build/p09-gcc16-neutral --prefix build/p09-gcc16-prefix), independent existing consumer configure (cmake -S tests/consumer -B build/p09-gcc16-consumer), build target onchain_x402_approval_consumer with --parallel 1; ctest --test-dir build/p09-gcc16-consumer -R '^installed\\.payment\\.x402\\.approval\\.' --output-on-failure --no-tests=error PASS 3/3, session 437056de-066e-44a1-b6ef-cd55b67dd413 exit 0. Clang 23 RPC sanitizer configure cmake -S . -B build/p03-rpc-sanitizer, build target onchain_x402_approval_tests --parallel 1; ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build/p03-rpc-sanitizer -R '^payment\\.x402\\.approval\\.' --output-on-failure --no-tests=error PASS 3/3, session d19e2b2b-dc52-4c7f-83e0-31b9e63cbfcb exit 0. Lexical architecture, pinned knowledge contract and diff check PASS. Synthetic provider tests exercise contract only, not actual crypto; real Keccak digest verified in prior increment. No live chain evidence, human identity authentication, signer, or payment. Full optional profile, real-provider approval integration, formatter, leak-enabled/TSan and non-Linux qualification not run.
Next eligible increment: independently qualify the approval boundary with actual existing Keccak provider and pinned offline synthetic fixture; review separate typed-data signer boundary and current evidence requirements without live signing, payment or settlement. P07 remains 0/1; overall 7/12 (58.3%).

## 2026-12-13 — P07 real-provider authorization approval qualification

V3 integration-only change at base 68a4b562a4d455c7f88c70d8b551166cfca77176. No production API or implementation change. Reuse synthetic digest vector from ADR-0082 and existing EthashKeccak provider; test review, explicit approval, current policy, two resources with identical EIP-712 digest, mismatched deployed domain, changed nonce status and backdate expiry. GCC 16.2 neutral tree temporarily enabled Keccak: cmake -S . -B build/p09-gcc16-neutral -DONCHAIN_ENABLE_EXPERIMENTAL_KECCAK=ON -DONCHAIN_KECCAK_PREFIX=/opt/genyleap/onchain-base-sdk/build/ethash-v1.1.0-prefix; cmake --build build/p09-gcc16-neutral --parallel 1; ctest --test-dir build/p09-gcc16-neutral --output-on-failure --no-tests=error PASS 86/86; actual graph (python3 scripts/check-build-architecture.py architecture.json build/p09-gcc16-neutral --config Debug --profile keccak) and negative graph (python3 tests/architecture_negative.py build/p09-gcc16-neutral --profile keccak) PASS; cmake --install build/p09-gcc16-neutral --prefix build/p07-digest-keccak-prefix PASS. Initial complete installed consumer build exposed an existing missing Transaction and TransactionSigning link edge in the legacy Keccak test (session 31393bbe-9372-46b8-bdee-7617cab44de7 exit 1). Corrected consumer's target dependencies to match its imports and existing in-tree target; cmake -S tests/consumer/keccak -B build/p07-digest-keccak-consumer; cmake --build build/p07-digest-keccak-consumer --parallel 1; ctest --test-dir build/p07-digest-keccak-consumer --output-on-failure --no-tests=error PASS 3/3; restored neutral configuration with Keccak OFF and prefix cleared, session 8e85cb81-a7a9-4302-901d-211cb91e3842 exit 0. Clang 23 RPC sanitizer temporarily enabled same Keccak prefix, cmake --build build/p03-rpc-sanitizer --target onchain_x402_digest_keccak_tests onchain_x402_approval_tests --parallel 1; ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build/p03-rpc-sanitizer -R '^(payment\\.x402\\.approval\\.|payment\\.x402\\.digest\\.keccak$)' --output-on-failure --no-tests=error PASS 5/5; restored Keccak OFF, session 5ace2efe-d6ac-4832-8af4-51ef40ecf71b exit 0. Lexical architecture, pinned knowledge contract and diff check PASS. Full optional profiles, leak-enabled/TSan, formatter and non-Linux qualification not run. No signature verification implementation, live chain evidence, key custody, signing or payment.
Next eligible increment: separate passive verification of caller-supplied typed-data EOA signatures using existing canonical Signature and RecoveryProvider/recoverAddress, preserving exact approved review and independent current-policy/observation checks; no actual signing or settlement. ADR-0084 records the boundary. P07 remains 0/1; overall 7/12 (58.3%).

## 2026-12-13 — P07 passive typed-data signature verification

V3 additive default component at base 506b75f0dc7ead837a17980d4246ba857ed667c0. GCC 16.2 neutral configure/build: cmake -S . -B build/p09-gcc16-neutral; cmake --build build/p09-gcc16-neutral --parallel 1; ctest --test-dir build/p09-gcc16-neutral --output-on-failure --no-tests=error PASS 84/84. Actual graph (python3 scripts/check-build-architecture.py architecture.json build/p09-gcc16-neutral --config Debug), negative graph (python3 tests/architecture_negative.py build/p09-gcc16-neutral) and lexical graph PASS. Install to build/p09-gcc16-prefix; cmake -S tests/consumer -B build/p09-gcc16-consumer; cmake --build build/p09-gcc16-consumer --target onchain_x402_approval_consumer --parallel 1; ctest --test-dir build/p09-gcc16-consumer -R '^installed\.payment\.x402\.approval\.' --output-on-failure --no-tests=error PASS 4/4; session 5f4848d9-86b6-4740-999a-2e8a2bb782d1 exit 0. Clang 23 RPC sanitizer configure/build: cmake -S . -B build/p03-rpc-sanitizer; cmake --build build/p03-rpc-sanitizer --target onchain_x402_approval_tests --parallel 1; ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build/p03-rpc-sanitizer -R '^payment\.x402\.approval\.' --output-on-failure --no-tests=error PASS 4/4; session c41cc549-5a76-4dfd-8665-d74eb77da5a7 exit 0. Synthetic provider checks only; real-provider end-to-end verification of the supplied typed-data signature, full optional profiles, formatter, leak-enabled/TSan and non-Linux qualification not run. No signer invocation, key material, live chain observation, payment or settlement.
Next eligible increment: independently qualify verification against an offline externally supplied EOA test vector using existing concrete Keccak and recovery providers. Keep live signing and settlement outside the development fixture. P07 remains 0/1; overall 7/12 (58.3%).

## 2026-12-13 — P07 real-provider signature verification qualification

V3 optional integration-only change at base 1fd7cff6f1cca940c93e3ee296b9b059c042b90a. Independent offline fixture generated in the local analysis environment using a standalone Keccak-f reference checked against empty/abc and the previous ADR-0082 domain/digest values, plus installed Python cryptography ECDSA with an ephemeral disposable secp256k1 key. ECDSA verification and normalized parity independently checked; no private key exported or retained, no live signing, network, deployed token or payment. Fixture has fictional token and recipient, expired Unix timestamps. Only public test constants are committed. Existing EthashKeccak and Secp256k1Recovery verify the approved digest; wrong parity, changed amount, resource, nonce observation and stale observation reject. No production API or implementation change. GCC 16.2 full neutral tree temporarily configured with ONCHAIN_ENABLE_EXPERIMENTAL_KECCAK=ON, ONCHAIN_KECCAK_PREFIX=/opt/genyleap/onchain-base-sdk/build/ethash-v1.1.0-prefix, ONCHAIN_ENABLE_EXPERIMENTAL_SECP256K1=ON, ONCHAIN_SECP_PREFIX=/opt/genyleap/onchain-base-sdk/build/secp256k1-v0.8.0-prefix; cmake --build build/p09-gcc16-neutral --parallel 1; ctest --test-dir build/p09-gcc16-neutral --output-on-failure --no-tests=error PASS 91/91; actual and negative graph PASS with --profile keccak --profile secp256k1 --profile x402_crypto. Install to build/p07-digest-keccak-prefix PASS. Initial installed consumer configure failed because the command mistakenly supplied OnchainBaseSdk_SECP_PREFIX rather than OnchainBaseSdk_SECP256K1_PREFIX; session c4221e15-8fad-4a12-922b-b86184260271 exit 1 after all in-tree tests/graph/install passed. Corrected the consumer cache with the documented prefix variable, no production workaround: cmake -S tests/consumer/crypto -B build/p07-x402-crypto-consumer -DOnchainBaseSdk_SECP256K1_PREFIX=/opt/genyleap/onchain-base-sdk/build/secp256k1-v0.8.0-prefix -UOnchainBaseSdk_SECP_PREFIX; cmake --build build/p07-x402-crypto-consumer --target onchain_x402_verification_crypto_consumer --parallel 1; ctest --test-dir build/p07-x402-crypto-consumer -R '^installed\.payment\.x402\.verification\.crypto\.' --output-on-failure --no-tests=error PASS 3/3; session 82156469-5f69-4ca2-a662-830ed99159ee exit 0. Clang 23 RPC sanitizer tree temporarily enabled both providers with identical explicit prefixes; cmake --build build/p03-rpc-sanitizer --target onchain_x402_verification_crypto_tests --parallel 1; ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build/p03-rpc-sanitizer -R '^payment\.x402\.verification\.crypto\.' --output-on-failure --no-tests=error PASS 3/3; session 69c5248d-4204-460f-8506-7632b44cbe59 exit 0. Both build caches restored to previous provider-disabled configurations. Existing provider C archives reused; their internals were not independently sanitizer-instrumented for this run. Added combined x402_crypto graph profile and updated existing security script's graph arguments, no hosted CI run. Full optional combined suite, complete installed crypto consumer suite, provider provenance, leak-enabled/TSan, formatter and non-Linux verification remain open. No live chain observation, resource delivery or settlement.
Next eligible increment: review the pinned x402 V2 PaymentPayload and settlement-response schema and design bounded passive validation with explicit independent policy, no automatic signing, payment execution or live settlement. P07 remains 0/1; overall 7/12 (58.3%).

## 2026-12-13 — P07 passive settlement report decoding

V3 additive API in existing optional X402Json component, base 6579d08d09876d8fd5572e6df14a4adeb58cf9d4. Pinned core spec revision 5a7491165101cfeb52125fed3e7dd364978ed236, blob 7f324a6d9af1a2403387dc64e65ad9555d2dd1fc, sections 5.2, 5.3 and 9. No new dependency or provider. Both initial Clang 23 builds compiled the implementation but failed the consumer test due to missing direct <optional> include (sessions a4904bd3-a0f6-4ed9-95ba-c22566e97342 and 1464408a-1fde-491d-8fc8-34c5318f2152, exit 1). Added the direct include and reran build from the failed stage. cmake -S . -B build/p02-rpc; cmake --build build/p02-rpc --parallel 1; ctest --test-dir build/p02-rpc --output-on-failure --no-tests=error PASS 126/126. Actual graph (python3 scripts/check-build-architecture.py architecture.json build/p02-rpc --config Debug --profile rpc) and negative graph (python3 tests/architecture_negative.py build/p02-rpc --profile rpc) PASS. Install to build/p02-rpc-prefix; configure standalone tests/consumer/x402-json in build/p07-settlement-json-consumer with Ninja, Debug, Clang 23, explicit installed prefix and OnchainBaseSdk_BOOST_JSON_PREFIX=/usr; cmake --build build/p07-settlement-json-consumer --parallel 1; ctest --test-dir build/p07-settlement-json-consumer --output-on-failure --no-tests=error PASS 5/5. RPC disabled-profile and missing-prefix negative checks PASS via python3 tests/rpc_profile_negative.py build/p02-rpc /opt/genyleap/onchain-base-sdk/build/p02-rpc-prefix /usr/bin/clang++-23. Session a55a7fec-3f01-4ee0-84b0-fe4c18fef0a2 exit 0. Clang 23 sanitizer: cmake -S . -B build/p03-rpc-sanitizer; cmake --build build/p03-rpc-sanitizer --target onchain_x402_json_tests onchain_x402_http_tests --parallel 1; ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build/p03-rpc-sanitizer -R '^payment\.x402\.(json|http)\.' --output-on-failure --no-tests=error PASS 9/9, session 2b11c935-c012-43a8-a859-30a594e54137 exit 0. Lexical graph, pinned knowledge contract and diff check PASS. GCC, full installed RPC suite, full optional combination, provider-internal instrumentation, formatter, leak-enabled/TSan and non-Linux qualification not run. No full engineering-authority compliance audit or live settlement claim.
Next eligible increment: bounded PaymentPayload structural validation against an independent exact requirement and reviewed authorization, with no payment execution; separately consider passive PAYMENT-RESPONSE header projection. P07 remains 0/1; overall 7/12 (58.3%).

## 2026-12-13 — P07 passive PAYMENT-RESPONSE projection

V3 additive API and shared private header-selection/projection refactor in existing optional X402Http component, base 809f7005292a520a92f72f379853680071765bb8. Pinned x402 HTTP transport spec revision 5a7491165101cfeb52125fed3e7dd364978ed236, blob fc720582dc2e7697997e8129680260081ba494fe. Clang 23.1.6 RPC-only configuration: cmake -S . -B build/p02-rpc; cmake --build build/p02-rpc --parallel 1; ctest --test-dir build/p02-rpc --output-on-failure --no-tests=error PASS 129/129. Actual graph (python3 scripts/check-build-architecture.py architecture.json build/p02-rpc --config Debug --profile rpc) and negative graph (python3 tests/architecture_negative.py build/p02-rpc --profile rpc) PASS. Install to build/p02-rpc-prefix and independent tests/consumer/x402-http configure in build/p07-settlement-http-consumer using Ninja, Debug, /usr/bin/clang++-23, CMAKE_PREFIX_PATH=/opt/genyleap/onchain-base-sdk/build/p02-rpc-prefix and OnchainBaseSdk_BOOST_JSON_PREFIX=/usr. Build --parallel 1 and ctest --test-dir build/p07-settlement-http-consumer --output-on-failure --no-tests=error PASS 7/7, session 12de892c-2e38-4499-90e7-6d4c316b352a exit 0. Clang RPC sanitizer: cmake -S . -B build/p03-rpc-sanitizer; cmake --build build/p03-rpc-sanitizer --target onchain_x402_http_tests onchain_x402_json_tests --parallel 1; ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build/p03-rpc-sanitizer -R '^payment\.x402\.(http|json)\.' --output-on-failure --no-tests=error PASS 12/12, session d7f04a9d-2752-4ecc-a942-106ce3365b4e exit 0. Lexical architecture, pinned knowledge contract and diff check PASS. New tests cover pinned success header, 402 pending/failure, 500 with reported success retained for reconciliation, duplicate/missing header, noncanonical/combined Base64, limits, nested policy error and owning HTTP projection. No new dependency, signer or network action. GCC, real HTTPS integration for settlement header, all-optional profiles, leak-enabled/TSan, automated formatting, non-Linux qualification and complete engineering-authority audit not verified.
Next eligible increment: bounded passive PaymentPayload schema validation against independently selected exact requirements and reviewed authorization, without signing, constructing a submission request or payment execution. P07 remains 0/1; overall 7/12 (58.3%).

## 2026-12-13 — P07 passive PaymentPayload matching

V3 additive API in existing optional X402Json at base 0e0e01046849f7e6b90e2cf59ae8793f5c372bbb. Pinned x402 V2 spec 5a7491165101cfeb52125fed3e7dd364978ed236, exact EVM blob cda2ed42b0169e8db05969c193a8012f74fb0b20. Reuse existing bounded parser and option validator. Synthetic structural test signature, not authenticated or usable payment evidence. Clang 23 RPC: cmake -S . -B build/p02-rpc; cmake --build build/p02-rpc --parallel 1; ctest --test-dir build/p02-rpc --output-on-failure --no-tests=error PASS 131/131; actual graph (python3 scripts/check-build-architecture.py architecture.json build/p02-rpc --config Debug --profile rpc) and negative graph (python3 tests/architecture_negative.py build/p02-rpc --profile rpc) PASS. Install to build/p02-rpc-prefix; cmake -S tests/consumer/x402-json -B build/p07-settlement-json-consumer; build --parallel 1 and ctest --test-dir build/p07-settlement-json-consumer --output-on-failure --no-tests=error PASS 7/7, session da6c7e2e-18fa-4a13-951b-66e027057112 exit 0. Initial sanitizer launch blocked by two-process server capacity; retried after normal build finished, without interrupting another project. Clang 23 sanitizer: cmake -S . -B build/p03-rpc-sanitizer; cmake --build build/p03-rpc-sanitizer --target onchain_x402_json_tests onchain_x402_http_tests --parallel 1; ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build/p03-rpc-sanitizer -R '^payment\.x402\.(json|http)\.' --output-on-failure --no-tests=error PASS 14/14, session 6faf94e4-c372-440a-b69d-7171cf6a8216 exit 0. Lexical architecture, pinned knowledge contract and diff check PASS. GCC, real-provider-to-payload integration, full combined optional profiles, formatter, full authority audit, leak-enabled/TSan and non-Linux qualification not verified. No live signing or settlement.
Next eligible increment: independently qualify the existing passive matching boundary against the verified authorization record, avoiding duplicate policy ownership; consider separate typed adapter and real-provider offline integration. No signing, payment request construction or execution. P07 remains 0/1; overall 7/12 (58.3%).

## 2026-12-13 — P07 typed passive payload matching

V3 additive opt-in X402Payload component at base d4c1eec73e4f7530b5425b67dd548bfd21264a22. Separate composition module preserves X402Json and X402Verification dependency directions. Recheck current approval using its existing owner before parsing; derive exact expected requirement and authorization fields from the immutable verified record, not independent caller-supplied signature text. Private temporary signature comparison representation only; no returned payload or signature, signing or request submission. Synthetic provider fixture (not cryptographic integration) exercises matching, changed parity, changed amount, changed block, stale observation and changed policy. Clang 23 RPC configure/build and full CTest PASS 133/133; actual and negative graph with --profile rpc PASS; install to build/p02-rpc-prefix and independent tests/consumer/x402-payload configure in build/p07-typed-payload-consumer, Ninja Debug /usr/bin/clang++-23, explicit installed prefix and OnchainBaseSdk_BOOST_JSON_PREFIX=/usr; build --parallel 1 and CTest PASS 2/2, session 72cf1d3f-cc5e-483a-a463-8458a84646d3 exit 0. Clang 23 ASan/UBSan configure build/p03-rpc-sanitizer, build target onchain_x402_payload_tests --parallel 1, ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build/p03-rpc-sanitizer -R '^payment\.x402\.payload\.' --output-on-failure --no-tests=error PASS 2/2, session 4c685e6d-9443-4820-821c-60660c999a3e exit 0. Lexical graph, pinned knowledge contract and diff check PASS. No GCC, concrete-provider payload integration, full optional suite, full authority audit, formatter, leak-enabled/TSan or non-Linux qualification. No live payment or settlement.
Next eligible increment: qualify typed matching with the existing expired synthetic offline real-provider signature fixture, then reconcile independent receipt/settlement evidence. No live signing or submission. P07 remains 0/1; overall 7/12 (58.3%).

## 2026-12-13 — P07 real-provider typed payload qualification

V3 integration-only qualification at base 1646b603e5348afe1746ae48ff4cf1e22dc35238. Shared existing expired synthetic offline signature fixture with the verification regression; new combined RPC/Keccak/secp256k1 test exercises typed payload match, changed signature parity, changed nonce observation and stale observation. No production API or implementation change. Clang 23 RPC tree temporarily enabled existing Keccak and secp256k1 providers using explicit local prefixes; full build --parallel 1 and CTest PASS 142/142. Actual and negative architecture checks PASS with profiles rpc, keccak, secp256k1, x402_crypto and x402_payload_crypto. Install to build/p02-rpc-prefix and independent tests/consumer/x402-payload-crypto configure in build/p07-payload-crypto-consumer with Ninja, Debug, /usr/bin/clang++-23 and explicit Boost.JSON, Keccak and secp256k1 prefixes; build and CTest PASS 2/2. Restored prior provider-disabled build configuration, session 1b4f8542-4c8d-4115-9ca8-d6e4b6fb0e22 exit 0. Clang 23 sanitizer tree temporarily enabled both existing providers, built onchain_x402_payload_crypto_tests and onchain_x402_verification_crypto_tests; ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build/p03-rpc-sanitizer -R '^payment\.x402\.(payload|verification)\.crypto\.' --output-on-failure --no-tests=error PASS 5/5. Restored prior provider-disabled configuration, session b27904a0-41e2-4971-806a-471b2bb2fc46 exit 0. Lexical graph, pinned knowledge contract and diff check PASS. GCC, full optional profiles, independent provider-internal instrumentation, formatter, full authority audit, leak-enabled/TSan and non-Linux qualification not run. No live chain, signing, submission or settlement.
Next eligible increment: passive independent settlement evidence reconciliation, starting with a bounded typed receipt/log observation and canonical finality classification; match exact approved token transfer and authorization nonce, no live submission. P07 remains 0/1; overall 7/12 (58.3%).

## 2026-12-13 — P07 typed passive settlement reconciliation

V3 additive optional X402Settlement composition at base d63ac6232e3b898f222729c2216fea343c8c7abe. Uses existing VerifiedAuthorization, SettlementReport, event identities and BaseFinality. ERC-3009 AuthorizationUsed event and exclusive validity window reference: https://eips.ethereum.org/EIPS/eip-3009. Caller-attested decoded logs/receipt only; no raw RPC decoder or cryptographic inclusion proof. Clang 23 RPC configure/build, full CTest PASS 136/136; actual and negative architecture checks with --profile rpc PASS; installed package at build/p02-rpc-prefix, standalone tests/consumer/x402-settlement in build/p07-reconciliation-consumer with Ninja Debug /usr/bin/clang++-23 and explicit Boost.JSON prefix, build and CTest PASS 3/3; session d87604aa-7cdf-4cf4-acb0-c3b885d40f76 exit 0. Clang 23 sanitizer build/p03-rpc-sanitizer target onchain_x402_settlement_tests; ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build/p03-rpc-sanitizer -R '^payment\.x402\.settlement\.' --output-on-failure --no-tests=error PASS 3/3, session 70f84ec7-d68a-4725-84a5-7564709f56ed exit 0. Synthetic provider and receipt fixtures cover missing receipt, reverted, incomplete and matching events, contradictory remote status, transaction/amount/nonce mismatch, validity, repeated log index and unknown/safe/finalized/noncanonical classification. Explicit event count limit and extra selected-token event branches require additional boundary tests. No GCC, raw receipt/log parsing integration, live chain/test-chain, all optional profiles, formatter, full authority audit, leak-enabled/TSan or non-Linux verification. No signer, payment execution, retry or resource-delivery claim.
Next eligible increment: preserve transaction/block identity in reconciliation results, add boundary cases for event count and ambiguous selected-token logs, then implement bounded passive decoding of independent receipt/log observations. P07 remains 0/1; overall 7/12 (58.3%).

## 2026-12-13 — P07 settlement reconciliation identities and bounds

V3 public result refinement at base 562430018af797e8a7a2c2bc432c8c028b2d8a7a. Retain owning chain ID, optional reported transaction and optional observed block identity in all successful reconciliation results, including missing receipts, reverted receipts and noncanonical blocks. Original three status members remain in order. This changes the pre-release aggregate layout and structured-binding arity; rebuild consumers. The event budget accepts 128 and rejects 129 observations, rejects duplicate selected-token Transfer and AuthorizationUsed observations, and rejects invalid transaction/block identities and zero emitters even on unrelated-token observations. Initial normal and sanitizer builds failed in the new test because Event contains non-default-constructible Hash256 and Address values; corrected the test fixture to initialize a bounded vector from an existing valid event, without changing production value types (sessions 554ce651-2f25-4642-9226-9ef772c8514a and 29330472-1eeb-48ee-9bfe-5eb09cce7203 exit 1). Clang 23 RPC full build and CTest PASS 137/137, actual and negative architecture with --profile rpc PASS, install to build/p02-rpc-prefix and independent existing tests/consumer/x402-settlement in build/p07-reconciliation-consumer build/CTest PASS 4/4; session 843c47c5-d453-4ec6-908a-353770008064 exit 0. Clang 23 sanitizer build/p03-rpc-sanitizer target onchain_x402_settlement_tests; ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build/p03-rpc-sanitizer -R '^payment\.x402\.settlement\.' --output-on-failure --no-tests=error PASS 4/4, session 5851d712-f539-48b6-909a-8344afb3ec28 exit 0. GCC, raw receipt/log decoding, live test-chain, full optional combinations, formatting, leak-enabled/TSan, non-Linux and full engineering-authority audit remain open. No transaction submission or independent consensus proof.
Next eligible increment: bounded passive RPC receipt/log decoding with independent correlated block time and exact selected-token event ABI projection, preserving absence and all existing evidence constraints. P07 remains 0/1; overall 7/12 (58.3%).

## 2026-12-13 — P07 passive settlement receipt decoder

V3 additive existing X402Settlement API at base 05f57569ccab466599ca1412fd935586f03023ad. Bounded passive receipt and independently correlated block JSON decoder; use existing encoding::json parser, exact Base chain and expected transaction/token, preserve null receipt, match block hash/height and canonical uint64 timestamp; bound all receipt logs to 128, validate identity/order, reject removed=true or malformed flag, accept absent removed flag for receipt logs, validate topics and hex data, project exact selected-token Transfer and AuthorizationUsed ABI shapes. Topic constants independently calculated with offline Keccak reference checked against empty digest and known ERC-20 Transfer topic; ERC-3009 event declaration reference https://eips.ethereum.org/EIPS/eip-3009. Returned owning ReceiptObservation exposes lvalue-only borrowed view. No new provider, target or network operation. Clang 23 RPC configure/build and full CTest PASS 139/139; actual and negative architecture checks --profile rpc PASS; install to build/p02-rpc-prefix and standalone tests/consumer/x402-settlement build/CTest PASS 6/6, session 36f16a6f-9317-4b15-a9b5-ffd708e929b1 exit 0. Initial sanitizer launch blocked by two-session server capacity; retried after normal build. Clang 23 sanitizer build/p03-rpc-sanitizer target onchain_x402_settlement_tests; ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build/p03-rpc-sanitizer -R '^payment\.x402\.settlement\.' --output-on-failure --no-tests=error PASS 6/6, session 7217a4f3-75ad-4af0-9540-49806eccb8ca exit 0. Lexical architecture, pinned knowledge and diff checks PASS. Tests cover synthetic raw receipt to matched reconciliation, null/reverted, mismatched block, malformed time, removed/repeated logs, invalid indexed address padding, invalid event data and duplicate JSON keys. Direct raw decoder count-boundary and unrelated-event regression cases remain open; existing reconciliation bounds tested. GCC, full optional combinations, live RPC acquisition, test-chain, leak-enabled/TSan, formatting and non-Linux not verified. Complete manual engineering authority coverage not established; API_DESIGN and NAMESPACE_USAGE were consulted.
Next eligible increment: qualify decoder boundaries (all-log count, unrelated event filtering and malformed identity cases), then integrate with existing correlated RPC read results and local isolated chain fixture without live submission. P07 remains 0/1; overall 7/12 (58.3%).

## 2026-12-13 — P07 settlement decoder bounds and correlated RPC qualification

V3 test-only integration at base 51884d6156f791a12778cd2e268072c3272f8ae5. Extend settlement fixture to exercise the raw all-log budget (128 accepted, 129 rejected), selected-token unknown and unrelated-token filtering, incomplete evidence after filtering, invalid unrelated log transaction/block identity, malformed hex data/topic and uint64 overflow, and invalid chain expectation. Exercise already-correlated JSON-RPC success envelopes through existing RpcCodec::decodeResponse into settlement::decodeReceipt and reconcile; wrong ID rejected, remote error remains distinct, null result remains absent. No production API, implementation or dependency change; test consumer explicitly requests RpcCodec. Clang 23 RPC full configure/build and CTest PASS 141/141, actual and negative architecture checks --profile rpc PASS, installed independent X402Settlement/RpcCodec consumer PASS 8/8, session 72b67ce9-5436-4125-bc00-ff9a3cae5d6d exit 0. Clang 23 sanitizer build/p03-rpc-sanitizer target onchain_x402_settlement_tests; ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build/p03-rpc-sanitizer -R '^payment\.x402\.settlement\.' --output-on-failure --no-tests=error PASS 8/8, session 99a787af-619f-4f9f-9d65-acd9f2e0de0f exit 0. Initial sanitizer start blocked by server process capacity, retried successfully after normal build. Lexical architecture, pinned knowledge contract and diff checks PASS. No live RPC, real local chain execution, GCC, full optional combinations, leak-enabled/TSan, formatting or non-Linux qualification. Full manual engineering-authority audit not established.
Next eligible increment: qualify passive end-to-end receipt reconciliation with existing local transport fixtures and real crypto providers; independently assess isolated test-chain availability and remaining P07 acceptance gates. No live signing or payment submission. P07 remains 0/1; overall 7/12 (58.3%).

## 2026-12-13 — P07 loopback HTTPS and real-crypto settlement qualification

V3 test-only integration at base 8c17367639f4c05b127f61f8eeb2aa47efc001fc. Reuse the existing TLS fixture, extract its read-only receive helper, and compose the existing expired synthetic signature vector with actual EthashKeccak and Secp256k1Recovery. Receive three scripted HTTPS GET responses over authenticated loopback TCP/TLS: PAYMENT-RESPONSE, correlated receipt result envelope and block result envelope. No PAYMENT-SIGNATURE or request body is sent. Match typed historical authorization, decoded Transfer and AuthorizationUsed, receipt identity and independently supplied synthetic canonical view; reject wrong response ID and preserve noncanonical classification. No new production API or dependency. Clang 23 RPC tree temporarily enabled HTTPS, Keccak, secp256k1 with the existing explicit local provider prefixes; full configure/build and CTest PASS 170/170, actual and negative architecture checks with --profile rpc --profile https --profile rpc_https --profile keccak --profile secp256k1 --profile x402_crypto --profile x402_payload_crypto --profile x402_settlement_https_crypto PASS. Install to build/p02-rpc-prefix and independent tests/consumer/x402-settlement-https-crypto configure/build in build/p07-settlement-https-crypto-consumer with Ninja, Debug, Clang 23, explicit Boost.JSON, HTTPS Boost/OpenSSL, Keccak and secp256k1 prefixes, CTest PASS 3/3, session 34c24153-fe18-4a7d-87c1-6e29567d577b exit 0. Clang 23 sanitizer tree temporarily enabled the same providers, built onchain_x402_settlement_https_crypto_tests and onchain_x402_https_tests; ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build/p03-rpc-sanitizer -R '^payment\.x402\.(settlement\.https-crypto|https)\.' --output-on-failure --no-tests=error PASS 6/6, session ee55f744-939e-4f87-85fe-2088674cce47 exit 0. Both caches restored to previous provider-disabled configurations. Lexical architecture, knowledge contract and diff checks PASS. P07 actual test-chain integration remains open: prior isolated_evm.py uses pinned Docker Anvil with network none and chain 31337, while current x402 profile accepts Base chain IDs only. Foundry v1.7.1 archive exists in build/anvil-v1.7.1; executable availability and isolated execution not established. Do not widen production chain policy merely for a test. No live RPC requests to a node, actual EVM execution, signing, payment, deployment or resource delivery. GCC, full optional profiles, provider internals, leak-enabled/TSan, full authority audit, formatting and non-Linux qualification remain open.
Next eligible increment: assess isolated Anvil availability and contract fixture prerequisites, preserve Base-only production policy, verify remaining P07 functional acceptance with isolated evidence. No public-chain signing or real-money payment. P07 remains 0/1; overall 7/12 (58.3%).

## 2026-12-13 — P07 isolated read-only x402 EVM oracle

V3 test-only isolated EVM oracle at base 4ccd34ade45e9207b43c724d5c1c2d94f62056af. Existing pinned Docker image digest 8347b728d5d393dac1c018691b36f506d23b9dcd78341d40ea0fcb11c3a19cdd confirmed cached. Reuse isolated_evm.py with restricted keyword-only chain_id (31337 default or 84532); verify actual eth_chainId after existing network-none/read-only/non-root/no-published-port isolation checks. No change to SDK chain policy. Read-only eth_call state override of a small test-only KECCAK256 oracle, plus native ECRECOVER precompile, independently derives the domain, struct hash, final digest and payer of the existing expired public synthetic fixture. Known empty digest, changed parity and changed amount checked. Verify unchanged block number and absent oracle code before/after calls. No private key, contract deployment, state-changing RPC, signed payment submission, or public chain. Clang 23 standalone installed crypto consumer configured in build/p07-x402-evm-consumer with Ninja Debug, /usr/bin/clang++-23, installed build/p02-rpc-prefix, explicit Keccak/secp256k1 prefixes and ONCHAIN_RUN_ISOLATED_EVM=ON; build target onchain_x402_verification_crypto_consumer --parallel 1; ctest --test-dir build/p07-x402-evm-consumer -R '^installed\.payment\.x402\.verification\.' --output-on-failure --no-tests=error PASS 4/4, session 0ba11381-5df4-4eaa-804f-98f02873d649 exit 0. Clang 23 sanitizer build/p03-rpc-sanitizer temporarily enabled existing concrete Keccak and secp256k1 providers; built onchain_x402_verification_crypto_tests --parallel 1 and ran ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 python3 tests/consumer/crypto/x402_evm.py build/p03-rpc-sanitizer/onchain_x402_verification_crypto_tests PASS; restored prior disabled settings, session f9ea37f4-a83b-4d1d-b336-62c67c9c9950 exit 0. Existing default-chain operator fees isolated test PASS 1/1 (ctest --test-dir build/p05-local-evm-operator-fees --output-on-failure --no-tests=error), session 1cb513b1-bbb3-499a-8a08-eead62cd1e0c exit 0. Initial attempt to launch default regression in parallel was blocked by shared two-session capacity; retried after sanitizer. No production C++ or dependencies changed. Not a stateful ERC-3009 contract execution or receipt of actual token movement. Actual local token-state/receipt integration and P07 exit review remain open. No full regression across all isolated consumers, GCC, independent provider-internal instrumentation, leak-enabled/TSan, non-Linux, or full manual engineering authority audit in this increment.
Next eligible increment: qualify an isolated test-only ERC-3009 contract's state and receipt semantics with disposable inputs and no public-chain or real-money action; then review the P07 functional exit gate. P07 remains 0/1; overall 7/12 (58.3%).

## 2026-12-13 — P07 historical isolated x402 state and receipt qualification

V3 test-only stateful integration at base 382ffa82e2bd08eb77e18f8ae3ebc942eab24654. Existing pinned network-none Anvil runner gains an explicit historical x402 fixture mode restricted to isolated chain 84532, Cancun and genesis timestamp 900, retaining defaults. Cancun avoids later precompile assignments at the existing synthetic token address 0x11. Existing expired public signature vector is unchanged; no private key generation or custody. TestX402Authorization is a fixed-vector Solidity test oracle, not a production ERC-20/ERC-3009 implementation. Reuse pinned solc 0.8.30 and existing artifact generator. First compilation rejected the address checksum; corrected to compiler-supplied checksum, session 22fd7e03-6eb2-4a80-9911-c85a4b60bf9d exit 1, rerun 3db7bf70-78e7-49d7-928e-9effaf74fd60 exit 0; all existing tracked fixture artifacts unchanged. Install only fixed runtime code inside ephemeral isolated Anvil after checking chain and empty address, verify runtime/source hashes and compiler/EVM target. Exercise actual mined disposable local transactions with fixed calldata, before/after balances, unused/used nonce, independent domain, wrong amount/parity, exclusive early/expiry bounds, replay, reverted/no logs and unchanged state. Restore a fixture snapshot before expiry test to establish independent unused-nonce expiry rejection. Installed C++ consumer verifies reviewed authorization with real providers before successful local execution and reconciles actual receipt/block result JSON with the historical verified record; success and replay receipts classify matched/reverted, preserving identity, with a deliberately conservative fixture-only head view (not actual Base consensus). Clang 23 installed normal package, build/p07-x402-evm-consumer with ONCHAIN_RUN_ISOLATED_X402_STATE=ON, explicit Boost.JSON prefix and existing Keccak/secp256k1 configuration; target onchain_x402_settlement_evm_consumer plus onchain_x402_verification_crypto_consumer, CTest '^installed\\.payment\\.x402\\.' final PASS 5/5, session 6a4ae457-5274-4b7b-b031-3dec5edc43f8 exit 0. Prior successful iterations 72424a46-1241-40cc-90d4-14308e1d0fc6 and e3a11f2f-be97-41fd-8436-34fbbaa5b112. Full instrumented SDK rebuild started then explicitly terminated due to stale cache and hundreds of unrelated rebuild steps (633e1b31-5cc4-41f8-80a4-8de39a34d740 SIGTERM); no full SDK sanitizer result from that attempt. Restored RPC-only cache. Reconfigured installed normal consumer with ONCHAIN_FIXTURE_SANITIZERS=ON, built new consumer, ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 CTest '^installed\\.payment\\.x402\\.settlement\\.evm$' PASS 1/1; consumer only instrumented, linked SDK/provider archives normal. Restored consumer option OFF. Default 31337 local operator fees regression PASS 1/1; session 374486ee-c959-40fb-93ec-1c1d4c1339d7 exit 0. No new production C++ or dependency, no public-chain activity, payment, production deployment, automatic signer or real funds. Full SDK/consumer instrumented stateful integration, GCC, full isolated regression, LeakSanitizer/TSan, full engineering authority audit, provider provenance, non-Linux and production qualification not established.
Next eligible increment: review the complete P07 functional exit package against the canonical acceptance criteria, including the verified isolated state/receipt integration, and preserve all open release gates. P07 remains 0/1 pending that review; overall 7/12 (58.3%).

## 2026-12-13 — P07 functional exit; P08 selected

Reviewed 60e823fa279201a2d40c9d10eb7dae2fe5a1add8. Owner-approved development/security split and original P07 criteria remain unchanged. Production source, root CMake, architecture graph and package config are unchanged since combined 4ccd34a qualification; the intervening changes are test-only and documentation. V0 documentation/state transition with existing V3 functional evidence and fresh installed regressions; not a V4 release or fresh all-profile build. cmake --build build/p07-x402-evm-consumer --target onchain_x402_settlement_evm_consumer onchain_x402_verification_crypto_consumer --parallel 1 PASS; ctest --test-dir build/p07-x402-evm-consumer -R '^installed\.payment\.x402\.' --output-on-failure --no-tests=error PASS 5/5; ctest --test-dir build/p07-settlement-https-crypto-consumer --output-on-failure --no-tests=error PASS 3/3, session 15d58dfb-7a19-444c-910d-5a74d0d0d5d1 exit 0. Existing combined Clang 23 RPC+HTTPS+crypto 170/170 and actual/negative graph results apply to unchanged production inputs (ADR-0096); stateful installed consumer-only ASan/UBSan 1/1, not full SDK instrumentation (ADR-0098). No new toolchain/platform qualification or independent production audit.
P07 accepted 1/1 under original bounded development scope; overall 8/12 (66.7%). See P07_EXIT_REVIEW.md. No production release. P08 in progress, 0/1: initial reference discovery https://eips.ethereum.org/EIPS/eip-4361 (SIWE version 1, structured message, independent origin/nonce/time/chain and signature checks; EIP-191 for EOA). Next executable increment: pin exact normative ERC-4361 and ERC-191 revisions, inspect existing Core/Crypto semantic owners, implement a bounded passive SIWE message validation contract with explicit relying-party expectations and rejection tests, no session establishment or signature generation. Keep contract-account verification and nonce consumption distinct from parsing; assess Basenames, Verify, Earn and Stocks service schemas/access independently before implementing them. No P08 source written or acceptance claimed. Full manual engineering authority coverage for the historical P07 C++ implementation not established. This transition is evidence review and documentation only.

## 2026-12-13 — P08 restricted passive SIWE validation

V3 additive default Siwe module and component at base d9b5bc3504dd271e7718665614aeeda9f44fb195. Reference ethereum/ERCs ERCS/erc-4361.md Git blob a2bd2284f7fded9e5bf7058ba2a1147605571ce7, ERCS/erc-191.md blob 9a166d62af91f78683cd3b4601d6299ddc8e72e2 (exact fetched content identifiers, not repository commit IDs). GCC 16.2 neutral configure cmake -S . -B build/p09-gcc16-neutral PASS; cmake --build build/p09-gcc16-neutral --parallel 1 PASS; ctest --test-dir build/p09-gcc16-neutral --output-on-failure --no-tests=error PASS 88/88; lexical architecture python3 scripts/check-architecture.py architecture.json, actual graph python3 scripts/check-build-architecture.py architecture.json build/p09-gcc16-neutral --config Debug, negative graph python3 tests/architecture_negative.py build/p09-gcc16-neutral PASS. cmake --install build/p09-gcc16-neutral --prefix build/p09-gcc16-prefix PASS; standalone cmake -S tests/consumer/siwe -B build/p08-siwe-consumer -G Ninja -DCMAKE_BUILD_TYPE=Debug -DCMAKE_CXX_COMPILER=/opt/gcc-16.2.0/bin/g++ -DCMAKE_BUILD_RPATH=/opt/gcc-16.2.0/lib64 -DCMAKE_PREFIX_PATH=/opt/genyleap/onchain-base-sdk/build/p09-gcc16-prefix PASS; cmake --build build/p08-siwe-consumer --parallel 1 PASS; ctest --test-dir build/p08-siwe-consumer --output-on-failure --no-tests=error PASS 4/4. Session 2afc4e6d-ad4e-44bc-ac4e-8b7fa0cf94f7 exit 0. Clang instrumented neutral configure cmake -S . -B build/neutral-sanitizer; cmake --build build/neutral-sanitizer --target onchain_siwe_tests --parallel 1; ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build/neutral-sanitizer -R '^identity\.siwe\.' --output-on-failure --no-tests=error PASS 4/4, session 9116e0e3-0cf4-4bfd-a7bc-13a2ec546385 exit 0. No full optional profile, formatter, leak-enabled/TSan or non-Linux qualification. Canonical policies FOUNDATIONS, ARCHITECTURE, CPP_ENGINEERING, PLATFORM_AND_BUILD, VERIFICATION_AND_DELIVERY and SYSTEM_DESIGN plus NAMESPACE_USAGE and API_DESIGN were consulted at pinned authority; complete manual reading of all routed detailed guides was not established, so full authority audit is not claimed.
Next eligible increment: add provider-neutral EOA signature verification over original ERC-191 bytes, revalidating current SIWE policy and existing ERC-55 checksum semantics; independent fixed offline vectors. No session establishment or nonce consumption until a separate caller-owned contract. P08 0/1; overall 8/12 (66.7%). Basenames, Verify, Earn and Stocks remain pending.

## 2026-12-13 — P08 SIWE EOA verification

V3 additive default SiweVerification boundary at base 248fd6e6765bcbc126472088666c39b23a15bdef. Existing SIWE validation is called on the raw input before any provider invocation. Canonical ERC-55 spelling is compared with the exact address line, then the original message is hashed with ERC-191 version 0x45 and its decimal byte length; use existing canonical low-S Signature and recoverAddress. Return an owning immutable verification record (copyable, nonassignable), not account-type proof, session or replay authority. The checksum implementation is local to this only current consumer; Core Address remains byte-oriented and provider-neutral. ERC-55 exact content Git blob 325a70f9683ef06b76e6e526c4526af5c9b5b69b; ERC-191 and ERC-4361 content identifiers recorded in ADR-0099. Fixed expired synthetic example.invalid vector generated offline with Python cryptography secp256k1 and independent Python Keccak reference, checked against empty digest and ERC-55 example; ECDSA signature checked with the independent public key, canonicalized low-S and recovery parity, no private key retained. Test-only fixture records public values. Mock tests check exact checksum input, ERC-191 preimage, public-key bytes, validation before providers, wrong case, provider failures and recovered-account mismatch. Real providers confirm the independent expected hash/public key/account and reject changed parity, case, explicit scheme and changed nonce under correspondingly changed policy.

Normal GCC 16.2 session 379bb669-cc13-41f5-bbca-08e8de00e035 exit 0. cmake -S . -B build/p09-gcc16-neutral; cmake --build build/p09-gcc16-neutral --parallel 1; ctest --test-dir build/p09-gcc16-neutral --output-on-failure --no-tests=error PASS 92/92. Lexical architecture and actual/negative graph PASS (python3 scripts/check-architecture.py architecture.json; python3 scripts/check-build-architecture.py architecture.json build/p09-gcc16-neutral --config Debug; python3 tests/architecture_negative.py build/p09-gcc16-neutral). cmake --install build/p09-gcc16-neutral --prefix build/p09-gcc16-prefix; independent consumer tests/consumer/siwe-verification configured in build/p08-siwe-verification-consumer, Ninja Debug GCC 16.2, explicit installed prefix and GCC runtime RPATH; build --parallel 1 and CTest PASS 4/4. Reconfigure same SDK tree with ONCHAIN_ENABLE_EXPERIMENTAL_KECCAK=ON and ONCHAIN_ENABLE_EXPERIMENTAL_SECP256K1=ON and existing explicit ethash 1.1.0 and secp256k1 0.8.0 prefixes; full build and CTest PASS 101/101; actual/negative graph PASS with --profile keccak --profile secp256k1 --profile x402_crypto --profile siwe_crypto. Reinstall and independently configure tests/consumer/siwe-verification-crypto in build/p08-siwe-verification-crypto-consumer with same GCC/runtime configuration plus explicit installed provider prefixes; build and CTest PASS 2/2. Restored neutral configure.

Clang 23 sanitizer session 03324228-3bbf-4003-a587-59b90dd5960e exit 0: cmake -S . -B build/neutral-sanitizer with existing explicit Keccak and secp256k1 prefixes and both experimental flags ON; cmake --build build/neutral-sanitizer --target onchain_siwe_tests onchain_siwe_verification_tests onchain_siwe_verification_crypto_tests --parallel 1; ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build/neutral-sanitizer -R '^identity\.siwe\.' --output-on-failure --no-tests=error PASS 10/10. Restored neutral configure. Existing external provider archives not independently instrumented. No new runtime dependency; no hosted CI, RPC/HTTPS/full optional matrix, leak-enabled/TSan, formatter, non-Linux, independent account-type or session/replay integration. NAMESPACE_USAGE and CORE_GUIDELINES consulted at pinned revision, canonical policies available from immediately preceding increment; complete manual per-increment routed-guide coverage not established. No full engineering-authority audit claimed.
Next eligible increment: independently qualify ERC-191 and ERC-55 behavior with the isolated read-only EVM oracle and define a caller-owned atomic challenge-consumption boundary before any session establishment; expand supported SIWE optional grammar only with explicit policy. P08 remains 0/1; overall 8/12 (66.7%). Basenames, Verify, Earn and Stocks pending.

## 2026-12-13 — P08 independent SIWE EVM qualification

V3 test-only installed consumer integration at base 876cb39916c3bcc25483d36cc21b14ecd6fabf52. Add explicit opt-in ONCHAIN_RUN_ISOLATED_SIWE_EVM, reuse pinned network-disabled Anvil runner with accounts=0 and chain_id=84532. A fixed expired synthetic SIWE vector independently checks EVM KECCAK256, canonical ERC-55 encoding (including normative mixed-case reference), exact ERC-191 byte-length prefix and digest, ECRECOVER address and rejection of changed parity, scheme and nonce. Use only read-only eth_call with ephemeral hash oracle override; verify unchanged block height and absent oracle code. Run installed SDK valid/mutation cases before oracle. No production C++ or package dependency changed, no private keys or signed/state-changing RPC, external network, deployment or session.
GCC 16.2 installed consumer: cmake -S tests/consumer/siwe-verification-crypto -B build/p08-siwe-verification-crypto-consumer -DONCHAIN_RUN_ISOLATED_SIWE_EVM=ON; cmake --build build/p08-siwe-verification-crypto-consumer --parallel 1; ctest --test-dir build/p08-siwe-verification-crypto-consumer --output-on-failure --no-tests=error PASS 3/3, session 95701966-2614-448d-952e-5b5167e5df26 exit 0. Reuse unchanged previously instrumented Clang 23 binary from ADR-0100 (SDK/test instrumented, external provider archives not independently instrumented): ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 python3 tests/consumer/siwe-verification-crypto/siwe_evm.py build/neutral-sanitizer/onchain_siwe_verification_crypto_tests PASS. Lexical architecture, pinned knowledge contract and diff checks PASS; session e9108d1f-38d8-4f3c-b650-c32d7eb229f7 exit 0. No fresh full SDK build, full optional profiles, leak-enabled/TSan, non-Linux, live account-type observation or full manual engineering audit. No nonce store, atomic consumption or session implementation in this increment.
Next eligible increment: implement a provider-neutral caller-owned atomic challenge-consumption contract following ADR-0101, with fail-closed outcomes and concurrent/ambiguous-commit tests. No session issuance or production store. P08 0/1; overall 8/12 (66.7%). Basenames, Verify, Earn and Stocks remain pending.

## 2026-12-13 — P08 SIWE atomic challenge boundary

V3 additive default SiweChallenge component at base b9e41cf48fb6d108864012d51132e0de311dc978. Revalidate the exact immutable verified message under current independently authenticated policy before dispatch; reject zero relying-party/session scope identifiers. Borrow a complete synchronous request containing scope, account, chain, domain, URI, nonce, message bytes, digest and timestamps. Delegate exactly one compareAndConsume to the application-owned store; preserve consumed/already-consumed/missing-or-mismatched/expired/unavailable/indeterminate outcomes and fail closed for unknown enum values. Store contract requires atomic durable match and commit, authoritative commit-time check, relying-party nonce uniqueness across sessions and restarts; no production store, session or retry implemented. Test-only atomic in-memory fixture covers concurrent callers, scope mismatch, expiry at store, clock rollback, local validation before dispatch, known unavailability, invalid outcome and lost acknowledgement after consumption. Initial GCC and Clang verification passed but emitted a shared optional fixture helper unused-function warning; marked helper maybe_unused and fixed test worker creation failure cleanup, then reran affected builds without warnings. Initial GCC 16.2 session d3753f45-bef6-43d5-b867-461ff5888389 exit 0: lexical graph, cmake -S . -B build/p09-gcc16-neutral, cmake --build build/p09-gcc16-neutral --parallel 1, ctest --test-dir build/p09-gcc16-neutral --output-on-failure --no-tests=error 96/96, actual/negative graph, cmake --install build/p09-gcc16-neutral --prefix build/p09-gcc16-prefix, independent Ninja Debug GCC 16.2 consumer tests/consumer/siwe-challenge configured in build/p08-siwe-challenge-consumer with explicit installed prefix and GCC runtime RPATH, build and CTest 4/4. Final GCC session 29ba48ad-1254-47cd-9518-ddfa9284c15b exit 0: incremental full neutral build, CTest 96/96; python3 scripts/check-build-architecture.py architecture.json build/p09-gcc16-neutral --config Debug and python3 tests/architecture_negative.py build/p09-gcc16-neutral PASS; independent consumer rebuild and ctest --test-dir build/p08-siwe-challenge-consumer --output-on-failure --no-tests=error 4/4. Production inputs unchanged between initial install and final test-only fixes. Clang 23 sanitizer initial session a94e95f7-50d4-4403-a5f3-7ae05cf651a8 exit 0, final session 836158c7-ac47-4cb1-9821-a38ef163d444 exit 0: cmake -S . -B build/neutral-sanitizer (initial), cmake --build build/neutral-sanitizer --target onchain_siwe_challenge_tests onchain_siwe_verification_tests onchain_siwe_tests --parallel 1; ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build/neutral-sanitizer -R '^identity\.siwe\.' --output-on-failure --no-tests=error PASS 12/12. No durable database, process restart, real multi-process atomicity, TSan, leak-enabled, new full optional profile, non-Linux or full engineering-authority qualification. API_DESIGN and NAMESPACE_USAGE read at pinned authority; complete per-increment required policy and routed-guide reading not established; no full SYN-013 audit claimed.
Next eligible increment: qualify the application-owned store contract using a disposable local durable transactional fixture and explicit restart/uncertain acknowledgement evidence; assess account eligibility and remaining SIWE grammar before Basenames. No production store, session issuance or public network changes. P08 0/1; overall 8/12 (66.7%).

## 2026-12-13 — P08 durable SIWE challenge qualification

V3 standalone test-only SQLite integration at base 9bff7c70a04d3de29bf8448341c45b9526e5726d. No production source, SDK dependency, root build graph or installed API change. Extract existing scripted crypto/scope fixture into a shared test-only textual helper. Use a disposable private temporary database initialized independently from the historical synthetic SIWE vector. SQLite 3.45.1, rollback journal DELETE, synchronous FULL, schema/application identity checks, prepared bound values, unique (relying_party, nonce) constraint, BEGIN IMMEDIATE transaction, exact record match and independent fixed historical commit-clock check. Exercise independent processes and connection reopening, one successful compare-and-consume among two contenders, abrupt process exit before commit (rollback) and after commit (persisted), lost acknowledgement (Indeterminate without SDK retry), exact field/scope mismatches, cross-session nonce uniqueness, commit-time expiry/clock rollback, actual lock contention and incompatible schema version. Inspect persisted row and integrity after each scenario, explicitly attempt a later consume from a new process and require AlreadyConsumed. No production clock, database, network, session or private keys. Fixed scripted crypto fixture is used here, not real provider invocation; real crypto and independent EVM verification recorded separately in ADR-0100/0101. This is process-exit/reopen durability evidence, not power-loss/fsync fault qualification.
GCC 16.2 standalone configure: cmake -S tests/consumer/siwe-challenge-sqlite -B build/p08-siwe-challenge-sqlite-consumer -G Ninja -DCMAKE_BUILD_TYPE=Debug -DCMAKE_CXX_COMPILER=/opt/gcc-16.2.0/bin/g++ -DCMAKE_BUILD_RPATH=/opt/gcc-16.2.0/lib64 -DCMAKE_PREFIX_PATH=build/p09-gcc16-prefix (absolute prefix used). Build --parallel 1 and ctest --test-dir build/p08-siwe-challenge-sqlite-consumer --output-on-failure --no-tests=error PASS 8/8; cmake --build build/p09-gcc16-neutral --target onchain_siwe_challenge_tests --parallel 1 and ctest --test-dir build/p09-gcc16-neutral -R '^identity\.siwe\.challenge\.' --output-on-failure --no-tests=error PASS 4/4. Session 16ef4045-83ec-437d-b665-307ad5e44b9c exit 0. Final Python connection-close improvement followed by normal installed regression PASS 8/8, configure same standalone tree -DONCHAIN_FIXTURE_SANITIZERS=ON, build --parallel 1 and ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build/p08-siwe-challenge-sqlite-consumer --output-on-failure --no-tests=error PASS 8/8; restored option OFF. Session 7b392d22-c088-4097-958c-ae966fd783c2 exit 0. GCC standalone fixture only instrumented; linked installed SDK and SQLite not instrumented in that run. Separate Clang 23 SDK/test instrumented regression: cmake --build build/neutral-sanitizer --target onchain_siwe_challenge_tests --parallel 1 and ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build/neutral-sanitizer -R '^identity\.siwe\.challenge\.' --output-on-failure --no-tests=error PASS 4/4, session a759393f-de81-4397-8dbf-d394c70bf105 exit 0. Initial parallel sanitizer launch rejected by shared session limit; targeted checks subsequently completed. Full instrumented SQLite+SDK integration not run; full SDK sanitizer installation would require unrelated missing targets. No fresh full SDK matrix, TSan, leak-enabled checks, native non-Linux, actual account eligibility/session issuance, production store, alternate database engine or power-loss evidence. PERSISTENCE, ERRORS_AND_RESOURCES, SAFETY_AND_LIFETIME, NAMESPACE_USAGE, CMAKE_AND_TOOLCHAINS and canonical ARCHITECTURE consulted at pinned authority; complete per-increment canonical/routed reading and full SYN-013 audit not established.
Next eligible increment: assess the caller-owned account eligibility observation and remaining SIWE grammar against the pinned ERC-4361 reference; implement a bounded, independently scoped read-only account observation contract or a grammar refinement, preserving the EOA-only restriction and separating session issuance. Then advance Basenames reference discovery. P08 0/1; overall 8/12 (66.7%). No production store or session.

## 2026-12-13 — P08 SIWE account observation

V3 additive default SiweAccount component at base 992131f1439cd417bceddaaad2372a255bd6a4f0. Revalidate exact historical verified message under current independent SIWE policy. Require independently attested account code result correlated to the same account, Base chain and exact current unsafe-head block identity, with coherent heads checked through existing BaseFinality. Require block time at or after issuedAt and at or before current trusted time, and an independently chosen positive age limit no greater than 24 hours. Accept only the exact empty DATA value 0x; absent or any other value fails closed, including nonempty delegation code. Return passive account/block/time/finality snapshot, not EOA proof or session authority. No RPC, signature generation, challenge consumption or store coupling. Tests use the existing scripted crypto fixture, not live account evidence. GCC 16.2 neutral configure cmake -S . -B build/p09-gcc16-neutral, full build --parallel 1, ctest --test-dir build/p09-gcc16-neutral --output-on-failure --no-tests=error PASS 100/100. Lexical architecture, actual graph python3 scripts/check-build-architecture.py architecture.json build/p09-gcc16-neutral --config Debug and negative graph python3 tests/architecture_negative.py build/p09-gcc16-neutral PASS. Install build/p09-gcc16-prefix, standalone tests/consumer/siwe-account in build/p08-siwe-account-consumer with Ninja Debug GCC 16.2 and explicit prefix/runtime RPATH, build and CTest PASS 4/4. Session adb69377-74b5-4386-a352-a4dc0e5c206f exit 0. Clang 23 sanitizer neutral configure, build targets onchain_siwe_account_tests onchain_siwe_challenge_tests onchain_siwe_verification_tests onchain_siwe_tests --parallel 1; ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build/neutral-sanitizer -R '^identity\.siwe\.' --output-on-failure --no-tests=error PASS 16/16, session dfc2e80a-673e-4be3-844e-604bc8c0fd54 exit 0. Lexical architecture, knowledge contract and diff checks PASS. No independent live account-code acquisition, EIP-1271 verification, consensus proof, atomic chain-state/session binding, full optional profiles, leak-enabled/TSan or non-Linux qualification. API_DESIGN, NAMESPACE_USAGE, DATA_MODELING, TESTING_AND_VERIFICATION and SYSTEM_DESIGN consulted; complete canonical and routed-guide reading and full SYN-013 audit not established.
Next eligible increment: qualify correlated read-only account code and current-head observations using existing RPC boundaries and an isolated fixture; then evaluate remaining restricted SIWE grammar and Basenames references. No public chain mutations, production session or account-type proof. P08 0/1; overall 8/12 (66.7%).

## 2026-12-13 — P08 SIWE account RPC qualification

V3 standalone test-only SIWE account RPC integration at base 4f50ace90f3b3030d89720ce446f959ce4480c70. Reuse network-disabled pinned Anvil runner with a restricted historical SIWE mode, chain 84532, zero unlocked accounts and genesis timestamp 1709164850 (fixed expired fixture). Read actual chain ID, latest/safe/finalized headers, account code using a block-hash selector with requireCanonical, then latest again. Verify unchanged head and empty code. Test harness obtains actual result values through the existing local Cast runner, reconstructs JSON-RPC result envelopes with fixture IDs (not raw wire captures), and exercises installed RpcCodec, EventsRpc header decoder, Json scalar projection and SiweAccount with the existing scripted crypto fixture. Controlled negative mutations cover wrong ID, wrong chain, null code, nonempty and malformed code, changed head and noncanonical timestamp. No production RPC adapter, live endpoint, account state mutation, actual session, signature generation, storage coupling or dependency change. Full Clang 23 RPC configure/build in build/p02-rpc with existing local Boost.JSON, parallel 1; CTest 157/157 PASS; actual and negative graph checks --profile rpc PASS; install to build/p02-rpc-prefix PASS, session a81f150f-9307-4f90-aa95-f01fb1155817 exit 0. Independent consumer tests/consumer/siwe-account-rpc configured in build/p08-siwe-account-rpc-consumer (Ninja, Debug, /usr/bin/clang++-23, explicit installed prefix, OnchainBaseSdk_BOOST_JSON_PREFIX=/usr); build --parallel 1 and ctest --test-dir build/p08-siwe-account-rpc-consumer --output-on-failure --no-tests=error PASS 1/1 covering eight harness invocations, session 9cc0cd8c-a7f6-401a-9e83-30e5a3637604 exit 0. No fresh sanitizer for this test-only RPC integration, full optional profiles, independent provider truth, real EOA eligibility, actual nonempty code observation, raw wire correlation, full manual engineering authority audit or non-Linux qualification. Prior SiweAccount ASan/UBSan and independent real crypto/EVM tests remain recorded in ADR-0100, ADR-0101 and ADR-0104.
Next eligible increment: assess restricted SIWE grammar against pinned ERC-4361 and choose only justified additions with explicit independent policy; advance Basenames read-only reference discovery. P08 0/1; overall 8/12 (66.7%). No production session or public-chain writes.

## 2026-12-13 — P08 Basenames reference baseline

V0 test/reference-only increment at base 9e213f6a69b0e479b57ff24a6156aac8dbb52d72. Pinned Base contract sources and ERC-4361 blob reviewed; ADR-0106 records proposed bounded read-only architecture, distinct chain-specific reverse namespaces and six synthetic Cast namehash vectors. `python3 -B tests/basenames_reference.py` PASS 6/6; existing GCC 16.2 neutral CTest PASS 100/100; lexical architecture and pinned knowledge contract PASS. No production code, dependency, configure/build, CMake graph, public API or chain mutation. Full C++ guide reading and implementation remain open; Python Crypto unavailable, existing offline Cast reused. P08 0/1; overall 8/12 (66.7%).
Next eligible increment: implement restricted canonical ASCII namehash with Core/Crypto, use frozen fixture for independent real Keccak comparison and qualify invalid inputs, installed consumer and sanitizers; then native read-only resolver contracts. Full ENSIP-15 and deployment qualification remain independent open gates.

## 2026-12-13 — P08 local Basenames namehash (ADR-0107)

V3 additive default Basenames component at base bbf7fcc2653eda10e826a3a3e6e1588d0c6a0a1e. Core/Crypto only; restricted canonical ASCII namehash, root, explicit Base 8453/84532 reverse-node derivation, complete pre-dispatch validation and provider error propagation. GCC 16.2 neutral: `cmake -S . -B build/p09-gcc16-neutral`, `cmake --build build/p09-gcc16-neutral --parallel 1`, `ctest --test-dir build/p09-gcc16-neutral --output-on-failure --no-tests=error` PASS 104/104; actual/negative architecture PASS; install to build/p09-gcc16-prefix, session 86efa747-d224-494f-98ab-332905a29ca0 exit 0. Installed consumer: `cmake -S tests/consumer/basenames -B build/p08-basenames-consumer -G Ninja -DCMAKE_CXX_COMPILER=/opt/gcc-16.2.0/bin/g++ -DCMAKE_BUILD_TYPE=Debug` with explicit installed prefix and GCC runtime RPATH; build and CTest PASS 4/4. First sanitizer configure failed due stale ethash_DIR (session 2efa12d6-778f-43fb-aaed-149f573722d2). Corrected explicit prefix/config: `cmake -S . -B build/neutral-sanitizer -DONCHAIN_ENABLE_EXPERIMENTAL_KECCAK=ON` with ONCHAIN_KECCAK_PREFIX=build/ethash-sanitized-prefix and matching ethash_DIR (absolute paths); `cmake --build build/neutral-sanitizer --target onchain_basenames_tests onchain_basenames_keccak_tests --parallel 1`; `ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build/neutral-sanitizer -R '^identity\\.basenames\\.' --output-on-failure --no-tests=error` PASS 5/5, including six Namehash and two reverse-node independent vector comparisons, session 0b70954a-a716-40eb-9577-7a962fb97ba2 exit 0. Restored neutral sanitizer feature settings. Clang-format 18.1.3 and source layout PASS for four new C++ files. After formatting, short GCC rebuild timed out; durable retry full build, CTest 104/104, install, installed rebuild and CTest 4/4 PASS, session a4bb7cc4-ad9b-4f5e-905e-91d7ab6106c4 exit 0. Lexical architecture, pinned knowledge contract and diff check PASS. Full optional graph, full manual authority audit, non-Linux, LeakSanitizer/TSan, full ENSIP-15 and native/L1 resolution remain open. No new external dependency, Qt or network operations.

Next eligible increment: design and implement bounded native registry/resolver read-only calls using ABI/Contract owners; verify chain, node and destination, distinguish absent records from failures; then add block-correlated RPC composition and primary-name forward confirmation. Full ENSIP-15 remains an independent open gate. P08 0/1; overall 8/12 (66.7%).

## 2026-12-13 — P08 native Basenames resolver contract (ADR-0108)

V3 additive default BasenamesResolver at base 90e148de17913f3ed305962eccf2e7dcc499fd72. Passive registry resolver, chain-specific forward address and reverse-name calls; strict ABI decode, explicit absent/error separation, raw candidate cap and shared coinType mapping. No network dispatch or verified-primary claim. Pinned offline Cast selector and calldata comparisons, synthetic ABI spot checks. GCC 16.2 neutral `cmake -S . -B build/p09-gcc16-neutral`, `cmake --build build/p09-gcc16-neutral --parallel 1`, `ctest --test-dir build/p09-gcc16-neutral --output-on-failure --no-tests=error` PASS 108/108; `python3 scripts/check-build-architecture.py architecture.json build/p09-gcc16-neutral --config Debug` and `python3 tests/architecture_negative.py build/p09-gcc16-neutral` PASS; `cmake --install build/p09-gcc16-neutral --prefix build/p09-gcc16-prefix` PASS, session 539edfb0-3561-4583-8f2b-cfb38586ef36 exit 0. Installed consumer: `cmake -S tests/consumer/basenames-resolver -B build/p08-basenames-resolver-consumer -G Ninja -DCMAKE_CXX_COMPILER=/opt/gcc-16.2.0/bin/g++ -DCMAKE_BUILD_TYPE=Debug` with explicit installed prefix and GCC runtime RPATH; build --parallel 1 and CTest PASS 4/4. Clang 23 ASan/UBSan: `cmake -S . -B build/neutral-sanitizer -DONCHAIN_ENABLE_EXPERIMENTAL_KECCAK=ON` with existing ethash-sanitized-prefix and matching ethash_DIR; `cmake --build build/neutral-sanitizer --target onchain_basenames_tests onchain_basenames_keccak_tests onchain_basenames_resolver_tests --parallel 1`; `ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build/neutral-sanitizer -R '^identity\.basenames\.' --output-on-failure --no-tests=error` PASS 9/9 including previous independent Namehash/reverse-node vectors, session 3462ad97-9bd2-4131-9b49-370d38a729a1 exit 0. Neutral sanitizer configuration restored (unused ethash_DIR warning). Formatter/layout 5 files, lexical architecture, pinned knowledge contract and diff check PASS. Full optional profiles, non-Linux, leak detection, complete authority audit, pinned inherited ENS dependency revision, real deployment/RPC integration, normalization and primary confirmation not verified.

Next eligible increment: isolated native registry/resolver read-only fixture, explicit deployment/chain/block correlation and primary-name forward confirmation; use existing RPC/Contract owners without implicit fallback. Full ENSIP-15 remains separate. P08 0/1; overall 8/12 (66.7%).

## 2026-12-13 — P08 block-correlated native Basenames RPC (ADR-0109)

V3 additive optional BasenamesResolverRpc at base 9c06cb0484e539ac844e4832870fa760e5379e48. One-shot registry/address/name reads use correlated RPC IDs, chain check, EIP-1898 canonical block hash and height/hash recheck before observation; no primary confirmation or deployment proof. Clang 23 RPC profile: `cmake -S . -B build/p02-rpc`, `cmake --build build/p02-rpc --parallel 1`, `ctest --test-dir build/p02-rpc --output-on-failure --no-tests=error` PASS 168/168; `python3 scripts/check-build-architecture.py architecture.json build/p02-rpc --config Debug --profile rpc`, `python3 tests/architecture_negative.py build/p02-rpc --profile rpc`, `cmake --install build/p02-rpc --prefix build/p02-rpc-prefix` PASS; session 219af214-a7ea-4b88-989f-4bbcc0847f4e exit 0. Installed consumer configured from tests/consumer/basenames-resolver-rpc with Ninja, Clang 23, Debug, explicit installed SDK prefix and OnchainBaseSdk_BOOST_JSON_PREFIX=/usr; build and CTest PASS 3/3. ASan/UBSan RPC profile: `cmake -S . -B build/p03-rpc-sanitizer`, `cmake --build build/p03-rpc-sanitizer --target onchain_basenames_resolver_rpc_tests onchain_basenames_resolver_tests onchain_basenames_tests --parallel 1`, `ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build/p03-rpc-sanitizer -R '^identity\\.basenames\\.' --output-on-failure --no-tests=error` PASS 11/11; session 2574569a-6fd2-4194-a885-bb000f6149e4 exit 0. Formatter/layout 3 files, lexical architecture and knowledge contract PASS. Scripted transport only; no new EVM execution fixture, full ENSIP-15, primary-name confirmation, deployment verification, all-platform/all-profile or complete manual authority audit. No new dependency; optional RPC reuses existing Boost.JSON. Leak detection disabled.

Next eligible increment: compose same-block registry, reverse-name and forward-address observations with exact resolver/node/account correlation, then independently qualify against isolated native registry/resolver contract execution. Full normalization, deployment qualification and financial API work remain separate. P08 0/1; overall 8/12 (66.7%).

## 2026-12-13 — P08 primary-name correlation (ADR-0110)

V3 additive API in BasenamesResolverRpc at base 0501e9bbef3fc8a2ac6f6f8d915184f46662be19. Correlates four trusted native observations against recomputed exact node, chain, block, destination and calldata; distinguishes missing records, wrong account and provider failures. Clang 23 RPC profile: `cmake -S . -B build/p02-rpc`, `cmake --build build/p02-rpc --parallel 1`, `ctest --test-dir build/p02-rpc --output-on-failure --no-tests=error` PASS 169/169; actual and negative RPC architecture gates, install to build/p02-rpc-prefix PASS; session 0989e8fc-222d-4941-b520-59f31648005b exit 0. Installed consumer reconfigured and rebuilt with Clang 23, explicit prefix and existing Boost.JSON, CTest 4/4 PASS. RPC ASan/UBSan profile configured and built three Basenames test targets; `ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build/p03-rpc-sanitizer -R '^identity\.basenames\.' --output-on-failure --no-tests=error` PASS 12/12; session b17db673-fefb-4fbd-9829-a80c85c8d364 exit 0. Source layout (3 files), lexical architecture, knowledge contract and diff checks PASS. Confirmation uses synthetic observations and a deterministic test-only provider; independent real Keccak and isolated contract execution for this composition remain unverified. No new external dependencies or network writes. Leak detection, other platforms, full profiles, full ENSIP-15 and comprehensive manual authority audit remain open.

Next eligible increment: independent isolated native registry/resolver EVM fixture using real Keccak and same-block read sessions through primary-name correlation. Deployment qualification, full normalization and remaining P08 financial API contracts stay open. P08 0/1; overall 8/12 (66.7%).

## 2026-12-13 — P08 isolated native Basenames EVM (ADR-0111)

Standalone installed-package consumer exercises four real native record reads and same-block confirmation using Ethash Keccak and three synthetic pure Solidity contracts in the pinned network-disabled Anvil fixture, Base Sepolia chain ID 84532, zero unlocked accounts. Exact 12 read requests, independently frozen node/selector/coin-type expectations, code and head recheck. Solidity 0.8.30 artifact reproduction PASS. Existing Clang 23 RPC+Keccak profile configure/build, CTest 173/173, actual architecture check with rpc and keccak profiles, install to build/p02-rpc-prefix, standalone consumer build and CTest installed.identity.basenames.evm 1/1 PASS (7.48 s); session 38301443-bdb2-4ddb-80ff-09950247e675 exit 0. Explicit existing Boost.JSON /usr and ethash-v1.1.0-prefix; no new production dependencies or source/API change. No real deployment, full ENSIP-15, independent finality, live network or sanitizer qualification of this new fixture.

Next eligible increment: qualify native Base deployment and normalization boundaries, then remaining P08 Verify, Earn and Stocks contracts. P08 remains open; overall 8/12 (66.7%).

## 2026-12-13 — P08 restricted ASCII normalization and deployment reference (ADR-0112)

Additive normalizeAsciiName API, explicit ASCII A-Z mapping with existing strict validation, no change to nameHash or confirmation semantics. Tests cover all 256 single-byte inputs, idempotence, mixed case, malformed labels and length boundaries. Clang 23 RPC+Keccak configure/build, CTest 174/174, actual architecture gate, install and rebuilt isolated EVM consumer CTest 1/1 (5.14 s), session 6728ece3-aaa2-4a24-ae10-6d21971725a8 exit 0. Neutral ASan/UBSan targeted 5/5 (leak detection disabled); GCC 16.2 neutral configure/build, CTest 109/109, actual architecture gate, install and rebuilt standalone consumer 5/5, session 0476545c-0878-4d91-9d46-18e3c2ae2800 exit 0. Formatter and lexical architecture checked. Published registry/proxy addresses recorded from pinned Base README; no live RPC, deployment code or proxy state verification. Full ENSIP-15, complete manual authority audit, other platforms and release qualification remain open. No new dependency.

Next eligible increment: start P08 Verify service contract discovery and bounded implementation; keep full ENSIP-15 and live deployment qualification as explicit independent gates, not silently accepted. Continue Earn and Stocks after Verify. P08 remains open; overall 8/12 (66.7%).

## 2026-12-13 — P08 Base Verify response contract (ADR-0113)

Additive optional Verify component, strict bounded JSON response projection with wallet/action correlation, distinct negative status reports, no request dispatch or token authorization. Official Base Verify demo docs/api.md and docs/core-concepts.md blob revisions recorded in ADR-0113. Clang 23 RPC+Keccak full configure/build, CTest 178/178, actual architecture gate and install PASS, session 4ee16733-8ae9-450c-a7f0-14c627f60c18 exit 0. Standalone installed consumer CTest 4/4 PASS; targeted Clang 23 ASan/UBSan CTest 4/4 PASS (leak detection disabled), session 4b9fb40d-34aa-42f4-b8c1-cc9fc17e5f1d exit 0. Pinned formatter/layout and lexical architecture PASS. All data synthetic; no live API access, secret, authenticated transport, resource-aware SIWE validation or atomic token consumption established. No new dependency; existing optional JSON backend reused. Full engineering authority and platform qualification remain open.

Next eligible increment: independently validate the service-specific signed SIWE resource/trait policy and backend request boundary; do not dispatch without authenticated backend authorization and documented access. Atomic token consumption and live service qualification remain separate. Continue Earn and Stocks after the bounded Verify contract. P08 open; overall 8/12 (66.7%).

## 2026-12-13 — P08 restricted Verify resource policy (ADR-0114)

Additive validateRequest API with exact backend-owned provider/action/trait resource-set correlation, reuse of restricted SIWE prefix validator, preservation of full original message, and no signature-verification or dispatch claim. Clang 23 RPC+Keccak full build, CTest 180/180, actual architecture gate, install and installed consumer 6/6 PASS, session 8607fb42-c819-42ac-959b-9110f71c3a6f exit 0. Targeted ASan/UBSan 6/6, lexical architecture, pinned formatter/layout and diff checks PASS, session 38b15998-e12e-4c79-95c6-06bc167bb225 exit 0; leak detection disabled. Official source blobs and compatibility boundaries recorded in ADR-0114. No new external dependencies. Statements, fractional timestamps, string/list traits, complete signature verification, replay consumption, live access and comprehensive manual authority audit remain open.

Next eligible increment: complete resource-aware signature verification over the original message using existing cryptographic owners; preserve default SIWE profile and add real signature fixtures. Then authenticated backend request boundary and atomic token consumption; Earn and Stocks remain pending. P08 open; overall 8/12 (66.7%).

## 2026-12-13 — P08 exact Verify message signature recovery (ADR-0115)

Additive VerifiedRequest API validates exact provider/action/trait policy and full original message, checks ERC-55 spelling and computes the ERC-191 digest over original bytes including Resources, and requires exact recovered account. Owning projection retains the original signed data and policy correlation. Clang 23 RPC+Keccak full configure/build, CTest 181/181, actual architecture gate, install and installed consumer 7/7 PASS (session cb513d73-f798-4125-aecb-b1cb87f07655 exit 0). Targeted ASan/UBSan 7/7, lexical architecture and diff check PASS (session 6d680b6b-6026-4745-82f3-b2861a3dcc07 exit 0; leak detection disabled). Pinned formatter/layout verified 3 files. Provider stand-ins use existing synthetic SIWE fixture outputs, not an independent signature of the Verify message; original preimage is checked byte-for-byte. New offline signature fixture generation was blocked; no alternate signing attempted. Positive real-crypto Verify fixture, EOA eligibility, replay consumption, authenticated dispatch, live access, full manual authority audit and other platform qualification remain open. No new external dependency.

Next eligible increment: implement the passive backend request projection and explicit replay-consumption boundary; require an independently authorized resource-bearing signature fixture for real-crypto qualification, keep authenticated dispatch and token consumption separate. Earn and Stocks remain pending. P08 open; overall 8/12 (66.7%).

## 2026-12-13 — P08 Verify challenge consumption (ADR-0116)

Additive consumeRequest API revalidates the exact resource-bearing signed message against current policy and time and forwards full identity, scope, nonce, message and digest to the existing application-owned SiweChallenge Store boundary. Distinct outcomes fail closed; no retry or dispatch. Clang 23 RPC+Keccak configure/build, CTest 182/182, actual architecture gate, install and installed consumer 8/8 PASS (session 082ea8f8-6fa6-4838-8914-7e1e9ef6f934 exit 0). Targeted ASan/UBSan 8/8, lexical architecture and diff checks PASS (session 8a8ddcfe-4e4c-47d3-88be-2a5cc4827dbf exit 0; leak detection disabled). Pinned formatter/layout verified three files. Test double validates exact forwarded fields, local rejection before store access, duplicate consumption and all store outcomes; it is not evidence of durable concurrent Verify-store behavior. No new external dependencies. Positive real-crypto fixture, persistent Verify store qualification, backend serialization and authenticated dispatch, service token consumption, live access and comprehensive manual authority audit remain open.

Next eligible increment: passive backend request serialization and response correlation, separately qualify durable Verify challenge consumption; retain real-crypto and live-service gates. Earn and Stocks remain pending. P08 open; overall 8/12 (66.7%).

## 2026-12-13 — P08 Verify backend request projection (ADR-0117)

Additive move-only PreparedRequest API serializes the exact signed message and conventional 65-byte EOA signature into the documented two-field JSON payload before attempting challenge consumption. Only confirmed consumption yields the payload; response decoding uses owned wallet/action expectations. No automatic dispatch, credentials, transport or retry. Clang 23 RPC+Keccak full configure/build, CTest 183/183, actual architecture gate, install and installed consumer 9/9 PASS (session 7ee89534-7676-4c93-8e6c-bfef6c9e36a8 exit 0). Targeted ASan/UBSan 9/9, lexical architecture and diff checks PASS (session 09766137-2469-45de-b2b2-86e0c2fb5568 exit 0; leak detection disabled). Pinned formatter/layout verified three files. Synthetic provider and store doubles; no proof of live service acceptance, independent response authentication, durable Verify-store behavior or valid resource-bearing cryptographic fixture. The backend owns authenticated association and dispatch timing; move-only ownership is not an exactly-once dispatch guarantee. No new external dependencies. Full manual authority audit and platform qualification remain open.

Next eligible increment: qualify the application-owned durable Verify challenge boundary and define atomic service-token consumption; authenticated transport, real cryptographic fixture and live-service access remain independent gates. Earn and Stocks remain pending. P08 open; overall 8/12 (66.7%).

## 2026-12-13 — P08 Verify token consumption and durable challenge fixture (ADR-0118)

Additive PreparedRequest::consumeToken and TokenStore interface; stable application ID plus exact token uniqueness, no wallet/session/action partition; exact wallet/action response correlation, one atomic store attempt, no automatic retry or reward grant. Initial build e6f46877-905c-4612-86a5-2b7298ef63f9 failed on test-double non-default-constructible Core fields; corrected explicit zero initialization. Final Clang 23 RPC+Keccak configure/build, CTest 184/184, actual architecture gate, install, installed Verify consumer 10/10, new installed SQLite Verify challenge consumer 8/8 (4.84 s), and rebuilt original GCC 16.2 installed SIWE SQLite consumer 8/8 (7.11 s), session ea8d826b-00df-45ac-9ca1-12bd05af4e08 exit 0. Both SQLite consumers share test-only store; full resource-bearing challenge text bound; restart, concurrent processes, before/after commit process exit, lost ack, binding, clock, unavailable cases PASS. Targeted Clang ASan/UBSan Verify 10/10, lexical architecture and diff checks PASS, session 0b9d648e-153c-4177-b5f8-38120453b713 exit 0; leak detection disabled. Pinned formatter/layout 6 files and knowledge contract PASS. No new production external dependency. SQLite Verify fixture uses synthetic crypto, normal SDK and system SQLite; no instrumented SQLite integration or physical power-loss claim. TokenStore is tested with a synchronous double only, not a durable token-store fixture. Real resource-bearing signature, authenticated transport, live service access, production persistence, other platforms and full manual authority audit remain open.

Next eligible increment: qualify durable TokenStore uniqueness and consumption across wallets and process restarts with a standalone fixture; retain real-crypto, authenticated transport and live-service gates. Continue P08 Earn and Stocks contract discovery. P08 remains open; overall 8/12 (66.7%).

## 2026-12-13 — P08 durable Verify token store fixture (ADR-0119)

Standalone installed Verify consumer exercises PreparedRequest::consumeToken against a disposable SQLite store with exact binary (application, token) primary key, wallet/action audit fields, bound values, BEGIN IMMEDIATE, synchronous FULL, DELETE journaling. Nine scenarios cover restart, cross-wallet/action duplicate rejection, namespace and token-case separation, competing wallet processes, before/after-commit exits, lost acknowledgement, policy rejection and unavailable database/schema. Check exact stored records and integrity after independent processes. Clang 23 installed Verify SQLite build and CTest 17/17 (9 token + 8 challenge; 8.46 s), original GCC 16.2 SIWE SQLite regression 8/8 (4.45 s), lexical architecture and diff check PASS, session 76bc576c-3d40-431e-a19e-f6e6d254824e exit 0. Pinned source layout for two modified C++ fixture files PASS. No production API/ABI, target graph or runtime dependency changes. Synthetic crypto and one-shot local challenge double isolate token persistence; actual challenge persistence has separate evidence. No new instrumented integration, physical power-loss, production store, real signature, live API, authenticated transport or comprehensive manual authority audit claim.

Next eligible increment: discover authoritative P08 Earn service contract and implement bounded passive read-only API, followed by Stocks. Verify real resource-bearing signature, authenticated transport/live access and production qualification remain explicit independent gates. P08 remains open; overall 8/12 (66.7%).

## 2026-12-13 — P08 Base Earn vault discovery (ADR-0120)

Add optional Earn component and bounded passive mainnet vault catalog projection using existing Core and JSON owners. Official Base Earn overview/list-vaults/get-vault references recorded in ADR-0120. Tests cover both provider modes, independent token decimals, optional field presence, page metadata, wrong types/network/provider/mode/address, duplicate IDs/keys, HTTP status and size limits. Initial build 3d32f1b0-dcd2-43b0-a6b3-cbf6d8afb80b failed on test-only optional comparisons; corrected explicit presence/value checks. Final Clang 23 RPC+Keccak build, CTest 188/188, actual architecture gate, install and standalone Earn consumer 4/4 PASS, session 1ce4cd8f-0c05-4dbb-9450-684e74a3b555 exit 0. Targeted ASan/UBSan 4/4, lexical architecture and diff checks PASS, session f55447c6-df7a-41cb-96fb-3e9c4209bc79 exit 0; leak detection disabled. Pinned formatter/layout verified three files. Synthetic fixtures only; no live service, deployment validation, metrics, fees, incentive projection, pagination traversal, writes or financial actions. No new external dependency. Full engineering-authority audit and platform qualification remain open.

Next eligible increment: extend Earn read-only vault detail, metrics and position projection against documented schema, then independent service access and deployment qualification; continue Stocks. No implicit financial actions. P08 remains open; overall 8/12 (66.7%).

## 2026-12-13 — P08 Base Earn vault details and metrics (ADR-0121)

Additive decodeVault and VaultPolicy enforce independent identity, provider, contract/token addresses and decimal correlation. Exact signed APY basis points with checked component sums, optional UTC Gregorian whole-second timestamps, bounded unsigned USD decimal text and canonical UInt256 atomic amounts. Existing catalog unchanged. Clang 23 RPC+Keccak full configure/build, CTest 190/190, actual architecture gate, install and installed Earn consumer 6/6 PASS, session 661583ad-cf82-4c25-82de-07c8f4bbb39d exit 0. Targeted ASan/UBSan 6/6, lexical architecture and diff checks PASS, session 07e19f85-61cc-4a3b-bb5c-1ca4f442d099 exit 0; leak detection disabled. Pinned formatter/layout three files PASS. Synthetic fixtures; no live API, onchain provenance, freshness verification, catalog metric projection, fee/incentive projection or financial action. No new external dependencies. Full manual authority audit and other platforms remain open.

Next eligible increment: bounded Earn position and earnings projections against documented schema and independent wallet/vault expectations; retain live-service/deployment gates and continue Stocks. P08 remains open; overall 8/12 (66.7%).

## 2026-12-13 — P08 Base Earn positions and earnings (ADR-0122)

Additive decodePosition, decodePositions and decodeEarnings; bounded independent wallet/vault policy, exact unsigned balances and signed-magnitude returns, optional USD text, reward availability, provider-specific net assets, period and custom window correlation. Official List Positions, Get Position and Get Earnings documentation reviewed. Clang 23 RPC+Keccak full configure/build, CTest 192/192, actual architecture gate, installation and standalone Earn consumer 8/8 PASS, session ce23208d-ef8d-4b15-b9e2-fbc5947eae42 exit 0. Targeted ASan/UBSan 8/8, lexical architecture and diff checks PASS, session 91574f61-121c-4a98-ade3-a4d8dfe24874 exit 0; leak detection disabled. Pinned formatter/layout verified three C++ files. Synthetic fixtures only; no live provenance, rolling-window duration/freshness validation, full schema qualification, automatic pagination, reward token approval, claims or other financial actions. No new external dependencies. Complete manual authority audit and other platforms remain open.

Next eligible increment: read-only Earn redemption status and documented fees/incentives projections, then Stocks contract discovery. Keep authenticated service access, onchain qualification, real Verify crypto and production release gates separate. No implicit financial actions. P08 remains open; overall 8/12 (66.7%).

## 2026-12-13 — P08 Earn redemption and incentive observations (ADR-0123)

Additive decodeRedemption and decodeVaultObservation preserve independent Upshift wallet/vault/date correlation, exact gross/net atomic units and checked difference, simulation diagnostic consistency, documented incentive availability/staleness and bounded reported campaign count. Existing VaultDetails layout and decodeVault semantics retained; no campaign schema or fee schedule invented. Official Get Redemption, List Vaults and Get Vault references recorded. Clang 23 RPC+Keccak full configure/build, CTest 194/194, actual architecture gate, installation and standalone Earn consumer 10/10 PASS, session 0f189a69-bcce-43ae-b178-25f2565c4fe5 exit 0. Targeted ASan/UBSan 10/10, lexical architecture and diff checks PASS, session 24ce3ac6-0f19-4c7b-b53e-7e0d76bcfc98 exit 0; leak detection disabled. Pinned formatter/layout three C++ files PASS. Synthetic fixtures only; no actual service access, deployment verification, freshness, complete schema or financial actions. No new external dependencies. Full manual authority audit and platform qualification remain open.

Next eligible increment: authoritative Tokenized Stocks API contract discovery and bounded passive read-only projection. Earn live service, deployment provenance, unsigned transaction validation, campaign contents and fee schedule remain independent gates. Verify real-crypto/live service and production qualification remain open. No implicit financial actions. P08 remains open; overall 8/12 (66.7%).

## 2026-12-13 — P08 Tokenized Stocks reference catalog (ADR-0124)

Add optional Stocks component using existing Core and JSON owners. Official Base documentation overview/list-tokenized-stocks reviewed. Bounded passive catalog projection with distinct contract and security identifiers, normalized supply/multiplier/NAV wire number spelling, optional UTC timestamps and opaque paused-feature codes, unknown versus explicit zero, duplicate contract rejection and opaque pagination. Clang 23 RPC+Keccak full configure/build, CTest 198/198, actual architecture gate, installation and standalone Stocks consumer 4/4 PASS, session fb9c6ea8-afd1-4d4d-8eb0-5f8cffb7f272 exit 0. Targeted ASan/UBSan 4/4, lexical architecture and diff checks PASS, session 9c543d0e-e562-4f4d-b5e7-8bad5d322d02 exit 0; leak detection disabled. Pinned formatter/layout three files PASS after correction of declaration comment layout. No new external dependencies. Synthetic fixtures only; no live access, authenticated provenance, trading, custody, wallet information, eligibility, ISIN checksum, full schema or production qualification. Local 100-record limit; larger service pages and automatic pagination not supported. Full manual engineering-authority audit and other platforms remain open.

Next eligible increment: Stocks protocol contract addresses, NAV feed discovery and normalized supply projection against independently selected chain/token identity. Then metadata, prospectuses and corporate actions. Verify, Earn and Stocks live service and deployment qualification remain independent gates. P08 remains open; overall 8/12 (66.7%).

## 2026-12-13 — P08 Stocks protocol, NAV feed and normalized supply (ADR-0125)

Additive decodeProtocolContracts, decodeNavFeed and decodeTotalSupply; independent chain/token selection, bounded complete list validation, exact canonical numeric chain IDs, nonzero binary address validation, duplicate rejection, optional missing feed and exact normalized supply JSON number lexeme. Official Base endpoint documentation reviewed; scalar supply does not echo identity and depends on caller-owned association. Clang 23 RPC+Keccak full configure/build, CTest 201/201, actual architecture gate, installation and standalone Stocks consumer 7/7 PASS, session 22e8ab41-7d5e-4dc5-bef4-81a3b9c80bd1 exit 0. Targeted ASan/UBSan 7/7, lexical architecture and diff checks PASS, session 88fa654c-2a7b-4152-bc25-edd341fd3ada exit 0; leak detection disabled. Pinned formatter/layout verified three files. No new external dependency. Synthetic fixtures only; no live access, EIP-55 checksum, onchain provenance, price feed rounds or freshness, automatic transport, financial execution, other platform qualification or comprehensive manual authority audit.

Next eligible increment: documented Stocks token metadata, cached prospectus list and passive document-reference handling, then corporate actions. Keep live service, onchain contract/feed provenance, EIP-55 qualification and remaining Verify/Earn production gates independent. P08 remains open; overall 8/12 (66.7%).

## 2026-12-13 — P08 Stocks metadata and cached prospectuses (ADR-0126)

Additive decodeMetadata and decodeProspectuses; independent Base mainnet contract/ticker correlation, stable API route checks, optional bounded text, uppercase cache ticker, separate underlying ISIN, primary/supplementary type, Gregorian date and restricted ADGM PDF path. No download or redirect traversal; no inferred document availability from stable links. Official Get Token Metadata, List Cached Prospectuses, Get Token Prospectus and Get Token Icon documentation reviewed. Clang 23 RPC+Keccak full configure/build, CTest 203/203, actual architecture gate, installation and standalone Stocks consumer 9/9 PASS, session 21a8ac24-486b-42fe-9e93-1a167d7e0390 exit 0. Targeted ASan/UBSan 9/9, lexical architecture and diff checks PASS, session e6b275df-863c-4218-9de3-7bd4200e8ffa exit 0; leak detection disabled. Pinned formatter/layout three files PASS. No new external dependency. Synthetic fixtures only; restricted ASCII and ADGM document path profile may reject legitimate service values. No live service, document provenance, redirect processing, corporate actions, other platform or complete manual authority audit qualification.

Next eligible increment: Stocks corporate action list and detail, independent UUID/token correlation, status, exact multiplier values and reported onchain announcement history. Keep live API and deployment qualification, document provenance, real Verify crypto and Earn production gates separate. P08 remains open; overall 8/12 (66.7%).

## 2026-12-13 — P08 Stocks corporate actions (ADR-0127)

Additive decodeCorporateActions and decodeCorporateAction; bounded summary page, independent UUID/contract/ticker correlation, exact URI and status validation, normalized multiplier lexemes, opaque announcement event IDs, chronological history with nanosecond timestamp comparison, canonical uint64 block numbers and correlated transaction references. Official List/Get Corporate Action documentation reviewed. Clang 23 RPC+Keccak full configure/build, CTest 205/205, actual architecture gate, installation and standalone Stocks consumer 11/11 PASS, session eab661be-fab5-45b9-b1fb-f8382d8a96cb exit 0. Targeted ASan/UBSan 11/11, lexical architecture and diff checks PASS, session 585dbb1c-2f0d-4bcf-909d-26edd80860d0 exit 0; leak detection disabled. Pinned formatter/layout three C++ files PASS. No external dependency. Synthetic fixtures only; local URI/UUID/ASCII/status/history limits can reject legitimate service representations. No live service, onchain provenance, economic entitlement, schedule execution, balance adjustment, other platform or complete manual engineering-authority audit qualification.

Next eligible increment: audit P08 documented endpoint coverage and passive HTTP request/response association, qualify independent live-read schema only where authorized and available, and close outstanding local Verify real-crypto and Earn/Stocks contract gates. P08 remains open; overall 8/12 (66.7%). No implicit financial actions.

## 2026-12-13 — P08 Stocks read request plans (ADR-0128)

Additive ReadRequest owns fixed-origin GET targets and independent decoder policy for all eight documented JSON routes; bounded explicit pagination, opaque percent-encoded cursor replacement and retained filters, typed response correlation without dispatch. Initial configuration session a5d31167-097a-4635-ab90-f93d59c4c318 failed because a closing CMake foreach parenthesis was omitted in two registrations; corrected before final build. Final Clang 23 RPC+Keccak full configure/build, CTest 206/206, actual architecture gate, installation and standalone Stocks consumer 12/12 PASS, session 02320fe9-a0ab-4513-b94e-f87ab996f3b5 exit 0. Targeted ASan/UBSan 12/12, lexical architecture and diff checks PASS, session dc522625-0fa9-4a9b-ab9c-a46d3f6cc84c exit 0; leak detection disabled. Pinned source layout three C++ files PASS. Synthetic tests only; caller owns actual response association, origin authentication and cursor provenance. No external dependencies, automatic transport, document/icon retrieval, live service, deployment verification, platform or full manual authority audit qualification.

Next eligible increment: bounded Earn GET request planning and independent policy correlation, followed by abstract HTTP integration and remaining P08 endpoint/qualification gates. Stocks document/icon retrieval, live service, onchain provenance, Verify real cryptographic fixture and Earn production gates remain independent. P08 open; overall 8/12 (66.7%). No implicit financial actions.

## 2026-12-13 — P08 Earn read request plans (ADR-0129)

Additive ReadRequest owns fixed-origin GET targets and independent wallet/vault policy for all six documented read routes, including the existing VaultObservation decoder, custom earnings UTC bounds with encoded colon separators, and independently selected redemption date. Positions owns a bounded vault-policy set; borrowed views are reconstructed during correlation. Official List Vaults, Get Vault, List Positions, Get Position, Get Earnings and Get Redemption references reviewed. Documented list responses contain continuation metadata but no documented continuation query parameter; no invented pagination traversal. Clang 23 RPC+Keccak full configure/build, CTest 207/207, actual architecture gate, installation and standalone Earn consumer 11/11 PASS, session 1a86681f-1bf0-4b71-b243-a495531b7b46 exit 0. Initial sanitizer dispatch rejected by shared two-session limit; retried after capacity became available without interrupting other sessions. Targeted ASan/UBSan 11/11, lexical architecture and diff checks PASS, session a268447a-d1be-40df-86db-3a72ce7f30d1 exit 0; leak detection disabled. Pinned formatter/layout three files PASS. Synthetic fixtures only; caller owns origin authentication and actual response association. No external dependencies, credentials, dispatch, automatic pagination, write routes, financial effects, live qualification or comprehensive manual authority audit.

Next eligible increment: abstract HTTP bridge for Earn and Stocks read plans with bounded request/response lifetime, origin association and typed transport/service failures; qualify via local synthetic transports. Keep actual authenticated transport, live API, document retrieval, Verify real-crypto and Earn write validation separate. P08 remains open; overall 8/12 (66.7%). No implicit financial actions.

## 2026-12-13 — P08 Earn/Stocks abstract HTTP read bridge (ADR-0130)

Add optional ReadHttp module and installed component; owning typed GET plans, caller-declared origin match, bounded HTTP reply limit, Accept JSON, restricted single Content-Type validation for HTTP 200, separate start/transport/service/local failures, and owning completion for inline/deferred delivery. Clang 23 RPC+Keccak full configure/build, CTest 210/210, actual architecture gate, installation and standalone ReadHttp consumer 3/3 PASS, session 8ce779a3-893a-41f6-811a-6803e6d5510a exit 0. Targeted ASan/UBSan 3/3, lexical architecture and diff checks PASS, session e64c6e53-f3ed-4e94-8a0f-35f0d74bc7c1 exit 0; leak detection disabled. Pinned source layout three C++ files PASS. Local scripted adapter only; caller declaration is not authenticated origin proof, adapter owns actual association and exactly-once delivery. No new external dependency, credentials, automatic network dispatch, retry, redirect, pagination or financial effects. Live service, concrete TLS integration, document retrieval, other platforms and comprehensive manual authority audit remain open.

Next eligible increment: qualify ReadHttp with the existing concrete HTTPS adapter in a controlled local TLS fixture, preserving fixed-origin authentication and no live service traffic; evaluate remaining P08 document, Earn and Verify qualification gates. P08 remains open; overall 8/12 (66.7%).

## 2026-12-13 — P08 local TLS bridge fixture (ADR-0131)

Clang 23 combined RPC/HTTPS targeted build and local TLS tests 3/3 PASS; session 0904601c-80fb-4866-a1c0-6c17d355f02c exit 0. Test-only source and build graph changes. Local TLS identity is localhost; the service origin label is synthetic and cannot establish actual production origin association. Installed consumer registered but not executed; combined full regression, actual combined architecture and sanitizer remain open. Next eligible increment: establish enforceable concrete adapter origin binding, then independently qualify installed HTTPS consumer and remaining profile gates. Preserve no live service traffic or implicit financial actions. P08 open, 8/12 phases (66.7%).

## 2026-12-13 — P08 concrete ReadHttps origin binding (ADR-0132)

Additive nonvirtual HttpsHttpTransport::matchesOrigin and optional ReadHttps component in the combined RPC/HTTPS profile. Concrete submit checks the retained TLS DNS identity and exact port 443 before acceptance; no caller declaration. Abstract ReadHttp retains its existing contract. Clang 23 p02-https configure and targeted ReadHttps build, CTest 4/4 PASS (1.94 s), session 6b43c257-928b-46a2-84bf-afd8f9a91c4f exit 0. Rebuilt existing HTTPS test target and ran combined targeted regression 13/13 PASS (11.86 s), session c0237ee5-b739-444c-87ba-7e828a047d49 exit 0. Local fixture rejects incompatible service origins; configured matching service endpoints are cancelled before polling and report NotSent. No external service traffic or service-specific certificate. Pinned source layout five C++ files PASS after correcting an existing SYN-024 spacing issue and formatting the touched HTTPS implementation; lexical architecture and diff checks PASS. No new external dependencies. Existing layout and virtual interface retained; comprehensive ABI comparison not performed. Installed component and consumer registrations added but not executed; full combined-profile build/test, actual compiler-scanned architecture gate, ASan/UBSan, live service and full manual authority audit remain unverified.

Next eligible increment: full combined RPC/HTTPS build, actual architecture gate, installed ReadHttps consumer and targeted sanitizer qualification using existing pinned dependency prefixes; continue remaining P08 gates without implicit financial actions. Overall P08 remains open; 8/12 phases (66.7%).


## 2026-12-13 — P08 ReadHttps combined-profile qualification (ADR-0132)

Clang 23 RPC+Keccak+HTTPS full configure/build, CTest 231/231 PASS (19.94 s), actual compiler-scanned architecture gate PASS, installation and standalone installed ReadHttps consumer 4/4 PASS (2.24 s), session 9afb4a77-ecb4-4ca5-84e7-d2c7945804e2 exit 0. Targeted Clang 23 ASan/UBSan ReadHttps 4/4 PASS, session 8b4e700e-d399-4229-9054-0d00987d2a5e exit 0; leak detection disabled. Pinned source layout five files and lexical architecture PASS. Initial broader RPC/HTTPS/WSS rebuild session a59c6fa6-6639-408a-8f58-601ef095b3d6 intentionally stopped (SIGTERM) at 155/493 to reuse the warm RPC build; WSS was excluded from the completed profile. Existing build caches p02-rpc and p03-rpc-sanitizer now enable HTTPS. Existing HTTPS installation prefix reused; not a clean-prefix qualification. No production source, API, ABI or dependency change in this verification increment. Local fixtures only; authenticated live service, comprehensive ABI comparison, other platforms, complete manual authority audit and release qualification remain open.

Next eligible increment: audit the remaining P08 service-contract and qualification gates, distinguishing locally verifiable read-only work from independently authorized live service access and financial actions. P08 remains open; overall 8/12 phases (66.7%).

## 2026-12-13 — P08 Stocks passive asset references (ADR-0133)

Additive AssetReadRequest for the documented non-JSON icon and prospectus GET routes. Own token/ticker policy and target; interpret HTTP 302 with exactly one bounded Location, distinguish documented 400/404/503 outcomes by endpoint, reject unexpected Location and unsupported statuses. Icon reference is opaque HTTPS-prefixed text, not a validated URL or approved destination; prospectus uses existing restricted ADGM path. No retrieval, automatic redirect, transport integration or provenance claim. Official Base Get Token Icon and Get Token Prospectus documentation reviewed. Clang 23 RPC+Keccak+HTTPS configure/build, CTest 232/232, actual compiler-scanned architecture gate and installation PASS; session 543e4383-d8d5-4ac6-8826-efb26e0d5824 then failed at installed Stocks consumer because cached OnchainBaseSdk_DIR still selected the old RPC-only installation. Explicitly corrected package directory; rebuilt installed Stocks consumer 13/13 PASS, targeted ASan/UBSan 13/13 PASS (leak detection disabled), session b8fed8a6-018d-4dfa-8121-89cf63b773e3 exit 0. Initial sanitizer dispatch rejected by shared session capacity; no other project process interrupted. Pinned source layout three files, lexical architecture and diff checks PASS. No external dependency, live service access, clean-prefix qualification, complete ABI comparison or comprehensive manual authority audit. Synthetic fixtures only.

Next eligible increment: integrate passive asset reference plans with the existing HTTP/HTTPS read boundary, preserve explicit no-follow behavior and header multiplicity; then remaining Earn and Verify qualification. P08 remains open; overall 8/12 phases (66.7%).

## 2026-12-13 — P08 Stocks asset HTTP integration (ADR-0134)

Additive AssetReadRequest overloads for ReadHttp and ReadHttps; owned AssetResult, fixed-origin GET, bounded ignored body (16 KiB or smaller caller limit), preservation of Location multiplicity, typed service/status and transport errors, and no redirect traversal. Local scripted and loopback TLS fixtures; concrete Coinbase origin check rejects localhost, matching configuration cancelled before polling. Clang 23 RPC+Keccak+HTTPS full configure/build, CTest 234/234, actual compiler-scanned architecture gate, installation, standalone ReadHttp 4/4 and ReadHttps 5/5 PASS, session 7d3748ef-1b35-4668-a147-d9433a3dd3c8 exit 0. Targeted ASan/UBSan 9/9 PASS, session c3db8867-64b7-4170-ab9f-2bb92d01efeb exit 0; leak detection disabled. Pinned formatter/layout six C++ files, lexical architecture and diff checks PASS. No new external dependency. Existing installation prefix reused; no clean-prefix or comprehensive ABI qualification. No external service traffic, file retrieval, redirect destination validation, live schema or full manual engineering-authority audit qualification. Icon location remains opaque untrusted reference text.

Next eligible increment: remaining Earn documented read-side incentive and fee projections, followed by independent Verify and service-contract qualification. All ten documented Stocks GET routes now have request, response and HTTP integration in the restricted profile; live service, document retrieval and destination trust remain distinct. P08 open; overall 8/12 phases (66.7%).

## 2026-12-13 — P08 enriched Earn catalog observations (ADR-0135)

Additive CatalogEntry, CatalogObservation and decodeCatalogObservation; shared bounded single-parse catalog projection, exact signed APY basis points, exact USD decimal text, atomic-unit TVL and timestamps, optional Upshift incentive availability/staleness and bounded reported campaign count. Legacy Catalog, ReadResult and decodeCatalog behavior retained; incentive validation shared with existing detail decoder. Official List Vaults, Get Vault, Concepts and FAQ reviewed; no documented campaign-element schema or structured fee schedule established. No inferred fee constants, campaign eligibility or financial effects. Clang 23 RPC+Keccak+HTTPS configure/build, CTest 235/235, actual compiler-scanned architecture gate, installation and standalone Earn 12/12 PASS, session 565e543e-da79-4852-b15f-f99858ab950b exit 0. Targeted ASan/UBSan 12/12 PASS, session 5fb093ec-5125-42f0-ad84-efee1629de9f exit 0; leak detection disabled. Pinned source layout three C++ files, lexical architecture and diff checks PASS. Synthetic fixtures only; no new dependencies, external service traffic, clean-prefix or full ABI qualification, comprehensive manual authority audit. Existing HTTP read plan retains the legacy Catalog variant; enriched decoding is a separate additive API.

Next eligible increment: provide explicit HTTP integration for enriched Earn catalog observations without altering legacy ReadResult, then assess remaining documented unsigned response and Verify qualification boundaries. Campaign details and fee schedules require authoritative schema; no implicit financial actions. P08 remains open; overall 8/12 phases (66.7%).

## 2026-12-13 — P08 enriched Earn catalog HTTP integration (ADR-0136)

Additive CatalogReadRequest, CatalogResult and CatalogCompletion reuse the existing bounded JSON bridge and concrete api.base.org:443 origin binding without changing legacy ReadResult or issuing a second request. Scripted and loopback TLS tests cover owned enriched results, exact USD text, continuation metadata, origin mismatch, non-200 status, invalid media type and malformed response. Clang 23 RPC+Keccak+HTTPS full configure/build, CTest 237/237, actual compiler-scanned architecture gate, installation, standalone ReadHttp 5/5 and ReadHttps 6/6 PASS, session b79db9ad-664e-4af2-8bed-c13722f00d07 exit 0. Targeted ASan/UBSan 11/11 PASS, session ff379880-676f-4584-8acb-3f3d0492f086 exit 0; leak detection disabled. Pinned source layout eight C++ files, lexical architecture and diff checks PASS. No external dependency, live traffic, automatic pagination, financial operation, clean-prefix or comprehensive ABI qualification. Campaign-element schema and fee schedule remain unestablished.

Next eligible increment: verify the authoritative Earn unsigned-response contract and implement only passive, independently correlated validation where documented, then remaining Verify qualification. No transaction signing or submission. P08 remains open; overall 8/12 phases (66.7%).

## 2026-12-13 — P08 Earn unsigned batch inspection (ADR-0137)

Additive inspectUnsignedBatch for independently reviewed ordered call expectations, wallet, provider/action, exact calldata bytes, zero native value, canonical Base chain, strict version and atomicity, with Gregorian estimated claim date for queued withdrawal. Reject nonempty capabilities and unknown fields rather than silently discard them. Passive summary only, no signing or executable payload. Official Base lending endpoint and Execute Calls documentation reviewed. Clang 23 RPC+Keccak+HTTPS full configure/build, CTest 238/238, actual compiler-scanned architecture gate, installation and standalone Earn 13/13 PASS, session cb7a214c-3c8a-44df-9956-5c50bfb8086f exit 0. Targeted ASan/UBSan 13/13 PASS, session ffe7a8bc-4c22-4d09-979d-0827fadefe04 exit 0; leak detection disabled. Pinned source layout three C++ files, lexical architecture and diff checks PASS. Inert synthetic fixtures only; exact byte matching does not prove semantic intent, deployment, approvals, amount, slippage, actual chain state or wallet compatibility. No POST construction, live service access, financial action, new external dependency, clean-prefix or comprehensive ABI qualification.

Next eligible increment: independently qualify remaining Verify contract and defensive local validation gates; distinguish real signature and authenticated service qualification from synthetic fixtures. P08 remains open; overall 8/12 phases (66.7%).

## 2026-12-13 — P08 clean-prefix and public catalog qualification; bounded HTTP chunked framing (ADR-0138)

Fresh prefix and six fresh installed consumers of f5802a1: Verify 10/10, Verify SQLite 17/17, Earn 13/13, Stocks 13/13, ReadHttp 5/5, ReadHttps 6/6 (64/64), session 2d3d8a52-9bfd-450a-8116-912731b620c9 exit 0. This used the prior verified SDK build, not a fresh SDK build. Opt-in public catalog fixture initially Earn PASS (two rows), Stocks InvalidReply/Unknown FAIL, session dd5fdf77-2958-4e3e-b953-6b80e93cce84 exit 8. One independent public header-only diagnostic of the documented GET observed HTTP 200 JSON with chunked transfer framing. Extended the existing bounded HTTPS parser to accept single HTTP/1.1 chunked coding with no Content-Length; no other codings, trailers, EOF framing or nonidentity content encoding. Targeted local chunked/rejections 2/2 PASS. Final Clang 23 RPC+Keccak+HTTPS full configure/build and CTest 239/239, actual compiler-scanned architecture, updated installation, rebuilt opt-in installed public catalog consumer 2/2 PASS (Earn 2 records/no continuation, Stocks 1 record/continuation; 0.69 s), session c8633709-29c7-42cc-ad7d-5ea873afd79f exit 0. Targeted ASan/UBSan HTTPS, ReadHttps and Verify 26/26 PASS, session 1f20ba43-8f67-4d6e-b110-b27e8a38a870 exit 0; leak detection disabled. Pinned source layout and lexical architecture PASS. Initial sanitizer dispatch encountered shared session limit; no unrelated process interrupted. No new dependency, credentials, wallet data, redirect traversal, financial action or release. Clean-prefix evidence precedes the HTTPS change; final public consumer used updated installation. No comprehensive ABI, all-route live schema, Verify real signed resource fixture/credentialed service, full ENSIP-15, onchain deployment or broader platform qualification. Official documentation reviewed; Morpho Borrow/Aave v4 forthcoming, Verify Onchain Sepolia-only is a distinct unimplemented surface. See P08_EXIT_REVIEW.md.

Next eligible work: continue public read-only route-by-route qualification and audit restricted schema mismatches, review Verify Onchain attestation scope separately, independently qualify P09 platforms where toolchains are available. P08 remains 0/1, P09 remains 0/1, overall 8/12 (66.7%). Do not waive registered Verify access, real signature, platform or P10/P11 security/release gates.

## 2026-12-13 — P08 public reference route compatibility (ADR-0139)

Expanded installed opt-in public fixture from two to eleven scenarios. Initial compile diagnostic fixed for enum AssetError versus variant JSON failures. Initial live 9/11 (session df76f359-49ff-4069-afc1-f255a3780bc6 exit 8): cached prospectuses HTTP 200 SizeLimit, metadata HTTP 200 InvalidSchema. Bounded diagnostic GETs observed 498 entries, 502 document occurrences, 130028 bytes and multiline UTF-8 description; three identical projected document references within their respective tickers. Official metadata/cache documentation rechecked. Raised local prospectus cap 256 to 512, retained independent 256 KiB, 4096-node and 32-document bounds, allowed JSON-validated UTF-8 description with LF and existing 4096-byte bound, rejected other ASCII controls and DEL. First correction live 10/11 (session b344244b-cedf-4d81-9937-e710b9a3d194 exit 8), cache DuplicateDocument. Coalesced identical URL/type/date within one ticker; conflicting metadata and duplicate tickers still rejected. Final Clang 23 RPC+Keccak+HTTPS regression 239/239, actual architecture, updated installation, installed Stocks 13/13 and live fixture 11/11 (4.81 s) PASS, session a4fc14aa-0dd0-4a66-96bc-aa00f80a2ba2 exit 0. Final Stocks ASan/UBSan 13/13 PASS, session 1d846f02-c8f5-42cc-a979-1ddf120965d2 exit 0, leak detection disabled; initial dispatch delayed by shared process capacity. Pinned source layout, lexical graph and diff checks PASS. Live cases: Earn catalog/detail; Stocks catalog, protocol, cache, action list, NAV, supply, metadata, icon and prospectus references. Discovery seeds same-service correlation, not independent deployment proof. No credentials, wallet data, financial action, asset retrieval, automatic page traversal, new dependencies, comprehensive ABI or clean-prefix qualification of this change. Corporate action detail and remaining Earn wallet-specific routes, Verify and P09 platform gates remain open.

Next eligible increment: corporate action detail and explicit bounded pagination qualification, then independent Verify Onchain contract and P09 platform gates. P08 and P09 remain open; overall 8/12 (66.7%).

## 2026-12-13 — P08 public Stocks continuation and action-detail qualification

Extended the existing opt-in installed public fixture with two additional bounded scenarios. Catalog uses page_size=1 and include_zero_supply=true, explicitly associates the first response cursor with nextPage, requires a different contract on the second one-record page and a nonrepeated cursor, and stops without further traversal. Corporate action detail uses one action from the public list, builds the fixed-origin detail request with its reported UUID/contract/ticker (not its URI), and checks the decoded correlated history. This same-service seed is not independent onchain provenance. Reviewed official List Tokenized Stocks, List Corporate Actions and Get Corporate Action documentation. Clang 23 rebuilt the independent installed consumer against the unchanged b80e1ce/364cef0 production artifacts updated in the existing prefix; CTest 13/13 PASS (4.85 s), session c3305035-30bb-4e76-bbb1-cf343fb7fea5 exit 0. Two distinct catalog pages and one announcement in the action detail observed. All ten documented public Stocks GET routes and the two public Earn vault routes now have positive live fixture observations; not exhaustive schema or deployment qualification. No new production code, API, ABI, dependencies, credentials, wallet data, downloads or transactions. Pinned source layout and lexical graph PASS. No new full SDK regression, sanitizer or clean-prefix run; previous 239/239 and Stocks 13/13 remain prior evidence only. Remaining: wallet-specific Earn reads, independent deployment trust, Verify and P09 platforms. P08 remains open; overall 8/12 (66.7%).

Next eligible increment: examine the documented Earn wallet-specific read response contract with an explicitly authorized or designated test identity; otherwise advance passive Verify Onchain contract assessment and P09 platform qualification. No financial actions or credentialed calls without separate authorization.

## 2026-12-13 — P08 passive Verify Onchain response inspection (ADR-0140)

Add restricted structural Onchain response inspection with caller-selected Base Sepolia context, strict three-field JSON, bounded nonzero identity hash and signature encoding, integer uint40 expiration and caller freshness budget. Return time summary only; no cryptographic validity, independent identity association, signing, service dispatch or authorization. Official Base Verify Onchain documentation reviewed. Clang 23 RPC+Keccak+HTTPS full configure/build, CTest 240/240, actual compiler-scanned architecture, updated installation and standalone installed Verify 11/11 PASS, session 64f06c1c-0c0c-4c32-99df-856aba371c24 exit 0. Targeted ASan/UBSan Verify 11/11 PASS, session 1528e815-897f-436f-85af-6c7c5e15dc81 exit 0; leak detection disabled. Pinned source layout three files, lexical architecture and diff checks PASS. Inert synthetic input only; no real signature or service credential, no new dependency. P08 remains open, overall 8/12 (66.7%).

## Owner-directed local verification policy (2026-12-13)

All three GitHub Actions workflows (ci, platforms, security) now use workflow_dispatch only; automatic push and pull_request triggers removed in response to the owner's exhausted hosted quota. Jobs, checks and qualification requirements remain intact. Routine build/test and diagnostic execution is on the development server, not hosted runners. Do not dispatch hosted runs without an explicit owner instruction. No repository-level branch protection or billing change; previously queued runs and hosted platform/provenance/LSan qualification are not verified by this change.

Next eligible increment: remaining passive Verify contract qualification and P09 local platform/toolchain gates; do not run GitHub Actions without separate owner instruction.

## 2026-12-13 — Owner-directed server-only verification

Removed all three tracked GitHub Actions definitions (ci.yml, platforms.yml, security.yml), superseding the earlier manual-only policy. AGENTS.md prohibits creating, restoring or dispatching hosted workflows; docs/CI.md retains local commands and labels prior hosted results historical. Reused the existing local Clang 23 RPC+Keccak+HTTPS build; CTest 240/240 PASS (41.36 s), lexical and compiler-scanned architecture PASS, session 74ca1d3e-afdf-417e-8c95-36572bab0800 exit 0. No production code or tests removed; no hosted run, branch protection, billing, historical run deletion or security/release gate waiver. Platform toolchains, independent provenance and leak-enabled qualification remain separate outstanding gates.

2026-12-13: server-only P08/P09/P10 supplemental verification. GitHub Actions history cleanup separately completed: 576 removed, remaining 0 confirmed by repository API; no hosted workflow. Added test-only fuzz_reference (Earn catalog projection agreement, Stocks identity/document uniqueness, Verify report correlation and lifetime bounds), synthetic corpus only; corrected two missing direct STL includes after first compile failure (b5c90449-017e-4579-9626-0283cc8c707b). Clang 23 instrumented SDK/harness, ASan/UBSan, 25,000 libFuzzer executions, CTest 2/2 including seed, 30.87 s, peak RSS 335 MiB; no failures detected; leak detection disabled. Same server session 9bf2b157-0436-4a75-bdd1-a1fd341074cb exited 0: GCC 16.2 neutral SDK incremental build, CTest 109/109, actual compiler scan and negative architecture checks PASS. Only production-file change corrects literal newline escapes in Stocks API documentation comments. No new dependencies or public behavior change. Not an exhaustive audit, live identity verification, release acceptance or non-Linux qualification. Emscripten/Android/Apple/Windows toolchains not active in inspected paths; P08/P09 remain open, P10 evidence only, 8/12 accepted.
Next: remaining P08 independent service/contract qualification and P09 local toolchain availability, then performance and security gates. Server-only verification remains mandatory.

## 2026-12-13 — Local optimized reference decoder baseline

Base production revision 974399a6f018d50a446001b5406efe51200f1a42, Clang 23.1.6, Release -O3 -DNDEBUG, Ubuntu 24.04.5, Intel Xeon Gold 6230R (one exposed CPU), 3.8 GiB RAM. Fresh standalone benchmark configure/build 58/58; CTest 1/1, session b7d931b5-5fdd-4dae-8816-a1eabc015a10 exit 0. Repeat CTest 1/1 exit 0. All batch checksums matched. Fifteen batch means per workload after two warmups. Recorded median microseconds/op, run 1 then run 2: Stocks 1 token (224 bytes) 4.8542 / 2.5159; Stocks 100 tokens (21302 bytes) 219.1351 / 233.1708; Prospectus cache 498 records (86062 bytes) 1337.4691 / 1191.3930; Earn 2 vaults (994 bytes) 12.7126 / 11.7951; Verify report (107 bytes) 0.9073 / 1.3454. Run 1 cache maximum batch mean 15.262 ms, indicating substantial variability; no controlled isolation or optimization claim. Synthetic local workload only. Separate attempted leak-enabled Verify inspection CTest timed out after 30 seconds without result; LSan gate stays open. No host-security changes or bypass, no GitHub Actions, no new production dependency or source behavior change. P10 remains Planned pending P08/P09 acceptance; this is supporting evidence, not a phase exit. See docs/PERFORMANCE.md.

Next: continue independent P08 and P09 gates; profile representative workloads before optimization, extend local benchmarks to core and ABI, and preserve leak-enabled/provenance qualification requirements. All execution on server.

## 2026-12-13 — Core and ABI benchmark extension

Extended the standalone Release benchmark with two exact maximum UInt256 round-trip workloads and two strict ABI tuple decode workloads. Clang 23.1.6 incremental build and two CTest runs PASS (1/1 each; 2.48 s and 2.45 s), session b885d652-3697-4ef1-b1dd-27a192bcd66c exit 0. All nine workload checksums matched. Median nanoseconds per operation (run 1 / run 2): decimal 8790.1 / 8834.6; quantity 350.5 / 800.3; ABI 32-byte payload 138.6 / 368.5; ABI 4096-byte payload 222.6 / 228.5. See docs/PERFORMANCE.md for methodology and dispersion. Production sources and public APIs unchanged. No hosted CI, independent ABI conformance claim, performance threshold, or phase acceptance. P08/P09 remain open; P10 supplemental evidence only, 8/12 accepted. Next: independent qualification and controlled profiling; no optimization without measured justification.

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

## 2026-12-14 — Numerical-safety audit (FEAT-034–039)

At source revision 7952e49175ee83fe36e02dbc205c44eeffea0342 and policy revision 007277a85ad3322ea905bb654d9bca715a982981, inventoried 243 C++ translation/interface/header files, performed source-wide numerical-type/conversion searches and targeted reviews of exact integer values, RLP/ABI/Base64/JSON, fees, exact decimal payment/earn/stocks and checkpoint/journal persistence. Preserved correct domain and boundary types. Added an implementation-only static accumulator-range proof in src/base/fees.cpp; no public type, ABI, persistence, dependency, OpenSSL requirement or selected C++26 mode changed. Clang 23.1.6 normal fee 3/3 and ASan/UBSan fee 3/3 (detect_leaks=0), GCC 16.2 fee 3/3; all targeted builds exited 0. Native numerical feature probes show std::in_range/std::cmp_less in both environments, GCC-only optional <stdfloat> aliases, incompatible saturation API spelling and no tested current <simd> API; see docs/TYPE_SYSTEM_AUDIT.md for exact matrix and limits. No measured performance/memory speedup; same 64 uint32 limbs. No new full-suite, independent consumer, ABI binary comparison, cross-platform runtime, leak or security qualification. P10 supplemental evidence only; P08/P09/P10/P11 stay open (8/12). Next action: independent mandatory service/platform/provenance/security gates and numerical-safety reassessment where new boundary risks arise; no unnecessary type migrations or GitHub Actions.

## 2026-12-14 — Reproducible numeric capability follow-up

At b10892a, corrected the standard SIMD API probe to std::simd::vec<int>, preserved the feature macro gate, and moved the standalone probes into tests/fixtures/numeric-capabilities/CMakeLists.txt. Fresh Clang 23.1.6 and GCC 16.2 C++26 configure/generate exit 0; applicable runtime saturation and checked integer arithmetic probes PASS (three families, 16 boundary/ordinary cases), corrected SIMD unavailable on both. Source follow-up confirmed payment timeout, version and byte extraction bounds; no production changes warranted for these conversions. See TYPE_SYSTEM_AUDIT.md for commands, exact scope and process IDs. No production build or CTest was run for this isolated fixture. No new dependency, no GitHub Actions, no phase closure. Concurrent root CMakeLists.txt/architecture.json changes preserved outside this increment. P08/P09/P10/P11 remain open (8/12); next mandatory work is independent P08 service/deployment and P09 target-runner evidence, then remaining P10/P11 gates. Full numerical review and platform/security qualification remain incomplete.

## 2026-12-14 — Numerical screening disposition

At cf21062 with authority 007277a85ad3322ea905bb654d9bca715a982981, completed repository-wide risk-based screening of 61 production implementations and 60 interfaces across nine groups. Corrected ERC-8021 private CBOR writer pre-append size budget and extended structured_limits boundary coverage; retained existing exact monetary/wire types and optional-feature policy. V2 affected build and CTest PASS: Clang 7/7, GCC 7/7, Clang ASan/UBSan 7/7 (detect_leaks=0); see TYPE_SYSTEM_AUDIT.md for evidence and limits. Existing unrelated CMakeLists.txt/architecture.json changes preserved. No dependency, OpenSSL-floor, public interface or release change; no GitHub Actions. Automated formatter unavailable (denied); manual diff review. Bounded numerical source review complete, not exhaustive formal proof or whole-project authority conformity. P08/P09/P10/P11 remain open (8/12); next eligible work is mandatory independent P08 service/deployment, P09 platform and P10 security/provenance gates, not further speculative numerical type migrations.

## 2026-12-14 — SIWE millisecond wire timestamp compatibility (ADR-0198)

At ee49bcc, implemented native C++26 acceptance of UTC seconds and exactly three fractional digits used by the Base Verify reference demo. Exact wire lifetime, ordering and optional not-before checked using bounded millisecond time points; whole-second issuedAt rounds upward, expiresAt downward, no empty or widened effective interval. Original signed bytes, required expiration, 24-hour maximum, public layout and storage contract preserved. Compile-time representation range checks; no conversion of arbitrary caller clock to milliseconds. V2 direct Clang 23 initial 20/20 (9f0ac9ff-7d31-48d5-afe8-bc4eaff51177); after explicit day-to-milliseconds conversion and broader downstream regression, session 3155d5dd-7497-42c9-ab86-608e356377fb exit 0: Clang 23 RPC profile SIWE, verification, challenge, account and Verify CTest 37/37 (0.40 s); RPC ASan/UBSan profile with HTTPS disabled (unrelated, former host OpenSSL prefix below minimum), build 80/80 and direct SIWE/Verify CTest 20/20 (0.27 s; detect_leaks=0). Tests cover exact wire lifetime excess by 1 ms, conservative boundaries, invalid fractions and extreme clocks, original signed text, not-before and Verify resource integration. Pinned format, lexical and affected compiler module scans, knowledge contract and diff checks passed. No installed consumer refresh, independent authenticated service, GCC/non-Linux or LeakSanitizer evidence, no new dependency or hosted CI. Existing unrelated CMakeLists.txt/architecture.json modifications excluded. Free disk below 700 MiB; no broad build. P08/P09/P10/P11 remain open (8/12 accepted); next gate is independent service/deployment and platform qualification.

## 2026-12-14 — Root ENSIP-15 corpus and resolver sanitizer qualification

At c7520ed, recovered the pending root CMake/architecture corpus registration from the interrupted 403c5ef0-bd67-4f85-80d3-5eadbd5b7300 configure (old host OpenSSL 3.0.13 rejected by the required 3.5 floor). The compatible RPC sanitizer profile already had HTTPS disabled and exact absolute pinned corpus inputs configured; no OpenSSL fallback. Default-off ONCHAIN_ENABLE_ENSIP15_CORPUS_TESTS exposes three offline pinned corpus tests using the actual native SDK target, alongside the boundary test. Clang 23 ASan/UBSan build 54/54, CTest 16/16 (14.95 s), session a1642727-801f-4ed1-85af-87baa6f02e18 exit 0; actual log raw 38,613/38,613, bounded 38,595/38,595 (18 raw-size exclusions and 1,380 expected size rejections), NFC/NFD 20,034/20,034 each, 12 resolver RPC cases including both native primary sessions. ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1. Scoped compiler graph and lexical architecture pass. This is new instrumented evidence, not independent leak, live-service, full current platform or release qualification. No new dependency, production API change or hosted CI. Owner-authorized server cleanup of inactive generated CMake/Ninja build products reclaimed approximately 2.1 GiB (714 MiB free to 2.8 GiB before the build, 2.7 GiB afterward); no tracked source, service configuration, database, pinned reference or active process removed. Direct removal of obsolete Zig files was denied; no bypass. P08/P09/P10/P11 remain open (8/12). Remaining independent gates: registered Verify backend with valid resource-bearing wallet signature and deployment/schema evidence, non-Linux qualified runners, approved provenance keys and independent leak/security review, distribution license and release approval. No phase closure inferred from partial evidence.

## 2026-12-14 — Public documented Earn position and earnings interoperability

At 1d0d1e3, added default-off ONCHAIN_RUN_LIVE_EARN_POSITIONS in the installed ReadHttps standalone consumer. Four fixed public GET cases use the wallet and vault identities in the official Get Position, List Positions and Get Earnings documentation (https://docs.base.org/sdks/base-earn/api-reference/get-position, https://docs.base.org/sdks/base-earn/api-reference/list-positions, https://docs.base.org/sdks/base-earn/api-reference/get-earnings; reviewed 2026-12-14). No caller wallet, credential, body/balance logging, financial transaction, redirect, retry or traversal. Existing enriched position and earnings correlation contracts, no production SDK change. GCC 16.2 existing installed p09-gcc16-p08-prefix (OpenSSL 3.5.9 and explicit host CA bundle): configure PASS; initial 48/49 build failed because the existing consumer lacked direct <expected> include (9116c49e-d7ad-45f6-b932-c767e046a465); added header, affected build 4/4 and four actual HTTPS CTests PASS (list positions, Morpho position, Upshift position, seven-day earnings; 2.17 s; eebc0220-ce1e-4016-b6a3-baca9e7954e6 exit 0). Pinned formatting and diff checks pass. This qualifies observed public GET route/schema and local correlation only, not populated wallet holdings, redemption, economics, freshness, chain equivalence, deployment provenance, credentialed Verify or all supported platforms. No new dependency or GitHub Actions. P08/P09/P10/P11 remain open (8/12 accepted).

Concurrent P11 local preflight: fresh Clang 23 Release configure in build/p11-current-linux-default PASS; build reached 158/323 then deliberately terminated (23d3f042-3e7a-48f7-a332-b835a02c4fa1 SIGTERM) to free a process slot for P08; independent Simurgh process untouched. No Release tests/install/consumer ran. A separate pending tests/architecture_negative.py edit removes the Debug-only argument to allow actual single-config Release graph checking, not staged with this live increment until verified. Next executable release preflight action: cmake --build build/p11-current-linux-default --parallel 1, then full CTest, actual/negative graph checks, dedicated prefix installation and ordinary independent consumer (exact original session command available). Free space approximately 2.2 GiB. Independent registered Verify backend/authorized resource-bearing signature, deployed trust provenance, target-platform runners, independent security/leak evidence and owner license approval still required; no release authority inferred.

## 2026-12-14 — P08 focused final public GET qualification

At 38f1563, added and executed the documented Earn redemption GET through installed GCC 16.2 ReadHttps / OpenSSL 3.5.9 (build 19/19, actual HTTPS CTest 1/1, session c0f8fe0e-2518-45fa-b485-ccf3982fefde exit 0). All six documented Earn GET routes and ten Stocks GET routes now have positive public observations; no transaction, additional library or hosted CI. Consolidated P08 exit matrix records independently qualified scopes and precise blockers. Base Verify app registration, backend-only credential and consented wallet-signed resource-bearing message must be provisioned by authorized owner; independent deployment provenance remains outstanding. No production secret sought, no waiver. P08 remains open, 8/12 accepted; suspend other phase work per owner priority. Pending unrelated architecture_negative.py change excluded.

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

## 2026-12-14 — Current full Linux Release profile (active qualification)

Base source 8a94b13399a1ec25bd74741bfa982933b15e0df0; no production/build
topology change in this increment. Fresh build/p11-current-linux-full,
Clang 23.1.6, Ninja, Release, all six optional provider/native switches ON,
sanitizers and offline ENS corpus option OFF; explicit /usr Boost 1.83.0,
/opt/openssl-3.5.9 and existing pinned ethash/secp Release prefixes.
Configure/generate PASS; generated exports 59 targets / 7 direct links,
328 CTests discovered (not yet executed at this checkpoint). Owner session
9164a7ed-995f-4f1f-bb77-c9d8a53008dc runs full build --parallel 1 and
CTest --output-on-failure --no-tests=error --timeout 120. Last observed
step 349/633. Provider local build/install archive byte comparisons 2/2
PASS; license input and exact file hashes in DEPENDENCIES.md. Observations
file build/p11-full-observed-links-8a94b13.json covers the generated link set.
After confirmed successful exit, run actual Release architecture graph
and negative graph with every applicable optional profile (all except
ensip15_corpus), install to a fresh build/p11-current-linux-full-prefix,
generate/recheck inventory and explicitly incomplete CycloneDX 1.6 BOM,
validate pinned official schema, and qualify independent installed
consumers. If interrupted, resume only this configured tree; inspect
current session and disk first. No phase acceptance or release inferred
from configure, generated exports or unfinished build. Overall 9/12 (75%);
local disposition 11/12 (91.7%).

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


## 2026-12-14 — Pinned execution-intensity adoption and mission reconciliation

Owner selects HIGH and authorizes adoption of the latest upstream authority.
Observed upstream default branch main at
398d3177aafac7f08b4c85abbade1c545010a88b (git ls-remote --symref, fetched
commit, matching local HEAD); supersedes efea260e0e1412bf476f5b90ec66551ec159e6af
for future work, not historical evidence. Consumer base main
21311134bd6faec0d2739175136e20bade4e1122 matched origin/main and was clean.
Reviewed the two authority revisions' canonical changes and routed migration
requirements: PRF-001–010, GOV-001–010, updated SCP/EFF/EXE/RDM/VER/CHG,
SYN-001, SAFE-021–028, FEAT-021–039 and BLD-018–019. Execution profiles
control execution defaults; other new rules apply when their surfaces are
touched, not as a retrospective source audit. No new exception to the
upstream policy is asserted. Existing owner-approved development/release
gate split is retained as product acceptance scope, not a security waiver.

Loaded upstream AGENTS.md, docs/policy/EXECUTION_PROFILES.md, FOUNDATIONS.md,
VERIFICATION_AND_DELIVERY.md and AGENT_GOVERNANCE.md, and
docs/agent/POLICY_MIGRATION.md, CONTEXT_ENGINEERING.md,
AGENT_GOVERNANCE.md, RECORD_VALIDATION.md, EXECUTION_DISCIPLINE.md and
ROADMAP_AND_STATUS.md for the governance migration. Future C++/build/release
work must load complete applicable families and guides before editing.
The consumer policy lock records the governance and existing core selectors
as a routing floor, not a waiver of other applicable rules.

Reconciled accepted P10/P11 checkpoint and recorded full Linux Release
sessions 9164a7ed-995f-4f1f-bb77-c9d8a53008dc,
ede435dc-af3c-4491-97d9-4c9d2720e5cc and
a98df83c-13c7-4467-a371-6e12087024de (all exit 0); no need to rerun them.
No SDK source, ABI, architecture, build definition, acceptance criteria or
historical evidence changed. The roadmap already counts coherent P00–P11
phase exits (11/12 accepted, 91.7%); preserve all IDs and coalesce the
remaining work by P08, P10 and P11 acceptance boundaries, not new microtasks.
P08 remains blocked on the registered Verify backend and consented wallet
signature/service response plus independent deployment trust evidence.
P10/P11 development acceptance remains valid; independent security,
provenance, leak-capable runner, controlled release performance, target
runtimes, distribution license/notices and final release gates remain open.
Next executable action: once the owner provisions authorized Verify fixture
and approved deployment anchors, use the existing P08 SDK acceptance
surfaces and validate actual service responses and correlated deployment
evidence as one coherent package; continue independent release gates only
when their prerequisites are available. Do not place secrets in chat or Git.
No additional dependency-ready development implementation is identified in
the current approved baseline. No production mutation, hosted CI, release,
dependency installation or additional SDK verification initiated.

V0 governance change. Upstream knowledge contract
`cmake -DAIMCPP_SOURCE_DIR=<authority-root> -P tests/knowledge_contract.cmake`
exit 0. Upstream record validator
`cmake -DKIND=lock -DRECORD=<consumer-root>/policy.lock.json -DEXPECTED_REVISION=398d3177aafac7f08b4c85abbade1c545010a88b -DEXPECTED_REPOSITORY=thecompez/ai-for-modern-cpp -DVERIFY_AUTHORITY_GIT=ON -DCLI=<authority-root>/build/data-modeling-check/aimcpp -DROOT=<authority-root> -P scripts/verify-record.cmake`
exit 0, exact authority HEAD/scoped clean inputs and record structure/available
integrity checked; no semantic compliance or independent approval inferred.
Initial existing GCC-built validator could not load GLIBCXX_3.4.36; used
existing compatible Clang-built validator instead. No current CLI rebuild.
No SDK configure/build/test required for this non-executable change.


## 2026-12-14 — P08 development acceptance and mission completion

Execution Level: HIGH. Base 4b701bce99dde61686e1c93e945fd6c1bb9c820e.
The owner explicitly confirmed the proposed P08 development/production gate
split. P08 is accepted for development on the retained functional evidence
in P08_EXIT_REVIEW.md; all 12 stable phase IDs are accepted exactly once
(12/12, 100% unweighted development acceptance). ROADMAP.md and
EXECUTION_PROTOCOL.md are reconciled. All prior verification and original
production requirements remain intact. No source, ABI, dependency or build
change. V0 documentation/acceptance reconciliation; no SDK rebuild or new
executable result claimed. The recorded full Linux Release 328/328 SDK and
6/6 selected installed consumer results remain revision-bound evidence.

Development mission complete; no eligible additional development work absent
concrete invalidation or newly approved scope. Independent P08 service/schema,
registered backend and consented wallet, deployment/economic trust; P10
provider provenance, complete SBOM, leak-enabled/security review and controlled
performance; P11 target profiles, license/notices, final V4 qualification and
separate publication approval remain mandatory and open. Next production work
requires the existing authorized inputs and scope; no secrets in chat or Git,
no hosted CI, no publication, deployment or real-money action authorized.


## 2026-12-14 — Ecosystem extension mission, E01 first executable slice

Execution Level: HIGH. Base 2ee4b9df0278c75caeac66d438f2d8f0e3b003e1.
Original P00–P11 development acceptance remains 12/12. Owner authorized
E01 account abstraction, E02 sponsorship, E03 standard bridge, E04
Flashblocks and E05 financial protocol interfaces; canonical added register
0/5 accepted. E01 native v0.7 operation packing/hash implemented under
ADR-0199 and installed UserOperation target. Default Release 3/3,
full-profile targeted 4/4 including four independent real Keccak comparisons,
fresh installed consumer 1/1, targeted ASan/UBSan 3/3 (leaks disabled);
all three process sessions exit 0. Actual and negative architecture checks
and lexical PASS. Automated formatting denied, NOT VERIFIED. See
VERIFICATION.md for commands and exact session IDs.

Next executable E01 work: pin EntryPoint v0.8 and v0.9 semantics, preserve
version-specific hashing (including explicit EIP-7702 treatment), then
bounded ERC-7769 bundler request/response contracts using the existing
RPC/JSON owner, independent gas estimate/receipt correlation and explicit
approval/signer boundary. E02 ERC-7677 stub/final sponsorship response
and reapproval remain open. E03/E04/E05 remain dependency-ready as described
in ROADMAP.md. No account creation, signing, transaction submission, live
sponsorship or production qualification inferred; no new library/runtime
dependency, GitHub Actions or release. No active test session remains from
this increment.


## 2026-12-14 — E01 versioned hashes and read-only Bundler contract

Execution Level: HIGH. Base 10bd15e6b6c762599aaf60f5939f0e359e4ae326.
ADR-0200 adds explicit v0.8/v0.9 EIP-712 digests, canonical EIP-7702
marker/delegate binding and v0.9 signature-aware paymaster hashing; original
v0.7 regression vectors pass. Optional Bundler implements bounded discovery
and correlated receipt read plans/projection using existing RPC/JSON.
Targeted Release 4/4 operation and 3/3 Bundler, installed 1/1 + 3/3,
ASan/UBSan 6/6 (leaks disabled), lexical/actual/negative graph PASS;
all four build/test sessions exit 0. No new dependencies or hosted CI.
Full evidence and limitations in VERIFICATION.md and ADR-0200.
Original P00–P11 acceptance 12/12; added E01–E05 0/5 accepted.

Next: implement version-specific owned UserOperation wire projection,
canonical RPC gas estimation request/response and by-hash lookup with
identity correlation, then explicit account/factory call preparation,
approval/signing, send/receipt reconciliation and isolated reference
integration. Preserve no-autonomous-authorization boundary. ERC-7677
stub/final sponsorship response, binding and reapproval remain E02.
E03–E05 unchanged. No live service, authorization/signature, publication
or actual chain mutation performed. No active build session remains.


## 2026-12-14 — E01/E02 estimation and sponsorship wire profile

Execution Level: HIGH. Base c4bcbe1888ab2c8feab84bf5e9d1c803b7ad37b2.
Bundler now owns versioned complete-field gas estimation parameters and
strict result projection, plus unsigned ERC-7677 stub/final service requests
and expected-paymaster response checks. Targeted Release 5/5, installed
RPC consumer 5/5 and actual/lexical architecture checks passed.
No live service, approval or signing. Changed surfaces not instrumented
this increment; previous sanitizer evidence remains historical.
Original development baseline 12/12; extension 0/5 accepted.
Next: account/factory calls, operation-by-hash correlation, explicit
approval/signing and submission/reconciliation; sponsor policy and
final-operation reapproval, independent lifecycle fixture. E03–E05 remain
eligible independently. Disk 98% used, 2.2 GiB free; avoid new large builds
and preserve valid evidence. No active build session remains.


## 2026-12-14 — E01/E02 reference account and approved submission profile

Execution Level: HIGH. Base 8aab2d2978cfe08b43b1f1793bff796fa670641d.
SimpleAccount installed component and strict owned Bundler lookup plus
immutable reviewed operation, caller-attested same-block simulation,
explicit approval, external account signer/verifier and passive send-plan/
returned-hash correlation implemented (ADR-0201). Full reviewed wire fields,
not only digest, bind approval. Release 9/9, installed 7/7 + 2/2,
ASan/UBSan 9/9 (leaks disabled); observed and lexical architecture PASS.
Initial missing header repaired; final test sessions exit 0. No live
transaction, actual account signature verification or production qualification.
No new SDK dependency or hosted CI. Original baseline 12/12, extension 0/5.

Next: isolated reference account deployment/simulation/execution and actual
account-specific verifier, durable reconciliation of uncertain submission,
sponsor service lifecycle and economic policy. E03–E05 remain independently
eligible. Disk 98% used, 2.1 GiB free; reuse build trees or reclaim verified
disposable artifacts before large new builds. No active test session remains.


## 2026-12-14 — E03 bridge primitives

Execution Level: HIGH. Base 194da2b24d1c83cef138656497aa50dd406238fd.
ADR-0202 adds default BaseBridge: passive ETH/ERC20 transfers in both
directions for matched mainnet/testnet pairs, explicit native value,
withdrawal digest and strict sent/finalized read flags. Release 3/3
plus Keccak 1/1; installed consumers 3/3 + 1/1; ASan/UBSan 3/3
(leaks disabled); actual and lexical graph PASS. All sessions exited 0.
No new dependency, hosted CI or financial action.
Baseline 12/12 accepted; extension 0/5, E01/E02/E03 in progress.
Next E03: version-specific portal proof/finalization call preparation
and correlated status, isolated lifecycle and deployment evidence.
E01/E02 independent lifecycle gates remain; E04/E05 independently eligible.
Disk remains constrained. No active test session remains.


## 2026-12-14 — E03 Portal2 proof and finalization contract

Execution Level: HIGH. Base 3145a007b560b495e3d74a04883ebc64444121db.
ADR-0203 extends BaseBridge with explicit Portal2 v1.8 prove, external-proof
finalize and readiness plans, version-zero output-root commitment and expected
hash matching, bounded opaque proof nodes and existing aggregate ABI encoder.
Release 5/5, installed 4/4 + 1/1, ASan/UBSan 4/4 (leaks disabled), lexical
and actual architecture PASS. All three sessions exit 0. No new library
dependency or live transaction. No active test session remains.
Original baseline 12/12, extension 0/5 accepted. E03 remaining: independent
trie/state proof verification, cross-chain lifecycle/recovery, isolated
execution and deployment qualification. E01/E02 independent gates remain;
E04/E05 independently eligible. Disk 98% used (2.1 GiB free); reuse existing
trees. Policy lock unchanged, no newer authority adoption or full audit.


## 2026-12-14 — E04 Denim migration and canonical observations

Execution Level: HIGH. Base d8ea75fb961f2e059613db8f09df38aa18331a52.
Official Denim activation retired Flashblocks; E04 functional goal retained
under canonical 200ms data. ADR-0204 adds optional BaseDenim header
timestamp and adjacency contracts and standard RPC plans. Release 3/3,
installed RPC consumer 3/3, ASan/UBSan 3/3 (leaks disabled), actual/lexical
architecture PASS. Direct read-only Sepolia probe observed 200ms adjacent
blocks; filtered header method rejected, standard block reads succeeded.
Not SDK end-to-end live evidence. All owned build sessions exit 0.
Original baseline 12/12; extension 0/5 accepted, E01–E04 in progress.
E03 independent proof/state verification and lifecycle correlation deferred
this increment; no change to its earlier acceptance. Next E04: mined
transaction/log timestamp projection and sustained canonical stream/recovery
integration. E05 independently eligible. No new dependency or hosted CI.
Disk 98% used, approximately 2 GiB free. No active test session from this
increment. Policy lock unchanged.


## 2026-12-14 — E04 timed continuity and mined projections

Execution Level: HIGH. Base 96dfbeb5e9c6af727fddab6cfcbef4a59f73681b.
TimedCursor composes BlockCursor with bounded 64-slot timing metadata,
fail-closed staged observations, duplicate consistency and explicit
rewind. Header-correlated mined transaction and log projections now
available. Release 5/5, installed consumer 5/5, ASan/UBSan 5/5
(leaks disabled); actual/lexical architecture PASS. All sessions exit 0.
No new dependency or hosted CI. Original baseline 12/12; extension 0/5.
E04 remaining: sustained live SDK stream and recovery integration and
independent acceptance. No new live network evidence or durable storage
claim. E01/E02/E03 gates unchanged; E05 remains independently eligible.
Disk approximately 1.9 GiB free; no active test session from this increment.
Policy lock unchanged.


## 2026-12-14 — E04 installed live and local TLS interoperability

Execution Level: HIGH. Base 6611c806dd49c983ddc9646cbb81f804a238c013.
Actual installed SDK HTTPS observed 25 consecutive Base Sepolia blocks,
24 exact 200ms intervals and simulated interruption/rewind/backfill.
Local WSS installed consumer 4/4 includes actual TCP disconnect,
new subscription, timed recovery and stale subscription rejection.
Offline HTTPS 1/1 and live Denim 1/1; initial cache and CA failures
resolved without weakening TLS. See VERIFICATION.md. Production code
unchanged. No active test session remains. Baseline 12/12, extension
0/5. E04 bounded live HTTPS and local WSS verified, sustained live
subscription and independent acceptance remain explicit. Next eligible
implementation E05 financial protocol interfaces; E01/E02/E03 remaining
gates unchanged. No hosted CI, new dependency, or financial operation.


## 2026-12-14 — E05 initial reference DeFi and mandatory V3/V4 scope

Execution Level: HIGH. Base 777b4f7402b0bd79d6aa65133828a67b67f034c8.
ADR-0205 implements default Defi component with Uniswap V2 exchange,
quote and liquidity, and Aave V3 variable-rate lending and account data.
Release 4/4, installed 4/4, ASan/UBSan 4/4 (leaks disabled), architecture
and diff checks PASS. No new dependency, hosted CI or financial action.
Owner requires Uniswap V3 and V4; both are mandatory acceptance gates.
Pinned initial reference ABI inputs recorded; implementation remains
next eligible work, with economic review/approval, block correlation
and isolated reference integration. E01–E04 remaining gates unchanged.
Original 12/12, extension 0/5. All owned build sessions exited 0.
Disk approximately 1.7 GiB free, 98% used. Policy lock unchanged.


## 2026-12-14 — E05 Uniswap V3 reference profile

Execution Level: HIGH. Base 281d57af60a17e426f5fe132da819a0b99739cdf.
ADR-0206 adds bounded forward/reverse fee paths, reference deadline-bearing
V3 router swap and QuoterV2 simulation/projection, NFT mint/increase/
decrease/collect with signed ticks and exact width checks. Independent
selector calculation corrected increaseLiquidity; exact-output single-pool
requires zero price limit for full delivery. Final Release 5/5 and installed
5/5, architecture PASS. Changed-surface sanitizer launch rejected by
process capacity; not verified. No new dependency, hosted CI or financial
dispatch. Original baseline 12/12, extension 0/5. Next: mandatory Uniswap
V4 typed PoolKey/actions, settlement, positions and bounded Permit2;
V3 deployment-compatible router profiles and position reads remain
explicitly open, as do economic approval, block correlation and isolated
reference integration. E01–E04 remaining gates unchanged. Disk 98% used,
approximately 1.7 GiB free. Policy lock unchanged. Owned build sessions
completed; no new active sanitizer session.


## 2026-12-14 — E05 Uniswap V4 hookless settlement

Execution Level: HIGH. Base 9de8c930396c60678bfcd937bee71de42ede4d10.
ADR-0207 adds pinned Universal Router V4 single-pool input/output plans,
PoolKey/PoolId, fixed settlement actions, NFT position liquidity/fee plans
and bounded direct Permit2 allowance. Pinned compatible source gitlinks
verified. Release 6/6, installed 6/6, ASan/UBSan 6/6 (leaks disabled),
architecture PASS. V3 changed-surface sanitizer coverage now present.
No new dependency, hosted CI or financial dispatch. Original baseline
12/12, extension 0/5 accepted. All five extension phases have implementation
increments. E05 remaining: V4 multi-hop/quotes, native/hook-specific policy,
position reads and signed permit lifecycle; V3 deployment-compatible routing,
position reads; economic approval, block correlation, isolated execution
and deployment qualification. E01–E04 gates unchanged. Disk approximately
1.7 GiB free; reuse existing builds. All owned sessions exited; policy lock
unchanged.


## 2026-12-14 — E05 V4 multi-hop and position observations

Execution Level: HIGH. Base 55edca9788783b4f474f2cf97fcceea27504694f.
ADR-0208 extends V4 with bounded multi-hop swap/quote and packed position
and liquidity reads. Exact output preserves V4 forward pool order and
encodes previous currency. Release 7/7, installed 7/7, ASan/UBSan 7/7
(leaks disabled), lexical and observed architecture PASS.
All owned test sessions exited 0. No new dependency, hosted CI or
financial dispatch. Baseline 12/12, extension 0/5 accepted.
Next: V3 position reads/deployment-compatible router, V4 native/hook
policy and signed Permit2 lifecycle, economic approval and block
correlation, isolated execution and deployment qualification.
Disk 98% used, approximately 1.7 GiB free. Policy lock unchanged.


## 2026-12-14 — E05 V3 Router02 and position reads

Execution Level: HIGH. Base f32abb0651c899b9bbf5033316f03e30c749f483.
ADR-0209 adds reference Router02 deadline-bound single-call multicall,
single/multi-pool swap and strict result limit projection, and complete
12-field position read projection. Release 8/8, installed 8/8,
ASan/UBSan 8/8 (leaks disabled), lexical and observed architecture PASS.
All owned sessions exited 0. No new dependency, hosted CI or financial
dispatch. Baseline 12/12, extensions 0/5 accepted.
Remaining E05: native/hook-specific V4 and signed Permit2 lifecycle,
broader liquidity/deployment-specific profiles, block-bound economics
and authorization, isolated execution and deployment qualification.
E01–E04 gates unchanged. Disk 98% used, approximately 1.7 GiB free.
Policy lock unchanged.


## 2026-12-14 — E05 native currency funding

Execution Level: HIGH. Base 8e38b1982553c9c3f0ebe8aeb73748d7a1dc2187.
ADR-0210 adds hookless native currency pool identity, zero-value native
output/intermediate routes, payable single/multi-pool swap and native
position mint/increase, quotes and position observations. NativeCall
owns exact wei; nondefault explicit whole-balance refund to caller
requires independently authenticated and authorized funding domain.
Release 9/9, installed 9/9, ASan/UBSan 9/9 (leaks disabled), lexical
and observed architecture PASS. All owned test sessions exited 0.
No new dependency, hosted CI or financial dispatch. Baseline 12/12,
extensions 0/5 accepted. Remaining E05: hook/dynamic-fee profiles,
signed Permit2 lifecycle, block-bound economics and authorization,
isolated execution and deployment/funding-domain qualification.
E01–E04 remaining gates unchanged. Disk 98% used, ~1.7 GiB free.
Policy lock unchanged; no new complete authority audit claimed.


## 2026-12-14 — E05 Permit2 single allowance review

Execution Level: HIGH. Base e39bb7314ad062bc0e9314ed7f94617947f16844.
ADR-0211 adds immutable same-block PermitSingle EIP-712 review, explicit
approval, external canonical EOA recovery boundary, passive permit,
revocation and nonce invalidation. Release 10/10, installed 10/10,
ASan/UBSan 10/10 (leaks disabled), lexical and observed architecture PASS.
Independent digest oracle; fixture recovery only, no real provider
integration or live execution. All owned sessions exited 0. No new
dependency, hosted CI or financial dispatch. Baseline 12/12, extensions
0/5 accepted. E05 remaining: hook/dynamic-fee profiles, broader permit
modes, block-bound swap/liquidity approval, isolated reference execution,
real provider and deployment/funding-domain qualification. E01–E04
remaining gates unchanged. Disk 98% used, about 1.7 GiB free.
Policy lock unchanged; no complete new authority audit claimed.


## 2026-12-14 — E05 reviewed beforeSwap hook and fee observation

Execution Level: HIGH. Base e6ade85a9e731a82ca2b08badc8f3ba00fea8d17.
ADR-0212 implements a narrow beforeSwap-only static/dynamic fee profile,
StateView slot decoding and immutable same-block single-pool ERC20-input
swap review, with caller-selected expected hook code hash and explicit
approval. Cached LP fee bound does not constrain runtime overrides.
Release 11/11, installed 11/11, ASan/UBSan 11/11 (leaks disabled),
lexical and observed architecture PASS. All owned sessions exited 0.
No new dependency, hosted CI or financial dispatch. Baseline 12/12,
extensions 0/5 accepted. E05 remaining: broader hook permissions and
typed payloads, multi-hop/position/payable hook profiles, real provider,
isolated reference execution, broader Permit2 modes and deployment/
funding-domain qualification. E01–E04 gates unchanged.
Disk approximately 1.7 GiB free; policy lock unchanged.


## 2026-12-14 — E05 Permit2 batch allowance review

Execution Level: HIGH. Base 1f284eebf084d6eb115196b621074ab8548accf9.
ADR-0213 adds ordered 2–16-token immutable PermitBatch review and
same-spender lockdown; shared single/batch hash helpers. Release 12/12,
installed 12/12, ASan/UBSan 12/12 (leaks disabled), lexical and observed
architecture PASS. Independent digest oracle; fixture recovery only.
All owned sessions exited 0. No new dependency, hosted CI or financial
dispatch. Baseline 12/12, extensions 0/5 accepted. E05 remaining:
broader hook profiles and permit modes, actual provider/isolated
reference integration, independent deployment/funding-domain
qualification and block-bound economic approval. E01–E04 gates
unchanged. Disk ~1.7 GiB free; policy lock unchanged, complete routed
policy reread not established for this increment.


## 2026-12-14 — E05 direct-owner SignatureTransfer

Execution Level: HIGH. Base 95514cb8447aa51082f8bdc9607accf62f4c5a90.
ADR-0214 adds single-token direct-owner SignatureTransfer review,
full-width unordered nonce bitmap read and single-bit invalidation.
Recipient is not signed by the permit itself; actual owner must approve
transaction recipient and amount, and the plan identifies required sender.
Release 13/13, installed 13/13, ASan/UBSan 13/13 (leaks disabled), lexical
and observed architecture PASS. All owned sessions exited 0. No new
dependency, hosted CI or financial dispatch. Baseline 12/12, extensions
0/5 accepted. Remaining E05: broader hook profiles, delegated/batch/witness
transfer with qualified recipient-binding semantics, actual crypto provider,
isolated reference execution, deployment/funding-domain qualification and
block-bound economic approval. E01–E04 gates unchanged. Disk ~1.7 GiB
free; policy lock unchanged, complete routed policy reread not established.


## 2026-12-14 — E05 direct-owner batch SignatureTransfer

Execution Level: HIGH. Base 7c5ffce2e69e7ab4e6e40a715dba773b55a39997.
ADR-0215 adds ordered 2–16-token batch transfer with one unordered
nonce, explicit amounts and recipients, same-block review and required
owner sender. Release 14/14, installed 14/14, lexical and observed
architecture PASS; sanitizer not rerun for this increment. Independent
hash oracle, fixture recovery only. All owned sessions exited 0. No new
dependency, hosted CI or financial dispatch. Baseline 12/12, extensions
0/5 accepted. Remaining E05: witness/delegated profiles with qualified
recipient-binding semantics, broader hooks, real providers, isolated
execution, deployment/funding-domain qualification and block-bound
economic approval. E01–E04 gates unchanged. Disk ~1.7 GiB free;
policy lock unchanged, complete routed policy reread not established.


## 2026-12-14 — E05 fixed direct-owner transfer witness

Execution Level: HIGH. Base 930cd93eb099ac87b4e606a51c4919bd2e03890e.
ADR-0216 adds fixed single-token TransferIntent witness and immutable
captureWitness, shared digest derivation and typed passive call plan.
Permit2 does not interpret witness fields; direct-owner sender policy
remains mandatory. Release 15/15, installed 15/15, ASan/UBSan 15/15
(leaks disabled), lexical and observed architecture PASS. Independent
hash oracle; fixture recovery only. All owned sessions exited 0.
No new dependency, hosted CI or financial dispatch. Baseline 12/12,
extensions 0/5 accepted. E05 remaining: batch witness, qualified
recipient-binding delegated contract profile, broader hook profiles,
actual providers, isolated execution and deployment/funding-domain
qualification, block-bound economic approval. E01–E04 gates unchanged.
Disk ~1.6 GiB free, policy lock unchanged; no full authority audit claimed.


## 2026-12-14 — E05 ordered direct-owner batch witness

Execution Level: HIGH. Base 92c3f888fcad895bd1e880a56e09cfa44c287cbc.
ADR-0217 implements fixed ordered BatchTransferIntent witness, bounded
2–16-token review and passive batch witness call. Direct-owner required;
no delegated recipient-binding contract is qualified. Release 16/16,
installed 16/16, lexical and observed architecture PASS; sanitizer not
rerun for this increment. Independent hash oracle; fixture recovery only.
All owned sessions exited 0. No new dependency, hosted CI or financial
dispatch. Baseline 12/12, extensions 0/5 accepted. Remaining E05:
qualified delegated transfer, broader hooks, actual crypto providers,
block-bound economic approval and isolated deployment/funding-domain
qualification. E01–E04 gates unchanged. Disk ~1.7 GiB free. Policy
lock unchanged; complete authority audit not established.


## 2026-12-14 — E05 real-provider Permit2 integration

Execution Level: HIGH. Base 76ce1e9c232005a3728edf4c9a50ec948beb231d.
Add opt-in real-provider tests and installed consumer for all six
Permit2 profiles. Independent public synthetic signature vectors,
actual Keccak and ECDSA recovery, negative approval/signature/witness/
nonce checks. Release 1/1 and installed 1/1 CTest each exercise six
positive profiles plus negative checks. Architecture PASS including
defi_crypto. Initial installed configure failures corrected by
explicit existing provider prefixes. All owned sessions exited.
No production code change or new dependency; no financial dispatch,
hosted CI, new sanitizer run or full provider-security audit.
Baseline 12/12, extensions 0/5 accepted. Remaining E05: qualified
delegated transfer and broader hooks, isolated reference execution,
block-bound economic approval, deployment/funding-domain and
production security qualification. E01–E04 gates unchanged.
Policy lock unchanged; complete authority reread not established.


## 2026-12-14 — E05 reviewed V4 hook paths

Execution Level: HIGH. Base e0ab085ad253b6a32e2e5949a7ad2d56c3636de4.
ADR-0218 adds immutable mixed hookless/beforeSwap-only 2–4-hop ERC20
route review, per-hop price/cached fee limits, exact same-block pool
and code identity observations, explicit approval and required sender.
Release 18/18, installed ordinary 17/17 and installed crypto 1/1;
lexical and observed architecture PASS. Two-hop exact input/output
fixture; no actual hook execution. All owned sessions exited 0.
No new dependency, hosted CI or financial dispatch. Sanitizer not rerun.
Baseline 12/12, extensions 0/5 accepted. E05 remaining: qualified
delegated transfer, broader hook permissions/payloads and runtime
qualification, block-bound economic approval, isolated reference execution,
deployment/funding-domain qualification. E01–E04 gates unchanged.
Disk ~1.6 GiB free; policy lock unchanged, complete authority reread
not established for this increment.


## 2026-12-14 — E05 reviewed V4 liquidity hooks

Execution Level: HIGH. Base 11f2b924ff7185403a326874cdf2a703976a4975.
ADR-0219 adds static-fee ERC20 beforeAdd/beforeRemove-only profile,
immutable owner/position/block review, exact principal limits and
passive mint/increase/decrease/collect plans with required owner sender.
Release 19/19, installed ordinary 18/18 and crypto 1/1; lexical and
observed architecture PASS. Independent pool hash oracle and exact
ABI fixtures; no actual hook execution. All owned sessions exited 0.
No new dependency, hosted CI or financial dispatch. Sanitizer not rerun.
Baseline 12/12, extensions 0/5 accepted. Remaining E05: qualified
delegated transfer, broader hook profiles/payloads, runtime behavior,
block-bound economic approval, isolated reference execution and
deployment/funding-domain qualification. E01–E04 gates unchanged.
Disk ~1.6 GiB free; policy lock unchanged, complete authority reread
not established for this increment.


## 2026-12-14 — E05 Base execution economic review

Execution Level: HIGH. Base a0dcfd623c259b1317e60b59c0fcbb65bae6714c.
ADR-0220 adds BaseExecutionReview, exact type-2 preimage correlation,
caller-attested same-block successful simulation, ERC20 gross bounds,
checked fee/value budget and explicit approval with required sender.
Release 1/1 and installed 1/1 integration cases PASS, lexical and
observed architecture PASS. Initial missing direct header corrected.
All owned sessions exited. No new dependency, hosted CI, signing or
financial dispatch. No new sanitizer or full authority audit. Baseline
12/12, extensions 0/5 accepted. Remaining E05: independently qualified
simulation/effects, broader hook and delegated transfer profiles,
other obligations, isolated reference execution and deployment/
funding-domain qualification. E01–E04 gates unchanged. Policy lock
unchanged; complete authority reread not established.

## 2026-12-14 — E05 correlated execution review RPC evidence

Execution Level: HIGH. Base f417cc8dbcf1492a43b77071c0ba57d34c52b20d.
ADR-0221 adds optional BaseExecutionReviewRpc, canonical block-pinned
account balance/nonce/header reads and exact simulation/oracle evidence
correlation. Release 1/1, installed 1/1, lexical and observed architecture
PASS. Initial installed configuration corrected with existing Boost.JSON
prefix. All owned sessions exited. No new dependency, hosted CI, live
financial dispatch or new sanitizer run. Gas estimates and gross token
effects remain caller-authenticated. No live endpoint or complete policy
audit established. Baseline 12/12, extensions 0/5 accepted. E05 remaining:
independent gas/effect and contract qualification, other obligations,
delegated transfers, broader hooks and isolated reference execution.
E01–E04 gates unchanged. Disk ~1.5 GiB free.

## 2026-12-14 — E05 ERC20 transfer-effect reconciliation

Execution Level: HIGH. Base 13f5681048a7e9844ab30e3730499622b6110464.
ADR-0222 adds checked ERC20 log projection and balance replay to
BaseExecutionReview. Existing RPC supplemental evidence accepts the
resulting owning effects. Release 2/2 and installed 2/2 PASS, lexical
and observed architecture PASS. All owned sessions exited 0. No new
dependency, hosted CI, financial dispatch or new sanitizer run. Full
routed policy reread/audit not established. Baseline 12/12, extensions
0/5 accepted. E05 remaining: independent acquisition/authentication
of isolated trace, gas and balance evidence, other obligations,
qualified delegated transfers and broader hooks, deployment and
isolated reference execution. E01–E04 gates unchanged. Disk ~1.5 GiB free.

## 2026-12-14 — E05 exact persistent-state obligation review

Execution Level: HIGH. Base 18d1f17dba3affd5a60d9feea9a502264f65ebaa.
ADR-0223 adds immutable economic/obligation composition for finite
ERC20 allowance and ERC721 existence, ownership, token approval and
inactive final operator approval. Release 2/2 and installed 2/2 PASS,
lexical and observed architecture PASS. Initial direct header failure
corrected; all owned sessions exited. No new dependency, hosted CI,
financial dispatch, new sanitizer run or full policy audit. Baseline
12/12, extensions 0/5 accepted. E05 remaining: lending and liquidity
position obligations, independently authenticated state/trace/gas
observations, delegated transfers, broader hook profiles and isolated
reference/deployment qualification. E01–E04 gates unchanged.

## 2026-12-14 — E05 lending and position obligations

Execution Level: HIGH. Base 4d4fc128e589a34261bdbdcded1f4ee9b35494ea.
ADR-0224 extends ObligationReview with exact Aave risk bounds and
NFT-correlated V3/V4 uint128 position liquidity transitions. Release
2/2, installed 2/2, lexical and observed architecture PASS. Synthetic
borrow/repay and V4 increase integration. All owned sessions exited.
No new dependency, hosted CI, financial dispatch, sanitizer rerun or
full policy audit. Caller-authenticated evidence only. Baseline 12/12,
extensions 0/5 accepted. Remaining E05: Permit2 persistent-state
obligations, independent state/trace/gas and oracle qualification,
delegated transfers, broader hooks and isolated reference/deployment
execution. E01–E04 gates unchanged. Disk ~1.5 GiB free.

## 2026-12-14 — E05 Permit2 persistent-state obligations

ADR-0225: exact finite Permit2 packed allowances and monotonic nonce
bitmap transitions. Release 2/2 and installed 2/2 PASS; lexical and
observed architecture PASS. All owned sessions exited. No new
dependency, hosted CI or dispatch. Independent deployment and state
qualification remain open. Baseline 12/12, extensions 0/5 accepted.

## 2026-12-14 — E05 independent reference qualification

Execution Level: HIGH. Base 8af4b242a9cc5c8cf2b9cb52cf61395294d3f82f.
Installed C++26 probe, independent ABI and block-pinned public read
evidence across V2/V3/V4/Aave/Permit2. Network-disabled actual-runtime
V2/V3/V4 ERC20 swaps/liquidity and Permit2 allowance/nonce lifecycle
PASS; actual swap Transfer logs reconcile with SDK and balances.
Final integrated session 1f5744ae-33a0-4c38-b4da-ca5891c60a86 exit 0.
No production API changes, new dependencies, public writes, hosted CI
or new sanitizer/full policy audit. E05_EXIT_REVIEW.md records exact
remaining gates, not generic new feature expansion. No full E05
acceptance: Aave positive lending lifecycle, hook/native/delegated
qualification, independent obligation/trace and deployment provenance
remain. Baseline 12/12, extensions 0/5 accepted. E01–E04 unchanged.

## 2026-12-14 — E05 independent Aave reference lending lifecycle

Execution Level: HIGH. Base d812b808113f44e2a0008be1007c05b3a8fc9170.
Pinned published Aave V3 core 1.19.3 artifact integrity and isolated
reference constructors/proxies/reserve initialization; actual SDK
supply/borrow/repay/withdraw with exact account, aToken, variable
debt and asset balances PASS (71e49687-aada-4957-896b-fa1bc3269837
exit 0). No production API change, new runtime dependency, public
writes, hosted CI or new sanitizer/policy audit. Historical reference
only, not current deployed mutation qualification. Remaining E05
gates: native funding, hooks, delegated transfer, complete independent
economic obligations/gas/trace and deployment provenance. Baseline
12/12, extensions 0/5 accepted. E01–E04 unchanged.

## 2026-12-14 — E05 independent native and static-hook qualification

Execution Level: HIGH. Base 99cc763992edd517ccb49b892ffc8c45dba4c24f.
Pinned V4 runtime read identities match; isolated native single-pool
mint/increase/exact input/output/decrease/collect with actual gas-
adjusted wei and refund reconciliation PASS. Independently compiled
static hook fixture with actual HookSwapReview/HookLiquidityReview
execution, callback counters, owner/position and gross balance checks
PASS. Both sessions exited 0. No production code change or new SDK
dependency, public writes, hosted CI, new sanitizer/full policy audit.
Remaining E05: qualified delegated transfer, native multihop/shared
funding domain, dynamic-fee/multihop/deployed hook qualification,
independent economic obligation/trace and deployment provenance;
historical Aave reference not current deployed mutation proof.
Baseline 12/12, extensions 0/5 accepted. E01–E04 unchanged.

## 2026-12-14 — E05 independent dynamic fee and two-hop qualification

Execution Level: HIGH. Base a88eb84aac4a87908d6f8f6f61431f0eb0de7d75.
Actual reviewed dynamic single and mixed two-hop exact-input/output
swaps and native hookless two-hop exact-input/output independently
execute PASS. Cached 300 ppm versus actual 500 ppm fee, callbacks,
asset/native balance and refund evidence verified. All six scenarios,
installed adapter and lexical boundaries PASS. No production change,
new dependency, public writes, hosted CI or sanitizer/full policy audit.
Remaining E05: qualified delegated transfer, three/four-hop runtime and
shared funding-domain/deployed hook qualification, independent economic
obligation/trace and deployment provenance; current deployed Aave
mutation not qualified. Baseline 12/12, extensions 0/5 accepted.

## 2026-12-14 — E05 independent three- and four-hop qualification

Execution Level: HIGH. Base 92846e88b5fe4bdb8b80ef440fa5bce860f7df8f.
Installed C++26 reference adapter extended to bounded two-to-four-hop
routes; three/four-hop mixed dynamic and native exact-input/output
reference executions PASS, eight new and six regression scenarios.
Session 4b5c4233-0cdd-4701-9063-47ccb1fc9ac2 exit 0; lexical graph
and diff checks PASS. No production API/code change, new runtime
dependency, public writes, hosted CI or new sanitizer/full policy audit.
Formatter invocation denied by restricted runner. Shared funding-domain,
deployed hooks, delegated transfer, independent economic obligation/
trace/fee and source-to-runtime evidence remain; current deployed Aave
mutation not qualified. Next: independent economic obligation and gas
reconciliation using already authorized network-disabled reference
fixtures; preserve all production and security gates.
Baseline 12/12, extensions 0/5 accepted. E01–E04 unchanged.

## 2026-12-14 — E05 independent lending obligation and fee reconciliation

Execution Level: HIGH. Base cfaf46bcd40fe7a2e7cc771a577cb391533a238d.
Installed C++26 adapter now consumes independently reconciled actual
Aave V3 borrower receipt effects, account risk and type-2 transaction
fields. Supply/borrow/repay/withdraw obligation and local L2 gas
reconciliation PASS 4/4; rejected decision, mutated block/health and
insufficient fee budget rejected per operation. Session
df8d966e-5e28-40a7-b5bc-24ac3e61474a exit 0. Lexical architecture and
diff checks PASS. Retrospective network-disabled reference execution;
not preflight approval, current deployed mutation or Base L1/operator
fee qualification. No production code change, new SDK dependency,
public writes, hosted CI or new sanitizer/full policy audit.
Next: complete independent allowance/NFT/liquidity/Permit2 obligation
reconciliation, then remaining funding/deployment trust gates.
Baseline 12/12, extensions 0/5 accepted. E01–E04 unchanged.

## 2026-12-14 — E05 independent V4 NFT and liquidity obligations

Execution Level: HIGH. Base 17f98e90de4607b15125ef658749325a89a4ec9f.
Installed C++26 adapter reconciles four reviewed static hook liquidity
operations against observed NFT ownership/approval, liquidity,
receipt effects, balances and local type-2 gas. Four obligation cases
and static swap regression PASS, session
5a6b12c3-864e-4434-8e1e-2b086586e213 exit 0. Missing ownership
obligation, altered liquidity and rejected decision fail preparation.
Lexical architecture and diff checks PASS. Retrospective isolated
fixture only, not full trace, deployment or Base L1/operator fee proof.
No production changes, new runtime dependency or hosted CI.
Next: independent finite ERC20/Permit2 allowance and nonce bitmap
obligation reconciliation; shared funding-domain and other provenance
and security gates remain open. Baseline 12/12, extensions 0/5 accepted.

## 2026-12-15 — E05 independent finite authority obligations

Execution Level: HIGH. Base 67924db. Installed C++26 adapter and
separate opt-in reference runner verify six ERC20/Permit2 approval,
revocation and nonce operations. Initial build PASS; first runner failed
at token fixture creation due to insufficient deployment gas limit.
Corrected fixture-only deployment limit; final runner session
9096fcf9-26d0-460a-8180-426254d0ed72 exit 0, 6/6. No token movement;
exact authority transition, local type-2 fees and negative review
checks PASS. No production change, new SDK dependency or hosted CI.
Next: reconcile remaining independent trust gates, including funding
domain, deployment provenance, NFT operator obligation and full economic
trace/fees. Delegated transfer and current deployed Aave mutation remain
unqualified. Baseline 12/12, extensions 0/5 accepted.

## 2026-12-15 — E05 independent ERC721 operator obligations

Execution Level: HIGH. Base 6281e41. Existing installed authority
adapter and opt-in runner extended with operator-only synthetic ERC721
fixture. SDK rejects blanket grant with ForbiddenAuthority; revocation
and inactive revocation reconcile exact state, event, unchanged NFT
owner, token approval, balances and local type-2 fee. Three cases PASS,
session 5069ecfa-5474-4eda-80c1-1aaef89106c6 exit 0. The operator-only
mode has no public RPC. No production code, dependency or hosted CI
change. Funding-domain boundary documented: zero snapshot is not
exclusive authorization or execution-time isolation; shared-domain
qualification remains open, with no shared settlement performed.
Next: remaining independent source-to-runtime provenance, deployed
hook/current Aave qualification and complete economic trace/fee gates.
Baseline 12/12, extensions 0/5 accepted.

## 2026-12-15 — E05 bounded deployment provenance cross-check

Execution Level: HIGH. Base 6f28699. New opt-in read-only provider
compilation/runtime comparison of the five pinned V4/Permit2 identities.
Four reconcile exactly after declared immutable substitutions; one
PositionManager record rejected due to inconsistent immutable IDs.
Live session 916a90c8-25e0-45d4-b6a6-1d5b0222f003 exit 1 (4/5),
synthetic comparator cases 10/10 PASS. This is independent comparison
of provider records, not local source compilation or exact source
identity. No production changes, compiler installation, public writes
or hosted CI. Next: obtain consistent PositionManager provenance and
locally reproduce the pinned compiler inputs if already authorized and
available; preserve open E05 trust gates. Baseline 12/12, extensions 0/5
accepted.

## 2026-12-15 — E05 complete pinned runtime record reconciliation

Execution Level: HIGH. Base 28c1bee. PositionManager compiler-reference
and transformation IDs differ, but eight entire groups containing 40
ranges have unique exact offset/length correspondence. Comparator now
requires complete coverage, nonoverlap and bijective group matching;
shared identities must agree. No metadata or arbitrary bytes masked.
Five pinned provider compilation/runtime records PASS, session
23d92749-db1e-4678-af1c-1d10b17efc1b exit 0; synthetic cases PASS 16/16.
The checked existing solcjs installation is 0.8.30, not the required
0.8.17/0.8.26. No new compiler installed or local deployed-source
recompilation performed. No production change, dependency or hosted CI.
Next: remaining source provenance, constructor/deployment trust,
current deployed Aave and hook qualification, full trace/fee/security
and platform gates. Baseline 12/12, extensions 0/5 accepted.

## 2026-12-15 — E05 Aave deployment provenance cross-check

Execution Level: HIGH. Base c4899c8. Added opt-in fixed Aave read-only
scope to existing provenance comparator. Four previously recorded
runtime identities reconcile, including L2PoolInstance; five same-block
proxy/provider/oracle identity links PASS. Synthetic comparator and
linkage tests PASS 23/23; V4/Permit2 regression PASS 5/5. Combined live
session 69543f25-a706-4c1b-adfa-e760c0c930dd exit 0. No automatic
repinning, production code, dependency, public mutation or hosted CI.
Remaining: local source reproduction with exact historical compilers,
independent consensus and constructor evidence, deployed Aave execution
qualification, funding domain and full trace/fee/security/platform gates.
Baseline 12/12, extensions 0/5 accepted.

## 2026-12-15 — E05 complete selected Uniswap runtime records

Execution Level: HIGH. Base 5ce434b. Added seven pinned V2/V3/V4
quoter identities and ten getter links to the existing comparator.
All sixteen selected runtime records and fifteen identity links
PASS under one finalized anchor; existing synthetic cases PASS 23/23.
Session 44ff79f3-0593-4769-b60e-68d3ad043b67 exit 0. No production
change, SDK dependency, public mutation or hosted CI. Remaining local
source reproduction and independent consensus/constructor evidence
are distinct from provider runtime reconciliation. Next: independent
Base execution-fee evidence; current Aave execution and other trust,
funding, trace, security and platform gates remain open.
Baseline 12/12, extensions 0/5 accepted.

## 2026-12-15 — E05 historical Base execution-fee reconciliation

Execution Level: HIGH. Base 335eb64. Installed C++26 fee adapter and
explicit read-only reference runner reconcile two historical Base
type-2 receipts, L2 effective price, L1 receipt fee, same-block
operator state/oracle and checked total. Build PASS 4/4; synthetic
cases PASS 6/6. First run expected three type-2 receipts but only two
occur in the first eight indices of the fixed block; corrected the
bounded expected count, final run exit 0, 2/2. Operator parameters
are zero; L1 is receipt-attested, not independently recomputed.
No production code, SDK dependency, hosted CI or public mutation.
Next: independent L1 charge evidence and nonzero live operator profile
if available; remaining source, funding, trace, deployed Aave/hook,
security and platform gates remain open. Baseline 12/12, extensions
0/5 accepted.

## 2026-12-15 — E05 independent historical Fjord L1 fee arithmetic

Execution Level: HIGH. Base 8268ca2. Existing read-only fee runner
reconstructs historical type-2 bytes, checks transaction hash, computes
bounded level-1 FastLZ length and exact Fjord fee using same-block
L1Block parameters independently correlated with receipt fields.
Both historical receipts match L1 fee exactly; SDK total matches.
Reference boundary cases 19/19 and existing SDK cases 6/6 PASS.
No production code, dependency, new build, public mutation or hosted CI.
Nonzero live operator parameters remain unavailable in selected block;
no general FastLZ equivalence or independent consensus/charge proof.
Next: remaining independent trace, deployment/source and trust gates;
nonzero operator evidence if an authorized bounded sample exists.
Baseline 12/12, extensions 0/5 accepted.

## 2026-12-15 — E05 isolated authority call-trace reconciliation

Execution Level: HIGH. Base 113d8c4. Test-only V2-scope increment.
Existing network-disabled authority runner verifies exact callTracer
root identity, zero value, gas, output, success and no nested calls
for nine direct ERC20/ERC721/Permit2 operations. Existing obligation,
state, event and economic checks remain. Ten distinct synthetic trace
cases PASS; combined isolated sessions 3/3 and 6/6 PASS, process
adb28074-bf64-48b0-a42c-cbaf7acfa58e exit 0. No public trace, production
change, new dependency, hosted CI or public mutation. No new build
required for test-only Python change. Next: remaining isolated nested
call/economic trace qualification and independent trust gates; full
opcode/state diff and independent execution engine not established.
Baseline 12/12, extensions 0/5 accepted.

## 2026-12-15 — E05 static V4 nested call-trace reconciliation

Execution Level: HIGH. Base 6acc2d0. Test-only V2-scope change.
Recovered session 310d3238-f5ae-4d3d-abc9-e31447060543 exit 0,
53.197s, after transient remote-tool rate limit. Five isolated static
hook swap/liquidity operations PASS, 71 call frames total; eleven
synthetic comparator cases PASS. Existing economic and obligation
checks preserved. No duplicate run, production change, new dependency,
public trace/write or hosted CI. Same-engine bounded trace only.
Next: remaining independent economic trace and deployment/source,
trust, security and platform gates; full E05 not accepted.
Baseline 12/12, extensions 0/5 accepted.

## 2026-12-15 — E05 historical Aave nested call traces

Execution Level: HIGH. Base ec81a36. V2-scope test-only increment.
Four historical reference borrower operations reconcile bounded local
call traces (66 frames), exact proxy implementation identity, fixture
call destinations and execution context; ten synthetic cases PASS.
Session 122dd3f3-6657-445f-946a-ed120382cde5 exit 0, 86.170s.
Existing risk, asset, debt and fee checks PASS. No production change,
new dependency, public mutation/trace, hosted CI or new SDK build.
Remaining: V3 reference position obligations, independent source and
state evidence, current deployed Aave/hook qualification and remaining
trust, security and platform gates. Baseline 12/12, extensions 0/5.

## 2026-12-15 — E05 isolated V3 position obligations

Execution Level: HIGH. Base 96132e4. Test-only V2-scope increment.
Dedicated V3 fixture runner verifies two pinned runtime identities,
independently derives Q96 liquidity expectations and reconciles four
NFT position operations with existing SDK ObligationReview, exact
local type-2 fees, owner, approval, events and gross balance effects.
Session 277eb0b8-84ee-4058-ab10-a872258cda5b exit 0, 40.780s, 4/4 PASS.
No production change, dependency, hosted CI or public mutation.
Remaining independent source, deployed state, funding-domain, trace,
security and platform gates remain open. Baseline 12/12, extensions 0/5.

## 2026-12-15 — E05 synthetic source reproduction

Execution Level: HIGH. Base e6ad82b. V2-scope test-tool increment.
Added nonmutating --check and two V4 hook artifacts to the existing
pinned fixture compiler. Ten of ten selected artifact records match
recompiled inputs, session 139f827d-aa39-4365-85ff-64ac9ab95b9b exit 0,
55.938s. No fixture rewritten, new dependency, production change,
SDK rebuild or hosted CI. Three other fixture records and sixteen
deployed source reproductions are outside this check; exact historical
compiler availability remains unverified. Baseline 12/12, extensions 0/5.

## 2026-12-15 — Product mission reconciliation (owner directive)

Execution Level: HIGH. Base d419a5c. Latest owner-approved authority
f28debdf0b2de2445bae2300d1d47f9dac8c84bf matches upstream main;
knowledge contract CMake PASS. EFF-011/012 and EXE-009/010 active;
prior support-only E05 increment STALLED as product progress. Preserve
all accepted baseline and existing evidence, no new script backlog.
Selected E01 (dependency-ready): implemented native reconcileRecovery
in existing Bundler module. Root build and seven existing Bundler
CTest cases PASS, session b6aa9aeb-1973-4ca9-87dc-8279f486ef33 exit 0.
V3 installed consumer build not started: shared remote execution limit
(two active sessions belonging to another project). Do not interrupt
other owners or bypass the cap. Working tree contains product and
policy migration; delivery pending required installed consumer gate.
Doxygen unavailable on observed host; no new documentation tooling.
Next: install affected build, use existing tests/consumer/rpc CMake
consumer, build bundler_consumer and run installed.account.bundler
CTest once; record gate, commit/push coherent verified work. Then
advance remaining native E01 implementation, or independent E03/E04
when blocked. No new Python or shell tooling; no hosted CI. Durable
storage, actual simulation and account-specific verifier still open.
Baseline 12/12, extensions 0/5; no criteria waived.

2026-12-15 — E01 handoff: shared execution capacity recovered. Install
PASS; initial consumer configure failed because explicit Boost JSON prefix
was absent. Corrected configure with existing /usr provider, clean external
consumer build and CTest 7/7 PASS (bb9f6da8-706e-4d8c-a84a-8fdb1afca3a3,
exit 0, 20.352s). Native recovery reconciliation increment verified on
Clang 23.1.6/Linux Release; no new dependencies, Python or hosted CI.
Doxygen not available; full documentation/release qualification remains
open. E01 acceptance still requires actual reference simulation/execution,
account-specific verification, durable recovery and isolated lifecycle.
Next: implement account-specific verifier in the existing native modules.
Baseline 12/12; extensions 0/5.

2026-12-15 — E01 DirectOwnerVerifier native product increment.
Base 2a15731. Restricted deployed v0.8/v0.9 raw-digest owner ECDSA
profile with same-block owner/domain binding, canonical signature and
provider error handling. V3 gate: root build, CTest 7/7, install,
consumer reconfigure/build and installed CTest 7/7 PASS; session
cc5444e6-738a-4864-9904-614568d92156 exit 0 (32.132s), recovered after
rate limit. Provider doubles only; deployed policy and real signature
integration remain unqualified. No new tooling/dependency/hosted CI.
Next: durable recovery and actual reference lifecycle. Baseline 12/12,
extensions 0/5. Existing Doxygen/release gates remain open.

2026-12-15 — E01 native durable user-operation identity recovery.
Base 463caed. Existing FileJournal gains UserOperationKey/Record and
reserve/load overloads with complete uint256 nonce, separate versioned
193-byte record, checksum, exclusive creation and existing durable
native backend. No signed wire material retained. Root build target
onchain_journal_tests and transaction.journal.native 1/1 PASS; install,
clean existing tests/consumer/journal configure, journal_consumer build
and installed.journal.native 1/1 PASS. V3 gate, Clang 23.1.6 Linux
Release; session 3ce17e26-793f-46d2-9d95-f908b05c6aa1 exit 0 (37.214s).
Existing test checks high nonce, reopen, duplicate, domain and corrupt
record rejection; existing ordinary record compatibility preserved.
No new source files, dependencies, tooling, Python or hosted CI.
Passive receipt identity only, caller supplies independently established
identity; no automatic SignedOperation reservation, full signed snapshot
recovery, actual reference execution or non-Linux qualification. Doxygen
still unqualified. Next: bind identity to signed operation and integrate
reference lifecycle. Baseline 12/12, extensions 0/5; no criteria waived.

2026-12-15 — E01 signed-operation receipt identity integration.
Base 3bfa5ee. PreparedOperation captures immutable ReceiptIdentity;
SignedOperation exposes it without parsing JSON or I/O. Existing Journal
and Bundler remain independently optional. Existing native journal-rpc
integration test links Bundler, exercises sponsored high-nonce synthetic
signed operation, reserve/reopen, correlated receipt and absence, sponsor
mismatch and duplicate rejection. V3 gate: root configure/build affected
onchain_bundler_tests/onchain_journal_rpc_tests, CTest 8/8 PASS; install,
clean tests/consumer/journal-rpc configure with existing Boost prefix,
journal_rpc_consumer build and installed.journal.restart 1/1 PASS.
Session a081ab3d-8d3d-4454-969b-44b183c630ba exit 0 (72.477s).
Clang 23.1.6 Linux Release; no production dependency, new tool/script,
public dispatch or hosted CI. Caller maps receipt identity and reserves
journal; no automatic reservation enforcement or signed wire retention.
Provider doubles, not deployed account qualification; actual reference
simulation/execution and full signed snapshot recovery remain open.
Next: reference simulation/execution and deployed profile authentication.
Baseline 12/12, extensions 0/5; existing documentation/platform gates open.

2026-12-15 — E01 direct-owner same-block state preflight.
Base b205a63. Existing Bundler now prepares EIP-1898 canonical block
hash-bound owner(), entryPoint() and getNonce(address,uint192) reads
for the restricted existing v0.8/v0.9 account profile, and correlates
strict ABI words with independently expected owner/domain/full nonce.
No state overrides, delegated or initializing account profile. Caller
still authenticates deployed code/policy and correlates RPC responses.
V3 gate: affected Bundler build, root CTest 7/7, install, existing consumer
build and installed CTest 7/7 PASS; session
9471c33e-9b2b-4be3-abfa-67c2b3a73a66 exit 0 (28.386s), Clang 23.1.6
Linux Release. No new scripts, dependencies, production dispatch or CI.
Only synthetic result correlation; not actual simulation/execution or
proof of account implementation. Next: actual reference execution profile
and full signed snapshot recovery. Baseline 12/12; extensions 0/5.

2026-12-15 — Owner-directed E01 active development closure.
Revision 6ea6ce6. Owner requested finalization and remaining-phase inventory.
Stop active E01 development; technical acceptance remains deferred, 0/1.
Official v0.8 reference artifacts and pinned Foundry image retrieved;
network-disabled chain 31337 EntryPoint and SimpleAccountFactory deployment
receipts succeeded; factory address derivation, deposit and contract
getUserOpHash read succeeded. Signed-operation simulation/execution did
not complete under available execution controls; fixture stopped. No
claim of SDK end-to-end or v0.9 reference qualification. Full signed
snapshot recovery and deployed direct-owner qualification also remain open.
No criterion waived; E02 dependency remains unresolved. Advance E03 as
next independent package, then E04/E05. Baseline development 12/12;
extension technical acceptance 0/5; release gates unchanged. Status-only
owner-directed checkpoint; no source changes or redundant build/test.

2026-12-15 — E03 native account/storage membership verification.
Base 71ec513. BaseBridge verifySentMessageV0 independently binds a
caller-authenticated output root, message passer account code hash and
storage root to a withdrawal identity. Read-only membership checks use
existing private Rlp, bounded ordered hashed/embedded node traversal,
exact secure trie paths and canonical true storage value. No external
library addition, proof construction, network dispatch or authorization.
Actual account implementation/layout, root and game trust remain caller
responsibilities. Root CTest 5/5 PASS; first installed configure lacked
explicit existing Keccak prefix. Corrected prefix and signedness warning,
added multi-node fixture coverage in existing test. Session
470863ff-8aab-49d6-a88f-59ec41a4cfda exit 0 (15.494s): root Bridge 5/5,
install and clean consumer configure/build, installed Bridge Keccak 1/1
PASS, Clang 23.1.6 Linux Release. Synthetic RLP fixtures with real Keccak;
no independent deployed proof interoperability or portal lifecycle claim.
No Python/hosted CI. E03 remains open for independent proof interoperability,
correlated lifecycle and deployment qualification; E04/E05 remain eligible.
Baseline 12/12; extension technical acceptance 0/5. E01 remains deferred.

2026-12-15 — E04 bounded functional development accepted.
Base c17cb4b; production Denim/Wss source unchanged. Existing installed
Events/WSS consumer gains explicitly opt-in live Sepolia mode, caller
selects numeric route, hostname and CA bundle; no SDK default endpoint.
PublicNode documented public Sepolia WSS endpoint, authenticated hostname
base-sepolia-rpc.publicnode.com, direct observed IPv6 route, existing
OpenSSL 3.5.9 and explicit system CA bundle. SDK persistent session,
correlated eth_chainId (84532), subscription codec and TimedCursor observe
100 contiguous provider-reported headers, 71980636..71980735, 99 exact
200ms adjacencies. Session 7109063a-63eb-4d1e-9efe-1a416624dc89 exit 0;
installed.events.wss.denim.live 1/1 PASS (20.37s). Prior installed HTTPS
backfill and local WSS recovery evidence preserved on unchanged owners.
This closes the remaining live interoperability development criterion;
not an external security review, independent consensus proof, real live
reorg or broader deployment qualification. Those independent production
assurance requirements remain mandatory. E04 1/1 development accepted;
extensions 1/5, baseline 12/12. No new dependency, Python or hosted CI.
Next: E03 remaining lifecycle/proof interoperability, then E05;
E01 deferred and E02 dependency unresolved. P10/P11 gates unchanged.

2026-12-15 — E03 native withdrawal event and recovery correlation.
Base 09ea9dc. BaseBridge owns decoded MessagePassed event fields, verifies
canonical ABI/topic/emitter/chain/log identity and recomputes the hash;
reuses existing Events block/log types. Passive restart reconciliation
checks retained source, sent/finalized flags and optional same-L1-block
readiness/submitter, rejecting contradictions, mismatched observations and
modified payload. No automatic retry/dispatch, proof construction or claim
of target execution. Canonical ancestry, deployment and response correlation
remain caller-attested. Foundry offline topic oracle matched; real Keccak
with synthetic event/observation fixtures. Root Bridge CTest 5/5 PASS;
install and installed Bridge Keccak consumer 1/1 PASS. Session
6f0036ae-8aca-4986-98d4-f26a40e5eeee exit 0 (24.464s), Clang 23.1.6
Linux Release. Public read-only finalized-block log probes returned no
matching withdrawal events in sampled Sepolia/mainnet ranges; no real
membership proof or isolated portal execution claimed. No new external
dependency, script or hosted CI. E03 remains open for independent proof
interoperability, full isolated lifecycle and deployment qualification.
E04 accepted unchanged; baseline 12/12, extensions 1/5. E01 deferred,
E02 blocked, E05 independent. Pinned engineering authority retained.

2026-12-15 — E03 actual read-only proof and recovery interoperability.
Base 9d298a6. Historical MessagePassed at Base block 70205880, source
receipt success and identical withdrawal hash; original archived proof
request through PublicNode required a token. Official Base RPC provided
EIP-1186 membership at finalized block 70635884 (nine account nodes, six
storage nodes, value one). PublicNode independently matched header hash
and state root; Foundry offline Keccak matched observed runtime code hash
and reconstructed version-zero output tuple digest. The reconstructed
commitment is a fixture expectation, NOT authenticated L1 game evidence.
Official Base deployment address reference:
https://docs.base.org/specifications/reference/base-contracts
Read-only sentMessages at L2 70635884 true; Ethereum finalizedWithdrawals
at block 26634063 false, portal version 6.0.1 observed. Existing installed
BaseBridge reconciles actual source receipt, full membership witness and
correlated flag observations as Sent; corrupted proof rejected. Frozen
historical fixture added to existing Keccak test, no production API change.
Sessions 106ec181-d1dd-49ae-87b6-f5db6efa0fb1 (proof) and
c5ec0710-ad1d-4971-a646-7ffa0ec7ce51 (additional actual receipt/status)
exit 0; final root and installed Keccak CTest 1/1 each PASS, Clang 23.1.6
Linux Release. No network mutation, new external dependency, Python or CI.
Real proof interoperability criterion complete. Full isolated reference
lifecycle and current deployed implementation/ABI qualification remain
open. No equivalence inferred between current 6.0.1 and reference v1.8,
no L1 game verification, finalization or recipient execution claimed.
E03 remains open; E04 accepted unchanged, baseline 12/12, extensions 1/5.
Upstream engineering authority 6ef9d986 reviewed for changed documentation
and layout guidance; repository-wide migration not performed. Existing
pinned authority retained for this test-only increment.

2026-12-15 — E03 selected current Portal ABI/deployment identity qualification.
Base 1ffb091. Observed at Ethereum block 26634063: EIP-1967 implementation
slot and version 6.0.1; Sourcify matchId 54957399; exact 19,458-byte RPC
runtime match, four immutable transformations. All four selected ABI
signatures, nested tuple shapes, return types, mutability and independently
derived Foundry selectors match existing SDK reference encoders. See
ADR-0203. V180 refers to op-contracts release, not contract semver.
No production source changes or redundant tests; preserved real EIP-1186
and recovery evidence, no public mutation. No cached OP Stack isolated
reference environment or verified complete lifecycle fixture present.
Following repeated owner direction to close E03 and prior separation of
development from execution qualification, close active development only.
Keep E03 technical acceptance 0/1, isolated reference execution, L1 game
commitment and remaining deployment behavior gates explicit. Do not
claim whole bridge qualification or waive criteria. Advance E05; E04
accepted, E01 deferred, E02 dependency unresolved; baseline 12/12,
extension acceptance 1/5. No new dependency or hosted CI.

2026-12-15 — Final owner-directed project handoff; active mission closed.
Base 173b09a. Owner requested termination of active project development.
Preserve all delivered source, tests, architecture and accepted evidence.
Original development acceptance remains 12/12 (100%); extension technical
acceptance remains 1/5 (20%), with E04 accepted. E01/E02/E03/E05 active
work closed, outstanding functionality and qualification explicitly deferred,
not waived or passed. No automatic next package. All independent security,
service, provenance, performance, platform and release gates remain open.
This is a status-only handoff, not a source change, fresh test result,
production readiness claim or publication authorization. No repeat tests,
new dependencies, hosted CI, release or deployment. Reopen only on a new
explicit owner instruction. ROADMAP.md remains the canonical acceptance
register; all detailed phase criteria are preserved.

2026-12-15 — Owner reopened development; native sponsored-operation budget review.
Base 978e874. Existing Bundler public API gains SponsorBudget, SponsorExposure
and reviewSponsorBudget on immutable PreparedOperation. Explicit chain,
EntryPoint version/address, sender and sponsor match; checked five-field
sum and exact gas-times-fee product, nonzero caps and typed mismatch,
limit and overflow rejection. Does not include token reimbursement,
service charges, extra fees, service policy, deposit or authorization.
Existing sponsorship test covers all three EntryPoint versions, exact
ceilings, one-below ceilings, invalid cap, mismatched identity, absent
sponsor and sum/product overflow. Server V3 session
fdc45637-fc86-4406-91b5-261bc1499f66 exit 0 (66.406s), Clang 23.1.6
Linux Release: onchain_bundler_tests build, account.bundler.* 7/7 PASS;
install existing package prefix, fresh tests/consumer/rpc configure,
bundler_consumer build, installed.account.bundler.* 7/7 PASS;
git diff --check PASS. No new dependency or hosted CI. No independent
service/production execution or full release qualification claimed.
E02 remains technically incomplete; overall acceptance baseline 12/12,
extensions 1/5. Existing closure entries are historical; owner reopened
implementation, no publication authorization.

2026-12-15 — E02 final ERC-7677 response/snapshot reconciliation.
Base 8db5f03. Added reviewFinalSponsor to the native Bundler module.
It binds the retained final request to the exact original unsigned wire
snapshot and caller-selected bounded policy context, validates the
correlated service result against the expected paymaster, and compares
captured candidate fields. Only paymasterData may change; sender, nonce,
call/factory fields, gas, fee caps, sponsor identity and sponsor gas
limits remain immutable. Optional service-reported gas limits must match
the candidate. The final immutable candidate is rechecked against the
local exact 256-bit sponsor budget. No network access, signing, approval,
or service trust is inferred. Existing sponsorship test covers v0.7,
v0.8 and v0.9, exact response, optional matching gas, wrong context,
mutated snapshot, changed request, changed postOp gas and non-final response.
Server session 85d6b5eb-818a-4cd7-b802-0fe4915a1083 exit 0 (86.860s),
Clang 23.1.6 Linux Release: root account.bundler 7/7 PASS, install
existing package prefix, installed consumer rebuilt against installed
modules and installed.account.bundler 7/7 PASS; git diff --check PASS.
No new dependencies or hosted CI. E02 remains 0/1 technical acceptance:
service policy, authenticated/service-correlated lifecycle fixture,
authorized integration and full E01 dependency/production qualification
remain outstanding. No publication or release qualification claimed.

2026-12-15 — E02 owning stub/final response application and three-version lifecycle.
Base fcec717. Added applySponsorResponse: rebuilds the exact ERC-7677
request from retained domain, operation, stage, expected sponsor and exact
bounded context; rejects altered request parameters; decodes the correlated
response and returns owning paymasterAndData bytes. The caller retains the
vector while binding a span and captures the immutable operation. Omitted
final gas fields preserve the previous reviewed values. No dangling span is
returned. Extended the existing sponsorship fixture to run Stub→apply→capture→
budget review→Final request→apply→capture→final snapshot review for EntryPoint
v0.7/v0.8/v0.9. Root account.bundler 7/7 PASS; installed consumer rebuilt
against installed modules and installed.account.bundler 7/7 PASS; git diff
--check PASS. Server session 710916a8-67e9-4a83-8eb6-8aca8f4271c2 exit 0
(9.765s), Clang 23.1.6 Linux Release. No new dependencies or hosted CI.
E02 remains 0/1 technical acceptance: authenticated remote service policy,
authorized service integration and E01 production qualification remain open.
Overall extension acceptance remains 1/5; no release authorization.

2026-12-15 — E01 same-block deployed account runtime identity.
Base e68176a. Added DirectOwnerCodeReadPlan and block-hash-pinned eth_getCode
request/decoder. Caller supplies a nonzero trusted runtime artifact hash; decoder
parses bounded code, enforces nonempty EIP-170 24,576-byte maximum, hashes exact
runtime bytes with the existing KeccakProvider, and rejects mismatched code,
request mutation and malformed/empty code. DirectOwnerObservation now carries
runtimeCodeHash; DirectOwnerVerifier rejects observations lacking code identity.
This is authenticated endpoint RPC evidence, not a cryptographic state proof;
caller still authenticates artifact, endpoint and account policy. Existing
Bundler authorization fixture covers request identity, expected/mismatched
hash, empty code and tampered request. Root account.bundler 7/7 PASS; installed
consumer rebuilt against installed modules and installed.account.bundler 7/7
PASS; git diff --check PASS. Server session c3025239-aa27-43c5-903a-18701abb31b4
exit 0 (34.243s), Clang 23.1.6 Linux Release. No new dependencies or hosted CI.
E01 remains 0/1: independently authenticated deployed artifact/policy,
reference simulation/execution and isolated lifecycle remain open.

2026-12-15 — E01 durable full signed user-operation snapshot recovery.
Added SignedUserOperationRecord as an explicit opt-in FileJournal format.
The journal stores exact caller-validated signed wire JSON as opaque bounded
bytes (128 KiB maximum), full-width chain/EntryPoint/sender/nonce, local
userOpHash and optional paymaster, with versioned Keccak integrity checksum.
Identity-only and signed records share the same exclusive reservation key;
neither can overwrite or bypass the other. load recovers identity from either
format; loadSigned recovers exact signed JSON. The caller must validate the
snapshot before reserve and revalidate hash/domain after restart; the journal
does not parse or recompute userOpHash, and never resubmits. The signed payload
contains replayable signature bytes and requires a private directory. Root and installed native Journal CTest 1/1 each PASS, Clang 23.1.6 Release.
Installed package prefix refreshed; independent consumer rebuilt and passed.
No new runtime dependency; JSON is deliberately not imported by the Journal module. E01 remains 0/1:
actual deployment policy, reference execution and isolated lifecycle gates open.

2026-12-15 — E01 block-pinned EntryPoint validation simulation.
Added packed ABI encoding for the signed PackedUserOperation and a zero-sender
sentinel, plus entryPointSimulationRequest (eth_call, explicit caller,
beneficiary, gas limit and EIP-1898 blockHash/requireCanonical). It hashes the
canonical handleOps and FailedOp signatures through the supplied Keccak provider.
The response decoder accepts only FailedOp index 1 with exact reason
AA20 account not deployed; index-0 failures, other reverts, malformed ABI data
and normal eth_call success are not validation success. SimulationEvidence
now has a correlated-reply overload binding userOpHash, domain and block to the
PreparedOperation before approval. The test fixture verifies canonical
selectors (Foundry cast), ABI request fields, expected sentinel, first-op
failure, wrong reason, success response and mismatched hash. Root account.bundler
8/8 PASS; installed consumer rebuilt and installed.account.bundler 8/8 PASS;
git diff --check PASS. Clang 23.1.6 Linux Release. The sentinel fails during
EntryPoint validation before the execution loop; this does not simulate target
execution, enforce bundler trace/opcode rules or establish a state proof.
E01 remains 0/1: deployed account artifact/policy qualification, target-call
execution simulation and isolated full lifecycle remain open. No new dependency,
hosted CI or network write.

2026-12-15 — E01 EntryPointSimulations execution probe.
Added EntryPointSimulationArtifact, entryPointExecutionSimulationRequest and
strict ExecutionResult decoding. The request accepts only a release-matched
v0.7/v0.8/v0.9 runtime artifact whose exact Keccak digest matches the caller's
trusted hash, and constructs simulateHandleOp with the signed PackedUserOperation,
optional target calldata, EIP-1898 block identity and third-parameter state
override that injects EntryPointSimulations code at the EntryPoint address.
The decoder validates the single-tuple return offset, six-word struct head,
canonical dynamic bytes offset/length/padding, bool encoding and EVM code-size
bounds; it exposes preOpGas, paid, account/paymaster validationData and target
result. Target success is not UserOperation execution success; the helper
ignores signature errors and does not enforce bundler trace/opcode/storage
rules. State override requires provider support; artifact is caller-supplied
and authenticated, not bundled. Foundry cast independently confirmed the
simulateHandleOp selector 0x97b2dcb9 and ABI tuple return layout. Root and
installed account.bundler 9/9 PASS; Clang 23.1.6 Linux Release; no new
runtime dependency or hosted CI. E01 remains 0/1 pending live release artifact
qualification, account/paymaster validation interpretation, trace-backed
UserOperation execution result and isolated lifecycle.

2026-12-15 — E01 ERC-4337 validationData decoding.
Added decodeValidationData for the packed aggregator address, signature-failure
sentinel, aggregator requirement and inclusive uint48 validity window; encoded
validUntil zero is normalized to the uint48 maximum per EntryPoint Helpers.
ExecutionSimulationResult now exposes both raw and decoded account/paymaster
validation data. Tests cover zero/unbounded, signature-failed, aggregated owner,
validAfter/validUntil inclusive boundaries and decoded execution results.
Targeted account.bundler.execution-simulation CTest PASS, Clang 23.1.6 Release;
no new dependencies. Full root and installed Bundler suites are rerun below.

2026-12-15 — E01 execution-event trace projection.
Completed pending LookupPlan receipt-identity retention and execution trace
projection. Root caller/EntryPoint/type and matching event emitter, hash,
sender, paymaster, nonce and canonical success/gas fields are checked.
The decoder accepts only root logs or successful direct EntryPoint self-call
logs, consistent with the reference innerHandleOp execution path; reverted
or unrelated subtrees are excluded. Duplicate matching events fail closed.
Synthetic fixtures cover success, failure, duplicate event, direct self-call
and reverted self-call. Root and installed account.bundler CTest 9/9 each
PASS (session b6ba2cac-9a3b-428b-bcf7-5115275f86f7, exit 0, 69.775 s).
No live trace request or on-chain execution was performed; provider/artifact
qualification, aggregator-signature integration and isolated lifecycle remain
open. No new dependencies or hosted CI. Technical acceptance unchanged.

2026-12-15 — E01 ERC-7766 aggregator signature pipeline.

Implemented the native caller-driven aggregator path for EntryPoint v0.7/v0.8/v0.9.
Aggregator runtime code is read with eth_getCode at an EIP-1898 block hash and
matched against the caller-trusted Keccak artifact hash. The SDK prepares and
decodes validateUserOpSignature for the exact signed PackedUserOperation,
replaces only its signature field with the returned fragment, and requires a
second release-matched simulateHandleOp at the same block. The alternate
signature is accepted only when the account still identifies the expected
aggregator, neither account nor paymaster reports signature failure, the
paymaster does not request aggregation, and both raw validationData words
remain unchanged.

ExecutionSimulationPlan is now a non-aggregate plan with private snapshots
of both generated requests and all bound operation/domain/block fields.
Simulation and trace decoders plus aggregator continuation reject post-build
mutation with SnapshotMismatch; tests cover changed request parameters, block
identity and replacement-simulation parameters.

AggregatorUserOpSignature retains a private copy of the original response;
altered identity, operation or fragment cannot be grouped. aggregateSignatures
and validateSignatures are prepared and decoded as bounded block-pinned eth_call
requests. Only a successful exact empty-bytes validateSignatures result creates
non-forgeable validation evidence. handleAggregatedOps calldata accepts 1–32
distinct validated aggregator groups sharing one EntryPoint domain and block;
group order is canonicalized by aggregator address. The 32-operation/group
bounds are SDK resource limits, not protocol limits.

Tests cover runtime-code hash match/mismatch and malformed code; per-operation
request/result correlation; replacement simulation; changed account/paymaster
validationData; wrong aggregator, paymaster aggregator and wrong block; response
mutation; duplicate/oversized groups; aggregator validation rejection and
malformed return; request tampering; and final handleAggregatedOps group
identity. Root Clang 23.1.6 Linux Release Bundler CTest 10/10 PASS; refreshed
installed package and independently rebuilt RPC consumer CTest 10/10 PASS;
targeted SDK ASan/UBSan aggregator CTest 1/1 PASS with LeakSanitizer disabled.
Lexical architecture and actual CMake/P1689 graph checks PASS for the enabled
RPC/Keccak/secp256k1/HTTPS/WSS/Journal profiles. clang-format 18.1.3 changed
ranges PASS; git diff --check PASS. No new runtime dependency, GitHub Actions,
hosted CI, signing, transaction submission or network write.

E01 mixed bundle increment (base revision 380876c, authority
f28debdf0b2de2445bae2300d1d47f9dac8c84bf): the pinned v0.7/v0.8/v0.9
IEntryPoint interfaces explicitly permit address(0) groups. The SDK now
provides handleMixedAggregatedOpsCalldata, preserving original ordinary
signatures and requiring correlated successful simulation replies without
signature failure or aggregation. Duplicate operation hashes, mismatched
domains/blocks and mutated simulation plans are rejected. The zero-address
group follows the address-ordered aggregate groups; original ordinary
operation order is retained. The aggregator CTest includes a byte-exact
mixed ABI fixture and rejection cases.

Server V3 affected-surface evidence (Clang 23, Release):
cmake --build build/p11-current-linux-full --target onchain_bundler_tests --parallel 1;
ctest --test-dir build/p11-current-linux-full -R '^account[.]bundler[.]' --output-on-failure --no-tests=error:
10/10 PASS (session ca7be102-3869-48b0-a6b9-7a1406a4218d).
cmake --install build/p11-current-linux-full --prefix build/p11-current-linux-full-prefix;
cmake --build build/p11-full-consumer-execution-rpc --target bundler_consumer --parallel 1;
ctest --test-dir build/p11-full-consumer-execution-rpc -R '^installed[.]account[.]bundler[.]' --output-on-failure --no-tests=error:
10/10 PASS, including rebuilt installed BMI and consumer
(session cd68d419-c101-44bb-89d0-6b1a330d0833).
cmake --build build/p03-rpc-sanitizer --target onchain_bundler_tests --parallel 1;
ASAN_OPTIONS=detect_leaks=0 ctest --test-dir build/p03-rpc-sanitizer -R '^account[.]bundler[.]aggregator$' --output-on-failure --no-tests=error:
1/1 ASan/UBSan PASS (session 87fca34c-f96c-478b-bf4d-b1c11ded9cc8).
The previously interrupted build recovered; no GitHub Actions or new runtime
dependencies. Direct clang-format-18 invocation was denied by the server
allowlist; automated formatting, documentation parser and clean full
release qualification are NOT VERIFIED for this increment. Existing module
ownership/import graph is unchanged; native build and installed module
import passed. E01 technical acceptance remains 0/1. Caller-trusted RPC
endpoint, artifact and block provenance; validity-window checks against
authenticated time; aggregator stake/allowlist/reputation policy; proxy
implementation and upgrade qualification; ERC-7562 opcode/storage compliance;
real release deployment/reference execution; and an isolated end-to-end
handleAggregatedOps lifecycle remain open. Runtime-code equality and successful
eth_call are not state proofs or production qualification.

Follow-on E01 implementation (base 2a3e1c0): the working tree adds
validationDataWithinRange and a block-identity-bound overload of
decodeEntryPointExecutionSimulation. Independently fetched pinned reference
EntryPoint._getValidationData implementations at
7af70c8993a6f42973f520ae0752386a5032abe7,
4cbc06072cdc19fd60f285c5997f4f7f57a588de and
b36a1ed52ae00da6f8a4c8d50181e2877e4fa410 establish the v0.7 inclusive
lower timestamp bound, v0.8/v0.9 exclusive lower bound, v0.9 two-bit-47
block-range mode (including zero validUntil normalization), inclusive
upper bound and all-zero word fast path. New C++ regression cases cover
time and height boundaries, oversized uint256 heights, mixed time/block
ranges, expired paymaster and block identity mismatch. Caller authentication
of the block/timestamp and RPC remains mandatory; no signature or production
admission claim is made by this helper. git diff --check PASS.
The server rejected the V3 build launch with "Maximum active process
session count reached (2)"; both slots belonged to other authorized projects.
The follow-on also adds block-bound EntryPoint getDepositInfo(address)
stake reads and checkAggregatorStake. The three pinned IStakeManager
interfaces have identical DepositInfo ABI widths (uint256, bool, uint112,
uint32, uint48). The decoder rejects wrong response length, noncanonical
boolean/high bits and mutated request parameters; the policy checks exact
caller-approved aggregator identity, positive minimum locked stake and
delay, and absence of an ongoing withdrawal. Native C++ tests cover these
checks, including the full uint112 stake representation. Reputation and
ERC-7562 trace admission, authenticated RPC and proxy/upgrade qualification
remain independent caller/operational responsibilities, not proved by
this helper. No external runtime dependency or automated financial action.

2026-12-16: the previous build trees and installed prefixes no longer
exist on the server; the source tree and history are intact. Fresh
Clang 23.1.6 / CMake 4.5.1 / Ninja RPC-only configuration with
ONCHAIN_ENABLE_EXPERIMENTAL_RPC=ON and ONCHAIN_BOOST_JSON_PREFIX=/usr.
Release target onchain_bundler_tests built 40/40, root CTest
^account[.]bundler[.] 10/10 PASS (session
4e6619ed-a11e-42dc-84c7-e0d498bf8ea1). Fresh Debug ASan/UBSan profile
ONCHAIN_ENABLE_SANITIZERS=ON built 40/40; targeted execution-simulation
and aggregator 2/2 PASS with detect_leaks=0 and halt_on_error=1 for both
diagnostics (session 91b79a3f-bfed-4c44-a5d1-a62700f80646).
The native source and behavioral tests are verified for these profiles.
Fresh RPC-only package library build 330/330 and install to
build/e01-rpc-prefix PASS. Independent tests/consumer/rpc configured
against that prefix (explicit Boost.JSON /usr, Clang 23.1.6 Release);
bundler_consumer build 22/22 and installed.account.bundler.* CTest 10/10
PASS (session d4e7a329-6110-481e-a939-c399b199c5b8, exit 0).
git diff --check PASS. Direct clang-format-18 remains unavailable under
the command allowlist; automated source formatting and full-profile
architecture/release qualification were not rerun. The server now permits
one active process session. No GitHub Actions.
The isolated reference EntryPoint execution lifecycle is still unverified.
The pinned v0.8 and v0.9 source revisions both expose the same
deployments/ethereum/EntryPoint.json blob
8a1309dedf556eda7f64e7922e57b33c2581bb9e, whose recorded deployment
address is the v0.8 EntryPoint. The v0.7 revision has no file at that path.
This is not a qualified release-specific v0.9 or v0.7 artifact. Obtain
independently version-matched EntryPoint and simulation artifacts and the
isolated aggregator/account fixtures before making a lifecycle claim.
The cached network-disabled Foundry image digest remains available.
The E01 acceptance count remains 0/1.

2026-12-16 follow-on reference artifact and local execution evidence
(base 6557ef9): downloaded the official @account-abstraction/contracts
registry tarballs into ignored build/e01-reference-artifacts without
installing a package or executing its scripts. Observed local SHA-256:
- 0.7.0 (111886 bytes): b4bf491250a21319635eecd14ce78784623d53a9135db7049a08789b1f134169
- 0.8.0 (93783 bytes): bb46b08a3f738a952d24a9e44c3f66148fa963c0e49ca6dce85d868d40be816c
- 0.9.0-rc.1 (99288 bytes): 5c583fb2c05285f714846b6307fad252671219c775403c250df89f14878ad669

Registry URL: https://registry.npmjs.org/@account-abstraction%2fcontracts/
followed by the exact version. SHA-256 values are local observations;
independent registry SHA-512 integrity/signature verification was not
performed (digest commands unavailable under the command allowlist).
EntryPoint.sol and EntryPointSimulations.sol from the 0.7.0 and 0.8.0
archives are byte-identical to the respective previously pinned upstream
source files. The 0.8.0 EntryPoint artifact creation/runtime bytecode
fields are exactly equal to the pinned upstream deployment artifact
(blob 8a1309dedf556eda7f64e7922e57b33c2581bb9e; 24175/21738 bytes).
The 0.7.0 creation/runtime artifact fields contain 16650/16035 bytes.
The registry returns HTTP 404 for final 0.9.0; the 0.9.0-rc.1
EntryPoint.sol differs from the final pinned source. Neither the RC nor
the shared v0.8 deployment artifact qualifies final v0.9.

Actual isolated Anvil 1.7.1 execution on chain 31337: pinned Foundry
digest 8347b728d5d393dac1c018691b36f506d23b9dcd78341d40ea0fcb11c3a19cdd,
network none, read-only root filesystem, UID 65534:65534, no port
bindings, --pull never, disposable local accounts. Deployments of
the official EntryPoint creation bytecode succeeded (v0.8 at block 1,
v0.7 at block 2), as did the associated SimpleAccountFactory deployments
(blocks 3 and 4) and depositTo calls for the two counterfactual account
addresses (blocks 5 and 6). All six local receipts had status 0x1.
At block 6 (hash
0xb63ade1f2ed1f1b53d45309edbacc27e169ef0282254ef006c54367cf8f12ea1),
actual EIP-1898 requireCanonical eth_call getDepositInfo(address) replies
for both reference EntryPoints were identical: 1e18 wei deposit,
staked=false, stake=0, unstakeDelaySec=0, withdrawTime=0.
Independent Cast selector digest:
0x5287ce12fb32cdc71716c6f4e900b0867a4f5dc87114ca25fab4629b1f214d56.
The raw five-word result and the exact request identities are retained in
bundler_tests.cpp for native replay. The synthetic code-hash marker is
not proof that the counterfactual accounts are aggregators. No actual
positive locked aggregator stake, aggregate-signature lifecycle, final
v0.9 EVM execution, or production admission is claimed. The signing and
full lifecycle execution step could not be performed with the available
tool permissions; no retry through an alternative route was attempted.
The disposable node was stopped and subsequent Docker inventory confirmed
absence. No public-chain write, new SDK dependency, or production changes.
Affected replay gate at base 6557ef9: root Release aggregator 1/1 PASS,
installed Release aggregator 1/1 PASS and targeted Debug ASan/UBSan
aggregator 1/1 PASS (detect_leaks=0, halt_on_error=1; session
f9f524a7-eb16-423e-b920-9d7b92d82acf, exit 0). git diff --check PASS.
Automated formatter and independent full release qualification not run.
E01 remains 0/1 pending remaining technical qualification.

2026-12-16 read-only deployed EntryPoint identity qualification
(base 6a39a05): the official GitHub v0.9.0 release was published
2025-11-16T16:51:31Z, is not a prerelease, and identifies EntryPoint
0x433709009B8330FDa32311DF1C2AFA402eD8D009. It has no binary release
assets; the final npm package remains unavailable.
Reference: https://github.com/eth-infinitism/account-abstraction/releases/tag/v0.9.0

Sourcify v2 verified contract records (chain 8453) report exact_match
for creation and runtime bytecode for all three EntryPoint deployments.
Each record's contracts/core/EntryPoint.sol was compared byte-for-byte
with the corresponding pinned upstream GitHub revision:
- v0.7: 0x0000000071727De22E5E9d8BAf0edAc6f37da032, matchId 148545,
  solc 0.8.23+commit.f704f362, 16035 runtime bytes, source exact.
- v0.8: 0x4337084D9E255Ff0702461CF8895CE9E3b5Ff108, matchId 6293500,
  solc 0.8.28+commit.7893614a, 21738 runtime bytes, source exact.
- v0.9: 0x433709009B8330FDa32311DF1C2AFA402eD8D009, matchId 15378634,
  solc 0.8.28+commit.7893614a, viaIR/optimizer 1000000/Cancun,
  24855 creation bytes and 22425 runtime bytes, source exact.
  The Sourcify record identifies deployment transaction
  0x2ffbdb43b7079c32215bb167afeb35a477dc721476dcce6e272f6bf3d0b46091
  in Base block 38222266.
Sourcify source: https://sourcify.dev/server/v2/contract/8453/{address}?fields=all
All three onchainBytecode runtime fields matched the complete eth_getCode
results byte-for-byte from https://mainnet.base.org at provider-reported
finalized block 71305989 (0x4400b05), hash
0xf0d57abe048312a4056ce334ec9b3f4b188e47df8d3d7f497331912e9ed96cf8.
Every code read used that exact EIP-1898 block hash and
requireCanonical=true. Thus the observed deployed v0.9 EntryPoint
artifact is no longer missing; the v0.8 artifact is not substituted.
This is deployment identity evidence for the selected block, not
independent state-proof/finality or complete source dependency audit,
official security-audit hash verification, simulation-runtime
qualification, aggregator/proxy admission or isolated execution
lifecycle evidence. No signing, transaction submission, or public-chain
state mutation. No SDK source changes; unchanged build/test suites
were not repeated. E01 technical acceptance remains 0/1 until its
remaining execution criteria are verified.

2026-12-16 simulation artifact review and audit document identity
(base edc4250): the official package EntryPointSimulations.json artifacts
for 0.7.0, 0.8.0 and 0.9.0-rc.1 all expose the same nonpayable
simulateHandleOp ABI: (address,uint256,bytes,bytes,bytes32,uint256,
bytes32,bytes,bytes), address, bytes; output tuple
(uint256,uint256,uint256,uint256,bool,bytes). The four numeric fields
are preOpGas, paid, accountValidationData and paymasterValidationData.
Each archive's EntryPointSimulations.sol is byte-identical to the
corresponding pinned reference (including the final v0.9 simulator
source), and each artifact has empty deployed link references.
Observed creation/runtime byte lengths and artifact-file SHA-256:
- 0.7.0: 22054/21210; 051f532f91f121b5a43915a62b5f098112ed4afb0449cb7a5795d186be1789f1
- 0.8.0: 26262/23785; 054872e57e5276a657a609294a75b8d71a180a157e90e9ef737387aa5cdbe348
- 0.9.0-rc.1: 25874/23483; e1a4190ecaa382e4a9613c8d39627417288da5df6e4bb527839a8666af73d9f1

These are JSON file hashes, not EVM runtime Keccak identities. The RC's
inherited EntryPoint.sol differs from the pinned final v0.9 source;
matching the simulator's own source and ABI does not qualify its full
compiled runtime. Independent source-to-runtime builds and the final
v0.9 simulator artifact remain unverified. Do not substitute RC bytecode.

The official v0.9 Cantina report was added to the reference repository
after the release by commit 1c6b669d0eea734e09a87e095ba15e076151718a
("Add audit for release v0.9 (#612)").
Path: audits/ERC-4337 Account Abstraction v0.9 Security Review - Cantina.pdf
Downloaded the pinned report into ignored build/e01-reference-artifacts;
498502 bytes, SHA-256
853a12e5a7b925a34a60c2d54cb21a0d51752aa4634ed1cb750a901dd9850449.
Its git hash-object result exactly matches the upstream GitHub blob
d0cd0ad29d341d35df1047cadde6cb67d453be91. Document identity verified;
the PDF contents and audit-to-deployment code-hash correlation were
not verified: server pdftotext is disallowed and the public PDF
viewer could not open the report. No inference of SDK audit approval.
No source code change or reason to rerun unchanged native tests.
The full isolated signed aggregation lifecycle remains blocked.
Stop collecting supplementary evidence as a substitute for that exit
criterion; do not reopen verified behavior, relax tool restrictions,
or mark E01 accepted without its remaining evidence.

E02 separable local transport integration follow-on (base 4982b30):
the working tree adds a native RPC/HTTPS sponsorship fixture to the
existing tests/rpc_https_tests.cpp and its root/installed CMake targets.
It composes the existing Bundler, RpcClient and caller-polled HTTPS
adapter with explicitly trusted disposable localhost certificates.
For each v0.7/v0.8/v0.9 profile it checks exact outgoing encoded request,
stub/final response application and retained gas fields, wrong JSON-RPC
ID rejection and wrong paymaster rejection. The twelve exchanges are
separate loopback fixtures, not a same-origin external service session.
No production source/API, dependency, signing or transaction mutation.

Verification level V3 (test integration/CMake changes). The prior
server capacity blocker cleared; session 5fb546fa-1dc9-48d8-ad1a-bc5437f9e23e
exited 0. Clang 23.1.6 Release, explicit Boost /usr and OpenSSL 3.5.9:
configure PASS; affected build 33/33 PASS; root rpc.https.* CTest
6/6 PASS (sponsorship 1.21 s); install PASS; fresh installed consumer
configure PASS, build 34/34 PASS, installed.rpc.https.* CTest 6/6 PASS
(sponsorship 1.06 s). No new production code or provider dependency.
No sanitizer or full release gate rerun for this test integration change.
Executed gate:

cmake -S . -B build/e01-rpc-release -DONCHAIN_ENABLE_EXPERIMENTAL_HTTPS=ON -DONCHAIN_HTTPS_BOOST_PREFIX=/usr -DONCHAIN_HTTPS_OPENSSL_PREFIX=/opt/openssl-3.5.9
cmake --build build/e01-rpc-release --target onchain_rpc_https_tests onchain_read_https --parallel 1
ctest --test-dir build/e01-rpc-release -R '^rpc[.]https[.]' --output-on-failure --no-tests=error
cmake --install build/e01-rpc-release --prefix build/e02-rpc-https-prefix
cmake -S tests/consumer/rpc-https -B build/e02-rpc-https-consumer -G Ninja -DCMAKE_CXX_COMPILER=/usr/bin/clang++-23 -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=/opt/genyleap/onchain-base-sdk/build/e02-rpc-https-prefix -DOnchainBaseSdk_BOOST_JSON_PREFIX=/usr -DOnchainBaseSdk_HTTPS_BOOST_PREFIX=/usr -DOnchainBaseSdk_HTTPS_OPENSSL_PREFIX=/opt/openssl-3.5.9
cmake --build build/e02-rpc-https-consumer --target rpc_https_consumer --parallel 1
ctest --test-dir build/e02-rpc-https-consumer -R '^installed[.]rpc[.]https[.]' --output-on-failure --no-tests=error

This is a local integration evidence slice only; E02 acceptance still
depends on E01 and a caller-approved authenticated service configuration
and authorized external integration. No progress count change.

E02 destination-policy API increment (base da0d0b7): HttpsTransport
now exposes matchesEndpoint(hostname, port, target), a synchronous
non-allocating comparison of its retained configuration against
caller-selected values. DNS identity uses the existing ASCII
case-insensitive origin comparator (shared with HttpsHttpTransport);
port and target, including query bytes, must match exactly. No new
network operation, automatic dispatch, dependency, credential access,
public data member, or virtual interface change. The API is a
predicate, not TLS authentication, sponsor approval or an independently
authenticated service configuration. The caller must enforce the result
and independently select trust roots, service and operation policy.

V3 verification, Clang 23.1.6 Release, Boost 1.83.0, OpenSSL 3.5.9:
session 29350659-310a-410a-a49e-ded0fd384887 exited 0.
Reused build/e01-rpc-release; affected target build 21/21 PASS.
Root HTTPS 10/10, ReadHTTPS 9/9, RPC/HTTPS 6/6 (25/25 total).
Install to build/e02-rpc-https-prefix PASS; existing independent
RPC/HTTPS consumer build 16/16 and CTest 6/6 PASS; fresh HTTPS-only
consumer configure PASS, build 13/13 and CTest 10/10 PASS. In particular,
hostname casing, wrong hostname/port, wrong target casing/query and
retained resolved-endpoint configuration were checked without I/O
before normal exchange; existing TLS failure and sponsor-correlation
tests passed. Exact commands:
cmake --build build/e01-rpc-release --target onchain_https_tests onchain_rpc_https_tests onchain_read_https_tests --parallel 1
ctest --test-dir build/e01-rpc-release -R '^(https|rpc[.]https|base[.]read-https)[.]' --output-on-failure --no-tests=error
cmake --install build/e01-rpc-release --prefix build/e02-rpc-https-prefix
cmake --build build/e02-rpc-https-consumer --target rpc_https_consumer --parallel 1
ctest --test-dir build/e02-rpc-https-consumer -R '^installed[.]rpc[.]https[.]' --output-on-failure --no-tests=error
cmake -S tests/consumer/https -B build/e02-https-consumer -G Ninja -DCMAKE_CXX_COMPILER=/usr/bin/clang++-23 -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=/opt/genyleap/onchain-base-sdk/build/e02-rpc-https-prefix -DOnchainBaseSdk_HTTPS_BOOST_PREFIX=/usr -DOnchainBaseSdk_HTTPS_OPENSSL_PREFIX=/opt/openssl-3.5.9
cmake --build build/e02-https-consumer --target https_consumer --parallel 1
ctest --test-dir build/e02-https-consumer -R '^installed[.]https[.]' --output-on-failure --no-tests=error

No full release, sanitizer, formatter or independent deployed
service qualification claimed for this increment. External integration
requires independently approved service endpoint/trust configuration
and authorized service access; E01's original execution blocker
remains. No acceptance count change.

E01 passive reputation policy increment (base da0cf1b): ERC-7766
requires rejection of throttled/banned aggregators. Added
AggregatorReputationObservation and checkAggregatorReputation to the
existing Bundler module. Only Ok reports correlated with the exact
caller-selected domain/block/deployment and nonzero independently
selected reputation source identity pass. Unknown and unrecognized
states fail closed. The report is caller-authenticated; block binding
does not prove off-chain reputation freshness. No calculation, live
service query, mutation, signing, or automated admission. The existing
stake predicate remains independent. Official reference:
https://eips.ethereum.org/EIPS/eip-7766

V3 verification: existing Clang 23 Release root and installed Bundler
consumers, plus Debug ASan/UBSan. Initial fixture compilation failed
because Hash256 has no default constructor; corrected to the existing
hash(0) fixture. First corrected root/installed suites 10/10 each PASS.
Initial sanitizer aggregation session was terminated after prolonged
CPU activity; no unrelated process was stopped. Separated the new
reputation test from the unchanged aggregation fixture. Session
627afab3-db68-4138-9b8e-57bee93b4ef6: root/installed configure and
build PASS (10/10 build steps each); CTest 11/11 each PASS.
Debug sanitizer build PASS, but both cases timed out with LeakSanitizer
warning that ptrace is blocked and child signal 31. No security policy
was changed. ASan/UBSan-only execution with detect_leaks=0 in session
9ebc55d1-1f50-441a-b72d-95e1fd6befa1 exited 0, 2/2 PASS.
LeakSanitizer remains NOT VERIFIED in this environment.
Commands:
cmake --build build/e01-rpc-release --target onchain_bundler_tests --parallel 1
cmake --install build/e01-rpc-release --prefix build/e01-rpc-prefix
ctest --test-dir build/e01-rpc-release -R '^account[.]bundler[.]' --output-on-failure --no-tests=error --timeout 15
cmake --build build/e01-rpc-consumer --target bundler_consumer --parallel 1
ctest --test-dir build/e01-rpc-consumer -R '^installed[.]account[.]bundler[.]' --output-on-failure --no-tests=error --timeout 15
cmake --build build/e01-rpc-sanitizer --target onchain_bundler_tests --parallel 1
ctest --test-dir build/e01-rpc-sanitizer -R '^account[.]bundler[.]aggregator(-reputation)?$' --output-on-failure --no-tests=error --timeout 15
cmake -E env ASAN_OPTIONS=detect_leaks=0 ctest --test-dir build/e01-rpc-sanitizer -R '^account[.]bundler[.]aggregator(-reputation)?$' --output-on-failure --no-tests=error --timeout 15

Changed-line formatter clang-format-diff-23 was not allowlisted;
manual scoped diff review and git diff --check PASS. No complete
release/security qualification or external reputation authority
authentication claimed. E01 still requires the original independent
execution, trace/storage compliance, proxy and artifact gates.
E02 still requires authorized external service evidence and E01.
No acceptance count change.

2026-12-17 v0.9 deployed EntryPoint full source-record correlation
(base 5b77dc1): retrieved the Sourcify chain 8453 exact_match record
15378634 for 0x433709009B8330FDa32311DF1C2AFA402eD8D009:
https://sourcify.dev/server/v2/contract/8453/0x433709009B8330FDa32311DF1C2AFA402eD8D009?fields=all
The compilation reports solc 0.8.28+commit.7893614a. All 29 returned
source contents matched their corresponding upstream GitHub file contents
exactly, without normalization. The 17 account-abstraction files were
fetched at pinned commit b36a1ed52ae00da6f8a4c8d50181e2877e4fa410.
The 12 OpenZeppelin files were fetched at v5.1.0, as selected by the
pinned account-abstraction yarn.lock entry @openzeppelin/contracts@^5.1.0.
The lockfile Git blob is a72b95a151e4c21431dab622d8fa96f2a749cd33.
The selected registry package is contracts-5.1.0.tgz (lockfile SHA-1
4e61162f2a2bf414c4e10c45eca98ce5f1aadbd4). No package installation
or runtime dependency addition.

Exact source comparison manifest (upstream paths and Git blob IDs):
account-abstraction/contracts/
  core/Eip7702Support.sol 51cababded8e1d0eb2dae0f52b51c6bf6b7976bb
  core/EntryPoint.sol 3b4feb6ec0ed1cf41310b24858c81f5012572af9
  core/Helpers.sol b00524b24d0c8baaa6cacfb29a7c7ff603d1ce33
  core/NonceManager.sol 4c0becd24f6e6d3b1a9b1b1464e94bd10a0a26a6
  core/SenderCreator.sol 18069895c02db8c0f34d0c1fb5a7e84622b2e60a
  core/StakeManager.sol 9731ea231a366e43f6eb65b61446f08e3f7d13cd
  core/UserOperationLib.sol c3fda269986ed74ba2aa6090d5f684138bc34b94
  interfaces/IAccount.sol e396ba8ba3797d198b050029ff4e9672a8665e35
  interfaces/IAccountExecute.sol 15e40501dbc0a6edc03449f4cdab4003d660bbee
  interfaces/IAggregator.sol c320cac5be6a5d80d0ac1ec559e180aaa7e6f7cf
  interfaces/IEntryPoint.sol 7d5f568b12bbf498efe80e929e6db7b631955c18
  interfaces/INonceManager.sol dd13609141117bd13cb1e32c919161a710dd22d1
  interfaces/IPaymaster.sol 4a1364a41530687cec24d1dbb0e6c73352c98a26
  interfaces/ISenderCreator.sol 68d867a670ff5c26be68f5420728886ee976ba4c
  interfaces/IStakeManager.sol f16d4c5eba4237e8a2c66cb387cd6ca35c6475d9
  interfaces/PackedUserOperation.sol bc14fb30e1b854e9d73c55e49da155794bbf4b8f
  utils/Exec.sol ef06f9db288a993c417574bf254e86c9851cf2e3
openzeppelin-contracts/contracts/
  interfaces/IERC5267.sol 47a9fd5885563f1d65a77f0847bdd91bfed9d17a
  utils/cryptography/EIP712.sol f15a67bd9b5a0e8a1e98d463dec80387dfd6349c
  utils/cryptography/MessageHashUtils.sol e1cbccb65ecc7b8870462651e7f0878ee4d1fc5c
  utils/introspection/ERC165.sol 9fbce0447e77f71b80bbfe9514178c0ceb1532ce
  utils/introspection/IERC165.sol 719ec358659d3bb92f2c6de3ca77ed7aad249d90
  utils/math/Math.sol 85a420b1a7b262af6555743fc0a0b2d485f2bde7
  utils/math/SafeCast.sol b345ede1e6994a12d8ca5ba4b6e87401952cb116
  utils/math/SignedMath.sol 7c97aa4c22da6567126a82c6949ec39e363ea891
  utils/Panic.sol e168824d34b3f0ba0be33317fb34b9e74fc148b6
  utils/ShortStrings.sol fb8bde516685af590c53dd1576b4f96a917d54cf
  utils/StorageSlot.sol aebb10524a2c82aa78ceb8394e5f3c1b0e5abeea
  utils/Strings.sol 35cdf5baa766916cd6e780c06c370b4065b7074d

Source-record coverage 29/29 PASS; no mismatches or missing returned
source files. This extends the earlier exact runtime byte observation
at Base block 71305989, not an independent compiler reproduction or
new on-chain observation. The registry package integrity was not
independently recalculated; only returned source content was compared.
No source of the SDK changed, so native builds/tests were not repeated.
The v0.9 audit document remains identity-verified but content-unverified:
public raw and GitHub PDF views were inaccessible. No audit-to-deployment
hash comparison, final simulation-runtime qualification, external
reputation/trace-provider qualification or signed execution gate is
claimed. E01 remains unaccepted; no acceptance count change.
