# ADR-0158: Composed standalone registrar primary-name acquisition

- Date: 2026-12-14
- Base: 84cab85
- Engineering authority: efea260e0e1412bf476f5b90ec66551ec159e6af
- Status: Implemented; targeted and independent installed isolated EVM verification passed. Live deployment and concrete normalization remain open.

## Decision

Compose the ADR-0157 RegistrarNameSession, native forward RegistryResolver ReadSession, and ForwardAddress ReadSession into a distinct RegistrarPrimaryNameSession. Validate both explicit destinations, chain equality, account, block and profile before dispatch. Retain the existing PrimaryReadFailure and PrimaryReadPhase vocabulary; only ReverseName, ForwardRegistry, ForwardAddress and terminal phases are reachable in this path. Own both completed typed observations and the active child, reuse the existing hashForwardName and confirmRegistrarPrimaryName validators, and preserve the registrar provenance in the result. The same absolute deadline, cancellation and block identity govern every child; each child rechecks chain and block. At most nine RPC requests with no discovery, retries, implicit fallback, additional workers or writes. Set the terminal failure phase before consuming a child or invoking a provider so exceptions cannot leave the composition resumable. Borrow the client exclusively and providers for the session lifetime; serialize callbacks and advances and drain accepted I/O even after destruction. No new module or dependency edge, no changes to legacy API layouts. This is native forward confirmation of an explicitly selected registry, not general ENS Universal Resolver/CCIP-read or authenticated identity.

## Verification scope

Consolidated RPC module build and existing resolver regressions plus registrar-primary-session: three valid profiles, exact nine requests, missing name/registry, invalid name, address mismatch, noncanonical block, cancellation, provider failure, invalid profile/chain/registry before dispatch, terminal advance and destruction with pending I/O. Scripted provider and transport only. Full regression, real deployment, independent ENSIP-15 provider and installed new scenario execution remain separate; no claims until observed. No hosted CI.
