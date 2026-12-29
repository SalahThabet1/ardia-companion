#!/usr/bin/env python3
"""Fetch and rasterize one inline Markdown image for the companion.

Usage: inline_image.py BASE SOURCE
Writes BASE.img (u32 width, u32 height, RGBA rows) or BASE.fail.
"""

import io
import os
import struct
import sys
import urllib.parse
import urllib.request

from PIL import Image, ImageOps

MAX_BYTES = 12 * 1024 * 1024
MAX_PIXELS = 24_000_000
MAX_SIDE = 720


def write_atomic(path, data):
    tmp = path + ".part"
    with open(tmp, "wb") as f:
        f.write(data)
    os.replace(tmp, path)


def read_source(src):
    if src.startswith("http://") or src.startswith("https://"):
        req = urllib.request.Request(src, headers={"User-Agent": "ArdiaCompanion/0.1"})
        with urllib.request.urlopen(req, timeout=15) as resp:
            final = resp.geturl()
            if not (final.startswith("http://") or final.startswith("https://")):
                raise ValueError("unsupported redirect")
            data = resp.read(MAX_BYTES + 1)
    elif src.startswith("file://"):
        parsed = urllib.parse.urlparse(src)
        if parsed.netloc not in ("", "localhost"):
            raise ValueError("remote file URL")
        path = urllib.parse.unquote(parsed.path)
        with open(path, "rb") as f:
            data = f.read(MAX_BYTES + 1)
    elif src.startswith("/"):
        with open(src, "rb") as f:
            data = f.read(MAX_BYTES + 1)
    else:
        raise ValueError("unsupported image source")
    if len(data) > MAX_BYTES:
        raise ValueError("image too large")
    return data


def main():
    if len(sys.argv) != 3 and len(sys.argv) != 4:
        return 2
    base, src = sys.argv[1], sys.argv[2]
    force = len(sys.argv) > 3 and sys.argv[3] == "force"
    img_path = base + ".img"
    fail_path = base + ".fail"
    if force:
        try:
            os.unlink(fail_path)
        except OSError:
            pass
    elif os.path.exists(img_path) or os.path.exists(fail_path):
        return 0
    try:
        os.makedirs(os.path.dirname(base) or ".", exist_ok=True)
        data = read_source(src)
        Image.MAX_IMAGE_PIXELS = MAX_PIXELS
        im = Image.open(io.BytesIO(data))
        im.seek(0)
        if im.width <= 0 or im.height <= 0 or im.width * im.height > MAX_PIXELS:
            raise ValueError("image dimensions out of range")
        im = ImageOps.exif_transpose(im)
        im = im.convert("RGBA")
        im.thumbnail((MAX_SIDE, MAX_SIDE), Image.Resampling.LANCZOS)
        w, h = im.size
        raw = im.tobytes()
        if w <= 0 or h <= 0 or len(raw) != w * h * 4:
            raise ValueError("bad raster")
        write_atomic(img_path, struct.pack("<II", w, h) + raw)
        return 0
    except Exception as exc:
        try:
            write_atomic(fail_path, (type(exc).__name__ + ": " + str(exc))[:240].encode("utf-8"))
        except Exception:
            pass
        return 0


if __name__ == "__main__":
    sys.exit(main())
