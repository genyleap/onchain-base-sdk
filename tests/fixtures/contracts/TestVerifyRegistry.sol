// SPDX-License-Identifier: MIT
pragma solidity 0.8.30;

// Synthetic ABI oracle only. This is not an attestation verifier or production registry.
contract TestVerifyRegistry {
    function isValidVerification(
        address consumer,
        address wallet,
        bytes32 identityHash,
        uint40 expiration,
        bytes calldata signature
    ) external pure returns (bool) {
        return consumer == address(0x33) &&
            wallet == address(0x44) &&
            identityHash == bytes32(uint256(5)) &&
            expiration == 1709165450 &&
            signature.length == 65 &&
            bytes32(signature[0:32]) == bytes32(uint256(1)) &&
            bytes32(signature[32:64]) == bytes32(uint256(1)) &&
            signature[64] == bytes1(uint8(27));
    }
}
