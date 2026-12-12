# ADR-0068: Explicit receipt operator parameters

- Date: 2026-12-12
- Status: Implemented; qualification recorded separately
- Scope: P05 Base type-2 receipt projection

Preserve the existing FeeObservation layout and decodeFees contract. Add ExtendedFeeObservation and decodeFeesWithOperatorParameters, reusing the existing chain, transaction, block, type, status and fee validation. RpcCodec owns the additive projectOptionalStrings operation, using the existing bounded parser, duplicate-key checks and projection schema validation. Missing fields are optional; present null and non-string values are invalid. No new module or dependency.

The OP Stack Isthmus execution-engine specification defines uint32 operatorFeeScalar and uint64 operatorFeeConstant and conditional receipt presence. Return a single optional typed pair. Reject one-field-only responses, noncanonical quantities and width overflow. Two explicit zero values are accepted as provider observations, not proof of protocol-conforming emission; absence never selects a fork or a fee. The parser reuses UInt256 canonical quantity validation and uses checked from_chars conversion to the exact protocol widths. The existing required projection and optional pair projection parse the same immutable bounded input twice deliberately to preserve the established API and error precedence; no unbounded retry or alternative parser.

The result attests a correlated provider response only, not canonicality, finality, charged operator fee, refund arithmetic or the applicable fork. A future caller-selected formula and block-pinned oracle comparison must separately bind identity and gas. No public chain mutation or submission.

References:
- https://specs.optimism.io/protocol/isthmus/exec-engine.html#receipts
- https://specs.optimism.io/protocol/jovian/exec-engine.html#fee-formula-update
