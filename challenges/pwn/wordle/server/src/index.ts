import express from "express";
import cors from "cors";
import jwt from "jsonwebtoken";
import fs from "fs";
import path from "path";
import { fileURLToPath } from "url";
import { textToCanvasOps } from "./glyphs.js";
import { encryptJson } from "./crypto.js";

const JWT_SECRET = process.env.JWT_SECRET || "wordlegame-secret-key-change-in-production";

// The hidden word a player can spell with six "?" tiles. Submitting it to
// /validate returns a drawn clue (same encrypted canvas-ops channel as a flag)
// pointing at the secret file below — the entry point to the meta-track.
const HIDDEN_WORD = "??????";
// Clue pointing at /hidd3n_36336232.txt (rendered uppercase by the glyph font).
const HIDDEN_CLUE = "GET HIDD3N_36336232.TXT";
// Obfuscated path that serves message.txt (which carries the meta-track flag).
const SECRET_FILE_ROUTE = "/hidd3n_36336232.txt";

const __filename = fileURLToPath(import.meta.url);
const __dirname = path.dirname(__filename);
// message.txt is baked into the image next to dist/ (see Dockerfile): /app/message.txt
const MESSAGE_FILE = path.join(__dirname, "..", "message.txt");

const app = express();
const PORT = process.env.PORT || 19931;

app.use(cors());
app.use(express.json());

// List of 6-letter words for random selection
const SIX_LETTER_WORDS = [
  "ABSORB", "BRANCH", "CASTLE", "DANGER", "ENERGY", "FABRIC", "GARDEN", "HONEST",
  "ISLAND", "JUNGLE", "KINDLY", "LADDER", "MAGNET", "NATURE", "ORANGE", "PLANET",
  "QUARTZ", "RANDOM", "SILVER", "TEMPLE", "UNIQUE", "VELVET", "WINTER", "YELLOW",
  "ZIGZAG", "ANCHOR", "BREEZE", "CHROME", "DRAGON", "ESCAPE", "FROZEN", "GOLDEN",
  "HARBOR", "INSECT", "JIGSAW", "KNIGHT", "LIVELY", "MARBLE", "NOTION", "OXYGEN",
  "PURPLE", "QUILTS", "RHYTHM", "SMOOTH", "THRONE", "UPWARD", "VIOLET", "WARMTH",
];

function getRandomWord(): string {
  return SIX_LETTER_WORDS[Math.floor(Math.random() * SIX_LETTER_WORDS.length)];
}

// A level is enabled only when its flag env var (FLAG_1..3, baked into the image
// from server/.env) is set to a non-empty value. If the flag is unset/empty the
// level is treated as nonexistent and all of its endpoints return 404.
const LEVEL_FLAG_ENV: Record<string, string> = {
  level1: "FLAG_1",
  level2: "FLAG_2",
  level3: "FLAG_3",
};

// Returns the configured flag for a level, or undefined when the level is
// disabled (no such level, or its flag env var is unset/empty).
function getLevelFlag(level: string): string | undefined {
  const envName = LEVEL_FLAG_ENV[level];
  if (!envName) return undefined;
  const flag = process.env[envName];
  return flag ? flag : undefined;
}

interface WordTokenPayload {
  word: string;
  level: string;
}

// Validate word and return flag as canvas commands. The level lives in the path
// so the reverse proxy can expose level1 over HTTP while keeping level2/level3
// HTTPS-only (see http_paths in the deployment config).
app.post("/api/wordle/:level/validate", (req, res) => {
  const { level } = req.params;
  const { word, token } = req.body;

  if (!word || !token) {
    return res.status(400).json({ error: "Missing word or token" });
  }

  const flag = getLevelFlag(level);
  if (!flag) {
    return res.status(404).json({ error: "Level not found" });
  }

  // Verify and decode the JWT
  let payload: WordTokenPayload;
  try {
    payload = jwt.verify(token, JWT_SECRET) as WordTokenPayload;
  } catch {
    return res.status(400).json({ error: "Invalid token" });
  }

  // Verify the level matches
  if (payload.level !== level) {
    return res.status(400).json({ error: "Token level mismatch" });
  }

  // The hidden word (six "?" tiles) is not the round's word — it returns a drawn
  // clue toward the meta-track instead of the flag. A valid session token is
  // still required, so it is only reachable by someone who saw the traffic.
  if (word === HIDDEN_WORD) {
    return res.json(encryptJson(textToCanvasOps(HIDDEN_CLUE)));
  }

  // Verify the word matches
  if (word.toUpperCase() !== payload.word) {
    return res.status(400).json({ error: "Incorrect word" });
  }

  // Convert flag to canvas drawing commands, then encrypt so the response is an
  // opaque blob on the wire — the client decrypts and renders it.
  const flagData = textToCanvasOps(flag);

  return res.json(encryptJson(flagData));
});

// Get target word for a level
app.get("/api/wordle/:level/word", (req, res) => {
  const { level } = req.params;

  if (!getLevelFlag(level)) {
    return res.status(404).json({ error: "Level not found" });
  }

  const word = getRandomWord();
  const token = jwt.sign({ word, level } as WordTokenPayload, JWT_SECRET);

  // hiddenWord is a breadcrumb that only shows up in intercepted traffic; the
  // app never displays it. Spelling it (six "?") unlocks the meta-track clue.
  return res.json({ word, token, hiddenWord: HIDDEN_WORD });
});

// Secret file named by the hidden-word clue. Serves message.txt (which holds the
// meta-track flag). Independent of level gating, so it works on every container.
app.get(SECRET_FILE_ROUTE, (_req, res) => {
  try {
    res.type("text/plain").send(fs.readFileSync(MESSAGE_FILE, "utf8"));
  } catch {
    res.status(404).json({ error: "Not found" });
  }
});

// Health check
app.get("/api/health", (_req, res) => {
  res.json({ status: "ok" });
});

app.listen(PORT, () => {
  console.log(`Server running on http://0.0.0.0:${PORT}`);
  const enabled = Object.keys(LEVEL_FLAG_ENV).filter((level) => getLevelFlag(level));
  console.log(`Enabled levels: ${enabled.join(", ") || "(none)"}`);
});
