// index.ts — HTTP API. POST /session issues a seeded JWT; POST /verify replays the
// submitted inputs through the WASM core and returns the flag on a verified win.
import express, { Request, Response } from "express";
import rateLimit from "express-rate-limit";
import { config } from "./config";
import { issueSession, verifySession } from "./jwt";
import { verifyRun } from "./sim";

export const app = express();
app.use(express.json({ limit: "2mb" }));

// Mild per-IP rate limiting. The local .so/.wasm means a determined attacker can brute
// force offline regardless, so this is just basic hygiene against hammering the API.
const limiter = rateLimit({ windowMs: 60_000, max: 120, standardHeaders: true });
app.use(limiter);

// sessionId is single-use. In-memory is fine for a single-instance CTF box; swap for
// Redis if you run multiple replicas.
const spentSessions = new Set<string>();

app.get("/healthz", (_req, res) => res.json({ ok: true, protocolVersion: config.protocolVersion }));

// Issue a new game: random seed signed into a JWT (seed is visible by design).
app.post("/session", (_req: Request, res: Response) => {
  const { token } = issueSession();
  res.json({
    jwt: token,
    targetScore: config.targetScore,
    protocolVersion: config.protocolVersion,
  });
});

// Validate the submitted jumpTicks: array of ascending, unique, in-range uint32 ticks.
function validateJumpTicks(v: unknown): number[] | null {
  if (!Array.isArray(v)) return null;
  if (v.length > config.maxJumpTicks) return null;
  let prev = -1;
  for (const x of v) {
    if (typeof x !== "number" || !Number.isInteger(x) || x < 0 || x > 0xffffffff) return null;
    if (x <= prev) return null; // strictly ascending => sorted + unique
    prev = x;
  }
  return v as number[];
}

// Verify a play. Body: { jwt, jumpTicks }. Returns { success, flag? }.
app.post("/verify", async (req: Request, res: Response) => {
  const { jwt: token, jumpTicks } = req.body ?? {};
  if (typeof token !== "string") return res.status(400).json({ error: "bad_request" });

  const ticks = validateJumpTicks(jumpTicks);
  if (ticks === null) return res.status(400).json({ error: "bad_request" });

  const result = verifySession(token);
  if (!result.ok) return res.status(401).json({ error: result.reason });

  const claims = result.claims;
  if (claims.protocolVersion !== config.protocolVersion) {
    return res.status(400).json({ error: "version_mismatch" });
  }

  // Anti-replay: each session can be redeemed at most once.
  if (spentSessions.has(claims.sessionId)) {
    return res.status(409).json({ error: "session_used" });
  }
  spentSessions.add(claims.sessionId);

  let seed: bigint;
  try {
    seed = BigInt(claims.seed);
  } catch {
    return res.status(400).json({ error: "bad_request" });
  }

  // NOTE: we deliberately do NOT inspect input *timing* for human plausibility —
  // super-human reaction via Frida is the intended solve, not cheating to reject.
  const won = await verifyRun(seed, ticks, claims.targetScore);
  if (won) return res.json({ success: true, flag: config.flag });
  return res.json({ success: false });
});

// Only listen when run directly (tests import `app` without binding a port).
if (require.main === module) {
  app.listen(config.port, () => {
    // eslint-disable-next-line no-console
    console.log(`trex-ctf-server listening on :${config.port} (protocol v${config.protocolVersion})`);
  });
}
