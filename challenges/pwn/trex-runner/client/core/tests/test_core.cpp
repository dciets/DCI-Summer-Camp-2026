// test_core.cpp — determinism oracle + golden-vector generator + winnability proof.
// Build: g++ -O2 -I../include test_core.cpp ../src/game_core.cpp -o test_core
// Run:   ./test_core   (writes golden.json next to cwd, asserts, exits non-zero on failure)
#include "game_core.h"
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <vector>
#include <string>

// ---- FNV-1a 64-bit over the per-tick state stream (checksum defined here) ----
struct Fnv {
    uint64_t h = 1469598103934665603ULL;
    void byte(uint8_t b) { h ^= b; h *= 1099511628211ULL; }
    void i32(int32_t v) { uint8_t b[4]; std::memcpy(b, &v, 4); for (int i=0;i<4;++i) byte(b[i]); }
};

static uint64_t streamChecksum(uint64_t seed, int maxTicks) {
    core_init(seed);
    Fnv f;
    for (int t = 0; t < maxTicks; ++t) {
        core_step(0); // no jumps: deterministic baseline
        const GameState* s = core_state();
        f.i32(s->tick); f.i32(s->dinoY); f.i32(s->dinoVelY); f.i32(s->speed);
        f.i32(s->score); f.i32(s->gameOver); f.i32(s->obstacleCount);
        for (int i = 0; i < s->obstacleCount; ++i) {
            f.i32(s->obstacles[i].x); f.i32(s->obstacles[i].height); f.i32(s->obstacles[i].type);
        }
        if (s->gameOver) break;
    }
    return f.h;
}

// Predictive auto-jumper (the intended Frida strategy): estimate ticks-until-impact for
// the nearest obstacle ahead (front_distance / speed) and jump when that lead time drops
// to `leadTicks`, if grounded. Speed-independent — exactly what a runtime hook would do.
// Returns true if it reaches targetScore; fills jumps with the jump tick indices.
static bool autoSolve(uint64_t seed, int targetScore, int32_t leadTicks, std::vector<uint32_t>& jumps) {
    jumps.clear();
    core_init(seed);
    const int MAX_TICKS = 200000;
    const int32_t DINO_FRONT = (100 + 44) * 256; // DINO_X + DINO_W
    for (int t = 0; t < MAX_TICKS; ++t) {
        const GameState* s = core_state();
        int32_t jump = 0;
        if (s->onGround && s->speed > 0) {
            int32_t nearestFront = 0x7fffffff;
            for (int i = 0; i < s->obstacleCount; ++i) {
                int32_t front = s->obstacles[i].x - DINO_FRONT; // gap from dino front to obstacle front
                if (front >= 0 && front < nearestFront) nearestFront = front;
            }
            if (nearestFront != 0x7fffffff) {
                int32_t ticksToImpact = nearestFront / s->speed;
                if (ticksToImpact <= leadTicks) jump = 1;
            }
        }
        if (jump) jumps.push_back((uint32_t)t);
        core_step(jump);
        s = core_state();
        if (s->score >= targetScore) return true;
        if (s->gameOver) return false;
    }
    return false;
}

// Try a spread of lead times; return the first that wins (fixtures must win).
static bool solveSeed(uint64_t seed, int targetScore, std::vector<uint32_t>& jumps) {
    for (int32_t lead = 8; lead <= 22; ++lead) {
        if (autoSolve(seed, targetScore, lead, jumps)) return true;
    }
    return false;
}

int main() {
    int failures = 0;
    const uint64_t seeds[] = {1ULL, 42ULL, 1337ULL, 9999999999ULL};
    const int N = sizeof(seeds)/sizeof(seeds[0]);
    const int TARGET = 500;

    // 1. Determinism: same seed → identical checksum on repeat.
    for (int i = 0; i < N; ++i) {
        uint64_t a = streamChecksum(seeds[i], 100000);
        uint64_t b = streamChecksum(seeds[i], 100000);
        if (a != b) { printf("FAIL determinism seed=%llu\n", (unsigned long long)seeds[i]); failures++; }
    }

    // 2. Winnability + core_verify agreement; collect solved fixtures.
    struct Fixture { uint64_t seed; uint64_t checksum; std::vector<uint32_t> jumps; bool win; };
    std::vector<Fixture> fx;
    for (int i = 0; i < N; ++i) {
        Fixture f; f.seed = seeds[i];
        f.checksum = streamChecksum(seeds[i], 100000);
        f.win = solveSeed(seeds[i], TARGET, f.jumps);
        if (!f.win) { printf("FAIL unwinnable seed=%llu\n", (unsigned long long)seeds[i]); failures++; }
        // core_verify must agree the solved inputs win:
        if (f.win) {
            int32_t v = core_verify(seeds[i], f.jumps.data(), (int32_t)f.jumps.size(), TARGET);
            if (v != 1) { printf("FAIL verify!=win seed=%llu\n", (unsigned long long)seeds[i]); failures++; }
        }
        // a no-jump run must NOT win:
        if (core_verify(seeds[i], nullptr, 0, TARGET) != 0) {
            printf("FAIL nojump won seed=%llu\n", (unsigned long long)seeds[i]); failures++;
        }
        fx.push_back(std::move(f));
    }

    // 3. Emit golden.json (committed; consumed by server determinism tests).
    FILE* out = fopen("golden.json", "w");
    if (!out) { printf("FAIL cannot write golden.json\n"); return 2; }
    fprintf(out, "{\n  \"protocolVersion\": %d,\n  \"targetScore\": %d,\n  \"fixtures\": [\n",
            core_protocol_version(), TARGET);
    for (size_t i = 0; i < fx.size(); ++i) {
        fprintf(out, "    { \"seed\": \"%llu\", \"checksum\": \"%llu\", \"win\": %s, \"jumpTicks\": [",
                (unsigned long long)fx[i].seed, (unsigned long long)fx[i].checksum,
                fx[i].win ? "true" : "false");
        for (size_t j = 0; j < fx[i].jumps.size(); ++j)
            fprintf(out, "%s%u", j ? "," : "", fx[i].jumps[j]);
        fprintf(out, "] }%s\n", i + 1 < fx.size() ? "," : "");
    }
    fprintf(out, "  ]\n}\n");
    fclose(out);

    if (failures == 0) printf("ALL TESTS PASSED (%d seeds, golden.json written)\n", N);
    else               printf("%d FAILURE(S)\n", failures);
    return failures == 0 ? 0 : 1;
}
