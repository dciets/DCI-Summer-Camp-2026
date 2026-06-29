import { Wallet } from "ethers";
import { existsSync, writeFileSync } from "node:fs";
import { resolve } from "node:path";

const outPath = resolve(__dirname, "../.env");

if (existsSync(outPath)) {
  process.exit(1);
}

const wallet = Wallet.createRandom();

const env = [
  "SEPOLIA_RPC_URL=https://sepolia.drpc.org",
  `DEPLOYER_ADDRESS=${wallet.address}`,
  `DEPLOYER_PRIVATE_KEY=${wallet.privateKey}`,
  "",
].join("\n");

writeFileSync(outPath, env, { mode: 0o644 });

console.log("Wallet saved to shared/.env");