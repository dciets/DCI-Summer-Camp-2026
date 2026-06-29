# Campfire Logs 1 — Solution

## Intended approach

Entry-level: no scripting required. Open the contract on Etherscan, go to the **Events** tab, and read the `PASSPHRASE BROADCAST` message directly.

## Steps

1. Open `https://sepolia.etherscan.io/address/<campRadio>#events`
2. Find the `Broadcast` event whose `message` contains `PASSPHRASE BROADCAST`
3. The flag is in plain text in that message field

## Flag

`DCI{0p3n-4irw4v3s-5d5edb}`
