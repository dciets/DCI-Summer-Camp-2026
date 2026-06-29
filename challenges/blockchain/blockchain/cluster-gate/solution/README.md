# Cluster Gate — Solution

## Intended approach

1. Fetch runtime bytecode from Etherscan or `cast code <CampGate> --rpc-url <sepolia>`.
2. Disassemble / decompile (`evmole`, `heimdall`, Panoramix, `cast disassemble`).
3. Find `_admitKey()` and three **26-byte** XOR constants.
4. XOR them together, decode as UTF-8 → full flag.

## Constants (from bytecode)

| Layer | Hex (52 chars = 26 bytes) |
|-------|-----------------------------|
| a | `a66cac920fcd4b54ae7128e217be79f6227be6c669a6bebb3d99` |
| b | `b862a1b133659becc02584aaac665a92282ea895322a4b38ef09` |
| c | `5a4d445857c6e0db0579c7268bbb48496437633763bec0e7b6ed` |

## CyberChef

**Input:** `a66cac920fcd4b54ae7128e217be79f6227be6c669a6bebb3d99`

**Recipe:**

```text
From Hex
XOR  Key: b862a1b133659becc02584aaac665a92282ea895322a4b38ef09  (Key format: Hex)
XOR  Key: 5a4d445857c6e0db0579c7268bbb48496437633763bec0e7b6ed  (Key format: Hex)
```

Output: `DCI{kn0ck-kn0ck-nb-d825dd}`

## Flag

`DCI{kn0ck-kn0ck-nb-d825dd}`