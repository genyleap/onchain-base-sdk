# onchain-base-sdk — engineering entry point

Approved product name: onchain-base-sdk.
Engineering authority: https://github.com/thecompez/ai-for-modern-cpp/tree/efea260e0e1412bf476f5b90ec66551ec159e6af
Read the pinned upstream AGENTS.md and complete applicable canonical policies and routed guides before each implementation increment. Resolve the exact revision from a local checkout or GitHub; do not silently follow mutable main. Stop affected work if required guidance is unavailable.

Read docs/REQUIREMENTS.md, docs/ARCHITECTURE.md, docs/ROADMAP.md, docs/EXECUTION_PROTOCOL.md, docs/EXECUTION_STATE.md and docs/VERIFICATION.md. The roadmap is canonical. Apply INI, ARC, MOD, SAFE, SEC, VER, EXE, RDM and CHG policies. Preserve project-owned C++ modules, explicit dependency direction, English technical documentation, and verified evidence.

Standalone execute/resume reconciles and continues the approved mission. status is read-only. The owner authorizes staging, committing and pushing each verified coherent engineering stage to genyleap/onchain-base-sdk on main. Do not force-push or publish releases, deploy, or perform real-money transactions without separate authorization. Apply SYN-013 and docs/agent/NAMESPACE_USAGE.md to every C++ increment. Do not assume a signer or key store. No automatic production mutations. The owner-approved development/security gate split is recorded in docs/EXECUTION_PROTOCOL.md and docs/ROADMAP.md; all unresolved security and release gates remain mandatory.

## Batched delivery

Owner directive (2026-12-13): complete coherent functional acceptance packages rather than repeatedly testing small intermediate changes. Consolidate verification at delivery boundaries; preserve the mandatory evidence and repair causal failures. Do not claim an unexecuted gate passed.

## OpenSSL version floor

Owner directive (2026-12-14): all OpenSSL-dependent components, consumers
and qualification probes require OpenSSL >= 3.5. SDK build and import
use an explicit compatible provider prefix; host-only probes are diagnostic.
Never fall back to 3.0 or infer release security from the minimum version. Preserve patch-level, provenance and runtime qualification.

## Server-only verification

Owner directive (2026-12-13): execute build, test, diagnostics, provenance and packaging qualification directly on the authorized development server or another explicitly authorized local platform. GitHub is source hosting only. Do not create, restore or dispatch GitHub Actions workflows, including manual workflows. Preserve the reusable local test scripts and all security/release gates. Unavailable toolchains or independent trust inputs remain unqualified; never substitute a hosted run or waive a gate.

## Native C++ dependency discipline

Owner directive (2026-12-14): implement SDK behavior in native C++26 using
project-owned modules and the standard library; do not introduce new external
library or language-runtime dependencies. Retire the experimental Zig ENSIP-15
provider and use pinned reference data with project-owned C++ algorithms.
Immutable standards/reference data and existing test/development tooling are
not runtime libraries; preserve provenance and applicable notices. Existing
explicit provider contracts, including the OpenSSL >= 3.5 requirement, are
unchanged by this increment. Do not silently replace or weaken cryptography.
