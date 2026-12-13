# ADR-0077: Independent bounded HTTP exchange contract

- Date: 2026-12-13
- Status: Bounded development increment verified; production qualification open.
- Authority: efea260e0e1412bf476f5b90ec66551ec159e6af.
- Scope: V3 additive public module and installed component.

## Decision

Introduce default `onchain.transport.http` / Http, importing only the existing transport module for Clock, Options, Error, Failure and Delivery. Do not alter the RPC message transport or existing HTTPS adapter. HTTP final status and individual field occurrences are part of the owning response rather than discarded when status is non-2xx.

Local profile: GET and POST, origin-form target at most 2048 bytes, no authority form, fragment, malformed percent escape or raw non-URI characters. GET has no body. Caller fields have unique case-insensitive ASCII token names, ASCII visible values plus SP/HTAB, at most 128 fields and 32 KiB aggregate name/value bytes. Routing, framing, connection and encoding fields are reserved for the adapter. Validate before copying. Body bounds reuse transport limits; cancellation precedes deadline and invalid-limit checks. No normalization of the target or interpretation of application credentials.

Final independently parsed status 200–599 and complete body; empty bodies allowed, content forbidden for 204/205/304. Preserve duplicate initial response fields and original spelling/order. ReplyReceived evidence applies to complete responses that fail local validation or arrive after cancellation/deadline. The adapter must independently enforce HTTP framing, origin authentication, bounded I/O and separation of trailers; no upgrades, automatic redirects, retries or proxy selection. This contract is not a raw HTTP parser or proof of remote execution.

Reuse the asynchronous ownership and terminal callback convention without conflating HTTP status with transport failure. Future network adapter can share reviewed TLS/I/O mechanisms with existing HTTPS transport; that integration requires its own verification. No concrete adapter, network traffic or payment in this increment.

## Verification

Owning values, duplicate response fields, invalid requests/replies, resource/deadline bounds and deterministic inline fixture lifecycle. See VERIFICATION.md for actual results.
