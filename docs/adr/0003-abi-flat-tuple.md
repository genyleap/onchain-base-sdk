# ADR-0003 — Typed strict ABI tuple codec

Status: accepted for the initial P01 ABI increment.
Date: 2026-12-11.
Authority: ai-for-modern-cpp efea260e0e1412bf476f5b90ec66551ec159e6af.

## Context

Solidity ABI parameter data is schema-dependent, not self-describing. Core already owns exact unsigned 256-bit and address values. The ABI codec must handle untrusted inputs without guessing a schema or introducing transport, wallet or cryptography dependencies.

## Decision

Introduce onchain.encoding.abi with an explicit Type schema and owning variant Value, supporting uint256, address, bool, bytes32 and dynamic bytes in flat tuples. Reuse core::UInt256 and core::Address rather than duplicate representations. Public importers explicitly import onchain.core when naming core types. Keep the existing core/RLP public APIs intact.

Generate canonical 32-byte head words, length-prefixed padded dynamic tails, and offsets relative to the tuple start. Enforce strict mode when decoding: exact contiguous offsets in declaration order, canonical address and boolean words, zero padding and complete consumption. Reject malformed sizes before offset/subspan arithmetic. Bound complete tuple encoding to 1 MiB and parameter count to 4,096. Allocation failures may propagate. These are SDK policies, not protocol limits.

Use an owning module namespace, explicit standard qualifications, and selective aliases in consumers under SYN-013. No function selector, signed or narrower integer, other bytesN, string, array or nested tuple support is claimed yet.

## Consequences

The explicit schema prevents implicit reinterpretation. A bounded flat representation keeps initial lookup and memory semantics straightforward but does not cover general Solidity ABI; extend in coherent increments with aggregate shape/depth and resource contracts. No packed ABI encoding is implied. Strict decoding deliberately rejects some noncanonical encodings accepted by permissive decoders.

Reference: https://docs.soliditylang.org/en/latest/abi-spec.html
