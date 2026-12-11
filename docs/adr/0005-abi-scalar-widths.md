# ADR-0005 — Additive explicit scalar schema

Status: accepted for the P01 scalar increment.
Date: 2026-12-11.
Authority: ai-for-modern-cpp efea260e0e1412bf476f5b90ec66551ec159e6af.

The original flat tuple API has a closed variant and implicit encoding type. Changing that variant would change the public type and risk source/ABI breakage. Introduce additive ScalarKind, ScalarType, SignedWord, ScalarValue and encodeScalars/decodeScalars. Integer widths are explicit multiples of 8 from 8 to 256; fixed bytes lengths 1–32. Other scalar kinds require width zero. SignedWord preserves the exact sign-extended 256-bit representation without native signed overflow. All narrower range/extension and fixed-byte right-padding constraints are checked. Strings are validated UTF-8, with embedded NUL preserved; reject malformed and non-shortest sequences, surrogate code points and values beyond U+10FFFF. Dynamic payloads are bounded before copies. Reuse the proven flat tuple framing codec rather than duplicate offsets/padding. Explicit qualification of the two calls into the original public codec intentionally excludes new ADL candidates. Other definitions remain in their owning namespace; consumer/test aliases or selective declarations follow SYN-013.

The old Type/Value/encode/decode definitions and function signatures remain unchanged. No independent binary compatibility certification is claimed. Additional types, including arrays, nested tuples, fixed-point and function values, are outside this increment. The schema is not a Solidity parser. The codec uses strict canonical encoding, not packed encoding. A later aggregate layer should reuse this scalar validation and bound schema and expanded value sizes.

Reference: https://docs.soliditylang.org/en/latest/abi-spec.html
