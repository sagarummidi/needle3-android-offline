# Android and Agent-Skill Audit for Pocket AI

**Research date:** 2026-11-27  
**Purpose:** identify a small, reviewable set of engineering skills that can accelerate this project without blindly installing or trusting a large skill catalogue.  
**Status:** reference shortlist only; nothing is installed into the app or automatically trusted.

## 1. Official Android skills — primary reference set

Repository: https://github.com/android/skills  
Reviewed commit: 7f7b21730a605d112ca9f79b6e40105ce7b670ee

| Skill | Exact path | Why it applies | How we should use it |
|---|---|---|---|
| litert-lm | device-ai/litert/litert-lm/SKILL.md | Official Kotlin integration for .litertlm text models, background engine initialization, streaming conversation and lifecycle | Use only for a LiteRT-LM spike; the skill itself covers CPU/GPU text chat and explicitly excludes NPU, multimodal inputs and tool calling. The runtime docs cover broader features, so follow those separately |
| appfunctions | device-ai/appfunctions/SKILL.md | Exposes our own app workflows to Android system agents and shortcuts | Evaluate later for first-party workflow discovery; not a generic API for controlling arbitrary third-party apps |
| android-jni-security | security/android-jni-security/SKILL.md | Current app crosses Kotlin/JNI/C++ and owns a process-global native model | Use for JNI reference lifetimes, UTF conversion, buffer boundaries, file-path TOCTOU, exceptions, native memory and thread-safety review |
| android-intent-security | security/android-intent-security/SKILL.md | Future inter-app intents, PendingIntent, exported services and AppFunctions handoffs | Apply before adding exported components or inter-app actions |
| android-permissions-security | security/android-permissions-security/SKILL.md | Permission minimization, IPC, URI grants and caller verification | Apply to the permission and app-to-app integration review |
| android-profiler | profilers/android-profiler/SKILL.md | CPU, native heap, Vulkan/DRM memory, Perfetto, LMK and battery analysis | Use for measured target-device performance, not README-based claims |
| anr-audit-and-fix | performance/anr-audit-and-fix/SKILL.md | Current code has synchronous tool execution on a UI callback and long-running inference/network work | Use its caller-thread and blocking-proof method before assigning ANR severity |
| testing-setup | testing/testing-setup/SKILL.md | Current tracked source ZIP has no executable test suite | Use to choose unit, instrumentation and UI test layers. Do not blindly add Hilt just because a broad skill suggests it; the app does not currently need dependency injection |
| play-policy-insights | play/play-policy-insights/SKILL.md | Public distribution and AccessibilityService/AppFunctions constraints | Use before Play submission and after any permission/API changes |
| android-cli | devtools/android-cli/SKILL.md | Build, inspect APK/AAB/JAR/AAR, SDK and device interaction | Useful on a workstation/CI runner; the user currently works phone-first, so CI remains the build path |
| agp-9-upgrade | build-system/agp/agp-9-upgrade/SKILL.md | Build-tool migration if later required | Do not run as routine maintenance; current AGP 8.10.1 builds the existing app and no AGP 9 migration is needed yet |
| litert-runtime | device-ai/litert/litert-runtime/SKILL.md | Future image/audio/embedding models using .tflite CompiledModel | Keep separate from LiteRT-LM; do not confuse the two runtimes or model formats |

### Important AppFunctions distinction

The official AppFunctions skill is about exposing functions in our own app to Android/system agents. It does not provide arbitrary control of other installed apps. The skill requires targetSdk 36+ and compileSdk 37+ and the Jetpack library. Cross-app invocation is permission-gated. It is a possible first-party integration, not the foundation for universal phone automation.

### Important LiteRT-LM skill distinction

The official litert-lm skill (last updated 2026-11-17) uses litertlm-android 0.18.0 and demonstrates CPU/GPU text chat. It explicitly does not cover image/audio input, tool calling, NPU backends or model conversion. The broader LiteRT-LM runtime documentation describes those additional features; the skill's narrower scope must not be mistaken for a runtime limitation.

The skill says LiteRT-LM 0.18.0 carries Kotlin 2.4.0 metadata. The current app uses Kotlin Gradle Plugin 2.1.20, AGP 8.10.1 and compileSdk 36. Before integrating any LiteRT-LM AAR, resolve the exact Kotlin/AGP/Gradle compatibility in an isolated build. No dependency upgrade is approved by this document.

## 2. Agentic Awesome Skills — selected references only

Repository: https://github.com/sickn33/agentic-awesome-skills  
Reviewed commit: 560a2b034d8ce3eb90445841ab6a53df7132926a

This catalogue is large and community-contributed. Its risk metadata is useful but not a substitute for code review, provenance review or licensing checks.

| Skill | Declared risk/source | Assessment |
|---|---|---|
| android-dev | safe / community | Useful broad checklist, but official Android skills and current platform docs take precedence |
| prompt-injection-defense | safe / community; MIT source | Useful threat checklist. The skill itself says its regexes and markers are advisory signals, not a security boundary. Do not copy its sanitizer as a real authorization mechanism |
| review-multi-agent-orchestration | safe / self-authored | Useful state-machine review: task ownership, idempotency, leases, cancellation, retries, joins and human escalation |
| ai-agent-evaluation-benchmarking | safe / self-authored | Useful benchmark register and regression evidence structure; adapt the schema to Android/local inference |
| llm-evaluation | critical / community | Do not install or execute as an autonomous workflow. Its examples and metrics are generic; BLEU/ROUGE are not suitable as universal chat/agent correctness measures |
| agent-orchestration-multi-agent-optimize | critical / community | Do not use for implementation. It is a design guide, not an executable framework, and is marked critical by its source catalogue |

AAS has duplicate packaged copies of some skills for different agent hosts. Use the canonical skills/<name>/SKILL.md path and pin the commit. Do not treat a duplicate plugin copy as a separately validated skill.

## 3. Skill governance for our project

1. No bulk installation of thousands of skills.
2. A skill is a reviewed reference document, not executable authority.
3. Pin repository commit SHA, exact path, content hash, author/source and licence.
4. Read the complete skill and referenced files needed for the task; do not rely on search snippets.
5. Check instructions against current official Android, Gradle, runtime and Play documentation.
6. Treat code snippets and security regexes as examples, not proven controls.
7. Community skills cannot grant permissions, authorize tool calls or bypass the app's policy engine.
8. Keep a local approved-skill manifest with scope, risk, reviewer, date and known limitations.
9. Re-run relevant tests after using a skill to change source.
10. Remove or reject skills whose provenance, license, risk or instructions cannot be verified.

## 4. Suggested skill use by project phase

| Phase | Skills to consult |
|---|---|
| Exact source and JNI audit | android-jni-security, android-intent-security, android-permissions-security |
| Embedded llama.cpp spike | android-profiler, anr-audit-and-fix, testing-setup |
| LiteRT-LM spike | litert-lm, android-profiler, testing-setup |
| Workflow/action security | prompt-injection-defense as a checklist, review-multi-agent-orchestration, android-permissions-security |
| Automation package and state machine | review-multi-agent-orchestration, ai-agent-evaluation-benchmarking |
| Cross-app integration | appfunctions, android-intent-security, android-permissions-security, play-policy-insights |
| Public release | play-policy-insights, android-profiler, testing-setup, android-cli |

**No skill is installed into the application, and no third-party skill is permitted to define or execute an automation action.**
