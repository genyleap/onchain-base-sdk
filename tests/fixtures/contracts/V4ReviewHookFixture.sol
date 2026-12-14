// SPDX-License-Identifier: MIT
pragma solidity 0.8.30;

/// @dev Test-only hook with no token movement, fee override or returned delta.
/// Install only on the isolated reference EVM at exact permission addresses.
contract V4ReviewHookFixture {
    struct PoolKey {
        address currency0;
        address currency1;
        uint24 fee;
        int24 tickSpacing;
        address hooks;
    }

    struct SwapParams {
        bool zeroForOne;
        int256 amountSpecified;
        uint160 sqrtPriceLimitX96;
    }

    struct ModifyLiquidityParams {
        int24 tickLower;
        int24 tickUpper;
        int256 liquidityDelta;
        bytes32 salt;
    }

    address private constant manager = address(bytes20(hex"498581ff718922c3f8e6a244956af099b2652b2b"));
    uint256 public swapCount;
    uint256 public addCount;
    uint256 public removeCount;

    function beforeSwap(address, PoolKey calldata, SwapParams calldata, bytes calldata hookData)
        external returns (bytes4, int256, uint24)
    {
        require(msg.sender == manager && hookData.length == 0);
        ++swapCount;
        return (this.beforeSwap.selector, 0, 0);
    }

    function beforeAddLiquidity(address, PoolKey calldata, ModifyLiquidityParams calldata params,
        bytes calldata hookData) external returns (bytes4)
    {
        require(msg.sender == manager && hookData.length == 0 && params.liquidityDelta > 0);
        ++addCount;
        return this.beforeAddLiquidity.selector;
    }

    function beforeRemoveLiquidity(address, PoolKey calldata, ModifyLiquidityParams calldata params,
        bytes calldata hookData) external returns (bytes4)
    {
        require(msg.sender == manager && hookData.length == 0 && params.liquidityDelta <= 0);
        ++removeCount;
        return this.beforeRemoveLiquidity.selector;
    }
}
