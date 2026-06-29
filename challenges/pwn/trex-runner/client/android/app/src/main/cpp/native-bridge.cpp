// native-bridge.cpp — JNI glue exposing the deterministic core to Kotlin.
// The core itself (seed expansion, obstacle generation, physics) lives in the native .so,
// so it can't be cheaply read off the JWT/decompiled Kotlin — the intended solve is to
// read the LIVE state below at runtime via Frida and inject jumps with perfect timing.
#include <jni.h>
#include "game_core.h"

extern "C" {

JNIEXPORT void JNICALL
Java_com_ctf_trex_NativeBridge_nativeInit(JNIEnv*, jobject, jlong seed) {
    core_init((uint64_t)seed); // Kotlin Long carries the uint64 bit pattern
}

JNIEXPORT void JNICALL
Java_com_ctf_trex_NativeBridge_nativeStep(JNIEnv*, jobject, jboolean jump) {
    core_step(jump ? 1 : 0);
}

JNIEXPORT jint JNICALL
Java_com_ctf_trex_NativeBridge_nativeProtocolVersion(JNIEnv*, jobject) {
    return core_protocol_version();
}

// Snapshot: out[0..7] = dinoY, dinoVelY, onGround, speed, score, gameOver, tick, obstacleCount
//           then up to 16 triples (x, height, type). out must have length >= 8 + 16*3.
JNIEXPORT void JNICALL
Java_com_ctf_trex_NativeBridge_nativeSnapshot(JNIEnv* env, jobject, jintArray out) {
    const GameState* s = core_state();
    jint buf[8 + GC_MAX_OBSTACLES * 3];
    buf[0] = s->dinoY;  buf[1] = s->dinoVelY; buf[2] = s->onGround; buf[3] = s->speed;
    buf[4] = s->score;  buf[5] = s->gameOver; buf[6] = s->tick;     buf[7] = s->obstacleCount;
    int n = s->obstacleCount;
    for (int i = 0; i < n && i < GC_MAX_OBSTACLES; ++i) {
        buf[8 + i*3 + 0] = s->obstacles[i].x;
        buf[8 + i*3 + 1] = s->obstacles[i].height;
        buf[8 + i*3 + 2] = s->obstacles[i].type;
    }
    jsize len = env->GetArrayLength(out);
    jsize copy = len < (jsize)(8 + n*3) ? len : (jsize)(8 + n*3);
    env->SetIntArrayRegion(out, 0, copy, buf);
}

// Individual getters — convenient Frida read points for the live state.
JNIEXPORT jint JNICALL Java_com_ctf_trex_NativeBridge_tick(JNIEnv*, jobject)          { return core_state()->tick; }
JNIEXPORT jint JNICALL Java_com_ctf_trex_NativeBridge_score(JNIEnv*, jobject)         { return core_state()->score; }
JNIEXPORT jboolean JNICALL Java_com_ctf_trex_NativeBridge_gameOver(JNIEnv*, jobject)  { return core_state()->gameOver != 0; }
JNIEXPORT jboolean JNICALL Java_com_ctf_trex_NativeBridge_onGround(JNIEnv*, jobject)  { return core_state()->onGround != 0; }
JNIEXPORT jint JNICALL Java_com_ctf_trex_NativeBridge_speed(JNIEnv*, jobject)         { return core_state()->speed; }
JNIEXPORT jint JNICALL Java_com_ctf_trex_NativeBridge_dinoY(JNIEnv*, jobject)         { return core_state()->dinoY; }
JNIEXPORT jint JNICALL Java_com_ctf_trex_NativeBridge_obstacleCount(JNIEnv*, jobject) { return core_state()->obstacleCount; }

JNIEXPORT jint JNICALL Java_com_ctf_trex_NativeBridge_obstacleX(JNIEnv*, jobject, jint i) {
    const GameState* s = core_state();
    return (i >= 0 && i < s->obstacleCount) ? s->obstacles[i].x : 0x7fffffff;
}
JNIEXPORT jint JNICALL Java_com_ctf_trex_NativeBridge_obstacleHeight(JNIEnv*, jobject, jint i) {
    const GameState* s = core_state();
    return (i >= 0 && i < s->obstacleCount) ? s->obstacles[i].height : 0;
}
JNIEXPORT jint JNICALL Java_com_ctf_trex_NativeBridge_obstacleType(JNIEnv*, jobject, jint i) {
    const GameState* s = core_state();
    return (i >= 0 && i < s->obstacleCount) ? s->obstacles[i].type : 0;
}

} // extern "C"
