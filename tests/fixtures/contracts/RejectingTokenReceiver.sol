// SPDX-License-Identifier: MIT
pragma solidity 0.8.30;

interface IERC721ReceiverRejectFixture {
    function onERC721Received(
        address operator,
        address from,
        uint256 tokenId,
        bytes calldata data
    ) external returns (bytes4);
}

interface IERC1155ReceiverRejectFixture {
    function onERC1155Received(
        address operator,
        address from,
        uint256 tokenId,
        uint256 amount,
        bytes calldata data
    ) external returns (bytes4);

    function onERC1155BatchReceived(
        address operator,
        address from,
        uint256[] calldata tokenIds,
        uint256[] calldata amounts,
        bytes calldata data
    ) external returns (bytes4);
}

/// @dev Deliberately returns invalid receiver selectors to exercise rollback.
contract RejectingTokenReceiver is IERC721ReceiverRejectFixture, IERC1155ReceiverRejectFixture {
    function onERC721Received(address, address, uint256, bytes calldata)
        external
        pure
        returns (bytes4)
    {
        return 0xffffffff;
    }

    function onERC1155Received(address, address, uint256, uint256, bytes calldata)
        external
        pure
        returns (bytes4)
    {
        return 0xffffffff;
    }

    function onERC1155BatchReceived(
        address,
        address,
        uint256[] calldata,
        uint256[] calldata,
        bytes calldata
    ) external pure returns (bytes4) {
        return 0xffffffff;
    }

    function supportsInterface(bytes4) external pure returns (bool) {
        return false;
    }
}
