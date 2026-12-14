# ADR-0210 — V4 native currency and explicit payable funding

Status: implemented bounded reference profile; E05 acceptance remains open.

References: compatible source gitlinks in ADR-0207, Universal Router
2fc038e45b2d1b44fd15579ae9b1c79e7cac7f84, Commands.sol
69a4875bcc07e46e1fba691d6f2a1dbab9543344, Dispatcher.sol
b807ae22b12365d44a1a181ed79020d5e233d193, Payments.sol
f2231b4d46288e070add55767fd57851d69b2eba, UniversalRouter.sol
0c96edd871215c2a0831f6e32ea10b8766dc2a4b; periphery
109d583e0dd20a8787e279837e1f00ffb813ce6b, V4Router.sol
8f30544aa2dcf0364f2a90b919c47bee780a9c1c, DeltaResolver.sol
fde68404967d67990af8f31f17760ad6efd0b4e9, PositionManager.sol
337409deb88ca248a1937e4a9325ea74d598c095 and Actions.sol
874dee2cc0fcc5463cd23d3362b414b219dbc18d.

Decision: extend the static-fee hookless V4 profile to native currency
represented by zero currency0. Currency1 must be nonzero and greater
than currency0. Existing zero-value swap plans accept native output
and intermediate currencies, but reject native input. Pool ID, quote,
position reads, decrease and fee collection accept native pools.
Keep funded plans separate and owning exact wei together with calldata.
Native swap funding is exact input or maximum input for exact output.
Native mint/increase funding is the native amount cap. These positive
amounts retain the existing positive-int128 policy. Existing ERC20
mint/increase APIs reject native pools. No implicit native funding.

Native funded plans require an explicit nondefault NativeRefund
selection: EntireContractBalanceToCaller. Append the pinned router
SWEEP command (0x04) or position manager SWEEP action (0x14) to the
fixed typed operation. Recipient is the protocol caller alias, not an
arbitrary caller-supplied address. No allow-revert. The reference
contracts sweep the ENTIRE native balance, not just this payment's
unused amount. This is not isolated reimbursement or a proof that
all swept funds belong to the caller. Caller must independently
establish and authorize the funding domain, including absence of
unrelated funds, and bind value, actual caller, deployment and limits
in simulation/approval; a preflight balance alone does not prove that
the domain remains isolated at execution. Do not use the funded plan
on an unqualified shared balance domain. No execution or custody in SDK.

No hook, dynamic-fee, one-sided liquidity, automatic approval, signing,
financial dispatch or deployed contract qualification. Existing native
balance/refund semantics are not emulated by a new external library.
Verification uses independent byte fixtures for fixed nested action
and command payloads, native value, zero-value rejection and explicit
refund selection. See VERIFICATION.md. Remaining E05: hook/dynamic-fee
profiles, signed Permit2 lifecycle, independently qualified deployment
and funding domain, block-bound economics/approval and isolated reference
execution.
