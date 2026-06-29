import { Contract, Signer } from "ethers";
import { ethers } from "hardhat";
import hre from "hardhat";

export interface ClusterGateDeployment {
  deployer: string;
  addresses: { campGate: string };
  contract: Contract;
}

export async function deployClusterGate(
  signer: Signer,
): Promise<ClusterGateDeployment> {
  const deployer = await signer.getAddress();
  const factory = await hre.ethers.getContractFactory("CampGate", signer);
  const gate = await factory.deploy();
  await gate.waitForDeployment();

  return {
    deployer,
    addresses: { campGate: await gate.getAddress() },
    contract: gate,
  };
}

if (require.main === module) {
  ethers
    .getSigners()
    .then(async ([signer]) => {
      const result = await deployClusterGate(signer);
      console.log("=== Cluster Gate deployment ===");
      console.log("Deployer:", result.deployer);
      for (const [key, value] of Object.entries(result.addresses)) {
        console.log(`${key}:`, value);
      }
    })
    .catch((error) => {
      console.error(error);
      process.exitCode = 1;
    });
}
