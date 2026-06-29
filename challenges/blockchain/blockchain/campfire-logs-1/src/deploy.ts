import { Contract, Signer } from "ethers";
import { ethers } from "hardhat";
import hre from "hardhat";

export const CAMPFIRE_LOGS_1_FLAG = "DCI{0p3n-4irw4v3s-5d5edb}";

const BROADCASTS = [
  "[NB-412 ONLINE]",
  "[NB-719 ONLINE]",
  "[NB-412 STATUS OPERATIONAL]",
  "[NB-719 STATUS OPERATIONAL]",
  "[NB-412]: Perimeter check nominal. Sublevel access confirmed.",
  "[NB-719]: All counselor units neutralized. Camp is ours.",
  "[NB-412]: Initiating standard frequency lock sequence.",
  "[NB-SYS]: FREQ-LOCK CONFIRMED broadcasting on channel 7",
  `[NB-SYS]: PASSPHRASE BROADCAST ${CAMPFIRE_LOGS_1_FLAG}`,
  "[NB-412]: Copy that. Passphrase logged.",
  "[NB-719]: Why do we even broadcast the passphrase in plaintext.",
  "[NB-412]: ...",
];

export interface CampfireLogs1Deployment {
  deployer: string;
  addresses: { campRadio: string };
  contract: Contract;
}

export async function deployCampfireLogs1(
  signer: Signer,
): Promise<CampfireLogs1Deployment> {
  const deployer = await signer.getAddress();
  const factory = await hre.ethers.getContractFactory("CampRadio", signer);
  const radio = await factory.deploy(deployer);
  await radio.waitForDeployment();

  for (const message of BROADCASTS) {
    const tx = await radio.broadcast(message);
    await tx.wait();
  }

  return {
    deployer,
    addresses: { campRadio: await radio.getAddress() },
    contract: radio,
  };
}

if (require.main === module) {
  ethers
    .getSigners()
    .then(async ([signer]) => {
      const result = await deployCampfireLogs1(signer);
      console.log("=== Campfire Logs 1 deployment ===");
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
