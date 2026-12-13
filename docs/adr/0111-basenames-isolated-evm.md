# ADR-0111: Isolated native Basenames EVM qualification

- Date: 2026-12-13
- Status: Verified for the bounded synthetic fixture; deployment qualification remains open.
- Base: 0ad7df2be87ac5e2520c4ab62f105e92947254d4.

## Decision

Use a standalone installed-package consumer rather than introducing a Docker or Solidity dependency into production CMake. Three independent pure-function synthetic contracts implement the exact registry, reverse-name and coin-specific address interfaces required by ADR-0108. Compile with the already pinned solcjs 0.8.30, optimizer 200 runs, Cancun, metadata bytecode hash disabled. Record source/runtime digests and ABI in the frozen artifact; reproduction confirmed.

Reuse the pinned network-disabled Anvil lifecycle with zero unlocked accounts and chain ID 84532. Fixture setup alone installs the three runtimes at predetermined synthetic addresses and mines a local block. The installed C++ consumer uses the existing real Ethash Keccak adapter and ReadSession. The supervising Python bridge admits exactly twelve predetermined read requests: four chain checks, four hash-pinned eth_call requests, and four canonical-height rechecks. Independent frozen Cast namehash vectors bind the requests' nodes. The bridge reconstructs correlated envelopes from actual EVM results. Confirm primary name/account and recheck unchanged block and code; stop the disposable node on completion.

No production source or public API change, no external network or signed transactions. This is qualification of synthetic native semantics, not the actual deployed Base registry/resolver implementation, full ENSIP-15, real transport wire behavior or independent finality proof.

## Evidence

Clang 23 combined RPC/Keccak configure and full build, CTest 173/173, actual architecture check, install, standalone consumer build and CTest 1/1 passed (session 38301443-bdb2-4ddb-80ff-09950247e675 exit 0). Isolated CTest took 7.48 seconds. Frozen Solidity artifact reproduction passed. Existing test-only bridge and pinned dependencies reused. No sanitizer run for this new fixture; prior targeted ASan/UBSan evidence remains separate.
