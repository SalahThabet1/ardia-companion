#!/usr/bin/env python3
"""Fetch site favicons for Ardia companion tabs and cache 32x32 RGBA tiles."""
import concurrent.futures
import glob
import io
import os
import subprocess
import sys
import urllib.parse
import urllib.request

from PIL import Image

CACHE = os.path.expanduser("~/.cache/ardia-companion/icons")
ARDIA = os.path.expanduser("~/.local/share/ardia-gpui/Favicons")
SIZE = 32
os.makedirs(CACHE, exist_ok=True)


def key(host: str) -> str:
    return "".join(c if (c.isalnum() or c in ".-_") else "_" for c in host)


def decode(data: bytes):
    if not data:
        return None
    lead = data[:256].lstrip()
    if lead.startswith(b"<svg") or lead.startswith(b"<?xml") or b"<svg" in lead[:120]:
        try:
            png = subprocess.run(
                ["rsvg-convert", "-w", "32", "-h", "32"],
                input=data, stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, timeout=5,
            ).stdout
            if png:
                data = png
        except Exception:
            return None
    try:
        im = Image.open(io.BytesIO(data)).convert("RGBA")
        im.thumbnail((SIZE, SIZE), Image.LANCZOS)
        canvas = Image.new("RGBA", (SIZE, SIZE), (0, 0, 0, 0))
        canvas.alpha_composite(im, ((SIZE - im.width) // 2, (SIZE - im.height) // 2))
        return canvas.tobytes()
    except Exception:
        return None


def local_index():
    idx = {}
    for path in glob.glob(os.path.join(ARDIA, "*.icon")):
        try:
            with open(path, "rb") as f:
                data = f.read()
            nl = data.find(b"\n")
            if nl <= 0:
                continue
            url = data[:nl].decode("utf-8", "replace").strip()
            host = (urllib.parse.urlparse(url).hostname or "").lower()
            if host.startswith("www."):
                host = host[4:]
            if host:
                idx.setdefault(host, data[nl + 1:])
        except Exception:
            continue
    return idx


def fetch(host, idx):
    dest = os.path.join(CACHE, key(host) + ".rgba")
    if os.path.exists(dest) and os.path.getsize(dest) == SIZE * SIZE * 4:
        return True
    clean = host[4:] if host.startswith("www.") else host
    payload = idx.get(clean)
    raw = decode(payload) if payload else None
    if raw:
        with open(dest, "wb") as f:
            f.write(raw)
        return True
    urls = [
        f"https://www.google.com/s2/favicons?domain={urllib.parse.quote(host)}&sz=64",
        f"https://{host}/favicon.ico",
    ]
    for url in urls:
        try:
            req = urllib.request.Request(url, headers={"User-Agent": "Mozilla/5.0"})
            with urllib.request.urlopen(req, timeout=2.0) as resp:
                data = resp.read(512 * 1024)
            raw = decode(data)
            if raw:
                with open(dest, "wb") as f:
                    f.write(raw)
                return True
        except Exception:
            continue
    return False


def main():
    hosts = []
    seen = set()
    for h in sys.argv[1:]:
        h = h.strip()
        if h and h not in seen:
            seen.add(h)
            hosts.append(h)
    if not hosts:
        return 0
    idx = local_index()
    with concurrent.futures.ThreadPoolExecutor(max_workers=8) as ex:
        list(ex.map(lambda h: fetch(h, idx), hosts))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
