package com.ctf.trex.net

import com.ctf.trex.BuildConfig
import org.json.JSONArray
import org.json.JSONObject
import java.io.BufferedReader
import java.math.BigInteger
import java.net.HttpURLConnection
import java.net.URL

/**
 * Minimal blocking HTTP client for the verification server. Call from a background thread.
 * Base URL is baked in at build time from the SERVER_URL env var (see client/.env);
 * it defaults to the Android emulator's host alias (10.0.2.2) -> your local server.
 */
object Api {
    // Set at build time via BuildConfig.SERVER_URL; reassignable for tests.
    var baseUrl: String = BuildConfig.SERVER_URL

    data class Session(val jwt: String, val seed: Long, val targetScore: Int)
    data class VerifyResult(val success: Boolean, val flag: String?)

    /** POST /session -> issued JWT; also decodes the (visible) seed for the local sim. */
    fun startSession(): Session {
        val body = post("/session", JSONObject())
        val jwt = body.getString("jwt")
        val target = body.getInt("targetScore")
        return Session(jwt, seedFromJwt(jwt), target)
    }

    /** POST /verify -> { success, flag? }. */
    fun verify(jwt: String, jumpTicks: IntArray): VerifyResult {
        val payload = JSONObject()
        payload.put("jwt", jwt)
        payload.put("jumpTicks", JSONArray().apply { jumpTicks.forEach { put(it) } })
        val body = post("/verify", payload)
        return VerifyResult(body.optBoolean("success", false), body.optString("flag", null))
    }

    /** The JWT payload is plain base64url; the seed is intentionally readable client-side. */
    private fun seedFromJwt(jwt: String): Long {
        val payloadB64 = jwt.split(".")[1]
        val json = JSONObject(String(android.util.Base64.decode(payloadB64, android.util.Base64.URL_SAFE)))
        // seed is a uint64 decimal string; keep the 64-bit pattern via BigInteger.toLong().
        return BigInteger(json.getString("seed")).toLong()
    }

    private fun post(path: String, json: JSONObject): JSONObject {
        val conn = (URL(baseUrl + path).openConnection() as HttpURLConnection).apply {
            requestMethod = "POST"
            doOutput = true
            connectTimeout = 8000
            readTimeout = 8000
            setRequestProperty("Content-Type", "application/json")
        }
        conn.outputStream.use { it.write(json.toString().toByteArray()) }
        val stream = if (conn.responseCode in 200..299) conn.inputStream else conn.errorStream
        val text = stream.bufferedReader().use(BufferedReader::readText)
        return JSONObject(text)
    }
}
