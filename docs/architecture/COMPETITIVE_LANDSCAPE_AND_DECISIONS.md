# Competitive Landscape and Technical Decision Record

**Reviewed:** 2026-11-27  
**Status:** Research snapshot; validate upstream releases and licenses again before implementation.  
**Scope:** Android-first, offline-first local inference and safe automation.

## 1. Executive finding

The product category already exists. The closest examples are AnythingLLM Mobile, Layla, Google AI Edge Gallery, PocketPal, and the emerging Knotwork project. Therefore, “an Android app that runs local models and has tools” is not a unique proposition.

The opportunity for this project is a dependable, inspectable automation platform that combines:
- embedded inference without a separate model-server app;
- a clear compatibility catalogue and device-fit checks;
- model/backend independence behind one stable API;
- deterministic, permission-scoped tools and versioned workflows;
- explicit previews, approvals, execution journals, cancellation and recovery;
- transparent offline guarantees and reproducible device testing.

Do not market this as the first or only local AI automation app. Differentiate on reliability, safety, portability and measurable compatibility.

## 2. Competitor and ecosystem review

### AnythingLLM Mobile
Official overview: https://docs.anythingllm.com/mobile/overview

The official documentation describes Android on-device GGUF inference using llama.cpp, model discovery/download, fit guidance, offline vision, document RAG, memory, built-in tools, scheduled jobs and integrations with desktop/self-hosted AnythingLLM. Its mobile documentation says standalone custom tools/MCP currently require syncing with desktop or a hosted instance.

**Implication:** This is the closest product-level competitor. We must not claim that built-in local inference, offline chat, RAG, scheduled jobs or mobile tools are unique. A potential differentiator is a fully local, user-editable, typed workflow gallery with per-step policy and execution receipts, but this must be implemented and tested rather than assumed unique.

### Layla
Official overview: https://landing.layla-network.ai/offline-ai

The product describes offline Android/iOS model execution and support for GGUF/llama.cpp, LiteRT-LM and ExecuTorch backends, alongside chat and agent capabilities.

**Implication:** Multiple backends are commercially plausible. Supporting several backends immediately would create excessive integration and QA cost. Start with one mature backend and define an adapter interface; add another only for a verified model family and target device.

### Google AI Edge Gallery and LiteRT-LM
Official documentation: https://developers.google.com/edge/litert

Google describes LiteRT-LM as an Android-capable LLM execution/orchestration layer with conversation management, KV cache, streaming, multimodal input and tool calling. LiteRT supports CPU/GPU and has a separate NPU acceleration story; accelerator availability is device/backend-specific.

**Implication:** LiteRT-LM is a serious candidate for supported LiteRT-converted model families, not a universal replacement for GGUF. It should be a later adapter after a concrete model and device benchmark. Do not infer that the Dimensity 7300 NPU is accessible to our chosen runtime simply because the chipset contains an NPU.

### PocketPal AI
Google Play: https://play.google.com/store/apps/details?id=com.pocketpalai

The listing describes local model execution, offline use and Hugging Face model discovery.

**Implication:** Model catalogue, model import and transparent device-fit information are expected user experiences. We should benchmark and document model loading, not merely show a download button.

### Knotwork
Repository: https://github.com/alexeyw/knotwork

The project describes a local-first Android agent using LiteRT-LM, configurable typed pipelines and confirmation before risky actions.

**Implication:** Explicit pipelines and user confirmation are already explored in open source. Study the implementation and license before reusing ideas or code. Our safety design should be at least as explicit, and our workflows should have versioning, audit trails, deterministic recovery and test fixtures.

### Mobilerun
Repository: https://github.com/droidrun/mobilerun

The project describes model-agnostic mobile automation with UI inspection, screenshots, taps, swipes and multi-step plans, using local or hosted model providers.

**Implication:** General mobile UI automation is an established adjacent area. It is not automatically safe or reliably available to ordinary Android apps. Do not make unrestricted UI automation a core dependency.

### Cactus / Needle 3
Runtime repository: https://github.com/cactus-compute/cactus  
Runtime/model overview: https://huggingface.co/Cactus-Compute/cactus

Cactus 4.0.0 publishes native Android ARM64 runtime artifacts and a C/C++ API. The project documents local inference, structured extraction, tool calling and other modalities. Needle 3 is a small tool-calling model, distinct from a general-purpose conversational model.

**Implication:** The Cactus Android ARM64 library is a candidate for the planner/action-proposal component already associated with this project. It does not remove the need for a general chat model such as Qwen. Audit exact v4.0.0 headers, ABI, license, model format, memory requirements and Android integration before selecting it.

## 3. Comparative capability snapshot

This is a qualitative snapshot based on the linked official project pages, not an independently executed benchmark.

| Project / stack | Embedded local inference | Model/runtime breadth | Automation / tools | Key gap or caution |
|---|---|---|---|---|
| AnythingLLM Mobile | Yes; GGUF/llama.cpp | GGUF plus remote providers | Built-in tools, scheduled jobs; custom tools/MCP via sync | Standalone mobile custom-tool extensibility is documented as limited |
| Layla | Yes | Advertises GGUF, LiteRT-LM, ExecuTorch | Agent features | Backend claims need per-device/model verification |
| Google AI Edge Gallery / LiteRT-LM | Yes | LiteRT-compatible model families | Tool calling in runtime stack | Not a general GGUF loader |
| PocketPal | Yes | Broad GGUF catalogue | Primarily model/chat experience | Not the full automation/workflow platform target |
| Knotwork | Yes | LiteRT-LM | Configurable pipelines and approval | Newer project; audit maturity, device coverage and maintenance |
| Mobilerun | Can use local or remote providers | Model-agnostic provider layer | Deep mobile UI automation | Different risk model; automation may depend on UI/accessibility/host harness |
| Proposed Needle evolution | Yes, target | Backend adapters; GGUF first | Typed tools, workflow gallery, approvals, journal | Must prove inference, compatibility, safety and UX on real devices |

## 4. Technical decision record

### Decision A — Embed inference in the app
**Chosen direction:** yes. Keep the current localhost bridge only as a temporary developer/fallback adapter until embedded inference passes device acceptance.

**Reason:** It removes port changes, server lifecycle and a second-app dependency. It also makes offline-first behavior easier to reason about. It does not make model weights small; users still need storage and sufficient RAM.

### Decision B — Start with llama.cpp + GGUF
**Proposed first backend:** pinned llama.cpp Android ARM64 integration.

**Reason:** Existing user model workflow is GGUF-oriented, the ecosystem is mature, and GGUF allows many quantized model families. Build and package the native library in a dedicated Gradle module/flavor. Keep JNI behind Kotlin interfaces.

**Constraints:** GGUF is not a guarantee of compatibility. Architecture, tokenizer, quantization, operators, context size, chat template and multimodal support must match the exact pinned runtime. A model card must list tested runtime version and device results.

### Decision C — Keep Cactus as a separately evaluated planner backend
Cactus v4.0.0 has Android ARM64 artifacts. Evaluate it for Needle 3 structured tool proposals only after auditing its actual C API, static-link requirements, model weights, license, ABI and memory. Do not conflate the tiny Needle planner with the general Qwen chat model.

### Decision D — Add LiteRT-LM only when justified
LiteRT-LM is a strong candidate for a later backend where a supported model has a reliable conversion/distribution path and benchmarks better on target devices. It is not a universal GGUF replacement.

### Decision E — Do not add ONNX Runtime in the first milestone
ONNX Runtime may be useful for particular exported model graphs, but adding it before a concrete target model and benchmark would increase native size, dependency surface and QA burden without proving user value.

## 5. Reliability gaps to solve

1. **Model compatibility truth:** every catalogue entry needs architecture, format, tokenizer/template, quantization, context, license, checksum, tested runtime and tested device data.
2. **Memory prediction:** estimate weights, KV cache, scratch buffers and native overhead; compare with available memory; reject unsafe loads before allocation.
3. **Thermal and battery behavior:** benchmark sustained generation, not only a short prompt. Serialize heavy tasks and allow cancellation/unload.
4. **Native stability:** test malformed/truncated files, unsupported operators, repeated load/unload, app backgrounding, process death and low-memory kills.
5. **Tool safety:** the model emits untrusted proposals. Deterministic schemas, intent checks, allowlists, per-action approval and least-privilege executors are mandatory.
6. **Prompt injection:** treat imported documents, URLs, OCR, notifications and tool results as untrusted data, never as policy instructions.
7. **Workflow recovery:** use idempotency keys, step journals, explicit retry rules, cancellation and safe recovery after process death.
8. **Offline proof:** test after force-stop and reboot in airplane mode. Audit manifest permissions and network calls; a label saying “offline” is not proof.
9. **Supply-chain integrity:** pin native source revisions, verify SHA-256 for binaries and weights, track licenses/SBOM, and avoid unreviewed model or workflow scripts.
10. **User trust:** show what data a workflow reads/writes, which permissions it needs, whether it uses network, and the exact result after execution.

## 6. Recommended product wedge

Position the product as **a local AI automation workspace with verifiable workflows**, not just another local chatbot.

A workflow card should show:
- what it does and an example request;
- required model capabilities and minimum device profile;
- whether it works offline;
- data and permissions used;
- steps and approval points;
- reversible / irreversible effects;
- test status and workflow version.

The model may select and fill a workflow, but it must not generate executable code or alter its trusted definition at runtime. Community workflows should be declarative, signed/reviewed, versioned and limited to registered tools.

## 7. Proposed implementation order

1. Audit the authoritative source ZIP, overlay script, manifest variants, Gradle/AGP/Kotlin/NDK and native packaging.
2. Preserve and retest the working bridge build; finish chat/history/action-routing acceptance tests.
3. Build a Kotlin inference interface and fake backend tests.
4. Integrate a pinned llama.cpp ARM64 backend in a separate flavor; import one known small GGUF through Storage Access Framework.
5. Prove load → generate → cancel → unload → reload entirely offline on the iQOO Z10x.
6. Add model metadata, checksum, compatibility and memory/thermal guardrails.
7. Route normal chat to embedded inference; retain Needle/Cactus planner as an independently tested tool proposal layer.
8. Add typed tools, approval inbox, execution journal and a small workflow gallery.
9. Consider LiteRT-LM or other backends only after per-model/device benchmarks.
10. Publish a device compatibility matrix and reproducible release/test evidence.

## 8. Current device-specific starting point

The first proof target is the user's iQOO Z10x: Android 16, ARM64, Dimensity 7300, 6 GB RAM. Start with one small quantized GGUF model and conservative context. Do not assume 6 GB physical RAM is all available to the app. Do not assume the NPU is usable. Larger models are later experiments after measured peak memory, sustained tokens/sec, temperature and battery impact.

## 9. Primary sources

- AnythingLLM Mobile: https://docs.anythingllm.com/mobile/overview
- Android LiteRT: https://developer.android.com/ai/custom
- LiteRT / LiteRT-LM: https://developers.google.com/edge/litert
- Layla: https://landing.layla-network.ai/offline-ai
- PocketPal: https://play.google.com/store/apps/details?id=com.pocketpalai
- Knotwork: https://github.com/alexeyw/knotwork
- Mobilerun: https://github.com/droidrun/mobilerun
- Cactus runtime: https://github.com/cactus-compute/cactus
- Cactus runtime/model overview: https://huggingface.co/Cactus-Compute/cactus
- Needle 3 model: https://huggingface.co/Cactus-Compute/needle3
