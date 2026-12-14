# ADR-0220 — Base execution economic review

Status: initial caller-attested economic review profile implemented;
E05 acceptance remains open.

Decision: introduce the project-owned BaseExecutionReview module
above Core, BaseFees, Contract and Transaction. The generic EVM DeFi
module retains its chain-independent contract encoding responsibilities.
Reuse the checked 256-bit fee composition and canonical empty-access-list
EIP-1559 transaction preparation; no duplicate fee multiplication,
RLP encoding, cryptography or external library.

Terms own the exact destination, chain (Base Mainnet/Sepolia), calldata,
sender, nonce, native value, gas limit, maximum and priority gas prices,
explicit L1 and operator fee budgets, total native debit budget and
1–16 ordered unique ERC20 token/account limits. Each limit states a
maximum gross debit and minimum gross credit in raw units; only the
required sender may have a positive permitted debit. Observations
must match the chain, sender, nonce, and byte-identical unsigned
preimage, and attest successful simulation, gas and fee estimates,
sender balance, ordered ERC20 effects and one authenticated block.

Calculate estimated fees and budgeted fees separately using BaseFees.
The budget uses gas limit times maxFeePerGas plus the explicit L1 and
operator budgets, then includes exact msg.value without netting refunds.
Reject overflow, insufficient balance, budget violations, wrong
identity, invalid simulation or effect bounds. No implicit price or
fee inputs. Freshness and approval expiration are at most 120 seconds
from observed block time. Immutable review owns terms and observations.
Approval requires the identical observation, monotonic time and explicit
decision; returns only unsigned preimage, required sender and economics.

The caller authenticates all evidence, semantics of the exact call,
required sender from any protocol-specific plan, effects, deployment
and authorization. The module does not execute or verify a trace,
independently prove complete effects, parse the protocol deadline,
validate native refunds, enforce a runtime L1/operator cap, or account
for arbitrary external obligations, approvals, NFT effects or lending
debt. The local deadline is not an additional on-chain deadline.
Do not interpret the approved preimage as a signed transaction,
a state guarantee or a production authorization. No signing, broadcast,
automatic fund movement, new runtime dependency or hosted CI.
Integration fixtures use reference V2 ERC20 and payable V4 call plans
with synthetic simulation/fee evidence. See VERIFICATION.md.
