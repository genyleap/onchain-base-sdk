# ADR-0007 — Exact fixed-point and function ABI representations

Status: accepted for P01.
Date: 2026-12-11.
Authority: ai-for-modern-cpp efea260e0e1412bf476f5b90ec66551ec159e6af.

Extend ScalarKind at the end of its existing enumerators, without replacing ScalarType, ScalarValue, legacy Value or exported signatures. A new factory makeFixedPointType validates bit width and decimal scale. For fixed-point kinds only, the existing 16-bit width field carries byte width in its high byte and decimal scale in its low byte; existing kinds keep their original width semantics. This explicit documented encoding avoids changing the schema layout and all existing aggregate schemas. The tradeoff is that fixed-point callers should use the named factory rather than write width manually.

Use existing SignedWord or UInt256 as the already-scaled integer. Enforce width via the existing sign/zero-extension check; no rounding, parsing decimal text or floating point. Function values use ScalarKind::Function, width zero and exactly 24 bytes (address and supplied selector), right-padded as bytes24. Selector derivation remains a separate cryptographic operation. Both additions are static 32-byte words in aggregate layouts. No new dependencies; retain owning namespace and selective using-declarations under SYN-013. No independent binary ABI comparison claimed.

Reference: https://docs.soliditylang.org/en/latest/abi-spec.html.
