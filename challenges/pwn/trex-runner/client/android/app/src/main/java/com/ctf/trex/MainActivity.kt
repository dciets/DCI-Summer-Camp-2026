package com.ctf.trex

import android.app.Activity
import android.app.AlertDialog
import android.os.Bundle
import android.widget.Toast
import com.ctf.trex.net.Api
import kotlin.concurrent.thread

/**
 * Orchestrates a round: fetch a seeded session from the server, run the game, then submit
 * the recorded jump ticks for authoritative verification and show the flag on a win.
 */
class MainActivity : Activity() {

    private lateinit var gameView: GameView

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        gameView = GameView(this)
        setContentView(gameView)
        newRound()
    }

    private fun newRound() {
        thread {
            try {
                val session = Api.startSession()
                runOnUiThread {
                    toast("Reach score ${session.targetScore}. Good luck (you'll need more than luck).")
                    gameView.startGame(session.seed, session.targetScore) { won, jumpTicks ->
                        submit(session.jwt, won, jumpTicks)
                    }
                }
            } catch (e: Exception) {
                runOnUiThread { toast("Session error: ${e.message}") }
            }
        }
    }

    private fun submit(jwt: String, localWon: Boolean, jumpTicks: IntArray) {
        thread {
            try {
                val result = Api.verify(jwt, jumpTicks)
                runOnUiThread {
                    if (result.success && result.flag != null) {
                        showFlag(result.flag)
                    } else if (localWon) {
                        // Hint: the win is decided by the server replaying your inputs, not by
                        // the client. Faking the local result won't work — only a jump-input
                        // sequence that genuinely survives the server's simulation is accepted.
                        retryDialog(
                            "Server rejected the run",
                            "The server re-simulated your inputs from the game's seed and they " +
                                "did not survive to the target score. It only accepts a set of " +
                                "jump inputs that actually wins the game when replayed server-side." +
                                "\n\nTry again?"
                        )
                    } else {
                        retryDialog("Game over", "Try again?")
                    }
                }
            } catch (e: Exception) {
                runOnUiThread { toast("Verify error: ${e.message}") }
            }
        }
    }

    private fun showFlag(flag: String) {
        AlertDialog.Builder(this)
            .setTitle("Verified win!")
            .setMessage(flag)
            .setPositiveButton("Play again") { _, _ -> newRound() }
            .setCancelable(false)
            .show()
    }

    private fun retryDialog(title: String, body: String) {
        AlertDialog.Builder(this)
            .setTitle(title)
            .setMessage(body)
            .setPositiveButton("Retry") { _, _ -> recreate() }
            .setCancelable(false)
            .show()
    }

    private fun toast(msg: String) = Toast.makeText(this, msg, Toast.LENGTH_LONG).show()
}
