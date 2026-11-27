# Pocket AI Automation — Architecture Proposal

**Status:** Architecture proposal; not an implementation or a claim of runtime support.  
**Target:** Android-first, offline-first, user-controlled AI assistant.  
**Current baseline:** Needle 3 Android ARM64 project with an optional localhost Qwen bridge to Mick Lab's LLM AI Server.

## 1. Product direction

Evolve the current Needle 3 Android app into a self-contained AI inference and automation platform. A user should be able to install one app, import or download a supported model, start inference, chat, and invoke prebuilt automations from one interface. The app must not require a second model-hosting app for its normal local-inference path.

The product is model-agnostic at the orchestration layer, not universally compatible with every model file. A model is supported only when its architecture, tokenizer, quantization, operators, context requirements, and license are compatible with an installed inference backend and the device.

## 2. Architectural principles

1. **One app, separable modules:** inference, orchestration, tools, workflow execution, storage, and UI have explicit interfaces.
2. **Offline by default:** no network access is required for local inference or local tools. Network-capable tools are separately permissioned and visibly marked.
3. **Least privilege:** the model never receives direct Android permissions or arbitrary executor access.
4. **Plan is not permission:** model output is untrusted data. A deterministic policy validates every proposed action; user confirmation is required for consequential actions.
5. **Backend independence:** the orchestration layer consumes a common streaming/non-streaming inference API.
6. **Device-aware:** model loading and workflow concurrency are bounded by measured RAM, storage, thermal state, and supported acceleration.
7. **Verifiable releases:** source, dependencies, model metadata, checksums, build outputs, and device test results are recorded. A CI build is not evidence of successful on-device inference.

## 3. High-level component map

```text
Android Application
├── Presentation
│   ├── Chat
│   ├── Model Library / Downloads
│   ├── Automation Gallery
│   ├── Approval Inbox
│   └── Settings / Diagnostics
├── Application Services
│   ├── Conversation & Context Manager
│   ├── Task Router / Orchestrator
│   ├── Model Registry
│   ├── Workflow Catalog & Runner
│   └── Permission / Consent Manager
├── Inference API
│   ├── ModelSession
│   ├── Tokenization / Streaming
│   ├── Resource Governor
│   └── Backend Adapters
│       ├── llama.cpp (first)
│       ├── LiteRT / MediaPipe (later)
│       └── ONNX Runtime (later)
├── Automation API
│   ├── Tool Registry (typed schemas)
│   ├── Policy Validator
│   ├── Approval Gate
│   ├── Execution Journal
│   └── Executors
│       ├── Safe local app actions
│       ├── Android intents / share sheet
│       ├── User-approved file operations
│       └── Optional accessibility workflows
└── Data & Platform
    ├── App-private model metadata
    ├── User-selected model files (SAF)
    ├── Encrypted preferences / secrets
    ├── Conversation database
    └── Android lifecycle / foreground service
```

## 4. Inference subsystem

### 4.1 Common interface

Define an internal `InferenceBackend` contract with operations equivalent to:

- enumerate supported model formats and architectures;
- validate a model manifest before loading;
- load / unload a model session;
- generate text with cancellation and token streaming;
- expose model identity, context limit, quantization, and backend diagnostics;
- release native memory deterministically.

A `ModelSession` owns exactly one loaded model initially. Multi-model residency is out of scope for the first release because it can exhaust mobile RAM.

### 4.2 First backend: llama.cpp

Use a pinned, audited llama.cpp Android integration with JNI (or a maintained Android binding whose native sources and license can be reviewed). GGUF is the first model format. Keep native code behind the inference interface; Kotlin UI and orchestration must not call JNI directly.

The initial model path should support user-selected GGUF files and an optional curated catalogue. Downloads must use HTTPS, show size and license, verify SHA-256, support resume where safe, and never load an incomplete file. Model files are not bundled in the APK.

Do not assume every GGUF model works: verify architecture support against the exact pinned llama.cpp version. Publish compatibility metadata per model.

### 4.3 Future backends

Add LiteRT / MediaPipe and ONNX Runtime only when a concrete supported model and device test justify them. They are adapters, not parallel UI implementations. Backend selection should be explicit and diagnosable; do not silently change model output engines.

### 4.4 Resource governor

Before loading, estimate model file size, mapped/working memory, KV cache from context length, and native overhead. Check available memory and free storage. Set conservative defaults for low-memory devices, allow context reduction, serialize heavy work, and unload on memory pressure. Expose CPU/GPU acceleration only when the device/backend combination is verified; do not promise NPU acceleration from chipset marketing alone.

For the initial iQOO Z10x 6 GB RAM target, use small quantized GGUF models as the first embedded-inference proof. Treat larger models as optional experiments after measured memory and thermal tests. Keep the existing 1.5B Q4 model as a baseline candidate, not a universal default.

## 5. Orchestration and model-agnostic task routing

The orchestrator decides whether a user request is:
- ordinary conversation / reasoning;
- a request to create a plan;
- a request for a supported automation;
- unsupported or requiring external connectivity.

The inference API generates assistant text or a constrained structured proposal. The orchestrator validates schema, tool name, arguments, user intent, and policy. The model is never given an executor object, Android Context, arbitrary function bridge, shell, or unrestricted filesystem access.

Separate conversation history from execution state. Tool outputs are added to context only after execution and must be marked as untrusted observations. Maintain bounded context and explicit truncation behavior.

Needle 3 can remain an initial planner/tool-proposal component, but it should be wrapped behind a planner interface and evaluated against alternatives. Do not bind the platform's future to one model or one planner format.

## 6. Automation subsystem

Each tool has:
- stable identifier and version;
- JSON schema / typed Kotlin argument model;
- required permission declarations;
- risk classification;
- deterministic validation rules;
- executor implementation;
- timeout, cancellation, and audit metadata.

Suggested risk tiers:
- **Tier 0 — read-only/local:** parse user-provided text, calculate, format, summarize local app state.
- **Tier 1 — reversible write:** create or edit an app-owned note/draft; show undo where possible.
- **Tier 2 — external or sensitive:** share content, modify user files, send communications, access network or third-party accounts. Require a clear preview and explicit per-action approval.
- **Tier 3 — prohibited / unsupported:** arbitrary shell, hidden surveillance, credential extraction, silent messaging, destructive bulk operations, or actions outside declared permissions.

The first automation release should use a small, testable set: save note, extract URLs from supplied text, prepare a message draft, and open an Android share/intent flow. Never silently send a message. Accessibility automation, if ever added, must be opt-in, transparent, narrow in scope, and independently reviewed against Android policy.

## 7. Workflow engine and one-button gallery

Represent workflows as versioned declarative graphs, not generated executable code. A workflow definition contains:
- input schema and user-facing description;
- ordered steps referencing registered tools;
- data bindings between typed outputs and inputs;
- branching only through a small, deterministic condition set;
- per-step permission and approval requirements;
- timeout, cancellation, and recovery behavior.

The model may fill workflow inputs or suggest a workflow, but cannot modify the workflow's executable definition at runtime. Each run shows the plan, affected data, and approvals. Persist a run journal so users can inspect what happened and resume only safe, idempotent steps.

## 8. Android platform integration

Use Android Storage Access Framework for user-selected model files. Use app-private storage for indexes, metadata, and sensitive state. A foreground service may be needed for long model downloads or inference sessions, with visible notification and correct lifecycle handling. Respect Doze, background limits, thermal throttling, and process death.

Android intents and share sheets are preferred for cross-app actions. Do not assume background UI control is possible. AccessibilityService is a high-risk optional capability requiring explicit user enablement, prominent disclosure, narrow action allowlists, and policy review. The app should remain useful without accessibility permission.

## 9. Security and privacy model

- Model prompt, model output, downloaded model metadata, and tool results are untrusted.
- No model output is executed as code.
- Tool allowlist and schemas are enforced in app code.
- Every consequential action is previewed and approved by the user.
- Network access is off unless a selected feature requires it; show destination and purpose.
- No API keys or credentials in prompts, logs, crash reports, or model files.
- Redact sensitive data from diagnostics; local logs are bounded and user-clearable.
- Verify downloaded model hashes and record source/license.
- Keep signing keys and release secrets out of source control.
- Threat-model prompt injection in copied text, documents, URLs, and tool results.
- Maintain an emergency kill switch to stop generation and cancel pending actions.

## 10. Current bridge: transition plan

The existing localBridge flavor is a useful temporary proof that the chat UI can talk to a local OpenAI-compatible endpoint. It is not the desired final architecture because it depends on a separately running model server and a port that can vary.

Do not remove the bridge until the embedded runtime passes acceptance tests. Keep it as an optional developer/test adapter during migration, then consider removing the extra-app dependency from the end-user release. The current repository workflow extracts the authoritative Android project from an uploaded ZIP and overlays bridge files into it; audit that archive and overlay before making runtime changes. The current successful CI build is packaging evidence only, not a device inference result.

## 11. Phased implementation and acceptance gates

### Phase 0 — Source and baseline audit
- Identify the authoritative source archive, exact project tree, Gradle/AGP/Kotlin/NDK versions, manifest variants, and current overlay behavior.
- Reproduce the current build from a clean checkout.
- Record the tested APK hash, device install, Qwen chat, history, and action separation.
- Do not modify runtime code until this inventory is complete.

**Gate:** source provenance and reproducible baseline documented; current draft PR reviewed separately.

### Phase 1 — Inference proof of concept
- Add a standalone native llama.cpp backend module behind the Kotlin interface.
- Load one small GGUF from SAF.
- Generate a short response, stream/cancel, unload, and recover from malformed/unsupported model files.
- Add JNI crash and memory diagnostics.

**Gate:** repeatable inference on the target phone without LLM AI Server installed or running; no severe memory/thermal instability in a defined test session.

### Phase 2 — Model manager
- Model manifests, import/download, checksum, license, compatibility checks, storage estimates, deletion, and model switching.
- No automatic model downloads without user confirmation.

**Gate:** corrupt, truncated, unsupported, and low-storage cases fail safely.

### Phase 3 — Unified orchestration
- Route normal chat to embedded inference.
- Route action requests through planner → schema validation → policy → approval → executor.
- Add bounded conversation memory and execution journal.

**Gate:** tests prove model output alone cannot execute a tool; rejected and malformed plans cause no side effects.

### Phase 4 — Workflow gallery
- Versioned workflow definitions, preview, approvals, cancellation, and recovery.
- Ship a small set of useful local workflows first.

**Gate:** workflow tests cover retries, duplicate execution, process death, and permission denial.

### Phase 5 — Additional runtimes and public release
- Add additional backend adapters only for verified model families.
- Publish device compatibility matrix, privacy/security documentation, licenses, and reproducible release process.
- Add opt-in community workflow catalogue with signing/review and safe sandboxed schemas.

**Gate:** security review, supported-device matrix, accessibility review if applicable, and user-facing limitations documented.

## 12. Initial non-goals

- Supporting every model architecture or file format.
- Running multiple large models simultaneously on 6 GB phones.
- Arbitrary shell or unrestricted computer-use automation.
- Silent background messaging or hidden cross-app control.
- Cloud inference as a requirement.
- Claiming NPU/GPU acceleration without measurement.
- Replacing Android permission dialogs with model-generated consent.

## 13. First implementation tasks

1. Audit the authoritative ZIP and generated MainActivity overlay; identify the exact source files and build toolchain.
2. Record the current Qwen chat/history and Needle action routing tests.
3. Select and pin a llama.cpp Android integration only after reviewing upstream license, API stability, Android ABI support, and native build reproducibility.
4. Create the Kotlin inference interface and a fake backend for unit tests before integrating JNI.
5. Build the minimal GGUF load/generate/unload proof of concept in a separate flavor so the working bridge build remains recoverable.

**Decision:** keep the current working app and bridge intact while the embedded runtime is developed behind a separate feature branch/flavor. No replacement of the user's working APK until all gates pass.
