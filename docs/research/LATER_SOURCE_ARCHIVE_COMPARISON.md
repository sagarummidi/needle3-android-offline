# Comparison of Later Needle 3 Source Archives

**Date:** 2026-11-27  
**Purpose:** Prevent mixing source versions and accurately record safety improvements present in the user's later Library uploads.

## 1. Three source states were inspected

The current repository's tracked ZIP at commit `8da5a282b8a87d32b9837744fc609a0e0a2f8785` is not the same as the later Library candidate archives.

| Source state | Project version in app Gradle | ToolPolicy.kt | Main routing behavior | Status |
|---|---:|---|---|---|
| Tracked repository source archive | 1.1.0 / versionCode 2 | Absent | Run invokes Needle for every prompt; Qwen has separate button | Current main baseline |
| Later `needle3-android-apk-project.zip,` Library candidate | 1.2.0 / versionCode 3 | Present | Run checks explicit supported intent; ordinary chat goes to Qwen bridge; Needle handles eligible actions | Candidate only; not current main |
| `needle3-android-apk-project-safety-hardened.zip` Library candidate | 1.1.0 / versionCode 2 | Present | Run skips unsupported requests; Qwen button is separate; no Qwen conversation history in this snapshot | Candidate only; not current main |

The candidates are different revisions. Do not combine individual files across them or assume the descriptive filename establishes chronological superiority.

## 2. Improvements in the 1.2.0 candidate

Compared with tracked main, the 1.2.0 candidate contains meaningful safety improvements:

- A deterministic `ToolPolicy.supportedTools(prompt)` preflight check.
- Ordinary prompts are routed to Qwen instead of invoking Needle.
- Needle is reset before each eligible action request.
- Model-produced tool calls are validated against the original prompt.
- The approval button captures a snapshot of the exact calls, confidence and source prompt in its closure.
- The same policy is run again inside `confirmAndExecute`.
- `ToolExecutor.executeConfirmed` independently calls `ToolPolicy.validateOrThrow` immediately before execution.
- Qwen history is cleared by the Reset action.
- Manual safety smoke cases and a validation plan are included.

This is materially better than the tracked main branch and should be preserved as a candidate for future migration.

## 3. Remaining limitations in the 1.2.0 candidate

These improvements do not yet constitute a production-grade authorization framework:

1. **Intent matching is regex-based.** It is conservative in some cases, but natural-language negation, quoted text, multiple intents and long-distance wording can produce false positives or false negatives. It is not a semantic security proof.
2. **Approval is not a durable proposal record.** The closure captures a snapshot, but there is no stable persisted proposal ID, canonical arguments hash, expiry, replay protection or execution journal.
3. **Confidence remains a model-reported quality signal.** It should not authorize an action. Deterministic policy and explicit approval are the security controls.
4. **Message content is not source-grounded.** The policy checks that the request explicitly asks for a draft and the body is nonblank/within a limit; the generated draft may add details not present in the prompt. The user must inspect the full body before copying.
5. **Tool schemas are not fully enforced.** The JSON asset documents schemas, but policy/executor code must validate exact field types, unknown fields, bounds and canonicalization at the execution boundary.
6. **URL normalization needs careful semantics.** Lowercasing the entire URL can change case-sensitive path/query semantics. Exact source matching should preserve path and query case while normalizing only components whose semantics are case-insensitive.
7. **Local records are append-only JSONL without idempotency.** A repeated confirmation can create duplicate records; partial writes and crash recovery are not explicitly handled.
8. **Action execution runs from the AlertDialog positive-button callback.** File writes and clipboard operations should be dispatched off the main thread with cancellation and lifecycle-safe completion.
9. **The validation files are plans/smoke cases, not a JUnit suite.** The repository candidate still needs executable tests for every policy boundary.
10. **The Qwen bridge still requires an external PocketPal server.** The 1.2.0 candidate improves routing but does not solve the embedded-inference objective.

## 4. Specific policy cases to test before adopting

| Input class | Required result |
|---|---|
| Arithmetic, explanations, normal conversation | Qwen route only; no Needle invocation |
| Raw JSON request without action intent | No action proposal/execution |
| Explicit save-note request with note text | Eligible save_note; arguments must be grounded in supplied text |
| “Do not save a note” | No save_note |
| “Explain how to save a note” | No save_note |
| Request asks to draft a message | Prepare draft only; full draft shown before copy |
| Prompt contains multiple independent actions, one negated | Correctly isolate positive action or ask clarification; never global-allow from a nearby keyword |
| URL in quoted/untrusted content | Treat as data, not action authorization |
| URL with case-sensitive path/query | Preserve semantic URL identity |
| Model returns unknown tool or extra arguments | Reject before approval and again before execution |
| User edits prompt after proposal | Existing proposal remains bound to original prompt snapshot; do not silently execute against new prompt |
| Double-tap approval / retry after crash | Idempotency prevents duplicate side effects |
| Activity recreation / process death | Pending proposal state cannot silently become approved |

## 5. Recommended migration posture

- Keep the 1.2.0 candidate as a separate reference until its provenance and exact file hashes are recorded in Git.
- Do not merge it wholesale or replace the tracked source ZIP by filename alone.
- Port its good changes through reviewed, minimal commits after writing unit tests.
- Replace regex-only intent matching over time with a typed action request pipeline in which model proposals are only candidate data and the application policy decides eligibility.
- Bind approval to immutable proposal data and persist an execution journal before adding more tools.
- Keep the current known-working APK and production branch untouched during experiments.

**Conclusion:** the 1.2.0 candidate addresses the most visible routing and intent-gating defect in tracked main, but it still needs deeper policy, execution, concurrency and lifecycle hardening. It is a valuable candidate, not yet an approved production source.
