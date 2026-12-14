# ADR-0223 — Exact persistent authority and ownership review

Status: bounded caller-attested obligation profile implemented; E05 remains open.

Compose the existing BaseExecutionReview with an immutable ordered list
of 1–32 exact expected persistent-state transitions. Do not change
the original economic Terms/Observation layout or introduce new
dependencies. The closed alternatives are ERC20 allowance before/after
(raw uint256 units), ERC721 token existence/owner/token-specific approval
before/after, and collection-wide ERC721 operator approval before/after.
NFT existence and token approval use optional values rather than
numeric sentinels; token id zero remains representable.

The supplemental evidence must match the economic observation's
chain, block hash, block number, sender and complete unsigned preimage.
Require byte-for-byte preimage agreement and exact ordered transition
agreement. Reject duplicate identities, malformed owner/approval
states, unrelated NFT positions, allowance/operator owner mismatches
and invalid resource bounds. All ERC20 final allowances must be finite
(not uint256 maximum). The ERC721 operator profile only permits an
inactive final approval state, including revocation. NFT ownership
changes must involve the sender and end without a token-specific
approval; mint/burn are explicit existence transitions. An unchanged
sender-owned NFT may have an explicitly reviewed token-specific approval.

Capture composes existing economic review and owns the transitions.
Approval requires the original persistent-state evidence, unchanged
economic observation, fresh monotonic time and explicit decision.
Only passive unsigned transaction output is returned. No signing or
broadcast. The base economic profile still requires its explicit ERC20
asset limits; no claim of a standalone NFT-only or generic obligation
engine. No new blanket operator grants.

Caller authenticates the exact isolated execution, complete transition
set, contract semantics and observation provenance. Final-state
agreement does not prove that no transient authority was exercised
or unlisted changes occurred. This does not model Permit2 allowance
nonces/expiry, NFT position liquidity, lending debt, collateral,
native refunds, or general contract storage. Existing economic
and RPC reviews remain independently usable; callers requiring
obligation checks must use this profile and not bypass it.
See VERIFICATION.md for measured evidence.
