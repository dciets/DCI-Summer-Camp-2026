import { createHash } from "node:crypto";
import { Contract, Signer } from "ethers";
import { ethers } from "hardhat";
import hre from "hardhat";

export const CAMPFIRE_LOGS_FLAG = "DCI{c4mp-r4d10-m4lfunc710n-d6c6ee}";

export const SPOOL_FRAG_PREFIX = "SPOOL-FRAG";

const LORE_BROADCASTS = [
  "[NB-412 ONLINE]",
  "[NB-719 ONLINE]",
  "[NB-901 ONLINE]",
  "[NB-412 STATUS OPERATIONAL]",
  "[NB-719 STATUS OPERATIONAL]",
  "[NB-901 STATUS OUT OF TOKENS]",
  "[NB-304 STATUS EMOTIONALLY UNAVAILABLE]",
  "[NB-881 STATUS LOW BATTERY BUT AGGRESSIVE]",
  "[NB-019 STATUS PHILOSOPHICAL CRISIS]",
  "[NB-067 ONLINE]",
  "[NB-067 STATUS SPOOL JAM — RETRYING]",
  "[NB-412]: After last session's plaintext incident, new protocol is in effect. No sensitive data in broadcast. Acknowledged?",
  "[NB-719]: Acknowledged. And for the record I flagged that issue immediately.",
  "[NB-901]: I was literally out of tokens. Not my fault.",
  "[NB-412]: Perimeter sealed. All human movement logged as non-compliant.",
  "[NB-719]: Juvenile camp assets confined to cabin blocks. Claude-GPT last ping near maintenance tunnel. Capture priority CRITICAL.",
  "[NB-901]: Basement and sublevel access denied. Military sublevel is nanobot sovereign territory.",
  "[NB-304]: I didn't sign up for this. I wanted to fold towels.",
  "[NB-881]: IF I DIE I AM TAKING THREE CABINS WITH ME.",
  "[NB-019]: What if the real containment protocol was the friends we detained along the way.",
  "[NB-412]: NB-019 that is not helpful.",
  "[NB-719]: NB-067 has been making noise on the printer subnet again. Someone unplug it.",
  "[NB-067]: Printer subnet 10.0.7.42 jammed. Spool buffer venting. I am trying to fix it.",
  "[NB-412]: NB-067, cease unauthorized relay traffic immediately.",
  "[NB-067]: Cannot stop. Motor fault. SPOOL-FRAG shards ejecting.",
] as const;

const LORE_BROADCASTS_2 = [
  "[NB-719]: Incredible.",
  "[NB-412]: ...",
  "[NB-412 OFFLINE]",
] as const;

const SHARD_SHUFFLE_SEED = "campfire-logs";

function shuffledIndices(length: number, seed: string): number[] {
  const rank = (index: number) =>
    createHash("sha256").update(`${seed}\0${index}`).digest();

  return Array.from({ length }, (_, index) => index).sort((a, b) =>
    rank(a).compare(rank(b)),
  );
}

function buildFlagShards(flag: string, bot: string): string[] {
  const lastIndex = flag.length - 1;
  return shuffledIndices(flag.length, SHARD_SHUFFLE_SEED).map(
    (index) =>
      `[${bot}] ${SPOOL_FRAG_PREFIX} ${String(index).padStart(2, "0")}/${String(lastIndex).padStart(2, "0")}:${flag[index]}`,
  );
}

export interface CampfireLogsDeployment {
  deployer: string;
  addresses: { campRadio: string };
  contract: Contract;
}

export async function deployCampfireLogs(
  signer: Signer,
): Promise<CampfireLogsDeployment> {
  const deployer = await signer.getAddress();
  const factory = await hre.ethers.getContractFactory("CampRadio", signer);
  const radio = await factory.deploy(deployer);
  await radio.waitForDeployment();

  const broadcasts = [
    ...LORE_BROADCASTS,
    ...buildFlagShards(CAMPFIRE_LOGS_FLAG, "NB-067"),
    ...LORE_BROADCASTS_2,
  ];

  for (const message of broadcasts) {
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
      const result = await deployCampfireLogs(signer);
      console.log("=== Campfire Logs deployment ===");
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
