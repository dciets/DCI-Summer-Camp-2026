import { Contract, Signer, hexlify } from "ethers";
import { ethers } from "hardhat";
import hre from "hardhat";

export const MESH_KEY = Buffer.from("NB-MESH-KEY-0x42", "utf8");

export interface PublicSecretDeployment {
  deployer: string;
  addresses: { campVault: string };
  contract: Contract;
}

export async function deployPublicSecret(
  signer: Signer,
): Promise<PublicSecretDeployment> {
  const deployer = await signer.getAddress();

  const factory = await hre.ethers.getContractFactory("CampVault", signer);
  const vault = await factory.deploy(hexlify(MESH_KEY));
  await vault.waitForDeployment();

  return {
    deployer,
    addresses: { campVault: await vault.getAddress() },
    contract: vault,
  };
}

if (require.main === module) {
  ethers
    .getSigners()
    .then(async ([signer]) => {
      const result = await deployPublicSecret(signer);
      console.log("=== Public Secret deployment ===");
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
