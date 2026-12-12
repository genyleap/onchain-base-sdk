// SPDX-License-Identifier: MIT
pragma solidity 0.8.30;

/// @dev Small deterministic ERC-1155 semantic fixture; not a production token.
contract TestERC1155 {
    mapping(uint256 tokenId => mapping(address account => uint256 amount)) private _balances;
    mapping(address owner => mapping(address operator => bool approved)) private _operatorApprovals;
    string private _baseURI = "ipfs://items/{id}.json";

    constructor() {
        _mint(msg.sender, 1, 100);
        _mint(msg.sender, 2, 200);
    }

    function balanceOf(address account, uint256 tokenId) external view returns (uint256) {
        require(account != address(0), "zero account");
        return _balances[tokenId][account];
    }

    function balanceOfBatch(address[] calldata accounts, uint256[] calldata tokenIds)
        external
        view
        returns (uint256[] memory values)
    {
        require(accounts.length == tokenIds.length, "length mismatch");
        values = new uint256[](accounts.length);
        for (uint256 index; index < accounts.length; ++index) {
            require(accounts[index] != address(0), "zero account");
            values[index] = _balances[tokenIds[index]][accounts[index]];
        }
    }

    function setApprovalForAll(address operator, bool approved) external {
        require(operator != msg.sender, "self approval");
        _operatorApprovals[msg.sender][operator] = approved;
    }

    function isApprovedForAll(address account, address operator) external view returns (bool) {
        return _operatorApprovals[account][operator];
    }

    function safeTransferFrom(
        address from,
        address to,
        uint256 tokenId,
        uint256 amount,
        bytes calldata
    ) external {
        require(
            msg.sender == from || _operatorApprovals[from][msg.sender],
            "not authorized"
        );
        _safeTransfer(from, to, tokenId, amount);
    }

    function safeBatchTransferFrom(
        address from,
        address to,
        uint256[] calldata tokenIds,
        uint256[] calldata amounts,
        bytes calldata
    ) external {
        require(tokenIds.length == amounts.length, "length mismatch");
        require(
            msg.sender == from || _operatorApprovals[from][msg.sender],
            "not authorized"
        );
        for (uint256 index; index < tokenIds.length; ++index) {
            _safeTransfer(from, to, tokenIds[index], amounts[index]);
        }
    }

    function uri(uint256) external view returns (string memory) {
        return _baseURI;
    }

    function supportsInterface(bytes4 interfaceId) external pure returns (bool) {
        return
            interfaceId == 0xd9b67a26 ||
            interfaceId == 0x0e89341c ||
            interfaceId == 0x01ffc9a7;
    }

    function _mint(address to, uint256 tokenId, uint256 amount) private {
        require(to != address(0), "zero account");
        _balances[tokenId][to] += amount;
    }

    function _safeTransfer(address from, address to, uint256 tokenId, uint256 amount) private {
        require(from != address(0) && to != address(0), "zero account");
        uint256 balance = _balances[tokenId][from];
        require(balance >= amount, "insufficient balance");
        unchecked {
            _balances[tokenId][from] = balance - amount;
        }
        _balances[tokenId][to] += amount;
    }
}
