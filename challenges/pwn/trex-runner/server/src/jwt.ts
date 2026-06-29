// jwt.ts — issue & verify the seed-carrying session token (HS256).
// NOTE: the JWT payload is signed, not encrypted. The seed is intentionally visible to
// the client (it must generate the game from it). Signing prevents the client from
// forging a seed/targetScore; single-use + exp (enforced in index.ts) prevent replay.
import jwt from "jsonwebtoken";
import { randomBytes } from "crypto";
import { v4 as uuidv4 } from "uuid";
import { config } from "./config";

export interface SessionClaims {
  seed: string; // uint64 as decimal string
  targetScore: number;
  sessionId: string;
  protocolVersion: number;
  iat: number;
  exp: number;
}

/** Generate a cryptographically random uint64 seed. */
export function randomSeed(): bigint {
  return randomBytes(8).readBigUInt64BE(0);
}

/** Issue a signed session token for a fresh game. */
export function issueSession(): { token: string; claims: SessionClaims } {
  const seed = randomSeed();
  const payload = {
    seed: seed.toString(),
    targetScore: config.targetScore,
    sessionId: uuidv4(),
    protocolVersion: config.protocolVersion,
  };
  const token = jwt.sign(payload, config.jwtSecret, {
    algorithm: "HS256",
    expiresIn: config.sessionTtlSec,
  });
  return { token, claims: jwt.decode(token) as SessionClaims };
}

export type VerifyResult =
  | { ok: true; claims: SessionClaims }
  | { ok: false; reason: "expired" | "invalid_signature" };

/** Verify signature + expiry. Throws nothing; returns a tagged result. */
export function verifySession(token: string): VerifyResult {
  try {
    const claims = jwt.verify(token, config.jwtSecret, {
      algorithms: ["HS256"],
    }) as SessionClaims;
    return { ok: true, claims };
  } catch (e: any) {
    if (e && e.name === "TokenExpiredError") return { ok: false, reason: "expired" };
    return { ok: false, reason: "invalid_signature" };
  }
}
