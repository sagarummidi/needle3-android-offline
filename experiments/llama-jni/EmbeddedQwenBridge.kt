package com.local.needle3

/**
 * Experimental embedded GGUF runtime. This class is deliberately separate from
 * NeedleBridge: it uses llama.cpp and does not replace the Cactus Needle engine.
 */
class EmbeddedQwenBridge {
    companion object {
        init { System.loadLibrary("needle_llama_jni") }
    }

    external fun nativeBuildInfo(): String
    external fun nativeLoadModel(modelPath: String): Int
    external fun nativeGenerate(prompt: String, maxTokens: Int = 192): String
    external fun nativeUnload()
}
