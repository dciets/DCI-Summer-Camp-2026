import { CanvaData } from "../components/CanvaRenderer";

export type Result<T> = { ok: true; data: T } | { ok: false; error: AppError };

export interface AppError {
  code: string;
  message: string;
}

export type ValidateWordResponse = CanvaData;

export interface LevelWordResponse {
  word: string;
  token: string;
  // An alternate word the server also accepts. It never appears in the UI and is
  // only visible to someone inspecting the traffic; spelling it returns a clue
  // instead of the level flag.
  hiddenWord?: string;
}
