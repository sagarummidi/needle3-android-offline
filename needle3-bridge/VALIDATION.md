# Validation plan and status

## Static checks
- Offline manifest has no INTERNET permission; localBridge is the only flavor with it.
- Qwen bridge accepts only HTTP loopback hosts and valid ports.
- Default endpoint is `http://127.0.0.1:11434`; saved endpoint and optional model profile persist across app restarts.
- No API key is requested, persisted or sent.
- Connection test checks `/health`; model discovery filters `/v1/models` to `status.value=loaded`.
- Chat uses `/v1/chat/completions` with `stream:false` and no `tools` field.
- Ordinary prompts route to Qwen; explicit supported actions route to Needle.
- Every proposed action is validated again immediately before execution.

## Required CI/device checks
1. Run `assembleOfflineDebug` and `assembleLocalBridgeDebug`.
2. Inspect both APK manifests: offline has no INTERNET; localBridge has INTERNET.
3. Install localBridge debug on an Android ARM64 device.
4. Start API/WebUI in LLM AI Server, confirm its displayed port, test health, loaded-model discovery and chat completion.
5. Test normal chat, follow-up, reset and explicit URL extraction.
6. Test false-positive prompts: raw JSON-only request, negated URL extraction, and explanation of URL extraction. None may create an action.
7. Test a non-loopback endpoint, invalid port, stopped server and unloaded model; each must fail safely with a useful error.
8. Confirm that changing the port in Qwen setup persists after closing/reopening Needle.

## Server-side safety precondition
Keep shared MCP and Function Definitions disabled for use outside the WebUI in LLM AI Server. Its API documentation states that enabling these shared settings can activate server-side tool execution for API requests. The server may also publish a LAN URL while Wi-Fi is connected; use trusted Wi-Fi or stop the server when not needed.

A build is not a device test. Do not claim Qwen connectivity until the app has been tested on the target phone.
