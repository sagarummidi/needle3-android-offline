# Runtime Compatibility Update — 27 November 2026

This document supplements `NEEDLE3_SOURCE_AUDIT_PRELIMINARY.md`. It records a fresh check of official upstream documentation and model artifacts. It does not select a runtime or authorize changes to the production APK.

## 1. Material update: upstream versions have moved

The earlier audit referenced LiteRT-LM 0.18.x and the official Android skill example. Current upstream release discovery now shows LiteRT-LM **v0.20.0** (with v0.19.1 also listed). The official Android skill's sample dependency may lag the main runtime release; do not blindly combine the skill's 0.18.0 dependency with current main documentation.

Sources:
- Releases: https://github.com/google-ai-edge/LiteRT-LM/releases
- Android guide: https://developers.google.com/edge/litert-lm/android
- Official Android skill: https://developer.android.com/agents/skills/device-ai/litert/litert-lm/skill

The current Android guide documents:
- Kotlin API and Gradle artifact `com.google.ai.edge.litertlm:litertlm-android`;
- CPU, GPU and NPU backend configuration;
- background model initialization and explicit `Engine.close()`;
- Kotlin Flow streaming;
- conversation objects and system prompts;
- tool calls, including manual mode via `automaticToolCalling = false`.

Important correction: the skill page itself says its scope excludes tools and NPU, but the broader current LiteRT-LM Android guide documents manual tool calling and NPU configuration. These are different scope statements. We must use the current guide and exact artifact API for implementation, not infer the whole runtime's capabilities from the narrower skill.

## 2. Direct same-family Qwen model exists for LiteRT-LM

Official model repository:
https://huggingface.co/litert-community/Qwen2.5-1.5B-Instruct

The model card lists Apache-2.0 and a Qwen2.5-1.5B-Instruct `.litertlm` variant for LiteRT-LM, including:
`Qwen2.5-1.5B-Instruct_multi-prefill-seq_q8_ekv4096.litertlm`

Published Android measurements are from a Samsung S25 Ultra, not our target phone:
- dynamic-int8 model artifact: 1,598 MB;
- CPU peak RSS: 1,997 MB at context 1,280 and 2,216 MB at context 4,096;
- GPU peak RSS: 1,846 MB at context 1,280 and 1,869 MB at context 4,096;
- decode: 34.25 tokens/s CPU at context 1,280; 26.06 tokens/s CPU at 4,096; 30.88 and 27.30 tokens/s respectively on GPU.

These figures are not a prediction for the iQOO Z10x. Device, Android build, thermal state, memory pressure, backend, context, model artifact and benchmark methodology differ. The model card also says first-run time-to-first-token differs from cached/initialized runs.

This artifact is not the same quantization or file format as a Q4_K_M GGUF. Comparing them directly would conflate runtime and model differences. For a fair runtime comparison, either:
1. use the same exact weights/quantization where both runtimes support them (not yet established); or
2. explicitly label the comparison as an end-to-end product comparison of two model packages, not a runtime-only benchmark.

## 3. llama.cpp Android integration is a strong GGUF compatibility candidate

Official Android guide:
https://github.com/ggml-org/llama.cpp/blob/master/docs/android.md

The upstream Android Studio sample is `examples/llama.android`. It documents:
- GGUF metadata parsing using `GgufMetadataReader`;
- an `AiChat` facade that creates an `InferenceEngine`;
- model loading from app-private storage;
- prompt/template processing and token streaming via Kotlin Flow.

The sample currently declares:
- compileSdk 36;
- minSdk 33;
- targetSdk 36;
- Java 17;
- NDK 29.0.13113456;
- CMake 3.31.6;
- ABI filters `arm64-v8a` and `x86_64`;
- AGP 8.13.2 and Kotlin 2.3.0 in its version catalog.

Our device is API 36 / arm64, so it meets the sample's declared SDK and ABI constraints. That does not prove our app's Gradle/Kotlin/NDK setup is compatible. We must compare the exact app build files and either adapt the sample module or isolate the JNI integration without upgrading the entire app stack unnecessarily.

The upstream build guide documents a portable Android arm64-v8a NDK build and optional KleidiAI acceleration. It explicitly requires `GGML_NATIVE=OFF` for cross-compilation, disables unsupported/unavailable components in the documented command, and warns against setting a global `-march` baseline that excludes older devices.

Sources:
- https://github.com/ggml-org/llama.cpp/blob/master/docs/android.md
- https://github.com/ggml-org/llama.cpp/blob/master/docs/build.md
- https://github.com/ggml-org/llama.cpp/tree/master/examples/llama.android

The upstream example is not a versioned Android SDK contract. Before building, pin an exact commit SHA, preserve the license and notices, inspect submodules/dependencies, and run the upstream sample's own tests. A moving `master` reference is not an acceptable production dependency.

## 4. LiteRT-LM GPU/NPU caveats matter on this device

The official Android guide says GPU use requires optional native library declarations for `libvndksupport.so` and `libOpenCL.so`; NPU setup may require the runtime library directory. These declarations do not prove the device exposes a compatible OpenCL driver or that the runtime can use the MediaTek APU.

The iQOO Z10x is reported by the user as Dimensity 7300 / MT6878 with Mali graphics. We have not established:
- whether the installed firmware exposes the OpenCL library required by LiteRT-LM;
- whether the Mali driver version is supported by the specific LiteRT-LM GPU backend;
- whether a compatible MediaTek NPU backend is available in the public LiteRT-LM distribution;
- whether any NPU path works without vendor-specific binaries or privileged access.

Therefore the first LiteRT-LM comparison must begin with CPU backend, then GPU only after capability detection and a controlled test. NPU acceleration is a research question, not a product promise.

## 5. AppFunctions: useful ecosystem direction, not our first automation dependency

Current Android developer documentation explicitly calls AppFunctions an experimental preview. It is available on Android 16+; caller apps require `EXECUTE_APP_FUNCTIONS` to discover and execute other apps' functions. The page describes integration with Gemini as private preview as of May 2026.

Sources:
- https://developer.android.com/ai/appfunctions
- https://developer.android.com/reference/androidx/appfunctions/AppFunctionAccessLevel

This makes AppFunctions promising for a future ecosystem where participating apps expose typed actions. It does not prove a third-party consumer app can obtain the required permission on ordinary retail devices. We should prototype it separately and never make core app functionality depend on it until an ordinary-app permission and distribution test succeeds.

## 6. Revised runtime candidate matrix

| Criterion | llama.cpp Android sample | LiteRT-LM Android |
|---|---|---|
| Existing Q4_K_M GGUF reuse | Direct format match | Requires a converted `.litertlm` artifact; no direct GGUF loading established |
| Qwen2.5-1.5B model availability | Broad GGUF ecosystem; exact user's artifact must be identified | Official Qwen2.5-1.5B `.litertlm` artifact exists |
| Kotlin integration | Upstream Android sample; API is sample/project code, not a stable Maven SDK | Official Kotlin API distributed through Google Maven |
| Streaming | Kotlin Flow in sample | Kotlin Flow in official API |
| Tool calling | Application must implement its own tool protocol/policy | API supports tools and manual tool-call handling; must set automaticToolCalling=false |
| GPU/NPU | CPU path and hardware-specific kernels; Android sample enables KleidiAI CPU acceleration | CPU/GPU/NPU API, but device backend support must be verified |
| Low-level control | High; JNI/C++ lifecycle and model-specific tuning | Higher-level managed Engine/Conversation API |
| Model ecosystem | GGUF broadly portable across many runtimes | Model artifacts require LiteRT conversion/packaging and supported model implementation |
| Main risk | Native build/ABI/lifecycle integration and API churn | Artifact availability, model conversion, backend/device support and version churn |
| Best first experiment | Load the exact existing GGUF without PocketPal | Load the official Qwen2.5-1.5B LiteRT artifact on CPU |

No score or winner is assigned. The user's exact GGUF artifact and device measurements are required.

## 7. Updated test protocol for both candidates

The POC must use the same device, same Android build, same charging/battery policy, same thermal starting condition, same prompt set and equivalent generation settings. Record:
- exact model filename, SHA-256, format, quantization, architecture, tokenizer and chat template;
- exact runtime release/commit and all Gradle/NDK/CMake versions;
- cold load and warm load time;
- time to first token, prefill tokens/s and decode tokens/s;
- peak process RSS, Java heap, native heap and system available memory;
- context length and KV-cache allocation;
- temperature and sustained speed at 5, 10 and 20 minutes;
- cancel latency, background/foreground behavior and app lifecycle;
- unload/reload and low-memory kill/recovery;
- airplane-mode run with no external service;
- prompt-following, long-context, structured-output and tool-call correctness.

Each run must include at least three repeats after a cold start and preserve raw logs. Report median and range, not a single best run. Stop if the OS reports memory pressure, thermal throttling, app instability or unexpected network traffic.

## 8. Revised next actions

1. Confirm the exact Qwen GGUF artifact the user currently has: filename, size and SHA-256; do not ask them to install or redownload it yet.
2. Audit the current app Gradle/AGP/Kotlin/NDK/CMake versions against the upstream llama.cpp Android sample.
3. Create a separate experimental branch and isolated library module for llama.cpp; do not change the current production branch.
4. Pin an exact llama.cpp commit and record upstream notices and native dependency inventory.
5. Build a minimal compile/load/generate/cancel/unload proof, then test the exact GGUF on the target phone.
6. In a separate branch/module, test LiteRT-LM 0.20.0 (or a newer stable release only after reviewing its release notes) with the official Qwen2.5 artifact; pin the artifact revision and SHA-256.
7. Compare measured outcomes and only then select a default runtime. Keep a model-format adapter interface so a second backend remains possible without promising universal model compatibility.

## 9. Decision status

- **No default inference engine selected.**
- **No model format advertised as universal.**
- **No NPU acceleration claim.**
- **No cross-app accessibility automation dependency.**
- **No production source code changed.**
- **Next deliverable:** reproducible runtime POC and device benchmark, not a broad feature implementation.

