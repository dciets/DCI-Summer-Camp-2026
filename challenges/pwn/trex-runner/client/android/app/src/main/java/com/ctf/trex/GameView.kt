package com.ctf.trex

import android.content.Context
import android.graphics.Bitmap
import android.graphics.BitmapFactory
import android.graphics.Canvas
import android.graphics.Color
import android.graphics.Paint
import android.graphics.RectF
import android.view.MotionEvent
import android.view.SurfaceHolder
import android.view.SurfaceView

/**
 * SurfaceView that runs the fixed-timestep game loop on its own thread and renders the
 * native core's state. Rendering is decoupled from the 60 Hz logical tick; the authoritative
 * simulation only ever advances at tick boundaries (60 Hz; see core/src/game_core.cpp).
 */
class GameView(context: Context) : SurfaceView(context), SurfaceHolder.Callback, Runnable {

    companion object {
        const val TICK_HZ = 60
        const val NS_PER_TICK = 1_000_000_000L / TICK_HZ
        const val FP = 256                 // subpixels per pixel

        // Visible play area width, in SIMULATION pixels. The (portrait) screen is scaled to
        // this width, so obstacles slide in from the screen's RIGHT EDGE (at sim x = VIEW_WIDTH)
        // instead of popping in mid-screen. The narrower this is, the shorter the on-screen
        // reaction window. It MUST stay < WORLD_WIDTH (640 px, in game_core.cpp): obstacles
        // exist in memory out to WORLD_WIDTH but are only drawn within VIEW_WIDTH, and that
        // off-screen band is exactly the read-ahead a Frida solve exploits. With the current
        // speeds the on-screen warning is <=~83 ms (and 0 ms late-game) — below human reaction.
        const val VIEW_WIDTH = 300         // sim px (dino sits at sim x=100, ~1/3 from left)
        const val GROUND_FRAC = 0.72f      // ground line as a fraction of screen height
    }

    private var thread: Thread? = null
    @Volatile private var running = false
    @Volatile private var controller: GameController? = null

    private val snapshot = IntArray(8 + 16 * 3)
    private val paint = Paint(Paint.ANTI_ALIAS_FLAG)

    // Trex sprite drawn in place of the plain rectangle. Decoded once; if the
    // drawable is missing we fall back to the black rect. Swap the sprite by
    // replacing res/drawable-nodpi/trex.png.
    private val trexBitmap: Bitmap? = BitmapFactory.decodeResource(resources, R.drawable.trex)
    private val dinoDest = RectF()

    // Cactus sprite drawn in place of each green obstacle rectangle (same
    // fallback behavior as the trex). Swap res/drawable-nodpi/cactus.png.
    private val cactusBitmap: Bitmap? = BitmapFactory.decodeResource(resources, R.drawable.cactus)
    private val obsDest = RectF()

    init {
        holder.addCallback(this)
        paint.isFilterBitmap = true   // smooth sprite scaling
    }

    /** Begin a game from a server-issued seed/target. Safe to call once the surface exists. */
    fun startGame(seed: Long, targetScore: Int, onEnd: (Boolean, IntArray) -> Unit) {
        controller = GameController(seed, targetScore, onEnd)
    }

    override fun onTouchEvent(event: MotionEvent): Boolean {
        if (event.action == MotionEvent.ACTION_DOWN) controller?.requestJump()
        return true
    }

    override fun surfaceCreated(holder: SurfaceHolder) {
        running = true
        thread = Thread(this).also { it.start() }
    }

    override fun surfaceChanged(h: SurfaceHolder, f: Int, w: Int, ht: Int) {}

    override fun surfaceDestroyed(holder: SurfaceHolder) {
        running = false
        try { thread?.join() } catch (_: InterruptedException) {}
        thread = null
    }

    override fun run() {
        var last = System.nanoTime()
        var acc = 0L
        while (running) {
            val now = System.nanoTime()
            acc += now - last
            last = now

            // Advance fixed logical ticks (catch up if rendering lagged).
            val c = controller
            if (c != null && !c.gameOver) {
                while (acc >= NS_PER_TICK) {
                    if (!c.advanceTick()) break
                    acc -= NS_PER_TICK
                }
            } else {
                acc = 0
            }

            draw()
            // Be nice to the CPU; the accumulator keeps logic at exactly 60 Hz.
            try { Thread.sleep(2) } catch (_: InterruptedException) {}
        }
    }

    private fun draw() {
        val canvas = holder.lockCanvas() ?: return
        try {
            canvas.drawColor(Color.WHITE)

            // Scale the simulation's VIEW_WIDTH (sim px) to the actual (portrait) screen width.
            val scale = width.toFloat() / VIEW_WIDTH       // canvas px per sim px
            val groundY = height * GROUND_FRAC

            paint.color = Color.DKGRAY
            paint.strokeWidth = 2f
            canvas.drawLine(0f, groundY, width.toFloat(), groundY, paint)

            val c = controller
            if (c != null) {
                NativeBridge.nativeSnapshot(snapshot)
                val dinoY = snapshot[0]
                val score = snapshot[4]
                val obstacleCount = snapshot[7]

                // Dino at sim x=100; its feet sit dinoY subpixels above the ground.
                val dinoLeft = 100f * scale
                val dinoBottom = groundY - (dinoY / FP.toFloat()) * scale
                val dinoTop = dinoBottom - 47f * scale
                val dinoRight = dinoLeft + 44f * scale
                val sprite = trexBitmap
                if (sprite != null) {
                    dinoDest.set(dinoLeft, dinoTop, dinoRight, dinoBottom)
                    canvas.drawBitmap(sprite, null, dinoDest, paint)
                } else {
                    paint.color = Color.BLACK
                    canvas.drawRect(dinoLeft, dinoTop, dinoRight, dinoBottom, paint)
                }

                // Obstacles slide in from the right edge: anything past VIEW_WIDTH is off-screen
                // (still in memory — that's the Frida read-ahead band), so we don't draw it.
                for (i in 0 until obstacleCount) {
                    val sx = snapshot[8 + i * 3] / FP.toFloat()       // sim px
                    if (sx > VIEW_WIDTH) continue                     // off the right edge
                    val h = (snapshot[8 + i * 3 + 1] / FP.toFloat()) * scale
                    val left = sx * scale
                    val right = (sx + 25f) * scale
                    val cactus = cactusBitmap
                    if (cactus != null) {
                        obsDest.set(left, groundY - h, right, groundY)
                        canvas.drawBitmap(cactus, null, obsDest, paint)
                    } else {
                        paint.color = Color.rgb(0, 140, 0)
                        canvas.drawRect(left, groundY - h, right, groundY, paint)
                    }
                }

                paint.color = Color.BLACK
                paint.textSize = 16f * scale
                canvas.drawText("Score: $score", 12f * scale, 24f * scale, paint)
                if (c.gameOver) {
                    paint.textSize = 28f * scale
                    canvas.drawText(if (c.won) "YOU WIN" else "GAME OVER", 12f * scale, groundY + 40f * scale, paint)
                }
            }
        } finally {
            holder.unlockCanvasAndPost(canvas)
        }
    }
}
