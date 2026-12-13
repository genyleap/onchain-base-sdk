// SPDX-License-Identifier: MIT
pragma solidity 0.8.30;

/// @dev Historical synthetic test oracle, not a deployable production token.
/// Fixed public expired vector; installed only in a network-disabled Cancun EVM.
contract TestX402Authorization {
    address public constant PAYER = 0xc681fe3625bD62461e1140977EF9e0030920af1a;
    address public constant RECIPIENT = address(0x22);
    mapping(address => uint256) public balanceOf;
    mapping(address => mapping(bytes32 => bool)) public authorizationState;
    bool private initialized;

    event Transfer(address indexed from, address indexed to, uint256 value);
    event AuthorizationUsed(address indexed authorizer, bytes32 indexed nonce);

    function initializeFixture() external {
        require(block.chainid == 84532 && address(this) == address(0x11));
        require(!initialized && block.timestamp < 970);
        initialized = true;
        balanceOf[PAYER] = 20000;
    }

    function DOMAIN_SEPARATOR() public view returns (bytes32) {
        return keccak256(abi.encode(
            keccak256("EIP712Domain(string name,string version,uint256 chainId,address verifyingContract)"),
            keccak256("Fixture Token"), keccak256("1"), block.chainid, address(this)
        ));
    }

    function executeFixture(uint256 amount, uint8 v) external {
        require(initialized && block.timestamp > 970 && block.timestamp < 1060);
        bytes32 nonce = bytes32(uint256(1));
        require(!authorizationState[PAYER][nonce]);
        bytes32 structure = keccak256(abi.encode(
            keccak256("TransferWithAuthorization(address from,address to,uint256 value,uint256 validAfter,uint256 validBefore,bytes32 nonce)"),
            PAYER, RECIPIENT, amount, uint256(970), uint256(1060), nonce
        ));
        bytes32 digest = keccak256(abi.encodePacked(hex"1901", DOMAIN_SEPARATOR(), structure));
        require(ecrecover(digest, v,
            hex"d6e25b5a43767b3a10e35174857d1e148df2eba402bc580ba14702c61fbeea55",
            hex"09a08b2ed31f9585f8269b09e01d934168756ec66bb8aab4f5b6704e452243a9") == PAYER);
        authorizationState[PAYER][nonce] = true;
        balanceOf[PAYER] -= amount;
        balanceOf[RECIPIENT] += amount;
        emit AuthorizationUsed(PAYER, nonce);
        emit Transfer(PAYER, RECIPIENT, amount);
    }
}
