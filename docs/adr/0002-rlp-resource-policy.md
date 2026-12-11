# ADR-0002 — Bounded canonical RLP framing

Status: accepted for the P01 pre-release increment.
Date: 2026-12-11.
Authority: ai-for-modern-cpp efea260e0e1412bf476f5b90ec66551ec159e6af.

## Context

Ethereum RLP encodes byte strings and recursively nested lists. Integer interpretation uses minimal big-endian bytes; integer zero is the empty byte string. Protocol reference: https://ethereum.org/developers/docs/data-structures-and-encoding/rlp/.

The SDK receives potentially hostile encoded input. A general, unbounded recursive object graph could exhaust stack, memory or CPU resources even if a wire representation is valid.

## Decision

Use a shared canonical frame parser with validated size before subspan/indexing. Lists accept/return complete encoded immediate children rather than a recursively owning tree; validate all descendants before materializing output. The decoder uses a bounded recursive validation pass, then a linear immediate-child extraction pass. Enforce 1 MiB payload per item, 32 nested list levels and 65,536 total items including root. These are initial engineering resource limits, not limits imposed by Ethereum. Unsigned integer helpers constrain the input/value to 32 bytes; leading zero padding is normalized on encoding and rejected on decoding. Retain the existing byte-string API, error enumerator ordering and error precedence. Allocation failure may propagate.

Use owning module namespace onchain::encoding::rlp, private anonymous-namespace helpers and explicit std qualification under SYN-013. The module is independent of the core value types; callers can pass UInt256::bytes() without a direct RLP-to-core dependency.

## Consequences and alternatives

Rejected an unbounded recursive owning tree and an implicit decoding of every child as an integer, which would erase byte-string semantics. Returning encoded children requires callers to explicitly choose how to interpret each item, while validating nested structure in the library. Fixed limits may reject valid large protocol objects; revise only after a documented workload/resource analysis. No claim of zero UB or fuzz completeness from unit and sanitizer tests.

Revisit if a qualified transaction/indexing workload needs larger messages, streaming or a configurable budget. Track conformance/fuzz evidence separately.
