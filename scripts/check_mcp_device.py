"""Developer-only protocol regression check. No runtime bridge process is needed."""
import json
import sys
import time
import urllib.error
import urllib.request

if len(sys.argv) != 2:
    raise SystemExit("Usage: python scripts/check_mcp_device.py http://<device-address>")
BASE = sys.argv[1].rstrip("/")
sequence = 0

def request(path, data=None, raw=None):
    body = raw if raw is not None else None if data is None else json.dumps(data).encode()
    req = urllib.request.Request(BASE + path, body, {"Content-Type": "application/json", "Accept": "application/json, text/event-stream"})
    with urllib.request.urlopen(req, timeout=5) as response:
        text = response.read()
        return response.status, json.loads(text) if text else None

def rpc(method, params=None):
    global sequence
    sequence += 1
    code, data = request("/mcp", {"jsonrpc": "2.0", "id": sequence, "method": method, "params": params or {}})
    assert code == 200 and data["id"] == sequence
    return data

def state(expected):
    deadline = time.monotonic() + 2
    while time.monotonic() < deadline:
        value = request("/api/gpt")[1]
        if value["state"] == expected:
            return value
        time.sleep(0.05)
    raise AssertionError((expected, value))

def event(source, turn, name, value):
    data = rpc("tools/call", {"name": "set_status", "arguments": {"source_id": source, "turn_id": turn, "event": name, "state": value}})
    assert data["result"]["isError"] is False, data

init = rpc("initialize", {"protocolVersion": "2025-06-18", "capabilities": {}, "clientInfo": {"name": "oszso-device-check", "version": "1"}})
assert init["result"]["protocolVersion"] == "2025-06-18"
assert request("/mcp", {"jsonrpc": "2.0", "method": "notifications/initialized"})[0] == 202
tools = rpc("tools/list")["result"]["tools"]
assert {tool["name"] for tool in tools} == {"set_status", "get_status"}
assert rpc("ping")["result"] == {}
assert rpc("unknown")["error"]["code"] == -32601
assert request("/mcp", raw=b"{")[1]["error"]["code"] == -32700
try:
    request("/mcp")
    raise AssertionError("GET must not claim an SSE stream")
except urllib.error.HTTPError as error:
    assert error.code == 405

stamp = str(time.time_ns())
a, b = "device-test-a-" + stamp, "device-test-b-" + stamp
try:
    event(a, "turn-a", "start", "working")
    state("working")
    event(a, "turn-a", "approval", "approval")
    state("approval")
    event(b, "turn-b", "start", "working")
    value = state("approval")
    ignored = value["ignored"]
    event(a, "subagent-turn", "resume", "working")
    assert state("approval")["ignored"] == ignored + 1
    event(a, "turn-a", "complete", "completed")
    state("working")  # another conversation is still running
    event(b, "turn-b", "interrupt", "stopped")
    state("stopped")
    event(b, "turn-b", "resume", "working")
    state("stopped")  # late events cannot restart a finished turn
    time.sleep(3.2)
    state("idle")
    result = rpc("tools/call", {"name": "get_status", "arguments": {}})["result"]
    assert json.loads(result["content"][0]["text"])["state"] == "idle"
    bad = rpc("tools/call", {"name": "set_status", "arguments": {"state": "approval"}})
    assert bad["result"]["isError"] is True
    print("PASS: MCP handshake/tools/notifications/errors, approval priority, stale/subagent suppression, multi-session completion and expiry.")
finally:
    for source, turn in [(a, "turn-a"), (b, "turn-b")]:
        try:
            event(source, turn, "interrupt", "stopped")
        except Exception:
            pass
