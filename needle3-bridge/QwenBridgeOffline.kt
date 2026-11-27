package com.local.needle3

import android.content.Context

/** Offline flavor deliberately has no socket client or INTERNET dependency. */
object QwenBridge {
    const val isAvailable: Boolean = false
    data class Settings(val endpoint: String, val model: String)

    fun settings(context: Context): Settings = Settings("http://127.0.0.1:11434", "")
    fun saveSettings(context: Context, endpoint: String, model: String) {
        throw UnsupportedOperationException("Qwen bridge is not included in the offline-only flavor")
    }
    fun testConnection(context: Context): String =
        throw UnsupportedOperationException("Qwen bridge is not included in the offline-only flavor")
    fun askLocalQwen(context: Context, prompt: String, history: List<Pair<String, String>>): String =
        "Qwen bridge is not included in the zero-network APK."
}
