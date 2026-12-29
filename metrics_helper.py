#!/usr/bin/env python3
"""Continuously sample Ardia browser CPU/RAM/GPU usage into a small JSON status file."""
import glob
import json
import os
import shutil
import subprocess
import sys
import time

PAGE = os.sysconf("SC_PAGE_SIZE")
CLK = os.sysconf("SC_CLK_TCK")


def is_ardia_browser(pid: int) -> bool:
    try:
        with open(f"/proc/{pid}/comm", "r", encoding="utf-8", errors="replace") as f:
            comm = f.read().strip()
        if comm != "ardia":
            return False
        with open(f"/proc/{pid}/cmdline", "rb") as f:
            cmd0 = f.read().split(b"\0", 1)[0].decode("utf-8", "replace")
        exe = cmd0.split(" ", 1)[0]
        return exe == "/usr/lib/ardia/ardia" or exe.endswith("/ardia/ardia")
    except OSError:
        return False


def sample_processes():
    procs = {}
    try:
        names = os.listdir("/proc")
    except OSError:
        return procs
    for name in names:
        if not name.isdigit():
            continue
        pid = int(name)
        if not is_ardia_browser(pid):
            continue
        try:
            with open(f"/proc/{pid}/stat", "r", encoding="utf-8", errors="replace") as f:
                stat = f.read()
            end = stat.rfind(")")
            if end < 0:
                continue
            fields = stat[end + 2:].split()
            utime = int(fields[11])
            stime = int(fields[12])
            rss_pages = int(fields[21])
        except (OSError, ValueError, IndexError):
            continue
        procs[pid] = (utime + stime, rss_pages * PAGE)
    return procs


def gpu_usage(pids):
    smi = shutil.which("nvidia-smi")
    if smi:
        try:
            run = subprocess.run(
                [smi, "pmon", "-c", "1"],
                capture_output=True,
                text=True,
                timeout=1.5,
            )
            if run.returncode == 0 and "pid" in run.stdout:
                total = 0.0
                matched = False
                for line in run.stdout.splitlines():
                    line = line.strip()
                    if not line or line.startswith("#"):
                        continue
                    parts = line.split()
                    if len(parts) < 4:
                        continue
                    try:
                        pid = int(parts[1])
                    except ValueError:
                        continue
                    if pid not in pids:
                        continue
                    matched = True
                    try:
                        total += float(parts[3])
                    except ValueError:
                        pass
                if matched:
                    return min(100.0, total)
                return 0.0
        except Exception:
            pass
        try:
            run = subprocess.run(
                [smi, "--query-gpu=utilization.gpu", "--format=csv,noheader,nounits"],
                capture_output=True,
                text=True,
                timeout=1.0,
            )
            first = run.stdout.strip().splitlines()[0].strip() if run.stdout.strip() else ""
            if first:
                return max(0.0, min(100.0, float(first)))
        except Exception:
            pass
    values = []
    for path in glob.glob("/sys/class/drm/card*/device/gpu_busy_percent"):
        try:
            with open(path, "r", encoding="utf-8") as f:
                values.append(float(f.read().strip()))
        except (OSError, ValueError):
            continue
    if values:
        return sum(values) / len(values)
    return -1.0


def parent_alive(pid: int) -> bool:
    if pid <= 0:
        return True
    try:
        os.kill(pid, 0)
        return True
    except OSError:
        return False


def write_status(path: str, payload: dict) -> None:
    tmp = f"{path}.tmp.{os.getpid()}"
    try:
        with open(tmp, "w", encoding="utf-8") as f:
            json.dump(payload, f, separators=(",", ":"))
        os.replace(tmp, path)
    except OSError:
        try:
            os.unlink(tmp)
        except OSError:
            pass


def main(argv):
    out = ""
    parent = 0
    interval = 1.0
    i = 1
    while i < len(argv):
        arg = argv[i]
        if arg == "--out" and i + 1 < len(argv):
            out = argv[i + 1]
            i += 2
        elif arg == "--parent" and i + 1 < len(argv):
            parent = int(argv[i + 1])
            i += 2
        elif arg == "--interval" and i + 1 < len(argv):
            interval = max(0.25, float(argv[i + 1]))
            i += 2
        elif not out and not arg.startswith("--"):
            out = arg
            i += 1
        else:
            i += 1
    if not out:
        return 2
    os.makedirs(os.path.dirname(out) or ".", exist_ok=True)
    prev_ticks = {}
    prev_time = time.monotonic()
    while parent_alive(parent):
        start = time.monotonic()
        procs = sample_processes()
        now = time.monotonic()
        elapsed = max(0.05, now - prev_time)
        delta_ticks = 0
        for pid, (ticks, _rss) in procs.items():
            old = prev_ticks.get(pid)
            if old is not None and ticks > old:
                delta_ticks += ticks - old
        cpu = (delta_ticks / CLK / elapsed) * 100.0
        if not prev_ticks:
            cpu = 0.0
        ram_mb = sum(rss for _ticks, rss in procs.values()) / (1024.0 * 1024.0)
        gpu = gpu_usage(set(procs.keys())) if procs else 0.0
        payload = {
            "ok": bool(procs),
            "cpu": round(max(0.0, cpu), 1),
            "ram_mb": round(max(0.0, ram_mb), 1),
            "gpu": round(gpu, 1) if gpu >= 0.0 else -1.0,
            "ts": time.time(),
        }
        write_status(out, payload)
        prev_ticks = {pid: ticks for pid, (ticks, _rss) in procs.items()}
        prev_time = now
        delay = interval - (time.monotonic() - start)
        if delay > 0.0:
            time.sleep(delay)
    try:
        os.unlink(out)
    except OSError:
        pass
    return 0


if __name__ == "__main__":
    raise SystemExit(main(sys.argv))
