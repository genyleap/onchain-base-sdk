# ADR-0192: Reconcile actual OpenSSL imported targets with explicit selection

- Date: 2026-12-14
- Base: f8c11dbc3acf6272d7eff5222e853b84886fbf83
- Engineering authority: efea260e0e1412bf476f5b90ec66551ec159e6af
- Status: Source and installed configuration regression PASS; broader platform and binary provenance remain open.

## Decision

CMake 4.5 FindOpenSSL retains an existing OpenSSL::SSL or OpenSSL::Crypto
target rather than replacing it after a subsequent discovery. Checking only
the discovered version and path variables does not ensure that the targets
used by the SDK link against the same selection. The existing SDK requires
OpenSSL >= 3.5 and explicit provider selection.

Use a single project-owned CMake validation function, installed alongside
the SDK package configuration and called at the source and package-import
boundaries. Require the normal MODULE-mode concrete imported library
targets, matching canonical include directories and concrete imported
library locations (including declared/build configurations) belonging to
the discovered library set within the selected prefix. Handle the
FindOpenSSL optimized/debug library-list convention conservatively.
Reject inconsistent targets with a causal diagnostic. Do not mutate
consumer targets, accept unknown wrappers, select a second provider, or
modify loader configuration. The existing version floor, compile/runtime
checks and TLS behavior remain unchanged. This is consistency of the
observed CMake selection, not authentication of third-party binaries or
proof of runtime resolution. Non-Linux configurations are not qualified
by the Linux evidence.

## Verification

Reconfigured the existing GCC 16.2 RPC/HTTPS/WSS tree using the approved
local OpenSSL 3.5.9 selection and refreshed its project-local installation
with the new package configuration and helper. No C++ source, archive
rebuild or dependency change in this increment. Added a configure-only
Linux regression using explicit old/new installed providers and parent
project discovery. Matching existing targets succeeded at source and
installed boundaries; mismatched existing targets were rejected at both
boundaries. PASS 4/4. The retained OpenSSL floor negative regression
PASS 4/4. Both executed in session 6fd57e90-6965-488e-8819-619396782b31,
exit 0 (19.295 s). No old provider executed or network activity required.

Refreshed exact install inventory: 189 files, 55 exported targets, five
declared external links; SHA-256
6e53e3eaadfa75ac4224e426f636c08f5ed870daad2e77bdef634b2227adff90.
Incomplete CycloneDX 1.6 BOM against the current inventory and existing
observed version labels, SHA-256
99c30ef88565d0d6a0e5bf294b81a97e8f3f6d0facfc35c6f4f84ad82becbcd8;
pinned CycloneDX 1.6.2 schema PASS. Ignored local artifacts, not release
artifacts. Diff check PASS. No fresh functional regression, external
audit, leak-enabled, platform, runtime libssl identity or 3.5.10
qualification claimed. No hosted CI or production changes.
