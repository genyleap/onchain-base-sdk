# ADR-0048 — Portable event checkpoint encoding

Status: implemented; local V3 development verification.

Decision: define one exact versioned binary representation in the existing Core-only Events module. No raw C++ memory representation, external dependency or filesystem operation. Encoder and decoder reuse BlockLogCursor::restore for canonical continuity and log identity validation; allocation is bounded by the existing history/log limits, with no partially returned decoded history. Header binds explicit nonzero chain and caller-assigned stable stream/filter identifier; the identifier is not itself an authenticated filter. Adapter must authenticate the stored state and effects. No checksum, MAC, encryption or independent corruption detection: valid-looking modified identities may decode, and trusted storage/integrity is a separate boundary. Unknown versions fail closed; no implicit format migration.

Wire format v1, all integers unsigned big endian:

| Field | Bytes |
|---|---:|
| ASCII magic OBEC (4f 42 45 43) | 4 |
| Version (01) | 1 |
| Chain ID | 32 |
| Stream ID | 32 |
| Number of retained blocks (1–64) | 1 |
| Each block: height, hash, parent hash, log count (0–1024) | 8 + 32 + 32 + 2 |
| Each log: transaction hash, block-wide log index | 32 + 8 |

Block position is derived from the enclosing chain/header; encoder first validates the original log position. Blocks are contiguous ascending and logs have strictly increasing indexes. Empty log lists allowed. Total bytes = 70 + sum(74 + 40 * logCount). Maximum = 2,626,246 bytes. Decoder rejects malformed sizes, excessive counts, trailing bytes, wrong chain/stream and invalid cursor history. No automatic restore-to-healthy, no finality proof. The codec copies/validates a bounded history; no performance claim.

Evidence: combined build 1c7a69c5-10c5-421a-b442-9f7e9b54a5eb exited 0, CTest 60/60, lexical/actual/negative graph and install PASS. Installed ordinary f7880663-0298-496c-93a6-48d707ca0c83 exited 0, 10/10. Instrumented 4e41b703-725a-4f5e-9d08-9f8b3e674e6b exited 0, targeted Events/EventsRpc 14/14 with detect_leaks=0; installed RPC 224fe2d7-6114-490e-b93d-b7d727f94928 exited 0, 16/16. Independent golden bytes, every truncated prefix, malformed fields/counts, stream/chain separation, trailing bytes, maximum history and uint64 index exercised. No persistent adapter, native desktop, formatter or leak-enabled qualification yet. Next qualify actual atomic storage in an isolated application-owned test fixture.
