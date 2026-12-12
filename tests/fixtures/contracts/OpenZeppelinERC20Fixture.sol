// SPDX-License-Identifier: MIT
pragma solidity 0.8.30;

import {ERC20} from "@openzeppelin/contracts/token/ERC20/ERC20.sol";

/// @dev Deterministic fixture around the independent ERC-20 implementation.
contract OpenZeppelinERC20Fixture is ERC20 {
    constructor() ERC20("Base OZ Token", "BOT") {
        _mint(msg.sender, 1000);
    }
}
