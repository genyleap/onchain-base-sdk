// SPDX-License-Identifier: MIT
pragma solidity 0.8.30;

// Synthetic read-only fixtures, not deployed ENS implementations.
contract TestBasenamesRegistry {
    function resolver(bytes32 node) external pure returns (address) {
        if (node == 0xdc698cb1f4850635d707de2013a4a7112231de1ff882cbbae68f9b43a0d7abe3)
            return address(0x1002);
        if (node == 0xe06c8e1e2a09e9ecb62da148d74471b08dfd54eaa6e2c416d0f8f59135fca1af)
            return address(0x1003);
        return address(0);
    }
}

contract TestBasenamesReverse {
    function name(bytes32 node) external pure returns (string memory) {
        if (node == 0xdc698cb1f4850635d707de2013a4a7112231de1ff882cbbae68f9b43a0d7abe3)
            return "fixture.basetest.eth";
        return "";
    }
}

contract TestStandaloneReverseRegistrar {
    function nameForAddr(address account) external pure returns (string memory) {
        if (account == address(0x33) || account == address(0x34))
            return "fixture.basetest.eth";
        return "";
    }
}

contract TestBasenamesForward {
    function addr(bytes32 node, uint256 coinType) external pure returns (bytes memory) {
        if (node == 0xe06c8e1e2a09e9ecb62da148d74471b08dfd54eaa6e2c416d0f8f59135fca1af
            && coinType == 0x80014a34)
            return abi.encodePacked(address(0x33));
        return "";
    }
}
