package com.ctf.trex

/**
 * JNI surface to the deterministic native core (libgamecore.so). The whole simulation —
 * seed expansion, obstacle generation, physics, collision — runs in native code, so the
 * game cannot be cheaply precomputed from the (visible) JWT seed. The intended solve reads
 * the LIVE state here at runtime (Frida) and injects jumps at the right tick.
 */
object NativeBridge {
    init { System.loadLibrary("gamecore") }

    /** (Re)start a game from a uint64 seed (passed as the Long bit pattern). */
    external fun nativeInit(seed: Long)

    /** Advance exactly one logical tick; jump=true applies the jump impulse if grounded. */
    external fun nativeStep(jump: Boolean)

    /** Protocol version implemented by the native core. */
    external fun nativeProtocolVersion(): Int

    /** Fill out[] with the state snapshot (see native-bridge.cpp for layout). */
    external fun nativeSnapshot(out: IntArray)

    // Convenience live-state getters (handy Frida read points).
    external fun tick(): Int
    external fun score(): Int
    external fun gameOver(): Boolean
    external fun onGround(): Boolean
    external fun speed(): Int
    external fun dinoY(): Int
    external fun obstacleCount(): Int
    external fun obstacleX(i: Int): Int
    external fun obstacleHeight(i: Int): Int
    external fun obstacleType(i: Int): Int
}
