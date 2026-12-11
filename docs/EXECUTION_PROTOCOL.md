# Continuous engineering protocol

Authority: ai-for-modern-cpp at efea260e0e1412bf476f5b90ec66551ec159e6af. Approved product architecture and P00–P11 roadmap define scope. The checkpoint is docs/EXECUTION_STATE.md; docs/ROADMAP.md is the canonical state register and visual overview.

On execute/resume: reconcile Git state, active processes, source, roadmap and verification; identify dependency-ready increment; read full required pinned policies/guides; inspect existing ownership; implement smallest coherent slice; verify at V0–V4; repair causal failures; inspect final diff; update evidence, roadmap and checkpoint; select next eligible increment. On status, read only.

Owner-approved gate split (2026-12-11): development acceptance requires the complete functional exit package and observed verification for the tested toolchain; security, independent dependency provenance, LeakSanitizer, platform qualification and external audit remain separate mandatory production/release gates. P01's functional package may satisfy P02's development dependency while its cryptographic providers remain experimental, opt-in and not production-approved. Carry every unresolved gate into P10/P11 without deleting, downgrading or claiming a pass. A hosted workflow definition or queued run is not evidence. Track its actual commit, job results and limitations before accepting qualification. No release or production use until the relevant gates pass and the owner authorizes publication.

Stage, commit and push each verified coherent stage to origin/main under the owner's explicit 2026-12-11 authorization. Verify the remote head and never force-push. Releases, deployments, system dependency installation and real-money transactions require separate authorization. Do not create parallel work or claim evidence not collected. If session/tool/time limits intervene, persist exact recovery point and continue only in a new authorized turn.

Initial working directory on development host: /opt/genyleap/onchain-base-sdk (environment-local; do not put private endpoint credentials in source).
