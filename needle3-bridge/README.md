# Needle 3 + LLM AI Server Local Qwen — Android ARM64 Agent

This project is a two-engine on-device assistant:

- Qwen through Mick Lab's **LLM AI Server with llama.cpp** handles ordinary chat, reasoning, planning and explanations.
- Needle 3 proposes a small allow-list of local actions.
- ToolPolicy and ToolExecutor validate every proposal against the original request and require explicit user approval before execution.

## Connect Qwen

1. Open LLM AI Server with llama.cpp and load your Qwen model/profile.
2. In Settings → Llama API Server, keep the default port `11434` unless you need to change it.
3. Return to the main screen and tap **Start API/WebUI**. Confirm the status header says the server is running and shows its port.
4. In Needle 3, open **Qwen setup**. Default: `http://127.0.0.1:11434`. If the port changes, edit the endpoint and tap **Save & test**. The endpoint is saved across restarts; no APK rebuild is needed.
5. Leave Model ID blank to select the first profile whose `/v1/models` status is `loaded`, or enter an exact loaded profile ID.
6. Needle checks `/health`, discovers loaded models at `/v1/models`, and sends non-streaming requests to `/v1/chat/completions`. No API key is required, stored or sent.

The Needle client accepts only HTTP loopback addresses (`127.0.0.1` or `localhost`) and a valid port. It rejects LAN and public endpoints. The LLM AI Server manual documents a LAN URL while Wi-Fi is connected; other devices on that Wi-Fi may be able to reach the server. Use trusted Wi-Fi or stop its API/WebUI server when it is not needed.

**Tool safety:** In LLM AI Server Settings → MCP Settings, keep shared MCP and Function Definitions disabled for use outside the WebUI. The server documentation says enabling these shared settings can activate server-side tool execution for API requests. Needle sends no tool definitions to Qwen; Needle actions must pass the separate local policy and approval flow.

The server has one inference slot. A busy or resetting server may return HTTP 503; wait and retry. Load the Qwen profile before testing. The localBridge flavor adds Android INTERNET permission for loopback HTTP only; its endpoint validator prevents connections to LAN/cloud hosts.

## Supported local actions

- `extract_urls`: save exact HTTP(S) URLs from the request locally.
- `save_github_repo`: save a local bookmark for an exact GitHub repository URL; no GitHub API is called.
- `prepare_message`: prepare and copy a draft after approval; never sends it.
- `save_note`: save content explicitly included in the request to app-private storage.

No arbitrary shell, accessibility, web browsing, GitHub write, file-moving, or autonomous background actions are implemented.

## Build and verification

Build both `assembleOfflineDebug` and `assembleLocalBridgeDebug`. A successful Gradle build does not prove device connectivity. Install and test the localBridge APK on the target Android ARM64 phone with the LLM AI Server running, a Qwen profile loaded, and MCP/Function Definitions disabled outside its WebUI.
