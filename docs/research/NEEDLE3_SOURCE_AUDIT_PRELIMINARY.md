# Needle 3 Current Source Audit — Preliminary Findings

**Audit date:** 2026-11-27  
**Repository:** https://github.com/sagarummidi/needle3-android-offline  
**Audited main commit:** 8da5a282b8a87d32b9837744fc609a0e0a2f8785  
**Status:** Exact tracked source and workflow inspected. Runtime selection and implementation are deliberately deferred.

## 1. Exact source identity

The ZIP tracked by the audited Git commit is needle3-redesigned-source.zip, recovered from the user's Library. Its Git blob SHA exactly matches the blob reported by GitHub for the repository's tracked file.

| Artifact | Size | SHA-256 | Git blob SHA |
|---|---:|---|---|
| needle3-redesigned-source.zip (tracked main source) | 20,154 bytes | dd4b9294a7a36e85fd47a2c8a430aed45d33d365910526bd92e499dc1d0d8014 | b541f15440f9d4b22a749ae7581291e18da5df00 |
| needle3-android-apk-project.zip, (separate later Library upload) | 24,694 bytes | 85775e620d03949d7b587db0b3bf05fdaf92ce4ff8f1296e7197f295c564b027 | f6c9c53341738a2e5ccc71973d07efd72419ec23 |
| needle3-android-apk-project-safety-hardened.zip (separate candidate) | 24,285 bytes | b4e421bbf5554e9ac7545a10ea657553f14f58bcf6029c9bb92ffca2349c415e | 38ea220c89bc6829ab1cddea7a2975c9c0b16d4e |

These are distinct source versions. The latter two are not the archive currently tracked by the audited main commit. Do not mix files between them without an explicit, reviewed source migration.

The Library copy of release-signing-final (2).patch also differs from the current repository patch blob. The workflow uses the repository's own patch and runs patch --dry-run before applying it. A dry run of the Library patch against the exact tracked ZIP succeeded for its three source-project files; this does not replace a CI run with the exact repository patch.

## 2. Current application behavior

### Inference routing

The current source has two distinct routes:

- **Qwen button:** calls the optional local HTTP bridge. The main-branch workflow replaces the source-set bridge with needle3-bridge/QwenBridge.kt, which calls an OpenAI-compatible server at loopback port 11434 by default.
- **Run button:** invokes the embedded Needle 3 native model and displays its structured response. It does not call Qwen.

Therefore, the successful arithmetic response through Qwen verifies the current bridge route, not embedded Qwen inference.

The current workflow overlay's expected insertion points were checked against the exact tracked ZIP. All expected source anchors occur exactly once before transformation: Qwen button field, Qwen action row, old Qwen call, catch message, status message, lifecycle insertion point and the ScrollView property fix. The tracked ZIP does not already declare qwenHistory, so the overlay's insertion creates one declaration. This validates the current source/overlay match at the inspected commit; the overlay should still gain explicit post-transform uniqueness checks.

### Needle 3 model and native lifecycle

- The app loads needle3.cact from the APK asset, copies it into app-private storage, and verifies SHA-256 before use.
- JNI maps the model file with mmap and calls the dedicated Needle 3 C API: needle_load, needle_init, needle_complete and needle_reset.
- Native state is process-global and guarded by a mutex. The model mapping is retained for process lifetime because this API surface has no unload/destroy call.
- needle_load must return exactly zero for success. The workflow verifies the pinned model and native-library checksums, header declarations and exported symbols.
- This is a compact tool-selection model/runtime, not a general-purpose GGUF/Qwen chat runtime. It cannot load an arbitrary GGUF file.

The current main workflow also verifies ARM64-only packaging, offline INTERNET permission absence, 16 KB ELF LOAD alignment, GNU_RELRO constraints, APK ZIP alignment and release certificate identity when release signing is requested.

## 3. Confirmed safety and correctness gaps

These findings are from the exact tracked ZIP, not from the later safety-hardened candidate.

### A. No deterministic intent gate before Needle inference

MainActivity.runNeedle() invokes nativeComplete() for every prompt sent through Run. There is no app-side ToolPolicy in the tracked ZIP that determines whether the original request explicitly authorized a particular action.

The app checks model-produced success, confidence and validation.ungrounded fields. These are useful model-quality signals, but they are not an authorization boundary. The model must be treated as an untrusted proposer.

This explains why the arithmetic request produced a process_clipboard proposal. The reported confidence was 0.3819, below the app's 0.70 threshold, and the user confirmed that only JSON was displayed; no action was executed. The test demonstrates proposal generation, not safe action execution.

### B. ToolExecutor does not validate original intent or argument grounding

ToolExecutor.executeConfirmed(context, calls) checks the tool name against a when allow-list, but it does not receive the original user prompt and does not validate JSON arguments against a schema or deterministic intent policy.

Consequences:
- extract_urls can store model-supplied URL records without proving those URLs were in the request.
- organize_github_repo stores model-supplied repository fields locally without checking them against an exact GitHub URL in the prompt. It does not access GitHub.
- process_clipboard stores a local note and does not read the system clipboard. It checks only that the supplied note value is nonblank.
- prepare_message copies a nonblank body to the clipboard after approval; it never sends a message.
- organize_file stores a pending proposal only; it does not read, move, rename or delete files.

The approval dialog is valuable, but it does not replace deterministic intent/argument validation.

### C. Approval UI state is not tied to a stable proposal

The tracked source has an empty approveButtonOrHide() method. Each eligible result adds a new approval button, but the activity does not retain and remove the previous button. The button calls confirmAndExecute() against mutable activity fields (pendingCalls and pendingConfidence) rather than a stable immutable proposal object bound to the exact prompt and arguments.

The dialog displays the current mutable proposal, so this is not evidence of a bypass by itself; it is a stale-control and auditability defect. The redesign should bind every approval to a proposal ID, original request, exact canonical arguments hash, risk tier and expiry.

### D. Reset and lifecycle are incomplete

- The workflow adds qwenHistory to the activity, but the injected history is not cleared by the source's existing resetSession(). Reset therefore clears Needle state but may leave Qwen's recent-turn context in memory.
- Needle's process-global context is reset only when the user presses Reset; the tracked runNeedle() does not reset before each independent action request.
- onDestroy() calls worker.shutdown(), but does not cancel an active inference or HTTP request, await completion, or prevent queued callbacks from targeting a destroyed Activity.
- Qwen HTTP generation is non-streaming, has a long read timeout, and has no cancellation path.

### E. Execution and persistence need stronger semantics

- The approval positive-button handler calls the executor on the UI thread. File writes and clipboard actions should be dispatched away from the main thread.
- JSONL writes have no transaction ID, idempotency key, structured result state or recovery marker.
- The app has no per-tool risk levels, undo/compensation contract, durable execution journal, or replayable workflow run trace.
- The app has no automated src/test suite in the tracked source ZIP. VALIDATION.md is a manual validation plan, not an executable test suite.

### F. The bridge is local by application policy, not by OS sandbox

The localBridge flavor adds Android's broad INTERNET permission and usesCleartextTraffic=true. Its current bridge validates loopback endpoints in application code. That is a useful restriction, but it is not an OS-enforced network sandbox. The offline flavor has no INTERNET permission and remains the correct zero-network build.

## 4. Current workflow audit

The current main-branch workflow is more complete than the older workflow file found in the Library:

- safely extracts the tracked ZIP after rejecting absolute and parent-traversal ZIP paths;
- applies only the three source-project files from the release patch, excluding the workflow hunk;
- performs a patch dry run before applying the patch;
- overlays the local Qwen client and setup UI;
- applies the ScrollView.isFillViewport Kotlin property correction;
- downloads immutable-revision Needle artifacts and verifies SHA-256, header signatures and archive exports;
- builds both offline and localBridge debug variants for non-release runs;
- checks offline INTERNET absence, localBridge INTERNET presence, ARM64 packaging, 16 KB alignment, GNU_RELRO, APK ZIP alignment and release certificate fingerprint.

Gaps:
- workflow dependencies use mutable major tags such as actions/checkout@v4, setup-java@v4, android-actions/setup-android@v3, gradle/actions/setup-gradle@v4 and upload-artifact@v4, not immutable action commit SHAs;
- there is no checksum/pinned Git blob assertion for the source ZIP or patch before transformation;
- the Qwen overlay checks for required strings but does not assert all inserted anchors are unique after transformation;
- the workflow does not run unit tests, static analysis, policy tests or physical-device inference tests;
- the bridge APK receives only limited manifest/host checks compared with the offline APK's more extensive packaging checks.

A successful workflow run proves the build and its declared artifact checks, not actual inference stability, model compatibility, action safety or target-device performance.

## 5. Research findings that change the product comparison

### Knotwork — strongest architecture reference

https://github.com/alexeyw/knotwork

Knotwork's current README identifies version 0.15.0 as a pre-release, Apache-2.0 Android API 34+ app. It already combines on-device LiteRT-LM inference, typed editable pipeline graphs, MCP tools, local model management and human approval. Its security documentation describes SQLCipher-protected chat/memory/run traces, Keystore-wrapped secrets, persistent pending approvals with exact tool arguments, model-call metadata and migration/recovery handling.

It is not a drop-in dependency: the project explicitly warns that APIs and persisted formats are not stable before 1.0.0, is maintained by one developer, and does not intend to operate other apps' screens or execute arbitrary generated code. Study its domain/data/presentation boundaries, risk model, workflow graph, execution trace and recovery patterns; do not wholesale fork it without a separate maintenance and licence review.

### Automatist — strongest test and workflow-engine reference

https://github.com/atj393/automatist-android

Automatist is Apache-2.0, uses a provider router and WorkManager scheduling, advertises 407 JVM unit tests, and supports on-device/offline MediaPipe .task models. It explicitly does not support GGUF or .litertlm in its current MediaPipe runtime path. Its ADR explains that an oversized input can terminate the process with native SIGABRT, so it applies both character-level truncation and token-level preflight. Its scheduling documentation honestly treats WorkManager as approximate under Doze and OEM battery management.

Study its provider abstraction, token-budget guards, secure model manifest/download flow, scheduling guarantees and test strategy. Do not adopt its MediaPipe runtime as a GGUF loader.

### HandleIT AI — broad ecosystem reference, licence caution

https://github.com/Mavaebrook/HandleIT-Android

The repository describes local MNN/GGUF inference, 40+ tools, workflows, MCP, Skills, ToolPkg, marketplace, terminal and workspace capabilities. Its main code is LGPL-3.0-only and the build requires additional external archives and a terminal submodule. Study the feature taxonomy and extension ecosystem; do not copy code until LGPL and every bundled/submodule licence are reviewed.

### Coati Agent and MagicPhone — automation boundary references

- https://github.com/coati-os/coati-agent — PolyForm Noncommercial 1.0.0; commercial use needs a separate licence. Accessibility-driven operation also creates a distribution-policy risk.
- https://github.com/fazakis/magicphone — MIT or Apache-2.0; user-selected apps, explicit approvals and typed scripts, but it uses AccessibilityService and cloud model context. Study approval/pause/stop UX, not its cross-app automation assumption.

### Runtime candidates — no selection made

| Candidate | What it offers | Main uncertainty |
|---|---|---|
| llama.cpp Android Kotlin example | Direct GGUF support, GGUF metadata inspection, streaming Kotlin Flow, load/unload lifecycle, portable ARM CPU kernels; MIT | Example API is not a stable separately versioned Android SDK; must pin and build a reproducible native integration; target-device performance unknown |
| LiteRT-LM Kotlin | Official Android API; CPU/GPU/NPU backend options, streaming, multimodal input and tool calls; Apache-2.0 | Uses .litertlm, not GGUF; model artifacts differ; runtime/Gradle/Kotlin compatibility and Mali OpenCL/NPU availability need target-device tests |
| ExecuTorch | Broad model/runtime ecosystem; BSD-style licence | Android Kotlin/Java integration and model export/operator/backend support need proof; more conversion/build complexity |
| MNN | Mobile/edge inference; Apache-2.0 | Exact Qwen model path, GGUF interoperability, JNI API, acceleration and maintenance need proof |
| MLC-LLM | Compiled model packages and mobile GPU backends | Per-model compilation and device-specific OpenCL/Vulkan paths increase build and compatibility complexity |
| MediaPipe LLM Inference | .task Android path and mature examples | Not a GGUF loader; Automatist documents maintenance-only status for its current use and severe native context-overflow failure mode |
| Cactus Needle 3 | Existing compact tool-selection model and C API; model repository declares Apache-2.0 | Not a general chat runtime; process-global native API has no unload surface in the current integration |

### A useful LiteRT-LM model discovery

The LiteRT Community publishes a Qwen2.5-1.5B-Instruct .litertlm artifact, so LiteRT-LM is a genuine candidate for the same model family rather than a purely theoretical alternative. The currently listed Q8 artifact is about 1.6 GB. The published Android benchmark is from a Samsung S25 Ultra, not the target iQOO device; it reports roughly 2.0–2.2 GB peak RSS depending on context. This is not proof it will fit or perform well on a 6 GB Dimensity 7300 phone.

The exact current GGUF model file and quantization used by PocketPal must be identified before a fair runtime comparison. A Q4 GGUF and Q8 LiteRT artifact are not a runtime-only comparison.

## 6. Platform and model-safety constraints

- Google Play's AccessibilityService policy restricts autonomous general-purpose action planning/execution. Do not make AccessibilityService the default automation substrate.
- Android AppFunctions is available from Android 16, but cross-app discovery/execution requires EXECUTE_APP_FUNCTIONS; whether an ordinary third-party app can obtain that permission in the intended deployment context must be tested, not assumed.
- LiteRT-LM supports manual tool calling: set automaticToolCalling=false, receive model-proposed calls, and route them through our own schema, intent, risk and approval gates. Never use automatic execution for consequential actions.
- WorkManager is appropriate for deferrable persistent work, not exact-time guarantees or unrestricted continuous inference.
- Model files should be imported/downloaded outside the APK, SHA-256 verified, licensed per artifact, inspected for architecture/tokenizer/template/quantization, and stored under app-private storage. Never load arbitrary executable scripts as skills.

## 7. Candidate architecture principles

These are proposed design constraints for the next architecture revision, not final framework selections:

1. One backend-neutral inference contract with separate adapters for supported formats.
2. One active large model session per device by default; preflight available memory, model size, context budget and estimated KV cache before load.
3. GGUF as the first compatibility target because the user's existing Qwen file is GGUF; LiteRT-LM remains a comparison candidate.
4. Model output is always untrusted. A deterministic intent parser and schema validator must bind every proposal to the original request.
5. Approval is bound to immutable proposal ID + original request hash + canonical arguments hash + tool version + expiry.
6. Tool registry uses typed inputs/outputs, per-tool risk tiers, least privilege, idempotency, execution receipts and explicit undo/compensation where possible.
7. Workflow packages are declarative data, versioned and signed; no arbitrary shell, Python, JavaScript or downloaded APK execution.
8. Every workflow has a durable run record, state machine, bounded retries/timeouts, cancellation, recovery and clear user-visible progress.
9. Community skills are reference instructions, not executable permissions. Pin source commit, licence and provenance; review and test before inclusion.
10. No autonomous cross-app screen control as a core promise. Prefer first-party APIs, explicit intents, SAF, AppFunctions where authorized, share sheets and user-confirmed handoffs.

## 8. Next verification work — still no implementation decision

1. Capture the exact PocketPal GGUF filename, size, SHA-256, architecture metadata, quantization, context and chat template.
2. Build a separate llama.cpp Android Kotlin proof-of-concept from a pinned upstream commit and load that exact GGUF without PocketPal or an HTTP bridge.
3. In a separate experimental branch, test LiteRT-LM with the published Qwen2.5-1.5B artifact; resolve Kotlin/Gradle metadata compatibility before adding it to the main app.
4. Measure cold/warm load, first token, sustained tokens/sec, peak RSS, native heap, temperature, cancellation, unload/reload and low-memory recovery on the iQOO Z10x.
5. Add executable unit tests for intent parsing, tool schemas, argument grounding, approval binding, idempotency and failure recovery before expanding automation.
6. Review exact repository revisions and subdirectory licences for any component considered for reuse.
7. Only then record a decision with evidence, rejected alternatives, confidence and rollback plan.

**This audit does not modify application source, replace the Qwen bridge, select a runtime, or authorize merging PR #2.**


## 9. Target-device inference implications — additional research

The target device is identified in prior device diagnostics as MediaTek Dimensity 7300 / MT6878, ARM64, Mali GPU, with 6 GB RAM. This matters because generic runtime support does not prove that a specific LLM model/backend package is supported.

### LiteRT and MediaTek NPU are not interchangeable claims

Google's general LiteRT documentation lists Dimensity 7300 (MT6878) among supported MediaTek NeuroPilot SoCs for the CompiledModel API. However, the separate LiteRT-LM NPU deployment page currently lists only MT6989 and MT6991 model artifacts for its MediaTek LLM path. It does not list MT6878. Therefore:

- General LiteRT NPU support for MT6878 is encouraging but does not prove LiteRT-LM can run an LLM on this phone's NPU.
- Do not promise MediaTek NPU acceleration for the target device until the exact LiteRT-LM model package and backend are validated on the phone.
- The LiteRT-LM MediaTek guide requires a SoC-matched .litertlm artifact, NDK r28b or newer for its documented source build, a MediaTek dispatch library and vendor runtime libraries.
- The current Qwen2.5 .litertlm model card is not evidence of an MT6878-specific NPU package.

Official references:
- https://developers.google.com/edge/litert/next/mediatek
- https://developers.google.cn/edge/litert/next/litert_lm_npu (MediaTek table and build instructions)
- https://developers.google.com/edge/litert-lm/android (Kotlin API CPU/GPU/NPU configuration)

### GPU preflight

LiteRT-LM's Android GPU backend requires libOpenCL.so and libvndksupport.so to be available to the app. The actual presence and working behavior of these libraries on the iQOO device has not been established. The app should query backend availability and fall back to CPU rather than assume that a Mali GPU implies a usable OpenCL path.

### Qwen model artifact and memory caveat

A Qwen2.5-1.5B-Instruct .litertlm artifact exists in LiteRT Community. The listed Q8 package is approximately 1.6 GB, and the public Android benchmark is from a Samsung S25 Ultra with roughly 2.0–2.2 GB peak RSS depending on context. Those measurements are not transferable to the target iQOO device.

The user's current PocketPal model is reported as Qwen2.5 1.5B Q4_K_M GGUF, but its exact filename, revision, size and SHA-256 have not yet been captured. The first apples-to-apples test should import that exact GGUF into the llama.cpp spike. A LiteRT-LM Q8 artifact is a separate model/runtime package comparison, not a pure runtime comparison.

### Build compatibility gate

The exact tracked Android project uses AGP 8.10.1, Kotlin Gradle Plugin 2.1.20, compileSdk 36, targetSdk 36 and minSdk 28. The official LiteRT-LM Android skill for 0.18.0 states that its AAR carries Kotlin 2.4.0 metadata. The current project has no Hilt, so the skill's Hilt-specific failure example does not directly apply; nevertheless, the Kotlin/AGP/Gradle dependency combination must be tested in an isolated flavor before any runtime dependency is added.

### Additional target-device benchmark requirements

Record:
- actual model file hash and metadata;
- backend selected and runtime-reported availability;
- app PSS/native heap before load, after load and after unload;
- first-token and sustained decode rates;
- prompt prefill latency and context usage;
- cancellation latency;
- thermal status before/after repeated runs;
- low-memory process kill, recovery and reload behavior;
- CPU fallback behavior if GPU/NPU is absent or fails.

No acceleration claim should be published based solely on a SoC family list or an optional native library declaration.


## 10. AppFunctions permission finding — verified against Android 16 source

The earlier wording that AppFunctions caller availability merely needed further testing is now more precise.

- The Android 16 QPR2 AOSP framework manifest declares android.permission.EXECUTE_APP_FUNCTIONS with protectionLevel internal|privileged and comments that it is currently only granted to privileged system apps.
- Knotwork's Android 16 AppFunctions end-to-end test documents the same AOSP permission protection level and reports that a developer-installed caller on a stock emulator cannot obtain the grant through pm grant or appops.
- Android's public AppFunctions API documentation says that a caller needs EXECUTE_APP_FUNCTIONS to discover/execute another app's functions. An app can execute functions it defines itself without that cross-app permission.
- Newer framework/API documentation describes Android-certified caller roles and access levels, but that does not change the Android 16 stock-device restriction relevant to this project.

References:
- https://android.googlesource.com/platform/frameworks/base/+/refs/heads/android16-qpr2-release/core/res/AndroidManifest.xml
- https://github.com/alexeyw/knotwork/blob/main/app/src/androidTest/java/app/knotwork/android/AppFunctionsEndToEndTest.kt
- https://developer.android.com/reference/kotlin/android/app/appfunctions/AppFunctionManager.html

Conclusion for the Android 16 target: do not design our public app around calling arbitrary third-party AppFunctions. AppFunctions may still be useful for exposing our own app's declared workflows to privileged system agents, where the OEM/system grants access. This is a capability exposure mechanism, not a universal app-automation API.


## 11. Later safety-hardened ZIP — useful candidate, not yet production-ready

The separate Library archive needle3-android-apk-project-safety-hardened.zip contains a ToolPolicy.kt and a revised MainActivity. It is not the ZIP tracked by the audited main commit and has not passed Android Gradle/NDK CI or target-device testing. Its README explicitly says its policy smoke suite was run against lightweight stubs and that the modified candidate has not been built or installed.

What it improves:
- deterministic pre-inference eligibility: Needle is skipped for ordinary questions and raw JSON prompts;
- explicit negation/informational request rejection;
- URL and GitHub owner/repository argument checks against the original prompt;
- note content must be present in the prompt;
- removal of misleading organize_file and process_clipboard tools;
- process-global Needle context reset before each independent action;
- immutable snapshots of calls, confidence and source prompt for the approval button;
- stale approval view removal when a new Run request starts;
- final policy validation repeated inside ToolExecutor before writes/copying.

What still needs correction or testing:
- the negation regex does not cover common forms such as "not", "cannot", "can't", "won't" and "shouldn't"; e.g. "I will not save a note" may still be classified as an explicit save request;
- the informational/negation regex can also block a positive action if quoted user text contains a negated phrase; parsing must distinguish quoted payload from the user's instruction;
- URL normalization lowercases the entire URL and strips trailing slashes, which can conflate case-sensitive paths or distinct resources. Canonicalization should lowercase only scheme/host and preserve path/query/fragment semantics;
- duplicate tool calls and unexpected extra argument keys are not explicitly rejected;
- save_note has no explicit upper size bound;
- prepare_message validates non-empty/bounded text but does not bind the generated draft to user-supplied facts; the approval preview remains essential;
- the approval executor still runs from the AlertDialog positive-button callback on the main thread;
- resetSession() nulls pendingApprovalView but does not remove the old View from the feed;
- the ZIP does not include executable unit tests for ToolPolicy; SAFETY_TEST_CASES.md is a manual test list;
- the Qwen history/reset integration in the current main-branch overlay still needs a deliberate merge: reset must clear both Needle context and Qwen history, and the Qwen route must remain independent of the action gate.

Conclusion: this ZIP is a promising source of safety improvements, not a patch to copy wholesale. Port the policy as a pure, tested domain component; strengthen negation and URL parsing; bind approvals to immutable proposal IDs and hashes; move execution off the UI thread; then build and test on the target device.
