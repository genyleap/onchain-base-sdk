# Continuous engineering protocol

Authority: ai-for-modern-cpp at 38e6f91b4694c8d2bab25f509d6682d76c625e4f (see [consumer policy lock](../policy.lock.json)). Active mission execution level: HIGH. Approved product architecture, original P00–P11 roadmap and separately owner-authorized E01–E05 extension register define scope. The checkpoint is docs/EXECUTION_STATE.md; docs/ROADMAP.md is the canonical state register and visual overview.

On execute/resume: declare the active level, reconcile Git state, active processes, source, roadmap and verification; identify the dependency-ready coherent package; read full required pinned policies/guides; inspect existing ownership; implement before administrative work; verify once at its delivery boundary at the minimum applicable V0–V4 level; repair causal failures; inspect final diff; update evidence, roadmap and checkpoint at a meaningful boundary; select the next eligible package. On status, read only.

Execution intensity (PRF-001–010): HIGH is owner-selected for this mission. NORMAL is the upstream default outside an explicitly selected or standing mission scope. Honor explicit switches immediately: FAST is one bounded package with V2 ceiling; NORMAL is one package by default, at most two for an explicitly authorized mission, with V3 ceiling; HIGH/ULTRA permit authorized continuous execution with V4 ceiling. Never lower a required gate to fit a ceiling, change permissions or waive acceptance. HIGH optional discovery is bounded to eight batches, 20 distinct files and 128 KiB per coherent package; mandatory canonical/guide/source/evidence reads are excluded from that optional budget. Stop earlier when the necessary context is known. At most two corrective retries after the first failure, each supported by new evidence or a causal fix; rerun only invalidated stages. Reconcile, consolidate and preserve existing stable IDs and acceptance traceability rather than creating micro-phases, checkpoint-only commits or repeat status cycles. Check termination after each gate and before selecting work: completion, explicit pause/switch, no eligible independent work, or actual permission/resource/safety/time limit. A commit or test result alone does not end an authorized HIGH mission.

Owner directive (2026-12-13): prioritize completing functional acceptance packages over repeated micro-increments. Accumulate related implementation work before verification; do not routinely repeat unchanged targeted, installed or sanitizer suites after each small edit. Run the necessary consolidated verification at a coherent delivery boundary, rerunning only affected checks after a causal failure or for a distinct mandatory gate. This changes cadence, not acceptance criteria or security/release requirements.

Owner-approved gate split (2026-12-11): development acceptance requires the complete functional exit package and observed verification for the tested toolchain; security, independent dependency provenance, LeakSanitizer, platform qualification and external audit remain separate mandatory production/release gates. P01's functional package may satisfy P02's development dependency while its cryptographic providers remain experimental, opt-in and not production-approved. Carry every unresolved gate into P10/P11 without deleting, downgrading or claiming a pass. A hosted workflow definition or queued run is not evidence. Track its actual commit, job results and limitations before accepting qualification. No release or production use until the relevant gates pass and the owner authorizes publication.

Owner decision (2026-12-14, P09): accept the framework-neutral wallet/platform
development package on the observed Linux x86-64 functional evidence and
reviewed platform boundaries. Defer execution on other target environments to
the independent platform qualification gate in P10/P11. This changes the
timing of P09 development acceptance, not the target-platform scope, API
contracts, security or release requirements. No unexecuted target is verified
or supported for release by this decision. Preserve the existing native-platform
qualification driver and the exact outstanding platform matrix.

Owner direction (2026-12-14, P10/P11): finish and close the remaining
development phases instead of repeatedly collecting supplemental local evidence.
Applying the previously approved development/production gate split, accept P10
development on its recorded internal threat model, numerical audit, diagnostics,
representative benchmarks and current full Linux Release qualification; accept
P11 development on its clean default and full Release build/test/install/export
evidence and tested independent consumers at 279e042. The remaining P08 service
and deployment qualification is a dependency of final release, not a reason
to repeat P10/P11 verification of the existing implemented source. P08 itself
remains open. Count P10 and P11 once in the canonical development register:
11/12 (91.7%). This supersedes the earlier local-closure-only interpretation,
not the original production acceptance requirements. Preserve all independent
security, provider provenance, leak-enabled, controlled performance, platform,
service, license/notice and publication gates. They remain unverified wherever
evidence is missing; no security approval, release readiness or publication
authorization is inferred. Reopen affected development only for concrete new
defects or changed source/requirements; no redundant verification to change
a percentage.

Owner decision (2026-12-14, P08): explicitly accept the bounded identity and
financial API development package on its recorded functional evidence, and
retain all independent current service access, schema, deployment provenance,
economic and applicable production security/platform qualification requirements
as mandatory P08/P10/P11 production gates. This supersedes the earlier P08
open development disposition above; it does not waive or verify those gates.
The canonical development register is now 12/12 (100%). No release approval,
new executable verification, or authorization to access credentials, sign,
transact, deploy or publish is inferred. Reopen only for concrete invalidation.

Stage, commit and push each verified coherent stage to origin/main under the owner's explicit 2026-12-11 authorization. Verify the remote head and never force-push. Releases, deployments, system dependency installation and real-money transactions require separate authorization. Do not create parallel work or claim evidence not collected. If session/tool/time limits intervene, persist exact recovery point and continue only in a new authorized turn.

Initial working directory on development host: /opt/genyleap/onchain-base-sdk (environment-local; do not put private endpoint credentials in source).
