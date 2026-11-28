#include <jni.h>
#include <llama.h>

#include <algorithm>
#include <cstdint>
#include <mutex>
#include <string>
#include <vector>

namespace {
std::mutex g_mutex;
llama_model * g_model = nullptr;
llama_context * g_context = nullptr;
bool g_backend_initialized = false;

std::string from_jstring(JNIEnv * env, jstring value) {
    if (value == nullptr) return {};
    const jchar * chars = env->GetStringChars(value, nullptr);
    if (chars == nullptr) return {};
    const jsize length = env->GetStringLength(value);
    std::string out;
    out.reserve(static_cast<size_t>(length) * 3);
    for (jsize i = 0; i < length; ++i) {
        uint32_t cp = chars[i];
        if (cp >= 0xD800 && cp <= 0xDBFF && i + 1 < length) {
            const uint32_t low = chars[i + 1];
            if (low >= 0xDC00 && low <= 0xDFFF) {
                cp = 0x10000 + ((cp - 0xD800) << 10) + (low - 0xDC00);
                ++i;
            }
        }
        if (cp <= 0x7F) out.push_back(static_cast<char>(cp));
        else if (cp <= 0x7FF) {
            out.push_back(static_cast<char>(0xC0 | (cp >> 6)));
            out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
        } else if (cp <= 0xFFFF) {
            out.push_back(static_cast<char>(0xE0 | (cp >> 12)));
            out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
            out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
        } else {
            out.push_back(static_cast<char>(0xF0 | (cp >> 18)));
            out.push_back(static_cast<char>(0x80 | ((cp >> 12) & 0x3F)));
            out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
            out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
        }
    }
    env->ReleaseStringChars(value, chars);
    return out;
}

jstring to_jstring(JNIEnv * env, const std::string & value) {
    std::vector<jchar> utf16;
    utf16.reserve(value.size());
    for (size_t i = 0; i < value.size();) {
        const uint8_t c = static_cast<uint8_t>(value[i]);
        uint32_t cp = 0xFFFD;
        size_t count = 1;
        if (c < 0x80) cp = c;
        else if ((c & 0xE0) == 0xC0 && i + 1 < value.size()) {
            cp = ((c & 0x1F) << 6) | (static_cast<uint8_t>(value[i + 1]) & 0x3F); count = 2;
        } else if ((c & 0xF0) == 0xE0 && i + 2 < value.size()) {
            cp = ((c & 0x0F) << 12) | ((static_cast<uint8_t>(value[i + 1]) & 0x3F) << 6) |
                 (static_cast<uint8_t>(value[i + 2]) & 0x3F); count = 3;
        } else if ((c & 0xF8) == 0xF0 && i + 3 < value.size()) {
            cp = ((c & 0x07) << 18) | ((static_cast<uint8_t>(value[i + 1]) & 0x3F) << 12) |
                 ((static_cast<uint8_t>(value[i + 2]) & 0x3F) << 6) |
                 (static_cast<uint8_t>(value[i + 3]) & 0x3F); count = 4;
        }
        i += count;
        if (cp <= 0xFFFF) utf16.push_back(static_cast<jchar>(cp));
        else {
            cp -= 0x10000;
            utf16.push_back(static_cast<jchar>(0xD800 + (cp >> 10)));
            utf16.push_back(static_cast<jchar>(0xDC00 + (cp & 0x3FF)));
        }
    }
    return env->NewString(utf16.data(), static_cast<jsize>(utf16.size()));
}

void unload_locked() {
    if (g_context != nullptr) {
        llama_free(g_context);
        g_context = nullptr;
    }
    if (g_model != nullptr) {
        llama_model_free(g_model);
        g_model = nullptr;
    }
}

bool process_tokens(const std::vector<llama_token> & tokens, bool output_last, std::string & error) {
    if (tokens.empty()) { error = "empty_prompt_tokens"; return false; }
    llama_batch_ext * batch = llama_batch_ext_init(g_context);
    if (batch == nullptr) { error = "batch_allocation_failed"; return false; }
    const int32_t batch_limit = static_cast<int32_t>(std::min<uint32_t>(llama_n_batch(g_context), 128));
    bool ok = true;
    for (size_t offset = 0; offset < tokens.size() && ok; offset += static_cast<size_t>(batch_limit)) {
        llama_batch_ext_clear(batch);
        const size_t end = std::min(tokens.size(), offset + static_cast<size_t>(batch_limit));
        for (size_t i = offset; i < end; ++i) {
            const int32_t idx = llama_batch_ext_add_token(batch, 0, tokens[i]);
            if (idx < 0) { error = "batch_add_token_failed"; ok = false; break; }
            const llama_pos pos = static_cast<llama_pos>(i);
            if (!llama_batch_ext_set_pos(batch, idx, &pos)) { error = "batch_set_position_failed"; ok = false; break; }
            if (output_last && i + 1 == tokens.size()) llama_batch_ext_set_output_logits(batch, idx, true);
        }
        if (ok && llama_process(g_context, LLAMA_PROCESS_TYPE_DECODE, batch) != 0) {
            error = "prompt_decode_failed";
            ok = false;
        }
    }
    llama_batch_ext_free(batch);
    return ok;
}
} // namespace

extern "C" JNIEXPORT jstring JNICALL
Java_com_local_needle3_EmbeddedQwenBridge_nativeBuildInfo(JNIEnv * env, jobject) {
    const char * info = llama_print_system_info();
    return to_jstring(env, info != nullptr ? info : "llama.cpp system info unavailable");
}

extern "C" JNIEXPORT jint JNICALL
Java_com_local_needle3_EmbeddedQwenBridge_nativeLoadModel(JNIEnv * env, jobject, jstring jPath) {
    std::lock_guard<std::mutex> lock(g_mutex);
    if (g_model != nullptr && g_context != nullptr) return 0;
    const std::string path = from_jstring(env, jPath);
    if (path.empty()) return -1;
    if (!g_backend_initialized) {
        llama_backend_init();
        g_backend_initialized = true;
    }
    llama_model_params model_params = llama_model_default_params();
    model_params.n_gpu_layers = 0; // Conservative CPU-only first pass for 6 GB devices.
    model_params.load_mode = LLAMA_LOAD_MODE_MMAP; // Stream GGUF weights from file-backed pages.
    g_model = llama_model_load_from_file(path.c_str(), model_params);
    if (g_model == nullptr) return -2;

    llama_context_params context_params = llama_context_default_params();
    context_params.n_ctx = 1024;
    context_params.n_batch = 128;
    context_params.n_ubatch = 64;
    context_params.n_seq_max = 1;
    context_params.n_threads = 2;
    context_params.n_threads_batch = 2;
    g_context = llama_init_from_model(g_model, context_params);
    if (g_context == nullptr) {
        llama_model_free(g_model);
        g_model = nullptr;
        return -3;
    }
    return 0;
}

extern "C" JNIEXPORT jstring JNICALL
Java_com_local_needle3_EmbeddedQwenBridge_nativeGenerate(JNIEnv * env, jobject, jstring jUserPrompt, jint maxTokens) {
    std::lock_guard<std::mutex> lock(g_mutex);
    if (g_model == nullptr || g_context == nullptr) return to_jstring(env, "ERROR:model_not_loaded");
    if (maxTokens <= 0 || maxTokens > 256) return to_jstring(env, "ERROR:invalid_token_limit");
    // Each request is an independent chat turn: discard the previous KV cache before
    // decoding from position zero, otherwise subsequent prompts reuse stale context.
    llama_memory_clear(llama_get_memory(g_context), true);
    const std::string user = from_jstring(env, jUserPrompt);
    if (user.empty() || user.size() > 8192) return to_jstring(env, "ERROR:prompt_empty_or_too_long");

    const std::string prompt =
        "<|im_start|>system\nYou are a helpful offline assistant. Be accurate and concise. "
        "If unsure, say so. Never claim to have performed an action.\n<|im_end|>\n"
        "<|im_start|>user\n" + user + "\n<|im_end|>\n<|im_start|>assistant\n";
    const llama_vocab * vocab = llama_model_get_vocab(g_model);
    std::vector<llama_token> tokens(prompt.size() * 2 + 64);
    int32_t n_tokens = llama_tokenize(vocab, prompt.data(), static_cast<int32_t>(prompt.size()),
                                      tokens.data(), static_cast<int32_t>(tokens.size()), false, true);
    if (n_tokens < 0) {
        tokens.resize(static_cast<size_t>(-n_tokens));
        n_tokens = llama_tokenize(vocab, prompt.data(), static_cast<int32_t>(prompt.size()),
                                  tokens.data(), static_cast<int32_t>(tokens.size()), false, true);
    }
    if (n_tokens <= 0 || n_tokens > 900) return to_jstring(env, "ERROR:prompt_token_limit");
    tokens.resize(static_cast<size_t>(n_tokens));
    std::string error;
    if (!process_tokens(tokens, true, error)) return to_jstring(env, "ERROR:" + error);

    llama_sampler * sampler = llama_sampler_chain_init(llama_sampler_chain_default_params());
    if (sampler == nullptr) return to_jstring(env, "ERROR:sampler_init_failed");
    llama_sampler_chain_add(sampler, llama_sampler_init_greedy());
    std::string output;
    output.reserve(static_cast<size_t>(maxTokens) * 8);
    // Keep generation inside the fixed 1024-token context, even for long prompts.
    const int generation_limit = std::min<int>(maxTokens, 1024 - n_tokens);
    for (int step = 0; step < generation_limit; ++step) {
        const llama_token token = llama_sampler_sample(sampler, g_context, -1);
        if (llama_vocab_is_eog(vocab, token)) break;
        char piece[256];
        const int32_t piece_size = llama_token_to_piece(vocab, token, piece, sizeof(piece), 0, false);
        if (piece_size > 0) output.append(piece, static_cast<size_t>(piece_size));
        if (step + 1 < maxTokens) {
            llama_batch_ext * batch = llama_batch_ext_init(g_context);
            if (batch == nullptr) { error = "generation_batch_allocation_failed"; break; }
            const int32_t idx = llama_batch_ext_add_token(batch, 0, token);
            const llama_pos pos = static_cast<llama_pos>(tokens.size() + static_cast<size_t>(step));
            const bool added = idx >= 0 && llama_batch_ext_set_pos(batch, idx, &pos) &&
                               llama_batch_ext_set_output_logits(batch, idx, true);
            const int32_t rc = added ? llama_process(g_context, LLAMA_PROCESS_TYPE_DECODE, batch) : -1;
            llama_batch_ext_free(batch);
            if (rc != 0) { error = "generation_decode_failed"; break; }
        }
    }
    llama_sampler_free(sampler);
    if (!error.empty()) return to_jstring(env, "ERROR:" + error);
    return to_jstring(env, output);
}

extern "C" JNIEXPORT void JNICALL
Java_com_local_needle3_EmbeddedQwenBridge_nativeUnload(JNIEnv *, jobject) {
    std::lock_guard<std::mutex> lock(g_mutex);
    unload_locked();
}
