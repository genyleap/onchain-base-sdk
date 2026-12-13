# ADR-0146: Bounded Stocks catalog sequence observation

- Date: 2026-12-13
- Base: e8e7506
- Authority: efea260e0e1412bf476f5b90ec66551ec159e6af
- Status: Implemented and locally verified; independent installed Clang/GCC and targeted ASan/UBSan pass. Bounded two-page public service observation now passes; complete catalog and independent deployment qualification remain open.

## Decision

Add passive decodeCatalogSequence for already received catalog pages. Reuse decodeCatalog and the documented continuation contract of ADR-0128/0139. Bound the sequence to eight pages and 800 records, preserve order and the final optional continuation, reject initial or subsequent cursor mismatches, repeated nonempty response cursors and cross-page duplicate contract identities. Decode all pages before returning any aggregate; failure yields no partial output. Borrow input only synchronously, own output. Caller must associate each authenticated response with the corresponding request and unchanged filters; this is not a snapshot, completeness or deployment proof. No automatic fetch, retry, new dependency or financial action. Existing APIs and layout unchanged.

## Verification

V3 additive API. Test correct and incomplete sequences, ownership, wrong or terminal cursors, cycles, duplicate contract identities, page cap, and preservation of decoder failures. Verify ordinary SDK, standalone installed component and targeted sanitizer where available. Record observed evidence separately.
