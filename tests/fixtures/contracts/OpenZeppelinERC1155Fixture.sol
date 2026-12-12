// SPDX-License-Identifier: MIT
pragma solidity 0.8.30;

import {ERC1155} from "@openzeppelin/contracts/token/ERC1155/ERC1155.sol";

/// @dev Thin fixture around the independently maintained OpenZeppelin ERC-1155 implementation.
contract OpenZeppelinERC1155Fixture is ERC1155 {
    constructor() ERC1155("ipfs://oz/{id}.json") {
        _mint(msg.sender, 1, 100, "");
        _mint(msg.sender, 2, 200, "");
    }
}
