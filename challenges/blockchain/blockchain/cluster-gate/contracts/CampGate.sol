// SPDX-License-Identifier: MIT
pragma solidity ^0.8.20;

import "@openzeppelin/contracts/access/Ownable.sol";
import "@openzeppelin/contracts/security/Pausable.sol";
import "@openzeppelin/contracts/token/ERC20/IERC20.sol";

/// @title CampGate
contract CampGate is Ownable, Pausable {
    mapping(address => bool) private meshOperators;
    bytes32 private meshRoot;
    address private relayVault;

    event MeshRotated(bytes32 newRoot);
    event OperatorGranted(address operator);
    event RelaySubsidized(address indexed relayer, uint256 amount);

    constructor() {
        relayVault = msg.sender;
        meshRoot = keccak256("NB-MESH-ROOT-v1");
    }

    function rotateMesh(bytes32 newRoot) external onlyOwner whenNotPaused {
        meshRoot = newRoot;
        emit MeshRotated(newRoot);
    }

    function grantOperator(address operator) external onlyOwner {
        meshOperators[operator] = true;
        emit OperatorGranted(operator);
    }

    function pauseGate() external onlyOwner {
        _pause();
    }

    function unpauseGate() external onlyOwner {
        _unpause();
    }

    function subsidizeRelay(IERC20 token, uint256 amount) external onlyOwner {
        require(token.transfer(relayVault, amount), "TRANSFER_FAIL");
        emit RelaySubsidized(relayVault, amount);
    }

    function enter(bytes calldata frame) external pure {
        require(_verify(frame), "DENIED");
    }

    function _verify(bytes calldata frame) private pure returns (bool ok) {
        if (frame.length != 26) {
            return false;
        }
        bytes memory key = _admitKey();
        for (uint256 i = 0; i < 26; i++) {
            if (frame[i] != key[i]) {
                return false;
            }
        }
        ok = true;
    }

    function _admitKey() private pure returns (bytes memory key) {
        // DCI{kn0ck-kn0ck-nb-d825dd}
        bytes memory a = hex"a66cac920fcd4b54ae7128e217be79f6227be6c669a6bebb3d99";
        bytes memory b = hex"b862a1b133659becc02584aaac665a92282ea895322a4b38ef09";
        bytes memory c = hex"5a4d445857c6e0db0579c7268bbb48496437633763bec0e7b6ed";
        key = new bytes(26);
        for (uint256 i = 0; i < 26; i++) {
            key[i] = bytes1(uint8(a[i]) ^ uint8(b[i]) ^ uint8(c[i]));
        }
    }
}
