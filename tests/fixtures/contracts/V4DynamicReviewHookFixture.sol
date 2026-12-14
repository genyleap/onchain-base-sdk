// SPDX-License-Identifier: MIT
pragma solidity 0.8.30;

// Test-only, installed exclusively in the network-disabled reference EVM.
struct DynamicPoolKey {
    address currency0;
    address currency1;
    uint24 fee;
    int24 tickSpacing;
    address hooks;
}
interface FixturePoolManager {
    function updateDynamicLPFee(DynamicPoolKey calldata key, uint24 fee) external;
}
contract V4DynamicReviewHookFixture {
    struct SwapParams {
        bool zeroForOne;
        int256 amountSpecified;
        uint160 sqrtPriceLimitX96;
    }
    address private constant manager = address(bytes20(hex"498581ff718922c3f8e6a244956af099b2652b2b"));
    uint256 public swapCount;

    function configure(DynamicPoolKey calldata key) external {
        require(key.hooks == address(this) && key.fee == 0x800000);
        FixturePoolManager(manager).updateDynamicLPFee(key, 300);
    }
    function beforeSwap(address, DynamicPoolKey calldata, SwapParams calldata, bytes calldata hookData)
        external returns (bytes4, int256, uint24)
    {
        require(msg.sender == manager && hookData.length == 0);
        ++swapCount;
        // A fixed 500 ppm override, distinct from the observed cached 300 ppm.
        return (this.beforeSwap.selector, 0, 0x400000 | 500);
    }
}
