# Embedded Runtime Spike and Acceptance Plan

**Date:** 2026-11-27  
**Branch:** design/pocket-ai-automation-architecture  
**Purpose:** choose an embedded Android inference backend from measured evidence, not assumptions.

## 1. Decision

Do not hardwire the product to a runtime yet.

Run two bounded spikes behind the same Kotlin interface:

- **A: llama.cpp Android binding + one known GGUF model.** The upstream repository now includes an Android Studio/Kotlin example, GGUF metadata reader, AiChat facade, and Kotlin Flow token streaming. It also documents NDK ARM64 builds and portable CPU feature detection.
- **B: LiteRT-LM Kotlin Android API + one officially supported .litertlm model.** The API documents CPU/GPU/NPU backend choices, asynchronous streaming, multimodal inputs and manual tool calling. Use automaticToolCalling=false if tools are enabled; the app must own policy and execution.

References:
- https://github.com/ggml-org/llama.cpp/blob/master/docs/android.md
- https://github.com/ggml-org/llama.cpp/blob/master/docs/build.md
- https://developers.google.com/edge/litert-lm/android
- https://developers.google.com/edge/litert-lm/overview

## 2. Shared application contract

Create a Kotlin interface before adding either runtime:

~~~kotlin
interface InferenceBackend : AutoCloseable {
    val backendId: String
    suspend fun inspect(model: ModelDescriptor): ModelCompatibility
    suspend fun load(model: ModelDescriptor, options: InferenceOptions): ModelSession
    override fun close()
}

interface ModelSession : AutoCloseable {
    val modelInfo: LoadedModelInfo
    fun generate(
        request: GenerationRequest,
        onToken: (String) -> Unit
    ): GenerationResult
    fun cancel()
    override fun close()
}
~~~

The exact suspend/Flow shape should match the app's existing coroutine/dependency baseline after the source ZIP audit. This is an interface sketch, not code to paste into the current source archive blindly.

Requirements:
- UI and orchestrator depend only on the contract.
- Native handles are owned by one session and closed deterministically.
- Only one heavyweight model is resident in the first release.
- Every generation has cancellation and a bounded output limit.
- Errors are typed: unsupported model, invalid file, insufficient memory, backend unavailable, cancelled, native failure.
- The backend never receives Android action executors or secrets.

## 3. Device and model test set

First target: iQOO Z10x, Android 16, ARM64, Dimensity 7300, 6 GB physical RAM.

Use the user's already-tested small GGUF model as the llama.cpp baseline only after verifying the exact file identity and SHA-256. For LiteRT-LM, use one official model artifact with a documented Android path. Do not assume a GGUF can be loaded by LiteRT-LM.

Record for every test:
- exact model filename, repository, revision, license and SHA-256;
- model architecture, tokenizer/chat template, quantization and context;
- backend library version, native ABI, Android API and build commit;
- free RAM before load, peak app/native memory if observable, model load time;
- first-token latency, steady-state tokens/sec, total generation time;
- device temperature before/after and sustained behavior over repeated prompts;
- cancellation latency, unload/reload behavior and app lifecycle behavior;
- CPU/GPU/NPU backend actually selected, with logs/evidence;
- crash/ANR, thermal throttling, low-memory kill, storage and battery observations.

Never compare one backend using a different model or quantization and call the result a runtime-only benchmark.

## 4. Minimum proof-of-concept tests

1. Import a model through Android Storage Access Framework; persist the URI permission or copy safely into app-private model storage.
2. Inspect GGUF/LiteRT metadata before load; reject unsupported format/architecture and truncated files.
3. Load one model on a background dispatcher; UI remains responsive.
4. Generate a short answer and stream tokens into the chat.
5. Cancel generation; confirm native work stops and session remains recoverable.
6. Unload and reload the model repeatedly; check native memory returns to baseline.
7. Force-stop/relaunch; verify model metadata remains but no stale native handle is reused.
8. Run in airplane mode after the model is already present; verify inference requires no network.
9. Test low-storage and low-memory preflight failures; do not crash or corrupt files.
10. Test long prompt/context and repeated generations for thermal behavior.
11. Verify no tool executes from model output in this spike.
12. Run on at least one additional ARM64 phone before advertising general compatibility.

## 5. Runtime selection scorecard

Score 1–5 with evidence; do not score untested claims.

| Criterion | Weight |
|---|---:|
| Stable inference on target phone | 25% |
| Supported model coverage relevant to users | 15% |
| Memory, thermal and battery behavior | 15% |
| Streaming, cancellation and lifecycle | 10% |
| Native build reproducibility / maintenance | 10% |
| Acceleration available on actual devices | 10% |
| Licensing and redistribution clarity | 5% |
| APK size and dependency footprint | 5% |
| Model import and metadata support | 5% |

A runtime is not selected merely because it compiles. It must pass the target-device acceptance suite.

## 6. Native integration and supply-chain controls

- Pin a specific upstream release/commit; do not use a floating master dependency in production.
- Audit the exact license and all bundled native dependencies before shipping.
- Build ARM64 reproducibly in GitHub Actions with pinned NDK/CMake versions.
- Keep model weights outside the APK; import/download only after explicit user action.
- Verify SHA-256 before marking a model install complete.
- Preserve notices and source-offer obligations for distributed native binaries.
- Keep JNI/native code in a dedicated module and isolate crashes from UI state as far as Android permits.
- Avoid global CPU -march flags; preserve portable ARM64 compatibility and runtime feature detection.
- Do not enable GPU/NPU code paths without checking vendor libraries, manifest declarations and target-device execution.

## 7. Integration with the automation engine

The runtime produces text or a structured proposal. It does not execute tools.

Required flow:

User request → task classifier/router → selected model session → optional structured tool proposal → schema parser → original-intent validator → risk policy → user preview/approval → typed executor → execution journal → result returned to model/UI.

For the LiteRT-LM adapter, disable automatic tool calling and handle tool proposals manually. For llama.cpp, parse any tool-call representation as untrusted output; never execute a tool merely because the model emitted JSON or a function-like string.

The current Needle planner can remain a separately selectable proposal model. The user-facing chat model and planner need not be the same model. If one model performs both roles, it still passes the same deterministic policy.

## 8. Model-agnostic support definition

Do not advertise “any model.” Publish a compatibility matrix with these fields:

- format and architecture;
- tokenizer and chat template;
- quantization and required operators;
- text / vision / audio capabilities;
- backend and pinned version;
- tested Android API, ABI, RAM class and accelerator;
- minimum recommended storage and context;
- license and redistribution restrictions;
- measured load time, tokens/sec and peak memory;
- known limitations.

A model is “supported” only after the relevant test suite passes. A model that technically loads but crashes under realistic context or overheats the device is not supported.

## 9. Exit criteria

The embedded backend spike is successful only when:
- it runs without the LLM AI Server app installed or active;
- a model can be imported and loaded entirely on-device;
- chat and follow-up context work;
- token streaming and cancellation work;
- model unload/reload is stable;
- offline mode is verified;
- low-memory/invalid-model cases fail safely;
- a recorded benchmark and device test report are attached to the commit.

Only then should the app's default chat route move from the bridge adapter to the embedded backend.


## 10. Target-device-specific compatibility gates (research update)

The reference device is MediaTek Dimensity 7300 / MT6878, ARM64, Mali GPU, 6 GB RAM, Android 16. Do not treat general chipset support as proof that a specific LLM runtime backend is supported.

### llama.cpp

The upstream Android documentation now includes a minimal Kotlin library example:
- GGUF metadata inspection from either a Storage Access Framework Uri or app-private File;
- a single InferenceEngine obtained through an AiChat facade;
- model loading, system prompt, token generation as Kotlin Flow;
- cleanup/unload and destroy methods;
- CPU feature detection for Arm and x86 hardware.

The Android guide describes CPU acceleration up to Arm SME2 and x86 AMX and documents NDK ARM64 cross-compilation. This is the most direct format match for the user's existing Qwen2.5 1.5B Q4_K_M GGUF.

Important: this is an upstream example/minimal frontend, not a separately versioned stable Android SDK. Its sample lifecycle implementation must be reviewed and adapted for cancellation, cleanup threading, memory preflight and error recovery before production use. Pin an exact llama.cpp commit; never build from floating master.

Reference:
https://github.com/ggml-org/llama.cpp/blob/master/docs/android.md

### LiteRT-LM

The official Android API supports CPU, GPU and NPU configuration, token streaming, multimodal input and manual tool calling. Use automaticToolCalling=false; the app must own tool validation and execution.

However:
- LiteRT-LM uses .litertlm artifacts, not GGUF. The user's current GGUF cannot be loaded directly.
- A Qwen2.5-1.5B-Instruct .litertlm artifact exists, but the currently listed Q8 package is about 1.6 GB and published benchmark memory figures are from a Samsung S25 Ultra, not this phone.
- The LiteRT-LM Android GPU backend requires libOpenCL.so and libvndksupport.so. The target phone's actual OpenCL runtime availability is not yet verified.
- General LiteRT documentation lists Dimensity 7300/MT6878 for its CompiledModel NPU path. The separate LiteRT-LM MediaTek NPU deployment table currently lists MT6989 and MT6991 model artifacts, not MT6878. Do not claim LiteRT-LM NPU acceleration on this phone without a matching model/backend test.
- The official LiteRT-LM Android skill for version 0.18.0 reports Kotlin 2.4.0 metadata. The current app uses Kotlin Gradle Plugin 2.1.20, AGP 8.10.1 and compileSdk 36. Compile compatibility must be proven in a separate build before integration.

References:
- https://developers.google.com/edge/litert-lm/android
- https://developers.google.cn/edge/litert/next/litert_lm_npu
- https://developers.google.com/edge/litert/next/mediatek
- https://github.com/google-ai-edge/gallery

### Benchmark fairness

The first llama.cpp test must load the exact GGUF file already used by the user. The LiteRT-LM test will use a different .litertlm artifact/quantization unless a genuinely equivalent conversion is found. Report these as model/runtime package comparisons, not as a pure runtime-only benchmark.

### Additional acceptance checks

- Verify actual CPU/GPU/NPU backend from runtime logs; do not infer from the SoC name.
- Test GPU fallback and CPU-only mode when OpenCL is missing.
- Check model file integrity, supported architecture, tokenizer and chat template before loading.
- Test context budget and KV-cache memory at multiple prompt lengths.
- Test cancel during prefill and during decode; verify native work stops and a subsequent generation succeeds.
- Verify cleanup on Activity recreation, app backgrounding and process death.
- Record memory before model load, after load, during generation and after unload.
- Do not allow both the Qwen chat model and a second large model to remain resident by default on a 6 GB phone.
