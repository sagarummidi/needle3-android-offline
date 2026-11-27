# Qwen2.5-1.5B GGUF Artifact Fingerprint

**Research date:** 2026-11-27  
**Purpose:** Establish the official candidate model artifact for the embedded llama.cpp proof of concept. This fingerprint is not proof that the file currently inside PocketPal is identical; local verification is still required.

## 1. Official upstream artifact identified

- Repository: https://huggingface.co/Qwen/Qwen2.5-1.5B-Instruct-GGUF
- Model: Qwen2.5-1.5B-Instruct
- Format: GGUF
- Quantization: Q4_K_M
- Filename: `qwen2.5-1.5b-instruct-q4_k_m.gguf`
- Repository revision containing this file: `dd26da440ef0330c47919d1ecae0966d24022222`
- Model repository licence: Apache-2.0
- Architecture: Qwen2
- Exact file size: `1,117,320,736` bytes (1.12 GB decimal display)
- SHA-256: `6a1a2eb6d15622bf3c96857206351ba97e1af16c30d7a74ee38970e434e9407e`
- Hugging Face Xet object hash: `6ca5463cf24c16cd56d7ad7461524d813b07b3f29889b2fbdbb8286a7e97a14a`

Sources:
- Model file page: https://huggingface.co/Qwen/Qwen2.5-1.5B-Instruct-GGUF/blob/dd26da440ef0330c47919d1ecae0966d24022222/qwen2.5-1.5b-instruct-q4_k_m.gguf
- Model repository: https://huggingface.co/Qwen/Qwen2.5-1.5B-Instruct-GGUF
- Commit: https://huggingface.co/Qwen/Qwen2.5-1.5B-Instruct-GGUF/commit/dd26da440ef0330c47919d1ecae0966d24022222

## 2. Why this is likely the right candidate

Prior project discussion identified the user's model as `Qwen2.5-1.5B-Instruct-Q4_K_M`, and the exact official Qwen repository contains the previously recommended lower-case filename and 1.12 GB file size.

This makes the official Qwen artifact a strong match for the existing PocketPal model. It is still only a likely match until the local file's SHA-256 or a trusted import/download record is compared.

## 3. Local verification rule

Before embedding or downloading another copy:
1. inspect the actual PocketPal model filename and byte size;
2. if the file is accessible through Android's document picker or an exported copy, calculate SHA-256 locally;
3. compare it with the expected SHA-256 above;
4. record whether it is an exact match, a different quantization, or an unknown repack.

If the SHA-256 differs, do not overwrite the user's existing model or silently replace it. Investigate the source repository, revision and quantization first.

## 4. Model compatibility and memory caution

The file is a Qwen2 GGUF artifact and the reviewed llama.cpp Android path directly supports GGUF metadata inspection and inference. The model card describes a 32,768-token trained context, but this does not mean the app should allocate a 32k runtime context on a 6 GB phone.

For the first device test:
- use a conservative, explicitly configured context budget;
- reserve RAM for Android, the UI, the Needle model and native runtime overhead;
- record actual peak RSS and KV-cache memory;
- test repeated generation, cancellation, unload/reload and sustained thermal behavior;
- increase context only when measured headroom justifies it.

Do not assume the Q4 file's 1.12 GB disk size equals total runtime RAM use.

## 5. Decision status

- The official candidate artifact and SHA-256 are now known.
- The exact local PocketPal file has not yet been hashed.
- No second copy has been downloaded.
- No app code has been changed to load this model.
- The model remains the first GGUF candidate for the isolated embedded-inference POC.
