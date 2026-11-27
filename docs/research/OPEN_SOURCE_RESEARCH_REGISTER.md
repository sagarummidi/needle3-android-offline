# Open-Source Research Register: Candidate Projects, Skills and Platform Constraints

**Research date:** 2026-11-27  
**Status:** Discovery register; NOT an architecture decision or approval to reuse code.  
**Scope:** Publicly discoverable repositories and official documentation relevant to an Android-first local inference + automation platform. This is a bounded research snapshot, not a claim that every GitHub repository has been found. Re-run searches before implementation because projects and licenses change.

## 1. Important research correction

The first architecture proposal was incomplete as a competitor survey. Directly relevant Android products discovered in this pass include Automatist, HandleIT AI, Amaya, Coati Agent, MagicPhone, PrismLocal, Open Horizon, HushAI, Enclave and MA OpenAssistant. Several already combine local inference with some agent or workflow capabilities.

Do not claim that the proposed product is first, unique, or the only Android app with embedded inference and automation.

## 2. Direct Android product / codebase candidates

The following are candidates for source-level study. “Study” does not mean copy, fork, embed, or adopt. Before reuse, inspect exact commit, licence, transitive dependencies, model licences, build reproducibility, maintenance, permissions and real-device evidence.

| Project | Publicly described capabilities | Potential research value | Cautions / unknowns |
|---|---|---|---|
| https://github.com/atj393/automatist-android | Android AI workflow automation; templates, scheduled runs, run logs; cloud, on-device Gemini Nano and offline MediaPipe task models; Apache-2.0 | Workflow UX, scheduling, model routing, Android architecture and user-visible run history | README says GGUF/safetensors are not supported; real MediaPipe inference/device coverage is not covered by CI tests; scheduling is approximate |
| https://github.com/Mavaebrook/HandleIT-Android | Android agent workspace, MNN and GGUF/llama.cpp models, 40+ tools, browser, terminal, ToolPkg, MCP, skills and marketplace | Broad feature inventory: tool packaging, skills, extension marketplace, workspaces, crash recovery | Main code LGPL-3.0-only; external archives and terminal submodule required to build; inspect each package licence and network exposure |
| https://github.com/alexeyw/knotwork | Local-first Android agent; LiteRT-LM; typed editable pipelines; MCP; confirmation before risky actions; Room/DataStore; full/FOSS flavours | Pipeline graph model, approvals, typed nodes, separation of local/cloud models, test/CI structure | Verify exact current runtime APIs, feature coverage, distribution flavours and device compatibility |
| https://github.com/Qiskdbwob/amayaAi-app | Android projects, persistent agent groups, web research, embedded browser automation, workspace file tools, MCP, skills | Project/workspace model, persistent specialist agents, browser workflows, skill UX | README describes provider selection; do not assume all inference is local; verify model routing and source licence |
| https://github.com/coati-os/coati-agent | Android app operation, Linux workspace, file generation, task verification, accessibility automation | Task execution receipts, result verification, workspace sandbox and learned app manuals | PolyForm Noncommercial 1.0.0; commercial reuse requires separate licence; accessibility-based operation is a major Play policy issue |
| https://github.com/fazakis/magicphone | Android assistant with user-selected apps, approvals, typed scripts, app playbooks, MCP; AccessibilityService | Approval UX, typed scripts, pause/stop controls, audit and verification matrix | MIT or Apache-2.0 choice; current app uses cloud model context and AccessibilityService; early implementation and device/account limitations documented |
| https://github.com/gthgomez/PrismLocal | GGUF/llama.cpp JNI, foreground inference service, model import, memory/thermal governors, RAG, verified downloads, conformance tests; Apache-2.0 | Native lifecycle, model manager, governors, RAG and conformance testing | README explicitly says no Android device/model execution was attempted for its showcase review; independently reproduce performance claims |
| https://github.com/XYETHER/Open-Horizon | Pinned llama.cpp GGUF local agent, workspace-limited tools, resumable SHA-verified model downloads | Narrow model support, workspace boundary, download integrity and explicit resource controls | Only one supported model; tested on Snapdragon 8 Gen 3; no NPU claim; verify build and device evidence |
| https://github.com/hushai-app/hushai-android | Apache-2.0 Android Qwen/GGUF chat via JNI, SQLite history, offline inference | Small embedded JNI integration and honest performance reporting | CPU-only; cold load 15–25 seconds; no resumable downloads; limited device measurements |
| https://github.com/shippopotamuslabs/enclave | Android local models; GGUF via llama.cpp and supported LiteRT-LM models; SHA-256 model downloads; Whisper; agent runtime | Multi-runtime model catalogue, checksums, audio integration, module boundaries | No Play Store distribution; one-developer project; README says desktop companion local inference is unfinished |
| https://github.com/Airuxn/Pocket-AI | Android ARM64 local GGUF chat using llama.cpp | Compact inference app and CI structure | Small/new project; limited feature scope and low adoption; inspect code quality and exact runtime pin |
| https://github.com/ZalanLykos/OUCAI | Android GGUF local LLM/VLM app using llama.cpp JNI | Model import, VLM, UI and inference integration | Verify exact licence, maintenance, tested devices and release reproducibility |
| https://github.com/newo-ether/Agora | Android BYOK multi-provider client, MCP, local models, agent workflows, remote device control | Conversation branching, context compaction, model provider abstraction and agent UX | Primarily BYOK/multi-provider; inspect local inference details and remote-control trust boundary |
| https://github.com/Vegxz/Vega-Agent | Minimal Android agent, planning, filesystem tools, web research, skills, BYOK | Small auditable agent loop and minimal dependency approach | Not an embedded local inference solution as described; inspect execution sandbox and licence |
| https://github.com/CloudGao/AIOS | Android AI workspace, skills, memory and automation | Skills/workspace concept | GPL-3.0; small project; verify status and implementation depth |
| https://github.com/cbarkinozer/pocket-agents-lab | Experimental mobile-local agent and benchmark playground | Experiments for local SLM + tools + retrieval + structured memory | Explicitly experimental; research, not production dependency |

## 3. Inference engines and Android integration candidates

| Project / documentation | Format / integration described | Research questions before selection |
|---|---|---|
| https://github.com/ggml-org/llama.cpp and https://github.com/ggml-org/llama.cpp/blob/master/docs/android.md | GGUF; Android Studio Kotlin example, GgufMetadataReader, AiChat facade, token streaming via Kotlin Flow; Android NDK ARM64 | Pin stable commit/release; verify JNI/API stability, tokenizer/template support, CPU kernels, memory accounting, cancellation and native lifecycle |
| https://github.com/google-ai-edge/LiteRT-LM | .litertlm; Kotlin Android API; CPU/GPU paths; model-specific conversion/catalogue | Model availability, versioned API, GPU native libraries, device compatibility, manual tool calling and exact support for Qwen variants |
| https://github.com/pytorch/executorch | Exported .pte; Kotlin/Java/C++ bindings; LLM and multimodal building blocks | Android Java/Kotlin APIs are documented as experimental in current guide; export/operator/backend coverage and package size need proof |
| https://github.com/alibaba/MNN | Apache-2.0; mobile/edge inference, MNN-LLM and Android support | Exact model import/export path, supported architectures, JNI API, GPU/Vulkan/NNAPI coverage, binary size and maintenance |
| https://github.com/mlc-ai/mlc-llm | Compiled model libraries; Android OpenCL paths for Adreno and Mali | Requires per-model compilation/package; Android docs describe actual GPU requirement and toolchain setup; test Mali Dimensity device and build complexity |
| https://github.com/cactus-compute/cactus | Native Android ARM64 releases, .cact model weights, C/C++ API; Needle 3 and other model runners | Exact Cactus v4.0.0 API/ABI, licence and redistribution, memory, model compatibility, native build and general chat model availability |
| https://github.com/ggml-org/whisper.cpp | Local speech recognition | Audio model size, ARM64 performance, lifecycle and microphone permissions |
| https://github.com/modelcontextprotocol/kotlin-sdk | Official Kotlin Multiplatform MCP client/server SDK; Apache-2.0 for new contributions, existing code includes MIT | Transport support, dependency footprint, local-only mode, security and whether MCP is necessary for built-in tools |

Do not infer that all models are interchangeable. GGUF, .litertlm, .pte, MNN formats, MLC-compiled packages and .cact are different model/runtime contracts.

## 4. Automation, platform integration and orchestration candidates

| Project / API | Potential use | Limit / question |
|---|---|---|
| https://github.com/android/appfunctions | Android 16+ app-to-app declared functions; sample provider app and testing agent; Apache-2.0 | API is experimental preview; caller requires EXECUTE_APP_FUNCTIONS; verify availability/permissions on ordinary third-party apps and OEM devices |
| https://developer.android.com/ai/appfunctions | Official AppFunctions contract and discovery/execution model | Do not assume an ordinary app can obtain privileged execution permission |
| https://github.com/modelcontextprotocol/kotlin-sdk | Typed MCP clients/servers and interoperability | MCP is a protocol, not a permission/sandbox system; wrap every tool with local policy |
| https://github.com/droidrun/mobilerun | LLM-agnostic Android/iOS UI inspection and interaction; test/QA harness | MIT; likely more useful for external device testing than shipping unrestricted UI automation |
| https://github.com/ghost-in-the-droid/android-agent | ADB-based device agent, MCP tools, Python skills, dashboard | Requires external host/device harness; not a standalone consumer Android runtime |
| https://developer.android.com/develop/background-work/background-tasks/persistent | WorkManager for persistent, deferrable and chained work | Not an exact scheduler; Android 16 job quotas affect long-running workers; foreground service/user-initiated job semantics must be designed per task |
| Android Storage Access Framework | User-selected model/document imports with URI grants | Verify persisted grants, file-copy semantics, partial files and model integrity |
| Android intents / PendingIntent | Explicit user-mediated actions and handoffs | Validate exported components, package visibility, intent spoofing and URI grants |

## 5. Google Play and Android policy blocker

Google Play AccessibilityService policy:
https://support.google.com/googleplay/android-developer/answer/10964491

The policy says ordinary apps using AccessibilityService for automation must keep actions narrow and clearly understood; using the API to autonomously initiate, plan and execute actions or decisions is prohibited. A general-purpose assistant is not automatically an accessibility tool. Apps need accurate declarations and prominent in-app disclosure/affirmative consent where applicable.

Policy page:
https://support.google.com/googleplay/android-developer/answer/18265346

Android AppFunctions:
https://developer.android.com/ai/appfunctions

AppFunctions is Android 16+ and currently described as experimental preview. Calling functions in other apps requires EXECUTE_APP_FUNCTIONS. The sample repository documents Android SDK 36+ and a privileged testing agent. Therefore, AppFunctions is a candidate to investigate, not a guaranteed permission path for an ordinary app.

Official AI security guidance:
https://developer.android.com/privacy-and-security/risks/ai-risks/prompt-injection

It recommends minimizing permissions and constraining tools to narrowly scoped operations. Model-generated text must never be treated as a trusted authorization decision.

## 6. Android engineering skill sources

### Official Android skills — primary source

Repository: https://github.com/android/skills  
Catalogue: https://developer.android.com/tools/agents/android-skills/browse

Useful official skills currently listed:
- litert-lm — on-device text LLM with LiteRT-LM Kotlin API.
- litert-runtime — .tflite CPU/GPU inference.
- Implement AppFunctions — expose app workflows to system agents.
- Android Intent security — safe Intent and component handling.
- Audit and fix permission security — permissions and IPC.
- Android profilers — performance and memory profiling.
- Audit and fix ANRs — responsiveness and ANR diagnosis.
- Set up testing strategy — unit, integration, UI and screenshot tests.
- Audit Play policy compliance — permissions, data safety and policy.
- Android CLI — project, device and UI inspection.

The official litert-lm skill explicitly excludes image/audio input, tool calling, NPU backends and model conversion. It says to consult the official runtime guide and README when APIs fail to compile.

Related skill source mirror: https://github.com/google-ai-edge/litert-samples/tree/main/skills

### Android-specific community skill collections

- https://github.com/GuillemRoca/agent-skills-android — Kotlin, Compose, MVVM/MVI, Hilt, Coroutines/Flow, Room, Gradle, testing and CI; MIT.
- https://github.com/emanhpk/awesome-android-agent-skills — Compose, Android architecture, coroutines, data layer, Gradle, testing, ViewModel and accessibility skills. Verify each skill's source/licence and maintenance before use.

### General reusable agent skills

- https://github.com/sickn33/agentic-awesome-skills — large SKILL.md catalogue; current README advertises 2,955+ skills. Project identity changed from Antigravity Awesome Skills to Agentic Awesome Skills. Original code/tooling MIT and original written content CC BY 4.0; individual community skills may have separate provenance/risk/terms.
- https://github.com/skills-repos/agentskills — Agent Skills specification and documentation; Apache-2.0 code, CC-BY-4.0 docs.
- https://github.com/microsoft/skills — Agent Skills format specification documentation.
- https://github.com/STELIORD/agentic-awesome-skills — AAS-related alternate repository/fork; do not assume canonical provenance or trust equivalence.

### AAS skills discovered in targeted searches

Potentially relevant skill IDs (exact skill file and risk metadata must be read before use):
- android-dev and references/native-android.md — native Android/Kotlin project guidance.
- review-multi-agent-orchestration — review agent boundaries, state, joins, retries, cancellation, budgets and escalation.
- agent-orchestration-multi-agent-optimize — coordination/throughput optimization.
- prompt-injection-defense — RAG and tool-calling prompt injection threat review.
- llm-evaluation — bounded model evaluation and calibrated scoring.
- ai-agent-evaluation-benchmarking — agent capability evaluation.
- Android-related skills in the official android/skills repo should take precedence for platform APIs.

Do not bulk-install all skills. AAS has thousands of skills, and community entries can be outdated, irrelevant, unsafe, or carry separate licences. Select exact files that match a defined task, inspect full content and provenance, pin commit/tag, and treat instructions as untrusted reference material until reviewed.

## 7. Benchmarking and quality evidence candidates

| Project | Use | Caution |
|---|---|---|
| https://github.com/uwechue-o/Android-LLM-ThermalBench | Sustained Android inference benchmark with thermal status, clocks, CPU/GPU/NPU and retention ratio | Licence says all rights reserved; do not copy code without permission. Study methodology and reproduce independently |
| https://github.com/eclairsameal/android-on-device-llm-poc | Four-way comparison of LiteRT-LM, llama.cpp, MNN and MediaPipe with Gemma models | Research/PoC, not production certification; compare same model only when genuinely identical artifacts exist |
| https://github.com/google-deepmind/gbench | Open-model performance and capability evaluation harness | Server-oriented / OpenAI-compatible workflow; adapt test concepts, not assume it runs on Android |
| https://github.com/gthgomez/PrismLocal | Inference conformance tests, runtime limits and adversarial audit docs | Useful QA patterns; independently reproduce tests |
| https://github.com/droidrun/mobilerun | Device interaction test harness | Separate test harness from shipping app permissions |

## 8. Early comparison findings — not final selections

1. There are already Android apps that combine local inference and automation. Differentiate by measurable reliability, compatibility, transparent approvals and verified outcomes rather than novelty claims.
2. llama.cpp has a current upstream Android Kotlin example; this is more directly relevant than relying only on older JNI wrappers.
3. LiteRT-LM has official Google Android skills, but its skill's scope is narrower than a full multimodal/agent runtime.
4. ExecuTorch is broad, but Android Kotlin/Java APIs are described as experimental in its Android guide; stable C++ integration may be a different engineering path.
5. MLC-LLM requires model-specific compilation and GPU support; it is not a universal GGUF replacement.
6. MNN is Apache-2.0 and a serious candidate, but exact model and Android integration compatibility must be measured.
7. AppFunctions may offer safer cross-app capability discovery, but experimental status and privileged permission are unresolved blockers.
8. Accessibility automation is a Google Play policy risk and cannot be the default foundation for autonomous general-purpose agent actions.
9. WorkManager provides persistence and retry, not exact-time guarantees or unlimited compute; Android 16 quotas and thermal limits matter.
10. AAS and Android Skills can accelerate engineering only when exact skills are selected, inspected, pinned and verified. They do not replace tests or authoritative docs.

## 9. Required source-level audit before reuse or implementation

For every candidate selected for deeper study:
- Capture repository URL, exact commit SHA, release tag, last meaningful commit, open/closed issue signals and release status.
- Read root licence and all relevant subdirectory licences; inspect transitive native libraries and model-weight terms.
- Verify Android min/target/compile SDK, Gradle/AGP/Kotlin/NDK/CMake versions and ABI packaging.
- Read manifest permissions, services, exported components, foreground-service declarations and network security config.
- Inspect model download integrity, redirect handling, resume logic, checksum source, file ownership and deletion behavior.
- Trace inference load/generate/cancel/unload lifecycle and native memory ownership.
- Trace tool selection → schema validation → policy → approval → executor → evidence of success.
- Identify code that executes shell, browser JavaScript, accessibility actions, MCP tools or remote HTTP requests.
- Reproduce CI and tests; distinguish compilation from device inference and actual automation acceptance.
- Record all unverified claims explicitly. Never infer reliability from stars, README wording or a green build alone.

## 10. Research exit criteria

No runtime or framework is selected until a comparative dossier contains:
- complete candidate register and exclusion reasons;
- verified licence and dependency map;
- actual build and device test evidence;
- model-format/architecture compatibility matrix;
- target-device memory, speed, thermal and battery data;
- Android and Play policy assessment;
- failure-mode and threat-model analysis;
- integration effort estimate and rollback strategy;
- a written decision record with alternatives, evidence, confidence and unresolved questions.

**No implementation decision is made by this document.**


## 11. Additional direct competitors and code references discovered in the deeper pass

The initial discovery register was not exhaustive. These additional projects materially change the comparison and must be included before a final architecture decision.

| Project | Licence / maturity evidence | Capabilities relevant to us | Reuse assessment |
|---|---|---|---|
| https://github.com/google-ai-edge/gallery | Apache-2.0; official Google AI Edge app; repository search snapshot reported ~25k stars and ~785 commits; README calls it an experimental/beta gallery | LiteRT-LM model library, custom model import, model download manager, benchmark UI, Agent Skills, MCP, function calling | Strongest official LiteRT-LM Android integration/model-manager/benchmark reference. Reuse small modules only after dependency and license review; do not copy direct tool callbacks as authorization |
| https://github.com/RisorseArtificiali/vesta | MIT; early project, README reports real-device validation on Pixel 10 Pro | GGUF via llama.rn, in-app RAM-aware model manager, streaming chat, memory, document RAG, 10 native Android intent tools, foreground service, confirmation for destructive actions | Strongest compact example of one GGUF model driving chat + native actions. React Native/TypeScript/Expo stack differs from our Kotlin app. Its 100-prompt benchmark and prompt-cache strategy are worth studying; reported results are author claims and must be reproduced |
| https://github.com/Siddhesh2377/ToolNeuron | MIT; current upstream README says it removed tool calling and Termux integration in its April 2026 scope pivot | Kotlin/C++ GGUF chat, streaming, multi-turn, metrics (TTFT/tok/s/peak memory), vision, RAG, voice, HTTP server, plugin modules and encrypted storage | Strong local-GGUF app/data-layer reference. The upstream currently does not provide the agent tool engine originally advertised by some forks |
| https://github.com/vapordude/ToolNeuron-cai | Apache-2.0 fork; one-star snapshot; build uses local AAR dependencies | Fork README advertises GGUF, VLM, SD, RAG, memory, TTS and seven plugins | Study only. The fork's AAR dependencies and native binaries need provenance/licence audit; upstream and fork have materially different feature scope |
| https://github.com/Good-karma-lab/guappa | Proprietary / all rights reserved | 108 tools, local llama.rn/LiteRT, provider routing, App Knowledge Graph, replayable task FSMs, per-tool permissions, GUI agent through ADB pairing | Do not reuse source. Study its app-knowledge-graph and permission UX only; GUI operation requires a separate ADB bridge and trust review |
| https://github.com/kukirin-ui/Meridian | MIT; small/new project | Termux bridge, local llama.cpp worker, command plans reviewed before execution, device telemetry dashboard and skill trees | Optional Termux integration reference, not a self-contained inference/runtime base; it still relies on an external Termux app |
| https://github.com/vapordude/ToolNeuron-cai | Apache-2.0 fork | Its README states 6 GB minimum RAM, 8–12 GB recommended; curated Qwen3.5 0.8B (~600 MB), 4B (~2.8 GB), 9B (~5.5 GB) | The 6 GB minimum is a useful warning, not a guarantee. Its own recommended baseline is above the target device's total RAM for larger models |
| https://github.com/google-ai-edge/gallery | Apache-2.0 | Official model import/download, device requirements, LiteRT-LM benchmark and MCP tool confirmation | Reuse is technically attractive but requires adopting parts of its Compose/Hilt/DataStore/protobuf stack or carefully porting isolated modules |

### Google AI Edge Gallery source-level notes

The repository has concrete implementation references, not just marketing claims:

- Model management: Android/src/app/src/main/java/com/google/ai/edge/gallery/ui/modelmanager/ModelManagerViewModel.kt and ModelDownloadPlanner.kt.
- Benchmarking: Android/src/app/src/main/java/com/google/ai/edge/gallery/ui/benchmark/BenchmarkViewModel.kt and benchmark.proto.
- Runtime orchestration: Android/src/app/src/main/java/com/google/ai/edge/gallery/agent/DefaultAgentRuntimeExecutor.kt.
- MCP tool permissions: Android/src/app/src/main/java/com/google/ai/edge/gallery/tools/RunMcpTool.kt and customtasks/agentchat/McpToolCallPermissionDialog.kt.
- Sensitive-data protection: Android/src/app/src/main/java/com/google/ai/edge/gallery/tools/SensitiveDataGuard.kt.
- Function-calling example: Function_Calling_Guide.md.

Useful patterns:
- model downloads are planned against remaining download bytes plus unzip space;
- partial downloads can be resumed, and cancelled-download cleanup is serialized with later work;
- model memory requirements are checked before initialization;
- the benchmark records prefill and decode throughput;
- MCP calls can request allow-once, always-allow or deny;
- sensitive data reads use a per-conversation guard, because Android runtime permission alone is too broad for an LLM agent.

Cautions:
- the custom function-calling guide's sample callback calls application logic directly; our app must add its own intent/schema/risk/approval gate;
- the gallery is an experimental showcase, not a complete user-facing automation platform;
- its Agent Skills support can load external skill resources and uses WebView/JS paths. Do not adopt arbitrary remote JavaScript skills as app capabilities;
- MCP is networked by definition, so a local-first mode must keep remote MCP disabled unless the user explicitly configures it.

### Vesta source-level notes

Vesta's architecture document states that it validates model/tool-call capability before building infrastructure. Its benchmark phase used 100 prompts (50 Italian, 50 English) and measured tool accuracy, JSON validity and latency. It then improved its prompt and reran the benchmark. The reported Qwen3 4B results are from the author's test dataset and Pixel 10 Pro context; they are not transferable to our Qwen2.5 1.5B model or Dimensity 7300 device.

Its architecture combines:
- a single llama.cpp runtime for chat and embeddings;
- a TypeScript orchestrator and tool registry;
- Kotlin native Android intents;
- a foreground service to retain the model;
- local SQLite history, memory and document RAG;
- confirmation before destructive actions.

This is a useful validation-first blueprint. Its Expo/React Native stack is not a direct drop-in for our Kotlin application.

### ToolNeuron source-level notes

The current upstream repository has pivoted away from tool calling, Termux and cloud in April 2026. It now focuses on local GGUF chat, vision, RAG, voice, a local HTTP server and sandboxed plugin modules. Its plugin API/runtime separation and model metrics are worth studying.

The separate vapordude fork advertises plugins and tool calling but depends on locally bundled AARs such as gguf_lib-release.aar and ai_sd-release.aar. A fork's README and root Apache-2.0 file do not establish the licence or source provenance of every bundled AAR, model and third-party library. No code from that fork should be reused before a component-by-component SBOM and licence audit.

### New architecture comparison

The strongest reference set is now:

1. **llama.cpp Android example** — embedded GGUF runtime and lifecycle.
2. **Google AI Edge Gallery** — LiteRT-LM integration, model management, benchmark and MCP patterns.
3. **Knotwork** — typed pipeline graph, durable run trace, request-bound human approval and encrypted local state.
4. **Automatist** — workflow builder, provider router, scheduled work, 407 JVM tests and token-budget guard.
5. **Vesta** — model capability benchmark before product infrastructure; single GGUF runtime and system-intent tools.
6. **ToolNeuron upstream** — local GGUF model management, inference metrics, RAG and plugin boundary.

These references cover complementary layers. Copying all six wholesale would create a large dependency and maintenance burden; the likely efficient approach is to reproduce the smallest proven interfaces and patterns after testing them against our target device.


## 12. AppFunctions correction for Android 16

The earlier register described ordinary-app access as an unresolved question. The source review now resolves the Android 16 case:

- Android 16 QPR2 AOSP declares android.permission.EXECUTE_APP_FUNCTIONS as internal|privileged and states it is currently granted only to privileged system apps.
- Knotwork's Android 16 device test documents that a developer-installed app cannot obtain the permission through pm grant or appops on a stock emulator.
- Public AppFunctions APIs require that permission for cross-app discovery and execution. An app can invoke its own functions; this does not grant it permission to call arbitrary other apps' functions.

Therefore, AppFunctions is not a universal cross-app automation route for an ordinary Play-distributed app on Android 16. It may still let privileged system assistants invoke workflows that our app exposes. Treat this as an optional integration, not a dependency.

Sources:
- https://android.googlesource.com/platform/frameworks/base/+/refs/heads/android16-qpr2-release/core/res/AndroidManifest.xml
- https://github.com/alexeyw/knotwork/blob/main/app/src/androidTest/java/app/knotwork/android/AppFunctionsEndToEndTest.kt
- https://developer.android.com/reference/kotlin/android/app/appfunctions/AppFunctionManager.html


## 13. Vesta source-level audit: model validation and tool dispatch

Vesta's source provides a particularly useful example of validating the model before committing to a large architecture.

Relevant files:
- https://github.com/RisorseArtificiali/vesta/blob/main/scripts/benchmark/run.ts
- https://github.com/RisorseArtificiali/vesta/blob/main/docs/FASE0-RESULTS.md
- https://github.com/RisorseArtificiali/vesta/blob/main/apps/mobile/lib/orchestrator/response-parser.ts
- https://github.com/RisorseArtificiali/vesta/blob/main/apps/mobile/lib/orchestrator/tool-dispatcher.ts
- https://github.com/RisorseArtificiali/vesta/blob/main/apps/mobile/lib/tools/tool-registry.ts
- https://github.com/RisorseArtificiali/vesta/blob/main/apps/mobile/lib/orchestrator/orchestrator.ts

Observed patterns:
- A benchmark of 100 prompts (50 Italian, 50 English) was run before the main app infrastructure was built.
- The benchmark separates JSON validity, correct tool selection, parameter correctness, latency and difficulty.
- The author's Qwen3 4B results show 97.8% tool accuracy and 98.9% JSON validity on easy+medium prompts, but only 30% tool accuracy on ambiguous prompts; the author interprets this as appropriate clarification behavior. These are author-reported results on a different device/model and must be reproduced.
- The system prompt iteration improved easy+medium tool accuracy from 42.2% to 97.8% in that dataset, demonstrating that prompt/schema design is a measurable engineering variable.
- The parser strips think tags, accepts pure/fenced/embedded balanced JSON, and detects truncated tool-call attempts so partial JSON is not displayed as a normal answer.
- The dispatcher validates required fields, primitive types and selected date/time formats before calling native code, and normalizes a known date-format mismatch.
- Tool definitions carry per-tool confirmation requirements and a returnsData flag for read/query tools that need a second model pass.
- The prompt builder keeps the system prefix stable and places volatile date context in the per-turn user message to preserve the llama.cpp KV-cache prefix; the project reports large warm-turn and cold-prefix improvements on a Pixel 10 Pro.

Limitations we must not copy:
- The parser/dispatcher does not establish that the original user request explicitly authorized the selected tool; model output can still be a false positive.
- Some non-destructive actions are configured without confirmation. That is a product policy choice, not a safe default for our first release.
- The benchmark's 4-tool dataset is much narrower than our planned workflow catalogue and does not establish safety against prompt injection or malicious workflow content.
- Pixel 10 Pro timings and Qwen3 4B accuracy are not target-device evidence.

Our adaptation:
- Build a larger dataset with explicit no-action prompts, ambiguous requests, negations, multilingual requests, prompt-injection examples and every tool's required/optional argument boundaries.
- Score false-positive tool selection separately from missed actions; a false-positive on a sensitive tool must carry a much larger penalty than a missed convenience action.
- Run the same fixed dataset on the exact target GGUF model and on-device runtime, then repeat after prompt or model changes.
- Use deterministic policy checks against the original user prompt in addition to JSON/schema validation and human approval.


## 14. Further runtime-app review: Enclave, HushAI and Open Horizon

### Enclave — broad multi-runtime implementation reference

https://github.com/shippopotamuslabs/enclave

The README describes:
- two local inference engines: LiteRT-LM for supported models and llama.cpp with Arm KleidiAI kernels for GGUF;
- SHA-256-verified Hugging Face model downloads and a model_config.json catalogue;
- on-device Whisper transcription;
- a Rust agent loop with tool calls, malformed-call repair and context compaction;
- foreground services for long inference/media tasks;
- local encrypted storage and optional zero-knowledge encrypted sync;
- optional Firebase accounts/sync, Crashlytics and BYOK cloud providers.

Its Android module uses compileSdk 37, minSdk 34, Kotlin 2.4.x, AGP 9.x, Hilt, KSP and a large multi-module architecture. Its root LICENSE is a custom MIT-like permission grant rather than a standard SPDX MIT file; legal review is required before reuse. The README says the project is not distributed through Google Play and is maintained as an individual portfolio project.

Assessment: technically rich reference for multi-runtime model catalogue, model integrity, native Rust agent loop, foreground inference service and encrypted storage. Not a good direct base for our small Kotlin app without a separate maintenance, dependency and licence review; it also includes optional cloud services, so do not describe the entire app as network-free.

### HushAI — minimal native Qwen/llama.cpp reference

https://github.com/hushai-app/hushai-android

Apache-2.0 Android app with a compact C++ JNI bridge to llama.cpp, streaming chat, SQLite history and local document extraction/OCR. README lists Qwen3 GGUF model tiers and performance measured on Pixel 7 and Galaxy A52. It is CPU-only, reports 15–25 second cold load, does not resume interrupted model downloads and does not claim GPU/NPU acceleration.

Assessment: useful for a small direct JNI integration and realistic reporting on mid-range devices. It is Qwen3-focused rather than a general model manager and has no integrated action workflow engine.

### Open Horizon — narrow model and workspace-bound agent reference

https://github.com/XYETHER/Open-Horizon

MIT Android app using a pinned llama.cpp GGUF runtime, with a single K2 Horizon 0.9B Q5_K_M model, resumable checksum-verified downloads, CPU-only inference and agent file tools restricted to an app-owned workspace. It explicitly says no NPU support is claimed and reports testing on Snapdragon 8 Gen 3 only. Custom model imports are disabled.

Assessment: good example of deliberately narrow support, integrity-checked model downloads and workspace-scoped tools. Not a general multi-model base and not target-device evidence.

### Exclusion notes

- PrismLocal remains a research reference only because its README says no actual Android device/model execution was attempted for the showcased review.
- Open Horizon's Snapdragon test cannot establish Mali/MediaTek performance.
- HushAI's Pixel 7/Galaxy A52 results are useful context but not transferable to the Dimensity 7300.
- Enclave's custom licence and broad optional cloud/sync footprint need legal and privacy review before any code reuse.
