# ADR-0196: Bounded Verify string traits and exact statement policy

- Date: 2026-12-14
- Base: b7876c6d906755fc34e4288993d3550842891832
- Engineering authority: efea260e0e1412bf476f5b90ec66551ec159e6af
- Status: Implemented; local qualification recorded in the execution checkpoint.

The current official Base Verify social-account documentation lists string
traits for X, Instagram and TikTok; its operation section also demonstrates
X verified_type membership. The previous SDK rejected all such policies and
all signed statements. Add the documented string names and retain the
existing exact backend-owned resource matching; do not interpret or rewrite
signed resource bytes. Equality for generic text is limited to 1–128 URI
unreserved ASCII bytes. X verified_type uses the four documented values,
including distinct comma-separated values for In in exact policy order.
Other list operations, encoded/delimited text, spaces, and non-ASCII text
remain unqualified; the public per-trait catalog lists equality only for
these other string fields and does not establish a wire-encoding convention.
Numeric and boolean comparisons do not accept In.

Add a default-empty borrowed statement to RequestPolicy and reuse the
existing SIWE extended validator for the prefix. The independently selected
statement must match exactly, with no new default behavior, resource
normalization, optional time fields or fractional-time interpretation.
The full original message remains the signed byte sequence and is checked
again before replay consumption. No new dependency, module edge, signing,
credential handling, service dispatch or authorization. Existing Operation
values retain their ordinals; importers must rebuild for RequestPolicy
layout change and review exhaustive Operation switches.

Reference: https://docs.base.org/sdks/base-verify/verify-social-accounts
(Trait Catalog, Type System, Implementation; observed 2026-12-14).

Official shared SIWE public test-vector checkout
https://github.com/signinwithethereum/test-vectors/tree/7f480da491b651164d7a31e43f45cc26557518e7
was clean; its verification_positive.json contains four examples, none with
Resources. It cannot qualify the exact Verify resource-bearing signature.
The local independent container could not resolve github.com or retrieve the
public Zig archive through its available download interface; no alternate
server execution restriction was bypassed. No SSH profiles are configured.
Native ENSIP-15, credentialed Verify, platform and release gates remain open.
