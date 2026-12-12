# ADR-0055: Isolated EVM Smoke Tests For NFT Call Bindings

- Status: Accepted for bounded test qualification
- Date: 2026-12-12
- Scope: P04 ERC-721/ERC-1155 integration smoke tests

## Context

Golden calldata tests prove selector and ABI word construction; decoder unit tests prove canonical return parsing. An additional installed-consumer test should exercise the prepared call and decoder through an executing EVM, without requiring a public RPC endpoint, external contract deployment service, wallet, or runtime RPC dependency in the token modules.

## Decision

Add the opt-in `tests/consumer/local-evm-contracts` fixture. It starts the repository's digest-pinned Foundry/Anvil image with `--network none`, a read-only root filesystem, no published ports, dropped capabilities, no-new-privileges, an unprivileged UID and explicit resource limits.

The Python harness deploys a tiny test dispatcher using a disposable local Anvil account. The dispatcher checks the first four calldata bytes and exact calldata length in EVM bytecode, reverting on mismatch. For each case, the harness replaces the dispatcher's code with another bounded selector/size response fixture using `anvil_setCode`; the installed C++ consumer sends the SDK-prepared call through `eth_call` and decodes the returned ABI bytes using ERC-721/ERC-1155 decoders.

Covered paths include ERC-721 balance, owner, operator approval, name, transfer and ERC-165; ERC-1155 balance, batch balance, URI, operator approval and safe transfer. Return fixtures cover uint256, address, bool, dynamic string and dynamic uint256 array. Golden tests remain authoritative for full argument words and nested/dynamic offsets.

## Explicit Non-Goals

- The dispatcher is not an ERC-721 or ERC-1155 implementation and does not model token storage, ownership, authorization, approval state or transfer side effects.
- No public RPC, fork URL, network route, production contract or real asset is used.
- The SDK does not deploy, sign or submit transactions; the test harness uses Anvil's disposable unlocked account only to deploy the fixture.
- This is not a replacement for real-token compatibility tests or a full deployed-contract semantic audit.

## Verification

The normal and ASan/UBSan local EVM CTest fixture passed 1/1 each. The sanitizer run disables LeakSanitizer because of the documented runner ptrace limitation. See `docs/LOCAL_EVM.md` and `docs/VERIFICATION.md`.
