# ADR-0067: Explicit versioned operator fee arithmetic

- Date: 2026-12-12
- Status: Implemented; verification recorded separately
- Scope: P05 Base fee arithmetic

Extend BaseFees with OperatorFormula, OperatorInputs and operatorFee. Callers supply the formula explicitly, together with uint64 gas, uint32 scalar and uint64 constant. Isthmus uses floor(gas * scalar / 1000000) + constant; Jovian uses gas * scalar * 100 + constant. No inferred fork or chain activation. Reuse portable checked UInt256 multiplication/addition and perform exact base-256 long division with bounded uint32 remainder for Isthmus. The typed input domain fits in 256 bits; defensive overflow is an explicit error. No compiler-specific extended integer type, floating point, network or provider dependency.

This is a non-deposit formula evaluator, not a receipt charge oracle. A caller supplies the applicable gas quantity and parameters, with separately established protocol/version evidence. Pre-Isthmus and deposit treatment, fork schedule, receipt parameter extraction, purchase/refund accounting and deployed oracle comparison are not inferred. Existing compose API remains unchanged. In particular, an omitted receipt parameter cannot automatically select a fork or assert a full charge.

References:
- https://specs.optimism.io/protocol/isthmus/exec-engine.html#fee-formula
- https://specs.optimism.io/protocol/jovian/exec-engine.html#fee-formula-update

Independent integer fixtures cover fractional truncation, zero gas/scalar, constant-only, division boundary, maximum protocol-width operands and unknown formula. Next: explicit receipt parameter interpretation and block-pinned oracle comparison.
