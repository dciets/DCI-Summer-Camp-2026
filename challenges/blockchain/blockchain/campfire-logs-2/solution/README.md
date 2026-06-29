# Campfire Logs — Solution

## Intended approach

Intro blockchain challenge: fetch on-chain events and script the reassembly.

1. Pull all `Broadcast` events from the contract.
2. Filter messages matching `SPOOL-FRAG NN/NN:C`, the malfunctioning printer bot.
3. Sort by index, concatenate → flag.

## Flag

`DCI{c4mp-r4d10-m4lfunc710n-d6c6ee}`

## Example script (ethers v6)

```js
import { JsonRpcProvider, Contract } from "ethers";

const CAMP_RADIO = "0x…";
const ABI = ["event Broadcast(address indexed sender, string message, uint256 indexed bulletinId)"];

const provider = new JsonRpcProvider("https://sepolia.drpc.org");
const radio = new Contract(CAMP_RADIO, ABI, provider);
const filter = radio.filters.Broadcast();
const logs = await radio.queryFilter(filter, 0, "latest");

const re = /SPOOL-FRAG (\d+)\/\d+:(.)$/;
const shards = [];

for (const log of logs) {
  const msg = log.args.message;
  const m = msg.match(re);
  if (m) shards.push({ index: Number(m[1]), char: m[2] });
}

shards.sort((a, b) => a.index - b.index);
console.log(shards.map((s) => s.char).join(""));
```