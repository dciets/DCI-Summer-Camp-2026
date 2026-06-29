// game_core.h — deterministic T-Rex runner simulation core.
// Single source of truth shared by: native test (g++), WASM (server), NDK (Android).
// This header + game_core.cpp are the single authority for the simulation; integer-only,
// bit-identical across all targets. (Wire/JWT contract lives in shared/spec/PROTOCOL.md.)
#ifndef GAME_CORE_H
#define GAME_CORE_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define GC_MAX_OBSTACLES 16

typedef struct {
    int32_t x;       // left edge, subpixels (1px = 256 subpx)
    int32_t height;  // subpixels
    int32_t type;    // 0 = SMALL, 1 = TALL
} Obstacle;

typedef struct {
    int32_t  dinoY;          // height above ground, subpx, >= 0
    int32_t  dinoVelY;       // vertical velocity, subpx/tick, + = up
    int32_t  onGround;       // 0/1
    int32_t  speed;          // world scroll speed, subpx/tick
    int64_t  distance;       // accumulated, subpx
    int32_t  score;          // distance / (100*256)
    int32_t  gameOver;       // 0/1
    int32_t  tick;           // current tick index
    int32_t  obstacleCount;  // active obstacles
    Obstacle obstacles[GC_MAX_OBSTACLES];
} GameState;

// Stateful API (used by Android render loop + Frida hook surface).
void             core_init(uint64_t seed);
void             core_step(int32_t jump);   // advance one tick; jump=1 applies impulse
const GameState* core_state(void);

// Headless verification (used by the server). jumpTicks MUST be sorted ascending & unique.
// Returns 1 if the run reaches score >= targetScore before gameOver, else 0.
int32_t core_verify(uint64_t seed, const uint32_t* jumpTicks, int32_t n, int32_t targetScore);

// Protocol version this binary implements (must match server/client expectation).
int32_t core_protocol_version(void);

#ifdef __cplusplus
}
#endif

#endif // GAME_CORE_H
