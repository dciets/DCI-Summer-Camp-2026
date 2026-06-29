import { API_BASE } from "./config";
import { fetchApi } from "./fetch";
import { initSslPinning } from "./ssl";
import { decryptFlag, EncryptedFlag } from "./flagCipher";
import { LevelWordResponse, Result, ValidateWordResponse } from "./types";

export function fetchLevel1Word() {
  return fetchApi<LevelWordResponse>(
    `${API_BASE.replace("https", "http")}/api/wordle/level1/word`,
    { requestDescription: "HTTP cleartext request (no encryption)" },
  );
}

export function fetchLevel2Word() {
  return fetchApi<LevelWordResponse>(
    `${API_BASE}/api/wordle/level2/word`,
    { requestDescription: "HTTPS request" },
  );
}

export async function fetchLevel3Word() {
  if (API_BASE.startsWith("https")) {
    await initSslPinning();
  }
  return fetchApi<LevelWordResponse>(
    `${API_BASE}/api/wordle/level3/word`,
    { requestDescription: "HTTPS request with SSL pinning" },
  );
}

export async function validateWord(
  game_id: string,
  word: string,
  token: string,
): Promise<Result<ValidateWordResponse>> {
  // Match each level's transport: level1 over HTTP cleartext, level2 over HTTPS,
  // level3 over HTTPS with SSL pinning.
  const base =
    game_id === "level1" ? API_BASE.replace("https", "http") : API_BASE;

  if (game_id === "level3" && API_BASE.startsWith("https")) {
    await initSslPinning();
  }

  const requestDescription =
    game_id === "level1"
      ? "HTTP cleartext request (no encryption)"
      : game_id === "level3"
        ? "HTTPS request with SSL pinning"
        : "HTTPS request";

  const result = await fetchApi<EncryptedFlag>(
    `${base}/api/wordle/${game_id}/validate`,
    {
      method: "POST",
      headers: { "Content-Type": "application/json" },
      body: JSON.stringify({ word, token }),
      requestDescription,
    },
  );

  if (!result.ok) {
    return result;
  }

  // Decrypt the flag envelope into renderable canvas draw-ops.
  try {
    const data: ValidateWordResponse = decryptFlag(result.data);
    return { ok: true, data };
  } catch {
    return {
      ok: false,
      error: {
        code: "DECRYPT_ERROR",
        message: "Failed to decrypt flag payload",
      },
    };
  }
}
