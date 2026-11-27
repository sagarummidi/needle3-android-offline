package com.local.needle3

import android.content.Context
import org.json.JSONArray
import org.json.JSONObject
import java.net.HttpURLConnection
import java.net.URI
import java.net.URL

/** OpenAI-compatible client for Mick Lab's on-device LLM AI Server. */
object QwenBridge {
    const val isAvailable: Boolean = true
    private const val PREFS = "local_qwen_settings"
    private const val DEFAULT_ENDPOINT = "http://127.0.0.1:11434"

    data class Settings(val endpoint: String, val model: String)
    private data class ServedModel(val id: String, val loaded: Boolean)

    fun settings(context: Context): Settings {
        val prefs = context.getSharedPreferences(PREFS, Context.MODE_PRIVATE)
        val endpoint = prefs.getString("endpoint", DEFAULT_ENDPOINT) ?: DEFAULT_ENDPOINT
        val model = prefs.getString("model", "") ?: ""
        return Settings(endpoint, model)
    }

    fun saveSettings(context: Context, endpoint: String, model: String) {
        val normalized = normalizeEndpoint(endpoint)
        context.getSharedPreferences(PREFS, Context.MODE_PRIVATE).edit()
            .putString("endpoint", normalized)
            .putString("model", model.trim())
            .apply()
    }

    fun testConnection(context: Context): String {
        val cfg = settings(context)
        val health = JSONObject(request(cfg, "/health", "GET"))
        if (health.optString("status") != "ok") {
            throw IllegalStateException("The local API responded, but its health status was not OK")
        }
        val models = fetchModels(cfg)
        val selected = chooseModel(cfg, models)
        return "Connected to LLM AI Server. Loaded model: $selected (${models.count { it.loaded }} loaded)"
    }

    fun askLocalQwen(context: Context, prompt: String, history: List<Pair<String, String>>): String {
        val cfg = settings(context)
        val model = chooseModel(cfg, fetchModels(cfg))
        val messages = JSONArray()
            .put(JSONObject().put("role", "system").put("content", "You are the reasoning and conversation engine in a private Android assistant. Answer the user's request clearly. You do not execute tools, access files, browse the internet, or claim actions happened. If a task requires an action, explain that the separate approved action layer handles it."))
        history.takeLast(6).forEach { (user, assistant) ->
            messages.put(JSONObject().put("role", "user").put("content", user))
            messages.put(JSONObject().put("role", "assistant").put("content", assistant))
        }
        messages.put(JSONObject().put("role", "user").put("content", prompt))
        val payload = JSONObject().apply {
            put("model", model)
            put("messages", messages)
            put("temperature", 0.25)
            put("max_tokens", 512)
            put("stream", false)
        }
        val response = JSONObject(request(cfg, "/v1/chat/completions", "POST", payload.toString()))
        val choice = response.optJSONArray("choices")?.optJSONObject(0)
            ?: throw IllegalStateException("Local model returned no completion choice")
        val message = choice.optJSONObject("message")
        val content = message?.optString("content", "")?.trim().orEmpty()
        if (content.isBlank()) {
            val reason = message?.optString("reasoning_content", "")?.take(180).orEmpty()
            throw IllegalStateException(if (reason.isBlank()) "Local model returned an empty response" else "Model returned reasoning but no final answer")
        }
        return content
    }

    private fun chooseModel(cfg: Settings, models: List<ServedModel>): String {
        val loaded = models.filter { it.loaded }
        if (loaded.isEmpty()) {
            throw IllegalStateException("API server is running, but no model is loaded. Load your Qwen profile in LLM AI Server first.")
        }
        if (cfg.model.isNotBlank()) {
            if (loaded.none { it.id == cfg.model }) {
                throw IllegalStateException("Configured model '${cfg.model}' is not currently loaded. Loaded: ${loaded.joinToString { it.id }}")
            }
            return cfg.model
        }
        return loaded.first().id
    }

    private fun fetchModels(cfg: Settings): List<ServedModel> {
        val body = JSONObject(request(cfg, "/v1/models", "GET"))
        val rows = body.optJSONArray("data") ?: JSONArray()
        return (0 until rows.length()).mapNotNull { index ->
            val row = rows.optJSONObject(index) ?: return@mapNotNull null
            val id = row.optString("id").trim()
            if (id.isBlank()) return@mapNotNull null
            val status = row.optJSONObject("status")?.optString("value", "") ?: ""
            ServedModel(id, status.equals("loaded", ignoreCase = true))
        }
    }

    private fun request(cfg: Settings, path: String, method: String, body: String? = null): String {
        val endpoint = normalizeEndpoint(cfg.endpoint)
        val connection = (URL(endpoint + path).openConnection() as HttpURLConnection).apply {
            requestMethod = method
            connectTimeout = 3500
            readTimeout = if (method == "POST") 240000 else 8000
            setRequestProperty("Accept", "application/json")
            if (body != null) {
                doOutput = true
                setRequestProperty("Content-Type", "application/json; charset=utf-8")
            }
        }
        try {
            if (body != null) connection.outputStream.use { it.write(body.toByteArray(Charsets.UTF_8)) }
            val code = connection.responseCode
            val stream = if (code in 200..299) connection.inputStream else connection.errorStream
            val response = stream?.bufferedReader(Charsets.UTF_8)?.use { it.readText() } ?: ""
            if (code !in 200..299) {
                val detail = runCatching {
                    val json = JSONObject(response)
                    json.optJSONObject("error")?.optString("message") ?: json.optString("error")
                }.getOrDefault(response.take(240))
                val hint = when (code) {
                    404 -> "Endpoint not found. Check the server port and app version."
                    503 -> "The local model server is busy or resetting. Wait and retry."
                    else -> detail.ifBlank { "HTTP $code" }
                }
                throw IllegalStateException("LLM AI Server HTTP $code: $hint")
            }
            return response
        } catch (error: java.net.ConnectException) {
            throw IllegalStateException("Cannot reach 127.0.0.1. Open LLM AI Server and tap Start API/WebUI; confirm its port matches the saved endpoint ${cfg.endpoint}.", error)
        } finally {
            connection.disconnect()
        }
    }

    private fun normalizeEndpoint(value: String): String {
        val input = value.trim().trimEnd('/')
        require(input.isNotBlank()) { "Local API endpoint is required" }
        val uri = try { URI(input) } catch (error: Exception) {
            throw IllegalArgumentException("Enter a valid local URL such as http://127.0.0.1:11434", error)
        }
        val host = uri.host?.lowercase().orEmpty()
        require(uri.scheme.equals("http", true) && (host == "127.0.0.1" || host == "localhost")) {
            "Only this phone's loopback server is allowed. Use http://127.0.0.1:11434"
        }
        require(uri.userInfo == null && uri.query == null && uri.fragment == null &&
            (uri.path.isEmpty() || uri.path == "/" || uri.path == "/v1")) {
            "Enter only the local server base URL; no credentials, query or fragment"
        }
        val port = if (uri.port == -1) 11434 else uri.port
        require(port in 1..65535) { "Port must be between 1 and 65535" }
        return "http://$host:$port"
    }
}
