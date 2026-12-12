# Installed Base Sepolia GasPriceOracle smoke

The default offline test prepares a synthetic unsigned type-2 transaction and validates header parsing and oracle binding. Explicitly opt in with ONCHAIN_RUN_LIVE_SEPOLIA=ON to use the public Base Sepolia HTTPS endpoint. The fixture checks chain 84532, obtains a provider-reported finalized block, then performs the three typed oracle reads and a repeated L1 fee read at the same hash. Each session checks chain and height/hash again. The selected Isthmus capability profile is an explicit test assumption, not inferred fork activation. If a method is unavailable or the provider refuses EIP-1898, the test fails without fallback.

The transaction is never signed or sent. No accounts, keys, funds, credentials or public writes. Fee composition uses an illustrative 1 gwei execution price and 21000 gas, not a live execution estimate or total quote. The size-based result is not a guaranteed cap. The test does not independently verify provider truth or finality.

Configure with an installed RPC/HTTPS-enabled SDK and explicit Boost/OpenSSL prefixes; use ctest --test-dir <build> --output-on-failure, and ctest --test-dir <build> -R live --verbose to record observations. Live tests remain disabled by default.
