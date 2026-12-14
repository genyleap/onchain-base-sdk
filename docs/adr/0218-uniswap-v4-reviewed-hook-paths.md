# ADR-0218 — Reviewed V4 multi-hop beforeSwap paths

Status: bounded reference profile implemented; E05 acceptance remains open.

Reuse the compatible Universal Router, core and periphery revisions
from ADR-0207/0208/0212. Preserve the reference forward PathKey order
for exact input and output (previous currency in exact output).
No new protocol ABI or dependency.

HookPathReview owns two to four forward ordered hops and correlated
observations. At least one hop must be beforeSwap-only with no return
delta permission; other hops may be static-fee hookless pools. All
currencies must be nonzero ERC20 addresses, distinct along the route.
Each hop requires a nonzero minimum price, bounded cached LP fee and
matching pool id; code hashes are independently selected for hooked
pools and zero for hookless pools. Reuse single-pool review validation,
require identical router/manager and block hash/number/time across
observations, and consistent expected code hash for repeated hook
addresses. Both freshness and expiry are bounded to 120 seconds from
the observed block. Preparation requires unchanged ordered evidence,
monotonic caller clock and explicit approval. The result carries the
required sender and passive zero-value calldata. Reuse the typed
multi-hop encoder with empty hookData and fixed settlement actions.
Ordinary swap/quote APIs continue to reject hooks.

The cached fee bound is not an execution-time cap. Independent hook
behavior and dependency qualification, block/state authentication,
economic simulation and actual sender authorization remain mandatory.
No native-funded hook paths, returned deltas, arbitrary hook data,
automatic signing, transaction dispatch or new dependency.
See VERIFICATION.md for measured evidence.
