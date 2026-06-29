// sim.ts — runs the shared C++ game core (compiled to WASM) to replay a submission.
// This is the SAME code that runs on the Android client (NDK), so the server's verdict
// is bit-identical to what the client simulated. Build the wasm with `npm run build:wasm`.
//
// eslint-disable-next-line @typescript-eslint/no-var-requires
const createCore: () => Promise<any> = require("./wasm/game_core.js");

let modPromise: Promise<any> | null = null;
function getModule(): Promise<any> {
  if (!modPromise) modPromise = createCore();
  return modPromise;
}

/**
 * Replay a run headlessly. Returns true iff the jump inputs survive to targetScore.
 * @param seed       uint64 game seed (as bigint)
 * @param jumpTicks  ascending, unique tick indices where the player jumped
 * @param targetScore score required to win
 */
export async function verifyRun(
  seed: bigint,
  jumpTicks: number[],
  targetScore: number
): Promise<boolean> {
  const Module = await getModule();
  const n = jumpTicks.length;
  const ptr = Module._malloc(Math.max(1, n) * 4);
  try {
    for (let i = 0; i < n; i++) {
      Module.setValue(ptr + i * 4, jumpTicks[i] | 0, "i32");
    }
    // _core_verify(uint64 seed, const uint32* ticks, int32 n, int32 target) -> int32
    const result: number = Module._core_verify(seed, ptr, n, targetScore);
    return result === 1;
  } finally {
    Module._free(ptr);
  }
}

/** Protocol version implemented by the compiled core. */
export async function coreProtocolVersion(): Promise<number> {
  const Module = await getModule();
  return Module._core_protocol_version();
}
