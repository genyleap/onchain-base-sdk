# Installed Base Sepolia receipt smoke

Offline by default. Enable ONCHAIN_RUN_LIVE_SEPOLIA=ON explicitly for the public read-only TLS endpoint sepolia.base.org. Verify chain 84532, capture one provider-reported finalized block, select the first type-2 transaction within eight indices, decode its receipt and recheck its block identity by number. A block without a qualifying transaction fails the live fixture; no unbounded search. The execution-plus-L1 subtotal excludes any operator fee; zero used in the subtotal arithmetic is not an observed operator fee. No inference of fork activation or total charge.

Configure against the installed RPC/HTTPS SDK with explicit Boost/OpenSSL prefixes. Run ctest --test-dir <build> --verbose. No signing, keys, public writes or independently verified consensus proof.
