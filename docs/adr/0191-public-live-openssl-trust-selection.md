# ADR-0191: Explicit CA bundle selection for public live qualification

- Date: 2026-12-14
- Base: 4225914dd5fe09fec745f68dff188c34bc91fcbb
- Engineering authority: efea260e0e1412bf476f5b90ec66551ec159e6af
- Status: Installed public Earn API/RPC path passed with OpenSSL 3.5.9; other live consumers wired, not re-executed.

## Decision

The independently installed /opt/openssl-3.5.9 has an empty ssl/certs
directory and no ssl/cert.pem in its observed prefix. Its default trust
paths cannot be assumed to match the distribution provider. Preserve
the existing TLS peer/hostname validation and explicit provider prefix.
Do not modify global trust, loader, OpenSSL installation or SDK network
behavior. Add an optional ONCHAIN_LIVE_CA_FILE CMake cache path to the
ten standalone projects registering opt-in public tests with the live
label. A shared CMake helper resolves and checks the path and sets
SSL_CERT_FILE only in those CTest process environments. Omission
preserves provider defaults; no automatic trust selection. This is a
default trust-file override, not exclusive trust, trust-directory
override or certificate pinning. The operator independently selects
the CA bundle. Production callers can use existing endpoint/origin
caFile fields instead.

## Evidence

Reconfigured existing GCC 16.2 standalone public-catalogs consumer
against the installed RPC/HTTPS/WSS package from ADR-0190, explicit
/opt/openssl-3.5.9 matching include/SSL/Crypto paths and
ONCHAIN_LIVE_CA_FILE=/etc/ssl/certs/ca-certificates.crt.
CTest listing confirmed the selected SSL_CERT_FILE in the live test
environment. Built public_earn_vault_smoke (24/24 final steps).
Session 68db4845-43a2-476f-bec1-8b2c407a7e06 exit 0 (30.961 s).
Targeted public-catalog.earn-queue-comparison PASS 1/1 (2.38 s),
using the existing independent Clearstar cbXRP policy. Public HTTPS
GET and Base Mainnet read-only RPC under the new provider selection;
provider-reported finalized block 70273071, hash
0xac5c8f42baa37d3f8520376d05bb19fb5d3ea78631f06749f9ec3427eb835c75.
Both pause flags false, lag 259200 seconds, three comparisons equal.
No shared API block anchor or independent consensus/provenance inferred.

The remaining nine CMake consumer projects include the same helper;
their live runs are not repeated in this increment. No fresh SDK
production build, dependency change, full regression, other-platform
or LeakSanitizer qualification. No change to the 3.5 minimum or
unqualified 3.5.10 release candidate. No hosted CI, credentials,
transactions or release. Diff check passed. Current disk free 2.9 GiB.
