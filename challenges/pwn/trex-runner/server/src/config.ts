// Central config from environment, with dev-friendly defaults.
// In production set FLAG and JWT_SECRET via the environment (see .env.example).
export const config = {
  port: parseInt(process.env.PORT || "3000", 10),
  // The flag handed out on a verified win.
  flag: process.env.FLAG || "DCI{fr1d4_g1v3s_sup3rhuman_r3fl3x3s}",
  // HS256 signing secret. MUST be overridden in production.
  jwtSecret: process.env.JWT_SECRET || "dev-insecure-secret-change-me",
  // Session JWT lifetime (seconds).
  sessionTtlSec: parseInt(process.env.SESSION_TTL_SEC || "300", 10),
  // Score the player must reach to win.
  targetScore: parseInt(process.env.TARGET_SCORE || "500", 10),
  // Protocol version this server speaks (must match the core).
  protocolVersion: 1,
  // Hard cap on submitted input length (anti-DoS).
  maxJumpTicks: 100000,
};
