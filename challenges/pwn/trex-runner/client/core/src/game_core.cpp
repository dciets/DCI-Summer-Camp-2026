// game_core.cpp — deterministic simulation. Integer-only.
// THIS FILE is the single source of truth for the simulation (PRNG, fixed-point physics,
// tick model, obstacle generation, collision, core API), compiled to both the client's NDK
// .so and the server's WASM. The golden vectors it produces (core/tests) pin the two builds
// together. (The client<->server wire/JWT contract is in shared/spec/PROTOCOL.md.)
#include "game_core.h"

namespace {

// ---- fixed-point ----
constexpr int32_t FP_ONE = 256;

// ---- world / physics constants (v1) ----
constexpr int32_t GROUND_Y         = 0;
constexpr int32_t GRAVITY          = 200;     // subpx/tick^2, pulls down
constexpr int32_t JUMP_VELOCITY    = 2700;    // subpx/tick, upward impulse (airtime ~27 ticks)
constexpr int32_t DINO_X           = 100 * FP_ONE;
constexpr int32_t DINO_W           = 44  * FP_ONE;
constexpr int32_t DINO_H           = 47  * FP_ONE;
constexpr int32_t OBSTACLE_W       = 25  * FP_ONE;
constexpr int32_t OBSTACLE_H_SMALL = 35  * FP_ONE;
constexpr int32_t OBSTACLE_H_TALL  = 50  * FP_ONE;
constexpr int32_t START_SPEED      = 3000;
constexpr int32_t SPEED_INC        = 3;
constexpr int32_t MAX_SPEED        = 6000;
// Obstacles spawn into the simulation here (in memory). The CLIENT only shows a narrower
// viewport (~VIEW_WIDTH px, see GameView), so obstacles slide in from the screen's right
// edge while already existing in memory well beyond it — that off-screen band is the bot's
// (Frida's) read-ahead advantage. Keep WORLD_WIDTH > the client's VIEW_WIDTH.
constexpr int32_t WORLD_WIDTH      = 640 * FP_ONE;
constexpr int32_t SCORE_UNIT       = 100 * FP_ONE;
constexpr int32_t MAX_TICKS        = 200000;

// Gaps are expressed in TICKS-of-travel and converted to subpixels via current speed, so the
// spacing stays constant in time as the world accelerates. The minimum (34 ticks) exceeds the
// jump airtime (~27 ticks), guaranteeing every single obstacle is clearable by a
// perfectly-timed jump. The wide MIN..MAX spread is deliberate JITTER: with a tight range a
// human can ignore the (too-short) visual warning and just tap a steady rhythm. A large random
// spread (≈±15 ticks ≈ ±250 ms, far beyond the ~4-tick jump window) makes any fixed rhythm
// miss — you must know each obstacle's real position, which on-screen you can't see in time.
constexpr int32_t GAP_TICKS_MIN    = 34;
constexpr int32_t GAP_TICKS_MAX    = 68;

// ---- xorshift128 PRNG with SplitMix64 seeding ----
struct Prng {
    uint32_t s[4];

    void seed(uint64_t seed) {
        uint64_t x = seed;
        for (int i = 0; i < 4; ++i) {
            x += 0x9E3779B97F4A7C15ULL;
            uint64_t z = x;
            z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
            z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
            z =  z ^ (z >> 31);
            s[i] = (uint32_t)(z & 0xFFFFFFFFULL);
        }
        if ((s[0] | s[1] | s[2] | s[3]) == 0u) s[0] = 1u;
    }

    uint32_t next_u32() {
        uint32_t t = s[3];
        uint32_t w = s[0];
        s[3] = s[2]; s[2] = s[1]; s[1] = w;
        t ^= t << 11;
        t ^= t >> 8;
        s[0] = t ^ w ^ (w >> 19);
        return s[0];
    }

    // inclusive [lo, hi]
    int32_t range(int32_t lo, int32_t hi) {
        uint32_t span = (uint32_t)(hi - lo) + 1u;
        return lo + (int32_t)(next_u32() % span);
    }
};

inline int32_t imax(int32_t a, int32_t b) { return a > b ? a : b; }

// One self-contained game instance. The stateful C API drives a static instance;
// core_verify uses its own — identical logic, no shared mutable state.
struct Game {
    Prng    prng;
    GameState st;
    int64_t  untilNextSpawn; // subpx of scroll remaining before next spawn

    static int32_t speedAt(int32_t tick) {
        int64_t s = (int64_t)START_SPEED + (int64_t)SPEED_INC * tick;
        return s > MAX_SPEED ? MAX_SPEED : (int32_t)s;
    }

    static int32_t gapMin(int32_t speed) { return speed * GAP_TICKS_MIN; }
    static int32_t gapMax(int32_t speed) { return speed * GAP_TICKS_MAX; }

    void init(uint64_t seed) {
        prng.seed(seed);
        st = GameState{};
        st.dinoY = GROUND_Y;
        st.dinoVelY = 0;
        st.onGround = 1;
        st.speed = speedAt(0);
        st.distance = 0;
        st.score = 0;
        st.gameOver = 0;
        st.tick = 0;
        st.obstacleCount = 0;
        // first gap before the very first obstacle
        untilNextSpawn = prng.range(gapMin(st.speed), gapMax(st.speed));
    }

    void spawnObstacle(int32_t xOffset) {
        if (st.obstacleCount >= GC_MAX_OBSTACLES) return; // hard cap (gaps make this unreachable)
        Obstacle o;
        o.x = WORLD_WIDTH + xOffset;                       // xOffset <= 0 (overshoot correction)
        o.type = (int32_t)(prng.next_u32() & 1u);
        o.height = o.type == 1 ? OBSTACLE_H_TALL : OBSTACLE_H_SMALL;
        st.obstacles[st.obstacleCount++] = o;
    }

    void step(int32_t jump) {
        if (st.gameOver) return;

        // 1. speed for this tick
        st.speed = speedAt(st.tick);
        const int32_t speed = st.speed;

        // 2. dino vertical physics
        if (jump && st.onGround) {
            st.dinoVelY = JUMP_VELOCITY;
            st.onGround = 0;
        }
        st.dinoVelY -= GRAVITY;
        st.dinoY    += st.dinoVelY;
        if (st.dinoY <= GROUND_Y) {
            st.dinoY = GROUND_Y;
            st.dinoVelY = 0;
            st.onGround = 1;
        }

        // 3. scroll obstacles, drop off-screen ones (compact left-to-right)
        int32_t w = 0;
        for (int32_t i = 0; i < st.obstacleCount; ++i) {
            Obstacle o = st.obstacles[i];
            o.x -= speed;
            if (o.x + OBSTACLE_W < 0) continue; // gone past left edge
            st.obstacles[w++] = o;
        }
        st.obstacleCount = w;

        // 4. spawn as the gap is consumed
        untilNextSpawn -= speed;
        while (untilNextSpawn <= 0) {
            spawnObstacle((int32_t)untilNextSpawn);
            untilNextSpawn += prng.range(gapMin(speed), gapMax(speed));
        }

        // 5. collision (AABB: dino vs each obstacle)
        const int32_t dl = DINO_X, dr = DINO_X + DINO_W;
        const int32_t db = st.dinoY, dt = st.dinoY + DINO_H;
        for (int32_t i = 0; i < st.obstacleCount; ++i) {
            const Obstacle& o = st.obstacles[i];
            const int32_t ol = o.x, orr = o.x + OBSTACLE_W;
            const int32_t ob = GROUND_Y, ot = GROUND_Y + o.height;
            if (dl < orr && dr > ol && db < ot && dt > ob) {
                st.gameOver = 1;
                break;
            }
        }

        // 6. distance / score
        st.distance += speed;
        st.score = (int32_t)(st.distance / SCORE_UNIT);

        // 7. advance tick
        st.tick++;
    }
};

Game g_instance; // backing store for the stateful C API

} // namespace

extern "C" {

void core_init(uint64_t seed) { g_instance.init(seed); }

void core_step(int32_t jump) { g_instance.step(jump); }

const GameState* core_state(void) { return &g_instance.st; }

int32_t core_verify(uint64_t seed, const uint32_t* jumpTicks, int32_t n, int32_t targetScore) {
    Game game;
    game.init(seed);
    int32_t idx = 0;
    for (int32_t t = 0; t < MAX_TICKS; ++t) {
        int32_t jump = 0;
        if (idx < n && (uint32_t)t == jumpTicks[idx]) { jump = 1; ++idx; }
        game.step(jump);
        if (game.st.score >= targetScore) return 1;
        if (game.st.gameOver) return 0;
    }
    return 0; // safety cap reached without winning
}

int32_t core_protocol_version(void) { return 1; }

} // extern "C"
