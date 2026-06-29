// SPDX-License-Identifier: MIT
pragma solidity ^0.8.20;

/// @title CampRadio
contract CampRadio {
    address public immutable operator;

    event Broadcast(
        address indexed sender,
        string message,
        uint256 indexed sequenceId
    );

    constructor(address _operator) {
        operator = _operator;
    }

    function broadcast(string calldata message) external {
        emit Broadcast(msg.sender, message, block.number);
    }
}
