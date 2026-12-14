# ADR-0199 — EntryPoint v0.7 UserOperation packing and digest

Status: implemented bounded development slice; E01/E02 remain open.

Context: the owner authorized extending the accepted P00–P11 baseline with
account abstraction, sponsorship, bridging, Flashblocks and typed financial
protocols. An ERC-4337 UserOperation is not an EIP-1559 transaction. Its version,
chain, EntryPoint and account-defined signing policy must remain explicit.

Reference: eth-infinitism/account-abstraction annotated v0.7.0 tag
d99245ddb2d7bde4d2132757c4394818f1d11da0, dereferenced commit
7af70c8993a6f42973f520ae0752386a5032abe7 (2026-12-14 observation).
Reviewed PackedUserOperation.sol blob fe20de56573fe205a20f7133734b577d5255f321,
UserOperationLib.sol blob dcf5740cc284d5eb39468455ebd4317878a16658 and
EntryPoint.sol blob 44501524df76c23eef6e60fda97dd9440fad01b7 getUserOpHash.
ERC-7769 and ERC-7677 define subsequent RPC/service work.

Decision: introduce provider-neutral onchain.evm.account.operation
(OnchainBaseSdk::UserOperation), importing Core and Crypto only. Use UInt256
at public numeric boundaries and checked 128-bit big-endian field packing.
Use project-owned C++26 and existing KeccakProvider, not a new crypto library,
foreign runtime or automatic network service. Empty factory/paymaster data
means absence; nonempty data must contain a nonzero 20-byte address and the
specified minimum prefix. The 128 KiB per dynamic field limit is a local
resource contract. Reject a zero sender, chain or EntryPoint, gas/fee word
overflow and inverted fee ordering before calling the provider. Digest
inputs are borrowed synchronously; packing results own bytes. Provider errors
are preserved and no subsequent digest is attempted after failure.

Alternatives: embedding an external wallet toolkit would add an unauthorized
dependency; using the existing EIP-1559 signer would conflate distinct wire
and authorization domains. A generic version enum could imply unsupported
versions; use an explicitly named v0.7 API instead.

Consequences: no default EntryPoint deployment, account signature, custody,
sponsorship approval, dispatch, nonce tracking, bundler admission proof or
gas simulation. The 128-bit wire boundary is not the stricter execution-time
EntryPoint gas/prefund constraint. Version 0.8/0.9 EIP-712 and EIP-7702
semantics are not supported by this API. Revisit when adding version-specific
hash, explicit signer/approval and RPC/paymaster modules.

Evidence: server-side Clang 23.1.6 Release targeted default 3/3 and enabled
Keccak 4/4; fresh installed Keccak consumer 1/1, four independent digest
vectors (unsponsored, sponsored, changed chain and changed EntryPoint).
Reference-vector construction independently used the host libnettle.so.8
Keccak permutation with Ethereum 0x01 padding, checked empty and abc standard
digests first; no libnettle SDK link or dependency was added.
See VERIFICATION.md for exact sessions and limitations.
