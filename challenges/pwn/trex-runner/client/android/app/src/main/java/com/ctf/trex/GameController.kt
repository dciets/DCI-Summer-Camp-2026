package com.ctf.trex

/**
 * Drives the deterministic core one tick at a time, records the player's jump ticks (the
 * exact data the server replays), and detects win/lose.
 *
 * Two ways a jump can fire on a given tick:
 *  1. [requestJump] — set by a screen touch (the human path; hopeless at this speed).
 *  2. [shouldJump]  — evaluated every tick; returns false by default. This is the intended
 *     Frida hook point: override it to read [NativeBridge] live state and return true at the
 *     perfect moment. Doing so by hand is impossible; with super-human timing it wins.
 */
open class GameController(
    private val seed: Long,
    private val targetScore: Int,
    private val onEnd: (won: Boolean, jumpTicks: IntArray) -> Unit
) {
    val jumpTicks = ArrayList<Int>(256)

    @Volatile private var pendingTouchJump = false
    @Volatile var gameOver = false; private set
    @Volatile var won = false; private set
    private var ended = false

    init { NativeBridge.nativeInit(seed) }

    /** Called from the touch handler; queues a jump for the next tick. */
    fun requestJump() { pendingTouchJump = true }

    /**
     * Per-tick jump decision. Default: never (humans must use touch). Frida overrides this
     * — see solve/frida_solve.js — to inject super-human timing from live native state.
     */
    open fun shouldJump(): Boolean = false

    /** Advance one logical tick. Returns false once the game has ended. */
    fun advanceTick(): Boolean {
        if (gameOver) return false
        val t = NativeBridge.tick()                 // tick index about to be processed
        val jump = pendingTouchJump || shouldJump()
        pendingTouchJump = false
        if (jump) jumpTicks.add(t)

        NativeBridge.nativeStep(jump)

        if (NativeBridge.gameOver()) finish(false)
        else if (NativeBridge.score() >= targetScore) finish(true)
        return !gameOver
    }

    private fun finish(didWin: Boolean) {
        if (ended) return
        ended = true
        won = didWin
        gameOver = true
        onEnd(didWin, jumpTicks.toIntArray())
    }
}
