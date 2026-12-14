# ADR-0190: Enforce OpenSSL 3.5 minimum across network surfaces

- Date: 2026-12-14
- Base: 63f3e0684a3b8736c5017fd58fe4f657667e7128
- Engineering authority: efea260e0e1412bf476f5b90ec66551ec159e6af
- Status: Owner-required minimum implemented; affected Linux and installed
  version qualification passed. Production patch/provenance gates open.

## Decision

The owner explicitly requires OpenSSL >= 3.5 at every OpenSSL-dependent
surface. Replace the previous exact 3.0.13 selection with a minimum 3.5
requirement in root CMake, installed package discovery, the standalone
network probe and optional Crypto/Keccak probe. Keep explicit SDK Boost
and OpenSSL prefix selection and real-path checks. Do not introduce an
OpenSSL dependency into provider-neutral or unrelated modules.

HTTPS (including generic Http adapter) and WSS (one-shot and persistent)
compile against headers meeting the version floor. Their existing factory
validation rejects a loaded libcrypto version below 3.5 before TLS context
creation, using the existing TrustConfiguration error and preserving the
public API, TLS verification and lifecycle. The version check does not
authenticate the runtime binaries or establish the independently resolved
libssl file identity. Keep provider probes subject to the same floor.
The current release candidate remains OpenSSL 3.5.10, not a blanket
approval of older patches. No host package replacement, global loader
configuration, automatic dependency provisioning or fallback.

The server already had /opt/openssl-3.5.9. Use that explicitly as a
development candidate; the current system OpenSSL 3.0.13 is no longer
an acceptable SDK network configuration. The local 3.5.9 installation
does not establish release patch status, independent provenance or
a default public CA store. The installed factory smoke takes an
explicit existing local CA bundle and performs no network I/O.

## Executed evidence

V3 dependency/build contract and runtime behavior. Reused Clang 23.1.6
Debug build/p02-rpc with RPC/HTTPS/WSS/Keccak enabled. Reconfigured with
ONCHAIN_ENABLE_EXPERIMENTAL_WSS=ON, explicit
ONCHAIN_HTTPS_OPENSSL_PREFIX=/opt/openssl-3.5.9 and matching OPENSSL_INCLUDE_DIR,
OPENSSL_SSL_LIBRARY and OPENSSL_CRYPTO_LIBRARY to replace stale cache
paths. Built onchain_https_tests and onchain_wss_tests; CTest
`-R '^(https|wss)[.]' --output-on-failure --no-tests=error`
PASS 20/20 (9.59 s); session 6b9c6a75-18c9-4d17-b99e-52bdd37b1190
exit 0 (121.928 s). Lexical architecture and compiler scanner checks of
both affected modules and both consumer targets passed. No other RPC,
ReadHttps, x402 or settlement scenarios were claimed freshly executed.

Existing GCC 16.2 Debug -g0 RPC/HTTPS production build was reconfigured
with WSS on and the same explicit OpenSSL prefix/cache paths;
full enabled library build and project-local installation passed,
session 1cc09327-58d8-412a-b799-b3a7dcd196ef exit 0 (135.057 s).
BUILD_TESTING=OFF for production tree. The standalone GCC
tests/consumer/network-version project configured against that installed
SDK with approved GCC runtime RPATH, explicit Boost/OpenSSL prefixes
and /etc/ssl/certs/ca-certificates.crt. Build 19/19; CTest
installed.network.version PASS 1/1 (0.11 s); session
2e3ffa09-092d-4479-a93a-cad0fb55ce5f exit 0 (44.687 s). All four
factories succeeded without network calls. Output:
Headers: OpenSSL 3.5.9 29 Sep 2026; loaded crypto runtime:
OpenSSL 3.5.9 29 Sep 2026. This confirms header/libcrypto version, not
source-to-binary or separately resolved libssl provenance.

Fresh negative source configure rejected /usr 3.0.13 for both
HTTPS and WSS. The durable script executed four source/import
rejections with the current installed package:
```sh
python3 tests/openssl_floor_negative.py \
  --sdk-prefix build/p09-gcc16-p08-prefix --boost-prefix /usr \
  --old-openssl-prefix /usr --compiler /usr/bin/clang++-23 \
  --work build/p02-rpc
```
PASS 4/4, including installed explicit version-floor diagnostics.
The standalone OpenSSL Crypto probe configured in a fresh build tree
against 3.5.9; KECCAK-256 empty/abc vectors PASS. The probe also
executed its existing host secp diagnostic; this is not new SDK
secp candidate qualification. The standalone network probe source
was updated but not rebuilt separately.

Refreshed current installed inventory: 188 files, 55 SDK targets,
five declared external CMake requirements; SHA-256
cc6c175947de004166585aeafa4596ed6af538b895d927f5263fd29280a704df.
Generated explicitly incomplete CycloneDX 1.6 BOM with observed
OpenSSL 3.5.9 labels and unchanged Boost 1.83.0, pinned official 1.6.2
schema PASS; SHA-256
01d8744a39a79ff1e516e1980e17098c95ba1e1ed49488639d2fad3668488b07.
Local ignored artifacts build/p10-install-inventory-openssl35.json and
build/p10-install-bom-openssl35.json, no release artifact or signature.

Pinned formatting and knowledge contract, affected compiler scans
and diff check passed. Full manual authority audit, fresh complete SDK
regression, sanitizer/leak evidence, non-Linux, complete runtime graph,
public service TLS under the new prefix, OpenSSL 3.5.10 security/provenance
and all other release gates NOT VERIFIED. No new production credentials,
system mutations, GitHub Actions or publication.
