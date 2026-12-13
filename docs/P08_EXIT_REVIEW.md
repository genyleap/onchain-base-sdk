# P08 — Identity and financial APIs acceptance review

Date: 2026-12-13. Reviewed production revision: f5802a1882b9fa1193641093811688b6074d84e9.
Engineering authority: efea260e0e1412bf476f5b90ec66551ec159e6af.

Decision: keep P08 open. The bounded local development profile has substantial
verified implementation and packaging evidence, but the original requirement
to independently qualify service access and current schema is not fully met.
No production or security gate is waived.

| Surface | Locally verified development scope | Remaining independent gate |
|---|---|---|
| SIWE | ADR-0099–0105; restricted EIP-4361, EOA verification, challenge consumption, SQLite process persistence and independent local account/head observation | Production store/session integration, supported identity grammar, current deployment and application policy |
| Basenames | ADR-0106–0112; ASCII normalization profile, namehash, resolver/forward/reverse correlation, pinned isolated EVM reads | Full ENSIP-15 normalization, deployed trust anchors and live resolver qualification |
| Verify social accounts | ADR-0113–0119; bounded request/response policy, exact original-message signature interface, challenge and token store boundaries, installed SQLite restart/concurrency fixtures | Independent valid resource-bearing signature fixture, registered backend access, authenticated current service response and production store/session integration |
| Earn | ADR-0120–0123, 0129–0132, 0135–0137; six read routes, enriched metrics/incentives, HTTP/TLS bridge, passive independent inspection of four lending unsigned response envelopes | Live route/schema qualification, current provider contracts and economics, campaign element schema, lending fee detail, wallet/action semantic approval and attribution capabilities |
| Stocks | ADR-0124–0128, 0130–0134; all ten listed GET routes in a restricted profile, exact numeric observations, HTTP/TLS and passive references | Live route/schema/deployment qualification, document destination trust and retrieval if needed, economic state and freshness |

## Current published surface

Rechecked the official Base documentation on 2026-12-13. The Earn
overview identifies lending as early access and Morpho Borrow/Aave v4
as forthcoming. Borrow has a separate market identity and fee-bearing
atomic response contract; it is not a lend vault and is not implemented
by inspectUnsignedBatch. Do not issue Borrow requests or declare this
preview feature supported. The Verify overview distinguishes backend
social verification from onchain verification on Base Sepolia only.
The latter has a different signed attestation contract and is not
implemented by the social token projection. Neither it nor Coinbase
Verifications EAS attestations are claimed as supported by the
current Verify module. These distinct boundaries must be considered
explicitly in service acceptance; they are not silently conflated.

Sources:
- https://docs.base.org/sdks/base-earn/overview
- https://docs.base.org/sdks/base-earn/api-reference/borrow
- https://docs.base.org/sdks/base-earn/api-reference/list-vaults
- https://docs.base.org/sdks/tokenized-stocks/api-reference/list-tokenized-stocks
- https://docs.base.org/sdks/base-verify/overview
- https://docs.base.org/sdks/base-verify/verify-social-accounts
- https://docs.base.org/sdks/base-verify/verify-users-onchain

The official social-account documentation requires registered backend
credentials and a wallet-signed message. No such secret or user
signature is supplied to this qualification. Do not attempt a
credentialed service call or infer access from a public document.

## Independent consumer and public catalog fixture

The test-only public-catalogs standalone consumer uses the installed
ReadHttps component with two fixed public GET plans, system DNS and
trust roots, a bounded caller-driven operation and exactly one terminal
completion. It is opt-in (ONCHAIN_RUN_LIVE_CATALOGS=ON); the default
SDK tests never contact these services. It emits only aggregate record
count/continuation presence or classified failures. It does not log
bodies, use wallets, provide credentials, follow redirects, traverse
pages, retry automatically, or construct, sign or submit financial
transactions. A successful catalog proves a single observed read
contract, not all routes, freshness, deployment trust or eligibility.

Local TLS, SQLite and synthetic signature provider tests remain
distinct from real service and cryptographic qualification.
The reviewed production source has a full Clang 23 RPC+Keccak+HTTPS
regression of 238/238 (ADR-0137). Actual test-only follow-up evidence
is recorded below; the P08 acceptance count remains 0/1, overall 8/12.
P09 remains independently open; no release is authorized.

## Clean-prefix evidence before the framing change

Clang 23.1.6 installed f5802a1 into a previously absent prefix and configured six previously absent independent consumer builds. Verify 10/10, Verify SQLite 17/17, Earn 13/13, Stocks 13/13, ReadHttp 5/5 and ReadHttps 6/6 PASS (64/64 total), session 2d3d8a52-9bfd-450a-8116-912731b620c9 exit 0. The actual SDK production build was the prior verified 238/238 build, not a fresh SDK build. Unused HTTPS-prefix CMake variables warned for neutral consumers; no optional provider loaded unexpectedly. The live-only public catalog fixture configured and built from that prefix; Earn two rows, no continuation, PASS; Stocks InvalidReply with Unknown delivery, FAIL (session dd5fdf77-2958-4e3e-b953-6b80e93cce84 exit 8). Independent read-only HTTP/1.1 header diagnostic: Stocks HTTP 200 JSON with Transfer-Encoding: chunked, 2026-12-13 16:30 UTC. No cookies, response payload or trace identifiers retained in this record. This observed interoperability gap motivated ADR-0138; a new full regression and repeat of the two public reads is required before claiming the fix verified.

## Framing correction and current public read evidence

ADR-0138 extends the bounded HTTP parser to support single HTTP/1.1 chunked response framing while retaining explicit rejection of trailers and other unsupported framing. Full Clang 23 RPC+Keccak+HTTPS 239/239, actual architecture, updated installation and rebuilt public consumer 2/2 PASS (Earn 2 records/no continuation, Stocks 1 record/continuation), session c8633709-29c7-42cc-ad7d-5ea873afd79f exit 0. Targeted ASan/UBSan HTTPS, ReadHttps, Verify 26/26 PASS (session 1f20ba43-8f67-4d6e-b110-b27e8a38a870 exit 0; leaks off). This establishes two actual authenticated public catalog reads through the installed SDK, not the other routes or credentialed Verify. Clean-prefix evidence above applies to the pre-change revision; updated installation used for final public fixture. P08 remains open.

## Expanded public reference qualification (ADR-0139)

Final installed public fixture 11/11 (Earn catalog/detail; nine Stocks routes including catalog and asset references), full regression 239/239, installed Stocks 13/13 and ASan/UBSan 13/13 (leaks off). Two observed compatibility gaps (entry cap and Unicode/LF description), plus repeated identical document occurrences, corrected under retained bounded validation. Corporate action detail, wallet-specific Earn reads, independently established service/deployment trust and credentialed Verify remain open. Discovery/detail correlation is same-service, not independently trusted. No document retrieval or financial operations.

## Public Stocks continuation and action detail follow-up

The installed opt-in public suite passed 13/13, session c3305035-30bb-4e76-bbb1-cf343fb7fea5 exit 0. All ten documented Stocks routes have positive public observations, including a correlated action detail with one reported announcement. Catalog continuation returned a distinct second token and a different cursor; traversal stopped at two pages. Same-service identity seeds are not independent deployment or legal provenance. Existing production source unchanged. Wallet-specific Earn reads, credentialed Verify, independent deployment and other acceptance gates remain open.

## Passive Verify Onchain inspection follow-up (ADR-0140)

A distinct restricted Base Sepolia success-envelope inspection now exists. Full local regression 240/240, installed Verify 11/11, targeted ASan/UBSan 11/11 (leaks off). This supersedes the earlier absence of any Onchain projection, but does not qualify signer trust, request or wallet association, live service, registry deployment or authorization. P08 remains open.

## 2026-12-13 — GCC 16.2 targeted P08 qualification

At 3b96eab, configured the existing GCC 16.2 Debug combined profile and built the Verify, Earn and Stocks targets and required dependencies. Session 5b403688-3857-44cd-82da-72b1580c7016 exit 0: targeted CTest 37/37 (Stocks 13, Earn 13, Verify 11; 0.19 s). This is a targeted ordinary Linux build, not a full combined rebuild, fresh installation, GCC sanitizer qualification of these modules, or independent resource-bearing signature proof. Attempted independent synthetic signature fixture generation in the preceding increment was blocked before execution; no signature fixture created. P08/P09 remain open; no hosted CI, new dependency or production source change. Overall 8/12 accepted.

## 2026-12-13 — GCC 16.2 clean installed P08 consumers

Production revision 0785f73 (subsequent 0d2c8f5 changes compatibility documentation only). Previously absent build/p09-gcc16-p08-install and build/p09-gcc16-p08-prefix: GCC 16.2, Ninja, Debug -g0, BUILD_TESTING=OFF, RPC enabled with Boost.JSON 1.83.0 /usr, HTTPS/WSS/Keccak/Secp256k1/Journal/sanitizers disabled. Configure, full production build 291/291 and project-local installation PASS. Three fresh independent consumer trees configured and built against that prefix, including rebuilding installed module interfaces: Verify 11/11 (0.04 s), Earn 13/13 (0.06 s), Stocks 13/13 (0.14 s). Session 97c74d2a-062b-4337-b6c7-02958b05e351 exit 0, 37/37 installed tests. No production source change, hosted CI, cross-compiler ABI claim, full SDK test suite, leak-enabled or independent live-service qualification. P08/P09 remain open; overall 8/12 accepted. Free disk 2.4 GiB; reuse existing trees for subsequent targeted verification.

## 2026-12-13 — Earn service error projection (ADR-0141)

Add independent `decodeServiceError` in the owning Earn module, eight documented HTTP rejection statuses and owned, bounded untrusted errorType/errorMessage/correlationId metadata. Legacy success decoders, dependency graph and transport behavior unchanged. No automatic retry, credentials or financial operation. V3: existing Clang 23 RPC+Keccak+HTTPS build, `cmake --build build/p02-rpc --parallel 1 --target onchain_earn_tests onchain_read_http_tests onchain_read_https_tests` and CTest regex `^(base[.]earn|base[.]read-http|base[.]read-https)[.]` PASS 25/25 (5.63 s), session 810cd613-5e2c-47d9-b411-2b63a2c4e7a4 exit 0. Updated existing installation and independent Earn consumer 14/14; ASan/UBSan Earn 14/14 (detect_leaks=0), session 3ef34b00-f5d8-4051-a84a-cb63744a96c4 exit 0. After test-only clang-format correction, rebuilt and reran SDK Earn, installed Earn and instrumented Earn: 14/14 each (0.05, 0.05, 0.24 s), session 920fbb50-5263-4156-bedc-602e1ec602e5 exit 0. Clang-format 18.1.3 and source layout three files, lexical/actual/negative architecture, pinned knowledge contract and diff checks PASS. No hosted CI, live rejection envelope, UTF-8 error text support, full SDK regression, independent leak-enabled, GCC requalification of this increment or cross-platform claim. Prior installed GCC ReadHttp session 718dfd1a-123c-437f-9210-4c518266ad19 failed 5/5 at loader startup (system libstdc++ lacks GLIBCXX_3.4.35); no functional verdict or host runtime changes. P08/P09 remain open, overall 8/12. Next: compose typed failure observation at the read bridge without changing legacy result variants; address GCC runtime selection independently.

## 2026-12-13 — Detailed Earn HTTP rejections (ADR-0142)

V3 additive public API: `submitDetailed` for ordinary Earn and enriched catalog reads in ReadHttp/ReadHttps. Reuses request ownership, exact origin checks, media validation, completion and ADR-0141 decoder; legacy API and dependency graph unchanged. Clang 23 existing RPC/Keccak/HTTPS profile: `cmake --build build/p02-rpc --parallel 1 --target onchain_read_http_tests onchain_read_https_tests` then `ctest --test-dir build/p02-rpc -R '^base[.]read-(http|https)[.]' --output-on-failure --no-tests=error --timeout 30` PASS 13/13 (5.77 s), session 2ec9f6cb-d364-4167-99ca-135dc22c35c3 exit 0. Updated existing local installation; independent installed ReadHttp 6/6 and ReadHttps 7/7 (0.02 and 5.52 s); same targeted CTest in build/p03-rpc-sanitizer ASan/UBSan 13/13 (5.63 s), detect_leaks=0, session 0efd9d17-7f70-4e59-aee1-0adbaea19c91 exit 0. Pinned clang-format 18.1.3 and source layout six files, lexical/actual/negative architecture, knowledge contract and diff checks PASS. No production service, retry, credentials, financial operation, new dependency, hosted CI, full SDK regression, GCC or non-Linux qualification. Local TLS fixture uses synthetic origin association. P08/P09 remain open, 8/12 accepted. Next: correct project-local GCC consumer runtime configuration and verify affected profile; then independent P08 implementation gates.

## 2026-12-13 — Opt-in extended ASCII Basenames (ADR-0143)

V3 additive Basenames API: normalizeExtendedAsciiName/nameHashExtendedAscii, shared internal validation and hashing, ASCII hyphen/dollar/leading-underscore subset with ENSIP-15 positional checks and unchanged local size limits. Legacy strict APIs and primary confirmation unchanged. Existing Clang 23 RPC/Keccak/HTTPS: `cmake --build build/p02-rpc --parallel 1 --target onchain_basenames_tests onchain_basenames_keccak_tests onchain_basenames_resolver_tests onchain_basenames_resolver_rpc_tests` and `ctest --test-dir build/p02-rpc -R '^identity[.]basenames[.]' --output-on-failure --no-tests=error --timeout 30` PASS 15/15 (0.45 s), session 491c0142-1167-49f1-ba20-60325bd3ce10 exit 0. Existing six frozen namehash and two reverse-node Keccak vectors pass; both hash entry points match the six ordinary-name vectors. No independent punctuation-bearing hash oracle yet. GCC 16.2 RPC-only affected three targets rebuilt and installed; existing independent consumer reconfigured against updated prefix and matching local RPATH, 6/6 (0.54 s). Clang ASan/UBSan affected Basenames and resolver targets 14/14 (0.31 s), detect_leaks=0, no concrete Keccak in that profile. Session 8d88adf6-6518-412f-b570-5b54475f1066 exit 0. Pinned clang-format 18.1.3 and source layout four C++ files, lexical/actual/negative architecture, knowledge contract and diff checks PASS. No new dependency, hosted CI, live service, full Unicode ENSIP-15 implementation, full SDK regression or non-Linux claim. P08 remains open; 8/12 accepted. Next eligible increment: independent punctuation-bearing namehash vectors and explicit extended-profile same-block primary correlation without changing the strict legacy default.

## 2026-12-13 — Extended ASCII primary-name observation correlation (ADR-0144)

V3 additive API: confirmPrimaryNameExtendedAscii, shared internal correlation and unchanged strict API; only explicit forward hash profile differs. Existing block, chain, calldata, record, and account checks retained, no implicit normalization or identity authentication. Clang 23 RPC/Keccak/HTTPS target onchain_basenames_resolver_rpc_tests rebuilt; `ctest --test-dir build/p02-rpc -R '^identity[.]basenames[.]' --output-on-failure --no-tests=error --timeout 30` PASS 16/16 (0.17 s), session 155e1866-b714-4d9c-a59e-8ea1e32d6608 exit 0. Existing installed prefix refreshed, standalone resolver RPC consumer rebuilt 5/5 (0.03 s); targeted Clang ASan/UBSan resolver RPC 5/5 (0.17 s), detect_leaks=0, session cb9433c8-9466-41e8-a368-16a0000e9b2a exit 0. New scenario repeats all 24 observation mismatch checks and other existing rejection cases with punctuation-bearing name, tests strict rejection, malformed names and owned result. Pinned clang-format 18.1.3/layout three files, lexical/actual/negative graph, knowledge contract and diff checks PASS. Independent punctuation-bearing namehash oracle not executed: Python Crypto unavailable and direct Cast command not allowlisted. Graphify has no indexed SDK project; source inspected directly. No new dependency, live service, hosted CI, full ENSIP-15, GCC requalification of this increment, leak-enabled or non-Linux result. P08 remains open, overall 8/12. Next eligible independent work: extend local P10 representative RPC codec measurements; P08 full normalization and independent deployment/service qualification remain mandatory.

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
