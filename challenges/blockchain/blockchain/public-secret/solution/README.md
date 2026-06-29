# Public Secret — Solution

Ciphertext is in storage (slot 3) the AES key only leaks in the contract-creation
calldata (slot 2 holds just `keccak256(key)`).

```js
import { JsonRpcProvider, keccak256, hexlify } from "ethers";
import { createDecipheriv } from "node:crypto";

const provider = new JsonRpcProvider("https://sepolia.drpc.org");
const addr = "0x..."; // CampVault

const ciphertext = await provider.getStorage(addr, 7);

const creationTx = "0x...";
const data = (await provider.getTransaction(creationTx)).data;
const key = "0x" + data.slice(-64, -32); // first 16 bytes of the trailing word

const d = createDecipheriv("aes-128-ecb", Buffer.from(key.slice(2), "hex"), null);
const ct = Buffer.from(ciphertext.slice(2), "hex");
console.log(Buffer.concat([d.update(ct), d.final()]).toString());
```

## Flag

`DCI{n0w-1ts-0UR-s3cr3t-2e8887}`