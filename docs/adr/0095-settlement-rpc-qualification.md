# ADR-0095: Settlement decoder bounds and correlated RPC qualification

- Date: 2026-12-13
- Status: Bounded offline development integration verified; test-chain and production qualification open.
- Authority: efea260e0e1412bf476f5b90ec66551ec159e6af.
- Scope: V3 test-only integration.

## Decision

Keep RPC envelope correlation at the existing RpcCodec owner. Feed only correlated success result JSON into the passive settlement decoder and reconcile with independently supplied finality observations. Verify the total log budget before filtering, unrelated event identity validation, unknown event filtering, malformed ABI metadata and quantity bounds. Reject mismatched response IDs, preserve remote errors as distinct from null results. The test executable explicitly links RpcCodec; production modules and dependencies remain unchanged. Synthetic receipts and block observations are not evidence of actual chain execution or consensus. No signer, submission or network operations.

## Verification

V3 test-only integration at base 51884d6156f791a12778cd2e268072c3272f8ae5. Extend settlement fixture to exercise the raw all-log budget (128 accepted, 129 rejected), selected-token unknown and unrelated-token filtering, incomplete evidence after filtering, invalid unrelated log transaction/block identity, malformed hex data/topic and uint64 overflow, and invalid chain expectation. Exercise already-correlated JSON-RPC success envelopes through existing RpcCodec::decodeResponse into settlement::decodeReceipt and reconcile; wrong ID rejected, remote error remains distinct, null result remains absent. No production API, implementation or dependency change; test consumer explicitly requests RpcCodec. Clang 23 RPC full configure/build and CTest PASS 141/141, actual and negative architecture checks --profile rpc PASS, installed independent X402Settlement/RpcCodec consumer PASS 8/8, session 72b67ce9-5436-4125-bc00-ff9a3cae5d6d exit 0. Clang 23 sanitizer build/p03-rpc-sanitizer target onchain_x402_settlement_tests; ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build/p03-rpc-sanitizer -R '^payment\.x402\.settlement\.' --output-on-failure --no-tests=error PASS 8/8, session 99a787af-619f-4f9f-9d65-acd9f2e0de0f exit 0. Initial sanitizer start blocked by server process capacity, retried successfully after normal build. Lexical architecture, pinned knowledge contract and diff checks PASS. No live RPC, real local chain execution, GCC, full optional combinations, leak-enabled/TSan, formatting or non-Linux qualification. Full manual engineering-authority audit not established.
