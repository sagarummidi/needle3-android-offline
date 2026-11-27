# Needle 3 Android ARM64 Agent

Android 16 / ARM64 project with two distinct build flavors:

- **offline** — Needle 3 local action proposal engine; no Android INTERNET permission.
- **localBridge** — adds an optional local Qwen chat client for **Mick Lab's LLM AI Server with llama.cpp**. Qwen remains in that app; Needle does not bundle or download a second Qwen model.

## LLM AI Server connection

1. In LLM AI Server, load your Qwen model/profile and tap **Start API/WebUI**.
2. In Needle, tap **Qwen setup**.
3. Default endpoint: `http://127.0.0.1:11434`. Change the port here if the server's status header shows another port. The endpoint is saved locally and survives app restarts.
4. Leave Model ID blank for automatic selection of the first loaded model, or enter the exact loaded ID.
5. Tap **Save & test**. Needle checks `/health`, discovers loaded models from `/v1/models`, and chats through `/v1/chat/completions`.
6. No API key is requested or sent.

The client only accepts HTTP loopback hosts (`127.0.0.1` / `localhost`), and it does not expose a listener. LLM AI Server itself may also publish a LAN URL when Wi-Fi is connected; use trusted Wi-Fi or stop its API/WebUI server when it is not needed.

**Important:** In LLM AI Server Settings → MCP Settings, keep shared MCP and Function Definitions disabled for use outside its WebUI. Enabling them can allow the server to execute tools for API requests independently of Needle's own approval flow.

## Action safety

Needle's tool policy is separate from Qwen. Qwen receives no tool definitions and cannot execute actions through this bridge. Needle only permits explicitly supported local actions after deterministic validation against the original prompt and explicit user approval. Do not interpret a model-proposed tool call as permission to act.

## Build

GitHub Actions builds the ARM64 debug APKs and verifies native library alignment and packaging. See [the LLM AI Server bridge notes](needle3-bridge/README.md) and [validation checklist](needle3-bridge/VALIDATION.md).

A successful CI build verifies compilation and packaging only. It does not prove connectivity to the user's running LLM AI Server or a successful device install.
