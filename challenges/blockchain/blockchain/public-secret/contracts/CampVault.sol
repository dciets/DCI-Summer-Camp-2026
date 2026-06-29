// SPDX-License-Identifier: MIT
pragma solidity ^0.8.20;

/// @title CampVault
contract CampVault {
    address public operator;
    uint256 public revision;

    bytes32 private keyCommitment;

    bytes32 private intel0 = "NB-OPS:MILITARY-SUBLEVEL-7G";
    bytes32 private intel1 = "CLAUDE-GPT:STATUS-CAPTURED";
    bytes32 private intel2 = "PERIMETER:CABIN-BLOCKS-LOCKED";
    bytes32 private intel3 = "TYPE:ENCRYPTED-CLUSTER-BULLETIN";
    // AES-128-ECB ciphertext of the flag.
    bytes32 private payload =
        0x6308d7748ce2401ff8de68e492e7bc25fe48ae5f61b628ac7ec9098f59e1d401;
    bytes32 private intel4 = "MESH-FREQ:CHANNEL-7-NOMINAL";

    constructor(bytes16 meshKey) {
        operator = msg.sender;
        revision = 1;
        keyCommitment = keccak256(abi.encodePacked(meshKey));
    }

    function vaultTag() external pure returns (string memory) {
        return "NB-VAULT-v2";
    }
}
