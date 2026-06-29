import { createHash, createCipheriv, randomBytes } from "crypto";

// Shared passphrase used to derive the AES key that protects the flag draw-ops.
// The server source is never shipped to players (they only get the APK), so the
// plaintext can live here; the client rebuilds the identical value through an
// obfuscation routine (see client/src/services/flagCipher.ts). Both sides must
// agree — if you override FLAG_ENC_PHRASE at deploy time, update the client too.
const FLAG_ENC_PHRASE =
  process.env.FLAG_ENC_PHRASE || "q7Lx2P9mZ4kV8nR3bT6wY1sD5aF0gH";

// AES-256 key = SHA-256(passphrase). The client derives the same 32 bytes.
const KEY = createHash("sha256").update(FLAG_ENC_PHRASE).digest();

export interface EncryptedPayload {
  v: number;
  iv: string;
  data: string;
}

// AES-256-CBC encrypt an arbitrary JSON-serializable value. A fresh random IV is
// used per call, so identical payloads never produce identical ciphertext.
export function encryptJson(value: unknown): EncryptedPayload {
  const iv = randomBytes(16);
  const cipher = createCipheriv("aes-256-cbc", KEY, iv);
  const plaintext = Buffer.from(JSON.stringify(value), "utf8");
  const ciphertext = Buffer.concat([cipher.update(plaintext), cipher.final()]);
  return {
    v: 1,
    iv: iv.toString("base64"),
    data: ciphertext.toString("base64"),
  };
}
