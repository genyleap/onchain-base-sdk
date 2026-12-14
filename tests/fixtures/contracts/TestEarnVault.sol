// SPDX-License-Identifier: MIT
pragma solidity 0.8.30;

// Synthetic read-only fixture; not a complete ERC-20 or ERC-4626 implementation.
contract TestEarnAsset {
    function decimals() external pure returns (uint8) {
        return 6;
    }
}

contract TestEarnVault {
    function asset() external pure returns (address) {
        return address(0x1001);
    }

    function decimals() external pure returns (uint8) {
        return 18;
    }

    function totalAssets() external pure returns (uint256) {
        return 1000061;
    }

    function totalSupply() external pure returns (uint256) {
        return 1e18;
    }

    function balanceOf(address owner) external pure returns (uint256) {
        return owner == address(0x33) ? 5e17 : 0;
    }

    function convertToAssets(uint256 shares) external pure returns (uint256) {
        require(shares <= 1e18, "fixture range");
        return shares * 1000061 / 1e18;
    }
}
