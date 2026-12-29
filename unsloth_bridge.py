#!/usr/bin/env python3
"""Bridge Ardia Companion to the local Unsloth Studio API.

Modes:
  models  Print a JSON catalog of chat-capable Unsloth Studio models.
  chat    Stream one OpenAI-compatible chat completion as OpenCode-style NDJSON.
"""
import base64
import json
import mimetypes
import os
import sys
import urllib.error
import urllib.request


def config_dir() -> str:
    return os.environ.get("XDG_CONFIG_HOME") or os.path.expanduser("~/.config")


def load_connection():
    base = os.environ.get("ARDIA_COMPANION_UNSLOTH_URL") or os.environ.get("UNSLOTH_STUDIO_URL") or ""
    key = os.environ.get("ARDIA_COMPANION_UNSLOTH_KEY") or os.environ.get("UNSLOTH_STUDIO_API_KEY") or ""
    path = os.path.join(config_dir(), "opencode", "opencode.json")
    try:
        with open(path, "r", encoding="utf-8") as fh:
            config = json.load(fh)
        options = config.get("provider", {}).get("unsloth", {}).get("options", {})
        if not base and isinstance(options, dict):
            base = str(options.get("baseURL") or "")
        if not key and isinstance(options, dict):
            key = str(options.get("apiKey") or "")
    except Exception:
        pass
    if not base:
        base = "http://127.0.0.1:8888/v1"
    return base.rstrip("/"), key.strip()


def headers(key: str, accept: str = "application/json") -> dict:
    out = {"Accept": accept}
    if key:
        out["Authorization"] = "Bearer " + key
    return out


def error_text(body: bytes, status: int) -> str:
    text = body.decode("utf-8", "replace").strip()
    try:
        obj = json.loads(text)
        if isinstance(obj, dict):
            detail = obj.get("detail") or obj.get("error") or obj.get("message")
            if isinstance(detail, dict):
                detail = detail.get("message") or detail.get("detail") or detail
            if detail:
                return str(detail)
    except Exception:
        pass
    if not text:
        return "HTTP %d" % status
    return text[:1200]


def fetch_json(url: str, key: str, timeout: float):
    req = urllib.request.Request(url, headers=headers(key))
    with urllib.request.urlopen(req, timeout=timeout) as resp:
        return json.load(resp)


def mode_models() -> int:
    base, key = load_connection()
    timeout = float(os.environ.get("ARDIA_COMPANION_UNSLOTH_TIMEOUT", "4"))
    try:
        payload = fetch_json(base + "/models", key, timeout)
    except urllib.error.HTTPError as exc:
        sys.stderr.write(error_text(exc.read(), exc.code) + "\n")
        return 1
    except Exception as exc:
        sys.stderr.write("Unsloth Studio is not reachable: %s\n" % exc)
        return 1
    entries = payload.get("data", payload) if isinstance(payload, dict) else payload
    if not isinstance(entries, list):
        sys.stderr.write("Unsloth Studio returned an invalid model list\n")
        return 1
    models = []
    for entry in entries:
        if not isinstance(entry, dict):
            continue
        model_id = str(entry.get("id") or "").strip()
        if not model_id:
            continue
        if entry.get("task"):
            continue
        if "embedding" in model_id.lower():
            continue
        caps = entry.get("capabilities")
        if not isinstance(caps, dict):
            continue
        if not (bool(caps.get("tools")) or bool(caps.get("reasoning"))):
            continue
        levels = caps.get("reasoning_effort_levels") or caps.get("reasoning_levels") or []
        if not isinstance(levels, list):
            levels = []
        levels = [str(level) for level in levels if str(level) not in ("", "none")]
        status = entry.get("status")
        status_value = ""
        if isinstance(status, dict):
            status_value = str(status.get("value") or "").lower()
        loaded = bool(entry.get("loaded")) or status_value in ("loaded", "ready")
        models.append({
            "id": model_id,
            "display_name": str(entry.get("display_name") or model_id.split("/")[-1]),
            "loaded": loaded,
            "quant": str(entry.get("quant") or ""),
            "context": int(entry.get("max_context_length") or entry.get("native_context_length") or 0),
            "reasoning": bool(caps.get("reasoning")),
            "reasoning_always_on": bool(caps.get("reasoning_always_on")),
            "reasoning_levels": levels,
            "vision": bool(caps.get("vision")),
            "tools": bool(caps.get("tools")),
        })
    models.sort(key=lambda item: (not item["loaded"], item["id"].lower()))
    sys.stdout.write(json.dumps({"base_url": base, "models": models}) + "\n")
    return 0


def chunk_text(value) -> str:
    if isinstance(value, str):
        return value
    if isinstance(value, list):
        out = []
        for item in value:
            if isinstance(item, str):
                out.append(item)
            elif isinstance(item, dict):
                if item.get("type") in ("text", "reasoning", "thinking", "output_text"):
                    out.append(str(item.get("text") or item.get("thinking") or item.get("content") or ""))
        return "".join(out)
    return ""


def emit(kind: str, part_id: str, text: str):
    if not text:
        return
    sys.stdout.write(json.dumps({
        "type": kind,
        "part": {"id": part_id, "type": kind, "text": text},
    }) + "\n")
    sys.stdout.flush()


def image_part(path: str):
    try:
        with open(path, "rb") as fh:
            data = fh.read(16 * 1024 * 1024)
        if not data:
            return None
        mime = mimetypes.guess_type(path)[0] or "image/png"
        encoded = base64.b64encode(data).decode("ascii")
        return {"type": "image_url", "image_url": {"url": "data:%s;base64,%s" % (mime, encoded)}}
    except Exception:
        return None


def build_messages(request: dict):
    prompt = str(request.get("prompt") or "")
    files = request.get("files") or []
    if request.get("vision") and isinstance(files, list) and files:
        parts = [{"type": "text", "text": prompt}]
        for path in files:
            part = image_part(str(path))
            if part is not None:
                parts.append(part)
        if len(parts) > 1:
            return [{"role": "user", "content": parts}]
    return [{"role": "user", "content": prompt}]


def mode_chat(request_path: str) -> int:
    try:
        with open(request_path, "r", encoding="utf-8") as fh:
            request = json.load(fh)
    except Exception as exc:
        sys.stderr.write("Invalid Unsloth request: %s\n" % exc)
        return 1
    base, key = load_connection()
    model = str(request.get("model") or "")
    if not model:
        sys.stderr.write("No Unsloth model selected\n")
        return 1
    payload = {
        "model": model,
        "messages": build_messages(request),
        "stream": True,
    }
    level = str(request.get("thinking") or "auto")
    if level == "off":
        payload["enable_thinking"] = False
    elif level and level != "auto":
        payload["enable_thinking"] = True
        payload["reasoning_effort"] = level
    data = json.dumps(payload).encode("utf-8")
    req_headers = headers(key, "text/event-stream")
    req_headers["Content-Type"] = "application/json"
    req = urllib.request.Request(base + "/chat/completions", data=data, headers=req_headers, method="POST")
    timeout = float(os.environ.get("ARDIA_COMPANION_UNSLOTH_CHAT_TIMEOUT", "900"))
    try:
        response = urllib.request.urlopen(req, timeout=timeout)
    except urllib.error.HTTPError as exc:
        sys.stderr.write(error_text(exc.read(), exc.code) + "\n")
        return 1
    except Exception as exc:
        sys.stderr.write("Unsloth Studio request failed: %s\n" % exc)
        return 1
    try:
        content_type = response.headers.get("Content-Type", "")
        if "text/event-stream" not in content_type:
            raw = response.read().decode("utf-8", "replace")
            try:
                obj = json.loads(raw)
                choice = (obj.get("choices") or [{}])[0]
                message = choice.get("message") or {}
                reasoning = chunk_text(message.get("reasoning_content") or message.get("reasoning"))
                text = chunk_text(message.get("content"))
                if reasoning:
                    emit("reasoning", "reasoning", reasoning)
                if text:
                    emit("text", "text", text)
                if not reasoning and not text:
                    sys.stderr.write("Unsloth Studio returned an empty response\n")
                    return 1
                return 0
            except Exception:
                sys.stderr.write(raw[:1200] or "Unsloth Studio returned an invalid response")
                return 1
        acc_text = ""
        acc_reason = ""
        for raw_line in response:
            line = raw_line.decode("utf-8", "replace").strip()
            if not line or line.startswith(":"):
                continue
            if not line.startswith("data:"):
                continue
            chunk = line[5:].strip()
            if chunk == "[DONE]":
                break
            try:
                obj = json.loads(chunk)
            except Exception:
                continue
            if isinstance(obj, dict) and obj.get("error"):
                err = obj.get("error")
                if isinstance(err, dict):
                    err = err.get("message") or err.get("detail") or err
                sys.stderr.write(str(err) + "\n")
                return 1
            choices = obj.get("choices") if isinstance(obj, dict) else None
            if not isinstance(choices, list) or not choices:
                continue
            choice = choices[0] if isinstance(choices[0], dict) else {}
            delta = choice.get("delta") or choice.get("message") or {}
            if not isinstance(delta, dict):
                continue
            reasoning_delta = chunk_text(delta.get("reasoning_content") or delta.get("reasoning"))
            if reasoning_delta:
                acc_reason += reasoning_delta
                emit("reasoning", "reasoning", acc_reason)
            text_delta = chunk_text(delta.get("content"))
            if text_delta:
                acc_text += text_delta
                emit("text", "text", acc_text)
        return 0
    finally:
        try:
            response.close()
        except Exception:
            pass


def main(argv) -> int:
    if len(argv) >= 2 and argv[1] == "models":
        return mode_models()
    if len(argv) >= 3 and argv[1] == "chat":
        return mode_chat(argv[2])
    sys.stderr.write("usage: unsloth_bridge.py models | chat REQUEST.json\n")
    return 2


if __name__ == "__main__":
    raise SystemExit(main(sys.argv))
