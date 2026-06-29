import CryptoJS from "crypto-js";
import type { CanvaData } from "../components/CanvaRenderer";

// Envelope returned by POST /api/wordle/<level>/validate. The flag draw-ops are
// AES-256-CBC encrypted; nothing readable ships in the response body.
export interface EncryptedFlag {
  v: number;
  iv: string;
  data: string;
}

// --- obfuscated key material -------------------------------------------------
// The passphrase is deliberately NOT a string literal. It is rebuilt at runtime
// from a byte-reversed, XOR-masked blob, so it survives neither a `strings` dump
// nor a naive grep of the JS bundle — recovering it means re-implementing this
// routine. (The matching plaintext lives only in the server source, which
// players never receive.)
const _b = "ca868c2d770894a48bd013f5ba670b1d3c89dab072376d1e9aebcc3f6944";

function _bytes(hex: string): number[] {
  const out: number[] = [];
  for (let i = 0; i < hex.length; i += 2) {
    out.push(parseInt(hex.slice(i, i + 2), 16));
  }
  return out;
}

function _mask(i: number): number {
  return ((0x5c * (i + 1) * 31 + 17) & 0xff) ^ ((i * 7) & 0xff);
}

function _phrase(): string {
  const raw = _bytes(_b).reverse();
  let s = "";
  for (let i = 0; i < raw.length; i++) {
    s += String.fromCharCode(raw[i] ^ _mask(i));
  }
  return s;
}

// SHA-256(passphrase) -> 256-bit AES key, identical to the server's derivation.
function _key(): CryptoJS.lib.WordArray {
  return CryptoJS.SHA256(_phrase());
}

// Decrypt the flag envelope back into renderable canvas draw-ops.
export function decryptFlag(payload: EncryptedFlag): CanvaData {
  const key = _key();
  const iv = CryptoJS.enc.Base64.parse(payload.iv);
  const ciphertext = CryptoJS.enc.Base64.parse(payload.data);

  const decrypted = CryptoJS.AES.decrypt(
    CryptoJS.lib.CipherParams.create({ ciphertext }),
    key,
    { iv, mode: CryptoJS.mode.CBC, padding: CryptoJS.pad.Pkcs7 },
  );

  const json = decrypted.toString(CryptoJS.enc.Utf8);
  return JSON.parse(json) as CanvaData;
}
