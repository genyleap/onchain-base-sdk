# ADR-0132: Concrete HTTPS origin binding for Earn and Stocks

- Date: 2026-12-13
- Status: Implemented; live service qualification remains separate.
- Base: ee572ffc900b68d2d93a4d70093d2ad19b86ee62.
- Engineering authority revision: efea260e0e1412bf476f5b90ec66551ec159e6af.

## Decision

Add a nonvirtual, allocation-free HttpsHttpTransport::matchesOrigin(hostname, port)
query over its retained endpoint configuration. Compare the entire DNS identity
case-insensitively in ASCII, and require the exact destination port. The route
address is not the TLS identity. This query is not proof of a completed handshake.

Add the optional onchain.base.read_https / OnchainBaseSdk::ReadHttps component
when both existing RPC and HTTPS profiles are enabled. The concrete submit
overloads require the exact configured service DNS identity and port 443 before
delegating to the existing ReadHttp bridge. There is no caller-supplied origin
string in this path; mismatch rejects before acceptance and without callback.
The concrete adapter still authenticates the configured identity during TLS,
using the caller-selected trust roots. No claim about the correctness of those
trust roots or a completed handshake is made by a successful submission.

Preserve the existing abstract ReadHttp contract and existing HTTPS adapter
layout, virtual interface and method signatures. Callers using the legacy
abstract submit remain responsible for their origin declaration. The new
concrete path is the recommended entry point for this adapter. No new external
dependencies, network automation, redirects, credential handling or financial
effects. Apply the pinned source layout to the touched HTTPS implementation.

## Verification scope

The local fixture retains the explicit synthetic-origin path for the existing
abstract bridge tests only; both concrete service plans must reject that
localhost adapter without sending anything. A separate binding test creates
configured adapters with correct and incorrect host/port pairs, rejects
cross-service and mismatched identities, and cancels accepted requests before
polling (no network connection). It checks terminal NotSent cancellation and
idle state. No public domain is contacted; no service-specific certificate
is issued or used. The existing local TLS identity tests still qualify
localhost and wrong-host rejection. Installed component, regression and
sanitizer results are recorded only when actually executed.

Remaining gates include authenticated live service and current schema,
independent trust configuration, other platform qualification, complete
manual engineering-authority audit and release gates.

Executed: Clang 23 targeted ReadHttps build and 4/4 local tests, session 6b43c257-928b-46a2-84bf-afd8f9a91c4f exit 0; rebuilt HTTPS and 13/13 combined targeted regression, session c0237ee5-b739-444c-87ba-7e828a047d49 exit 0. Source layout, lexical architecture and diff checks PASS. Installed consumer, full combined graph, sanitizer and live qualification remain open.


### Combined-profile follow-up

Clang 23 RPC+Keccak+HTTPS full configure/build, CTest 231/231 PASS (19.94 s), actual compiler-scanned architecture gate PASS, installation and standalone installed ReadHttps consumer 4/4 PASS (2.24 s), session 9afb4a77-ecb4-4ca5-84e7-d2c7945804e2 exit 0. Targeted Clang 23 ASan/UBSan ReadHttps 4/4 PASS, session 8b4e700e-d399-4229-9054-0d00987d2a5e exit 0; leak detection disabled. Pinned source layout five files and lexical architecture PASS. Initial broader RPC/HTTPS/WSS rebuild session a59c6fa6-6639-408a-8f58-601ef095b3d6 intentionally stopped (SIGTERM) at 155/493 to reuse the warm RPC build; WSS was excluded from the completed profile. Existing build caches p02-rpc and p03-rpc-sanitizer now enable HTTPS. Existing HTTPS installation prefix reused; not a clean-prefix qualification. No production source, API, ABI or dependency change in this verification increment. Local fixtures only; authenticated live service, comprehensive ABI comparison, other platforms, complete manual authority audit and release qualification remain open.
