# Pinned llama.cpp Android Sample Source Review

**Review date:** 2026-11-27  
**Upstream repository:** https://github.com/ggml-org/llama.cpp  
**Reviewed commit:** `4c7344447cb1727f1e2f982febc99a8f88dcb77f`  
**Commit title:** `[Inkling 2] Support nvfp4 pass-through (#33062)`  
**License at reviewed revision:** MIT (retain copyright and permission notice).

This pins the source inspected for a reproducible POC. It is not a recommendation to import the sample wholesale.

## 1. Exact upstream Android module requirements

Reviewed source files:
- `examples/llama.android/lib/build.gradle.kts`
- `examples/llama.android/lib/src/main/cpp/CMakeLists.txt`
- `examples/llama.android/lib/src/main/cpp/ai_chat.cpp`
- `examples/llama.android/lib/src/main/java/com/arm/aichat/InferenceEngine.kt`
- `examples/llama.android/lib/src/main/java/com/arm/aichat/internal/InferenceEngineImpl.kt`
- `examples/llama.android/lib/src/main/java/com/arm/aichat/gguf/GgufMetadataReader.kt`
- `examples/llama.android/gradle/wrapper/gradle-wrapper.properties`
- `examples/llama.android/gradle/libs.versions.toml`

Exact upstream toolchain at the pinned commit:
- Gradle wrapper 8.14.3
- AGP 8.13.2
- Kotlin 2.3.0
- Java 17
- NDK 29.0.13113456
- CMake 3.31.6
- compileSdk/targetSdk 36
- minSdk 33
- arm64-v8a and x86_64 ABIs

The Android sample CMake project itself declares CMake 3.31.6. The llama.cpp repository root CMake declares a lower minimum, but that does not mean the sample's custom JNI wrapper can be built with our existing CMake 3.22.1 unchanged.

## 2. Native architecture observations

The sample exposes a Kotlin `InferenceEngine` interface:
- `loadModel(path)`
- `setSystemPrompt(prompt)`
- `sendUserPrompt(message, predictLength)` as a Flow of generated text
- `bench(...)`
- `cleanUp()` to unload the model
- `destroy()` to free backends and cancel the engine scope

Its implementation serializes operations on `Dispatchers.IO.limitedParallelism(1)`, publishes state through `StateFlow`, and uses a native cancellation flag checked in the generation loop. Native unload frees the sampler, chat templates, batch, context and model; shutdown frees llama backends.

This is a useful lifecycle reference. However, the class is a singleton and its init path launches asynchronously; our app should expose a well-defined repository/service lifecycle rather than letting an Activity own native engine state.

## 3. Critical target-device concern: sample defaults are not suitable to copy blindly

The inspected native wrapper hardcodes:
- `DEFAULT_CONTEXT_SIZE = 8192`
- `BATCH_SIZE = 512`
- `N_THREADS_MIN = 2`
- `N_THREADS_MAX = 4`
- a sampler temperature of 0.3

An 8,192-token context plus KV cache can materially increase RAM usage. On a 6 GB Android phone, these defaults must not be copied into production without a measured memory budget. Start with a conservative configurable context (e.g. 1,024 or 2,048 only as a test point, not a final recommendation), inspect actual model metadata, reserve memory for Android/UI/Needle, and increase only after stress tests.

The sample truncates an overlong user prompt before decoding, but the inspected code retains the original pre-truncation token count when advancing its context position. This path deserves a regression test and correction before reuse; do not assume the sample's overflow handling is a complete production policy.

The sample's native context and model pointers are process-global. It supports one loaded model session at a time, which is a reasonable first design for our phone's memory budget, but the ownership, cancellation and destruction semantics must be wrapped and tested carefully.

## 4. What we can reuse conceptually

- GGUF metadata reader and model compatibility checks.
- Kotlin Flow streaming interface.
- Explicit engine state model.
- Serialized native operations.
- A clean load / generate / cancel / unload / destroy lifecycle.
- ARM64 CPU feature detection and upstream KleidiAI support where compatible.

Do not copy the demo's UI, singleton, hard-coded 8k context, 512 batch, or all dependencies without review.

## 5. POC build path

The first POC should not transplant the entire upstream sample. Build a small isolated ARM64 JNI module around the pinned llama.cpp commit. Keep the current Needle app Gradle plugin/Kotlin versions unless a specific build error proves an upgrade necessary.

A CI experiment should:
1. pin `4c7344447cb1727f1e2f982febc99a8f88dcb77f` and verify it is checked out exactly;
2. use NDK 29.0.13113456 and CMake 3.31.6 for the upstream sample-compatible baseline, initially in a separate workflow/job;
3. test whether the native library can be packaged by the existing AGP 8.10.1 / Kotlin 2.1.20 app without importing upstream UI modules;
4. build only arm64-v8a;
5. verify 16 KB ELF alignment, GNU_RELRO, symbols, APK size, ABI and offline manifest;
6. include model-load failure, context-overflow, cancellation, unload/reload and Activity-destruction tests.

If the existing AGP 8.10.1 module cannot consume the native library cleanly, evaluate the smallest isolated module/toolchain upgrade. Do not upgrade the entire app until required and measured.

## 6. Remaining POC blockers

- Exact local Qwen GGUF file path, SHA-256 and GGUF metadata remain unknown.
- We have not built this pinned upstream revision for our app.
- We have not tested the engine on the iQOO Z10x.
- CPU throughput, memory, thermal behavior and battery draw are unknown.
- Mali GPU acceleration is not part of the first POC.
- No inference backend is selected for production.

**Decision:** use this pinned upstream commit as a reproducible research baseline only. Continue with an isolated compile/load POC after model artifact identity is confirmed.
