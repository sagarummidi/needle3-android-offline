# Deep Source Study: Knotwork and Automatist

**Date:** 2026-11-27  
**Purpose:** Record concrete source-level patterns that can improve Needle's reliability. This is a design study, not a recommendation to copy either project.

## 1. Knotwork — tool safety and workflow execution

Repository: https://github.com/alexeyw/knotwork  
Reviewed revision for the files below: `a3607f0435e17f709ae209163fee44ad8cf59723`  
License: Apache-2.0 per repository README (verify exact root and dependency notices again before reuse).

### Source files inspected

- `domain/models/ToolRisk.kt`
- `domain/models/ToolApprovalPolicy.kt`
- `domain/engine/executors/ToolInvocationGate.kt`
- `domain/repositories/ToolRepository.kt`
- `data/repositories/ToolRepositoryImpl.kt`
- `domain/models/AgentTool.kt`
- `domain/models/AgentOrchestratorState.kt`
- `domain/services/ApprovalNotifier.kt`
- `docs/architecture.md`
- `docs/extending.md`
- `SECURITY.md`
- `app/src/test/.../ToolInvocationGateTest.kt`
- `app/src/test/.../ToolApprovalPolicyTest.kt`

### Important design patterns

**A. One shared gate for every execution path**

Knotwork documents one `ToolInvocationGate` used by both tool-node and skill-node execution. A new caller cannot bypass risk checks by having a different route. Needle should have one execution boundary regardless of whether a tool was proposed by Needle, a chat model, an imported workflow or an MCP server.

**B. Risk is assigned by application policy, not by the model/tool server**

Knotwork defines `READ_ONLY`, `SENSITIVE` and `DESTRUCTIVE`. The canonical risk lookup is in the repository, with conservative defaults. MCP server-provided hints are not trusted as the sole source of truth. This is stronger than letting a model's JSON or a remote tool declaration decide whether approval is required.

**C. Approval identity is request-scoped**

The gate creates a unique request ID and carries it through the UI, notifications and durable pending record. A response approves only the request ID it names, not “whatever the current session is waiting for.” This prevents stale approvals from accidentally approving a newer proposal in the same conversation.

**D. Pending approvals survive process death**

Knotwork distinguishes a live in-process wait from a durable parked interaction. The run can be parked in storage, surfaced in a notification, then resumed after the user responds. This is an advanced feature and not needed in the first Needle release, but the state model should not make it impossible later.

**E. Risk policy has a hard floor**

Its default prompts for sensitive and destructive operations; destructive actions always require confirmation, and a setting to block destructive actions rejects them rather than silently suppressing approval. A user preference must not accidentally weaken the most dangerous class.

**F. Tests exercise lifecycle semantics, not just regexes**

The actual `ToolInvocationGateTest` includes resumed approval decisions, changed risk/arguments, and ensuring a previous decision is not incorrectly reused. This is a much better test target than a handful of static prompt examples.

**G. Run budgets and traceability**

Knotwork's architecture documents step/token/money ceilings, durable run records, structured console traces and golden-run trace tests. Our workflows should have bounded steps, model tokens, wall-clock time, retries and storage, plus a trace explaining what happened.

### What not to copy blindly

Knotwork is a large application with a complex graph engine and evolving pre-1.0 APIs. Its architecture is a reference, not a drop-in dependency. For Needle, implement a much smaller typed domain model first.

## 2. Automatist — resource safety and scheduling

Repository: https://github.com/atj393/automatist-android  
Reviewed revision: `113c9b72a7e154d811740c090b4710a6c1bf9474`  
License: Apache-2.0 per repository README.

### Source files inspected

- `docs/architecture/adr-002-provider-router.md`
- `docs/architecture/adr-003-workmanager-scheduling.md`
- `docs/architecture/adr-004-offline-token-budget.md`
- `README.md`
- `AGENTS.md`
- `CONTRIBUTING.md`

### Important design patterns

**A. Provider router hides runtime differences**

A single provider interface keeps the workflow engine from branching at every call site based on model/runtime. For our app, a future `InferenceProvider` interface can unify llama.cpp, LiteRT-LM and perhaps remote endpoints without promising that model files are interchangeable.

Do not make the abstraction too weak. It must preserve streaming, cancellation, token accounting, capability metadata, model load/unload, and tool-call response types where supported.

**B. Context preflight is a crash-prevention feature**

Automatist documents that its MediaPipe native runtime can abort the entire process with SIGABRT on an oversized prompt rather than returning a Kotlin exception. It therefore uses two guards:
- character-level truncation while assembling prompts;
- token-level preflight before the native call, preserving output reserve.

This is a critical lesson for llama.cpp too: do not trust an LLM's context handling to save the process. Inspect/tokenize before decode, keep explicit input/output budgets, and handle context exhaustion as a normal bounded error. The exact constants in Automatist apply to its Gemma model and must not be copied to Qwen.

**C. WorkManager guarantees are described honestly**

Automatist uses WorkManager for recurring workflows but explicitly documents that Doze and OEM battery management can delay execution. It displays the computed next run and actual last run instead of promising exact cron-like timing.

For Needle, WorkManager can provide persistent, deferrable workflows, but never claim exact-time scheduling or continuous background inference on an ordinary phone.

## 3. Proposed Needle requirements derived from the study

| Area | Requirement |
|---|---|
| Tool execution | One shared executor/gate used by chat, Needle proposals, workflows and skills |
| Risk | Application-owned risk registry; model/tool-server metadata is untrusted |
| Approval | Immutable proposal ID, original request, canonical arguments hash, risk, expiry and one-time decision |
| Replay | Idempotency key per proposal/tool invocation |
| Pending state | Durable approval record before supporting process-death resume |
| Destructive operations | Always confirm or hard-block; no “never ask” bypass |
| Resource budgets | Per-run input tokens, output tokens, step count, tool calls, time and memory limits |
| Context safety | Token preflight plus truncation strategy; reserve output tokens |
| Scheduling | WorkManager for deferrable work; honest delay guarantees and explicit cancellation |
| Observability | Durable run trace with input/model/runtime version, tool call, approval decision, result/error and retry history |
| Tests | Unit tests for policy/gate/replay, instrumentation for persistence/recovery, golden traces for workflows |

## 4. Integration posture

Do not import Knotwork or Automatist wholesale. Reimplement the small number of patterns that fit the product:
1. typed tool contract;
2. single tool invocation gate;
3. risk/approval state machine;
4. model provider interface;
5. token/resource budget guard;
6. durable execution journal;
7. golden workflow tests.

This keeps Needle smaller, auditable and easier to maintain on low-memory Android hardware.
