# Needle Build-Toolchain Compatibility Audit for Embedded Inference

**Date:** 2026-11-27  
**Scope:** Compare the exact tracked Needle 3 Android source build configuration with the current upstream llama.cpp Android sample. This is an integration-risk audit, not a runtime selection.

## 1. Needle 3 baseline (tracked main source + workflow)

The tracked project source uses:

| Component | Current project setting |
|---|---|
| compileSdk | 36 |
| targetSdk | 36 |
| minSdk | 28 |
| ABI | arm64-v8a only |
| Android Gradle Plugin | 8.10.1 |
| Kotlin Android plugin | 2.1.20 |
| Java/JVM target | 17 |
| Gradle distribution in workflow | 8.11.1 |
| Android NDK | 27.2.12479018 |
| CMake | 3.22.1 |
| Android Build Tools | 36.0.0 |

Evidence:
- Source archive: `app/build.gradle.kts`, root `build.gradle.kts`, `settings.gradle.kts`.
- Workflow: `.github/workflows/build-apk.yml`, SDK setup and Gradle setup steps at audited main commit `8da5a282b8a87d32b9837744fc609a0e0a2f8785`.

The source archive does not include a Gradle wrapper or version catalog. CI installs Gradle 8.11.1. The application has two flavors: offline (no INTERNET permission) and localBridge (localhost HTTP client). Keep both flavors buildable and retain offline manifest checks.

## 2. Current upstream llama.cpp Android sample

Official source:
https://github.com/ggml-org/llama.cpp/tree/master/examples/llama.android

Its current sample configuration differs materially:

| Component | Upstream sample |
|---|---|
| compileSdk / targetSdk | 36 / 36 |
| minSdk | 33 |
| ABIs | arm64-v8a, x86_64 |
| AGP | 8.13.2 |
| Kotlin | 2.3.0 |
| Java/JVM target | 17 |
| NDK | 29.0.13113456 |
| CMake | 3.31.6 |
| CMake project | upstream C++ library and JNI module |

Sources:
- https://github.com/ggml-org/llama.cpp/blob/master/examples/llama.android/app/build.gradle.kts
- https://github.com/ggml-org/llama.cpp/blob/master/examples/llama.android/lib/build.gradle.kts
- https://github.com/ggml-org/llama.cpp/blob/master/examples/llama.android/gradle/libs.versions.toml

The user's device is Android 16 / API 36 / arm64, so it satisfies the sample's minSdk and ABI. The existing app's minSdk 28 does not. Raising the entire app to API 33 solely to adopt the sample would unnecessarily drop Android 9–12 compatibility for existing Needle users.

## 3. Integration options and risks

### Option A — transplant the entire upstream Android sample

Not recommended as the first experiment. It would likely require reconciling the root Gradle plugin, Kotlin, NDK and CMake versions; the sample's minSdk 33; additional libraries and UI; and possibly Gradle wrapper/version catalog changes. This expands the change surface before we have proved the native runtime.

### Option B — isolate llama.cpp as a native library module under our existing app

This is the preferred *experiment shape*, not yet an approved implementation decision.

- Keep the current app module and flavors unchanged.
- Create an experimental module or JNI target with its own CMake configuration.
- Pin an exact llama.cpp commit.
- Build only `arm64-v8a` for the first POC.
- Keep the app minSdk at 28 unless the native dependency demonstrably requires a higher API.
- First test the existing NDK 27.2.12479018 / CMake 3.22.1 combination against the pinned llama.cpp revision. If upstream source requires newer versions, document the minimum and upgrade only the isolated POC workflow first.
- Avoid adding GPU or vendor backends in the first pass; establish reliable CPU load/generate/cancel/unload first.
- Do not merge the new native target into the production build until APK size, 16 KB ELF alignment, GNU_RELRO, ABI packaging, offline permission and lifecycle checks all pass.

Potential risk: current upstream sample uses NDK 29 and CMake 3.31.6, while Needle CI uses NDK 27.2 and CMake 3.22.1. Compatibility cannot be assumed from the general Android guide; it must be proven with the exact pinned source revision and CI.

### Option C — upgrade the entire Android build toolchain

Possible but higher risk. AGP/Kotlin/Gradle/NDK upgrades can affect the existing native Needle static library, CMake link flags, 16 KB alignment checks, APK packaging and signing. Do not do this before Option B proves it is necessary.

## 4. LiteRT-LM integration implications

LiteRT-LM is delivered as a Maven Android artifact, so it may avoid importing llama.cpp's entire CMake project. However, it is a different runtime and uses `.litertlm` model artifacts rather than directly loading the current Q4_K_M GGUF.

Official Android guide:
https://developers.google.com/edge/litert-lm/android

Current upstream release page:
https://github.com/google-ai-edge/LiteRT-LM/releases

Before adding LiteRT-LM to the existing app:
- inspect the exact 0.20.0 Maven AAR metadata and transitive native dependencies;
- compare its minimum compileSdk, minSdk, Kotlin/Java requirements and ABIs with our project;
- pin a specific stable version, never `latest.release` in a reproducible production build;
- verify APK size and native-library packaging;
- begin with CPU backend;
- test GPU library requirements only on the actual Mali firmware;
- preserve `automaticToolCalling = false` and our own policy/approval boundary.

The official skill's sample dependency may lag the newest runtime release; always reconcile skill guidance with the exact release and Android guide.

## 5. Model artifact identity remains unresolved

Prior discussion identifies the model family as `Qwen2.5-1.5B-Instruct-Q4_K_M`, filename previously suggested as `qwen2.5-1.5b-instruct-q4_k_m.gguf`, approximately 1.1 GB. The exact Hugging Face repository/revision, file size, SHA-256, GGUF metadata, tokenizer/template, and actual file path have not been verified.

Do not download or substitute a model yet. The POC must first establish the identity of the user's actual file. A different Q4_K_M file or a converted LiteRT Q8 artifact is not the same artifact.

## 6. POC acceptance gates

The isolated llama.cpp module may proceed to device test only after:
1. pinned upstream commit and source licence recorded;
2. current toolchain compatibility either passes or exact minimum upgrade is justified;
3. both offline and localBridge flavors still compile;
4. no extra network permission is introduced into the offline flavor;
5. native library has correct arm64 ABI and 16 KB alignment;
6. model load failure, cancellation, Activity destruction, low-memory termination and unload/reload are handled;
7. a unit/instrumentation smoke test proves one prompt/response cycle;
8. the exact Q4_K_M model artifact is hash-verified.

No production code changes or runtime choice are made by this audit.
