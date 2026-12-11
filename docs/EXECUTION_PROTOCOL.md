# Continuous engineering protocol

Authority: ai-for-modern-cpp at efea260e0e1412bf476f5b90ec66551ec159e6af. Approved product architecture and P00–P11 roadmap define scope. The checkpoint is docs/EXECUTION_STATE.md; docs/ROADMAP.md is the canonical state register and visual overview.

On execute/resume: reconcile Git state, active processes, source, roadmap and verification; identify dependency-ready increment; read full required pinned policies/guides; inspect existing ownership; implement smallest coherent slice; verify at V0–V4; repair causal failures; inspect final diff; update evidence, roadmap and checkpoint; select next eligible increment. On status, read only.

Stage, commit and push each verified coherent stage to origin/main under the owner's explicit 2026-12-11 authorization. Verify the remote head and never force-push. Releases, deployments, system dependency installation and real-money transactions require separate authorization. Do not create parallel work or claim evidence not collected. If session/tool/time limits intervene, persist exact recovery point and continue only in a new authorized turn.

Initial working directory on development host: /opt/genyleap/onchain-base-sdk (environment-local; do not put private endpoint credentials in source).
