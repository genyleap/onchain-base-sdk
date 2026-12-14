# ADR-0205 — Reference DeFi exchange and lending call profiles

Status: implemented initial E05 increment; expanded owner-approved scope remains open.

Reference ABI sources observed 2026-12-14:
- Uniswap/v2-periphery commit ed24991304291297c3b4a52818d02f46a17aa9a2,
  contracts/interfaces/IUniswapV2Router01.sol blob
  46199676662a0910779fd890197af7e45df1f749.
- aave/aave-v3-core commit 782f51917056a53a2c228701058a6c3fb233684a,
  contracts/interfaces/IPool.sol blob ef306e737f93a6ae9a4e54fb2ed3684aee35b64f.

These are explicit reference ABI profiles, not proof of any current Base
deployment, router implementation or supported reserve.

Decision: add a default Defi component under the EVM contract layer with
separate uniswap_v2 and aave_v3 namespaces. Reuse existing Core, Contract,
Abi and private AbiAggregate rather than new encoding or provider libraries.
V2 includes getAmountsOut, exact-input ERC20 swap, add and remove liquidity.
Require 2–5 distinct nonzero path tokens, positive input/output minima,
desired liquidity quantities at least their minima, positive LP units and
a caller-observed Unix-second deadline strictly in the future. Quotes
require canonical array layout, exact path length and matching initial
quantity. Quote observations are not execution guarantees.

V3 lending includes exact supply/withdrawal, variable-rate borrow and
repayment (mode 2), and getUserAccountData. Referral code is uint16,
quantities are exact UInt256 and max-uint256 amounts are rejected by local
policy, including on calls where max is not a protocol sentinel. Preserve
protocol-defined base units, basis-point thresholds and 1e18-scaled health
factor, including the no-debt maximum observation. Require threshold <=
10000 bps and LTV <= threshold. No floating-point arithmetic, derived
prices, collateral advice or inferred solvency.

All call plans are passive and require zero native value. Caller authenticates
contract version, chain, token pairing, reserves, recipient, allowances,
observed block/time and economic limits. No permit, automatic allowance,
signing, dispatch, simulation or approval authority. No native token,
fee-on-transfer, cyclic path, rebasing or stable-rate borrowing profile.

Owner scope update 2026-12-14: Uniswap V3 and V4 are mandatory, not optional
future enhancements. Preserve separate version-specific interfaces and
acceptance gates; do not close E05 with V2 alone. V3 must cover version-bound
router swaps/quotes, fee tiers and packed path, concentrated liquidity NFT
position operations, signed ticks and uint160/uint128 boundaries. V4 must
cover explicit PoolKey and pool identity, supported fee/tick-spacing/hook
policy, version-bound router action encoding and settlement, position
liquidity actions and bounded Permit2 integration with explicit approval.
Native currency and unsupported hook behavior must be explicit; no generic
opaque arbitrary command escape hatch as a substitute for typed support.

Initial reference discovery for the next increments (not yet implemented):
Uniswap/v3-periphery commit 24ccf014fe7f81d74a14c1689d6fdf123f280e45,
ISwapRouter.sol blob 35806a2a41323d3cd5c24b4ba1251bb2aa5f72ff,
INonfungiblePositionManager.sol blob 10a40e9df6613a5a6039068bc34b0ac01d73b8fa;
Uniswap/v4-periphery commit 109d583e0dd20a8787e279837e1f00ffb813ce6b,
IV4Router.sol blob 328248c430f215715eeda448abf9e97a1371e749,
Actions.sol blob 874dee2cc0fcc5463cd23d3362b414b219dbc18d,
IPositionManager.sol blob 4e18c4c2c425a6e6ee318a23bc37747621777b64.
The selected V4 deployment's router, core, periphery and Permit2 revisions
must be mutually compatible; main-branch ABI discovery does not qualify
a deployed release.

Evidence: independent selectors via existing host libnettle Keccak
permutation with Ethereum padding and empty digest self-check; independent
byte fixtures for nine function selectors and canonical parameter layouts.
No libnettle SDK linkage. See VERIFICATION.md.

Remaining E05: V3/V4 as above, block-bound observations and economic review/
approval, isolated reference execution and authenticated deployment evidence.
