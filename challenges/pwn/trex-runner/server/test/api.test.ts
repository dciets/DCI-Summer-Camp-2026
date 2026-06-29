// End-to-end API tests: /session issuance, /verify accept+flag, single-use, tamper, validation.
import { describe, it, expect } from "vitest";
import request from "supertest";
import jwt from "jsonwebtoken";
import { readFileSync } from "fs";
import { resolve } from "path";
import { app } from "../src/index";
import { config } from "../src/config";

const golden = JSON.parse(
  readFileSync(resolve(__dirname, "../../core/tests/golden.json"), "utf8")
) as { targetScore: number; fixtures: { seed: string; jumpTicks: number[] }[] };

// Mint a valid session token for a known seed (so we can submit a known winning run).
function tokenForSeed(seed: string, sessionId: string): string {
  return jwt.sign(
    { seed, targetScore: golden.targetScore, sessionId, protocolVersion: config.protocolVersion },
    config.jwtSecret,
    { algorithm: "HS256", expiresIn: config.sessionTtlSec }
  );
}

describe("POST /session", () => {
  it("issues a JWT carrying a numeric seed and the target score", async () => {
    const res = await request(app).post("/session").send({});
    expect(res.status).toBe(200);
    expect(res.body.targetScore).toBe(config.targetScore);
    const claims = jwt.decode(res.body.jwt) as any;
    expect(typeof claims.seed).toBe("string");
    expect(BigInt(claims.seed) >= 0n).toBe(true);
    expect(claims.protocolVersion).toBe(config.protocolVersion);
  });
});

describe("POST /verify", () => {
  it("accepts a winning run and returns the flag", async () => {
    const f = golden.fixtures[0];
    const token = tokenForSeed(f.seed, "sess-win-1");
    const res = await request(app).post("/verify").send({ jwt: token, jumpTicks: f.jumpTicks });
    expect(res.status).toBe(200);
    expect(res.body.success).toBe(true);
    expect(res.body.flag).toBe(config.flag);
  });

  it("rejects a second redemption of the same session (single-use)", async () => {
    const f = golden.fixtures[1];
    const token = tokenForSeed(f.seed, "sess-once");
    const first = await request(app).post("/verify").send({ jwt: token, jumpTicks: f.jumpTicks });
    expect(first.body.success).toBe(true);
    const second = await request(app).post("/verify").send({ jwt: token, jumpTicks: f.jumpTicks });
    expect(second.status).toBe(409);
    expect(second.body.error).toBe("session_used");
  });

  it("reports failure (no flag) for a losing run", async () => {
    const f = golden.fixtures[2];
    const token = tokenForSeed(f.seed, "sess-lose");
    const res = await request(app).post("/verify").send({ jwt: token, jumpTicks: [] });
    expect(res.status).toBe(200);
    expect(res.body.success).toBe(false);
    expect(res.body.flag).toBeUndefined();
  });

  it("rejects a tampered token", async () => {
    const f = golden.fixtures[0];
    const token = tokenForSeed(f.seed, "sess-tamper") + "x";
    const res = await request(app).post("/verify").send({ jwt: token, jumpTicks: f.jumpTicks });
    expect(res.status).toBe(401);
    expect(res.body.error).toBe("invalid_signature");
  });

  it("rejects unsorted / duplicate jumpTicks", async () => {
    const token = tokenForSeed(golden.fixtures[0].seed, "sess-bad");
    const res = await request(app).post("/verify").send({ jwt: token, jumpTicks: [5, 5, 3] });
    expect(res.status).toBe(400);
    expect(res.body.error).toBe("bad_request");
  });
});
