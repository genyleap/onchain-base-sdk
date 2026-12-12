// SPDX-License-Identifier: MIT
pragma solidity 0.8.30;

import {ERC721} from "@openzeppelin/contracts/token/ERC721/ERC721.sol";

/// @dev Thin fixture around the independently maintained OpenZeppelin ERC-721 implementation.
contract OpenZeppelinERC721Fixture is ERC721 {
    constructor() ERC721("Base OZ NFT", "BOZ") {
        _safeMint(msg.sender, 1);
    }

    function _baseURI() internal pure override returns (string memory) {
        return "ipfs://oz/";
    }
}
