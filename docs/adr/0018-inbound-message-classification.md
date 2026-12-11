# ADR-0018 — Strict inbound RPC message classification

Status: accepted experimental development increment; persistent session and production qualification pending.
Date: 2026-12-11.
Authority: ai-for-modern-cpp efea260e0e1412bf476f5b90ec66551ec159e6af.

Add decodeInbound to the existing bounded RPC codec, returning a discriminated owning Response (RequestId and Reply) or SubscriptionNotification (opaque subscription ID and Success JSON). This prepares the proposed persistent-session boundary ADR-0017 without claiming a persistent network session or event dispatch.

Parse once with existing Boost.JSON SAX handler, duplicate-key checks, full input consumption and structural budgets. Share private reply extraction with decodeResponse; preserve existing decodeResponse validation order and compatibility behavior. The new classifier deliberately applies stricter mixed-envelope rejection: a response must not contain method or params; a notification must not contain top-level id, result or error, must use exact eth_subscription method and object params containing subscription and result, and must not contain params.error. Unknown nonconflicting fields remain validated and ignored. No batches, generic server requests or notifications.

Responses use canonical decimal uint64 string IDs including zero, reject empty, leading-zero, signed, numeric-typed and overflowing IDs. Subscription IDs are opaque decoded nonempty visible ASCII strings of at most 256 bytes, not converted to numbers or normalized for case/leading zeros. This is an SDK-specific profile, not a general Ethereum identifier rule. Keep exact numeric result spelling and owning output; allocation failure may throw. Appended InvalidResponseId and InvalidNotification enum values, no earlier values changed. No new project/provider dependency.

A classified response is not correlated until the caller matches the outstanding request; a classified notification is not authorized for delivery until the caller matches a registered subscription. No network operation, callback routing, subscription registry, automatic resubscription or replay. Existing one-shot transport semantics unchanged. Tests and fuzz compare accepted responses against existing decodeResponse and ensure notifications cannot satisfy a response. Production provenance, persistent session and live Base integration remain open.
