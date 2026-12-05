#!/usr/bin/env python3
"""Time real application export; includes startup, analysis, rendering and PNG."""
import hashlib
import os
from pathlib import Path
import statistics
import struct
import subprocess
import sys
import tempfile
import time

def main():
    executable = Path(sys.argv[1]).resolve(strict=True)
    fixtures = Path(sys.argv[2]).resolve(strict=True)
    with tempfile.TemporaryDirectory(prefix="spekslice-benchmark-") as directory:
        root = Path(directory).resolve(strict=True)
        env = dict(os.environ, HOME=str(root), XDG_CONFIG_HOME=str(root / "config"))
        for fmt in ("wav", "flac", "mp3"):
            source = fixtures / f"benchmark.{fmt}"
            digest = hashlib.sha256(source.read_bytes()).digest()
            samples = []
            for repeat in range(3):
                target = root / f"{fmt}-{repeat}.png"
                start = time.perf_counter()
                p = subprocess.run([str(executable), str(source), str(target),
                                    "960", "640"], cwd=root, env=env,
                                   capture_output=True, timeout=45)
                elapsed = time.perf_counter() - start
                if p.returncode != 0:
                    raise RuntimeError(p.stderr.decode("utf-8", "replace"))
                data = target.read_bytes()
                if len(data) < 33 or data[:8] != b"\x89PNG\r\n\x1a\n" or data[12:16] != b"IHDR":
                    raise RuntimeError("Expected a new PNG")
                width, height = struct.unpack(">II", data[16:24])
                if width <= 0 or height <= 0 or hashlib.sha256(source.read_bytes()).digest() != digest:
                    raise RuntimeError("Invalid dimensions or changed source")
                samples.append(elapsed)
                print(f"APPLICATION RUN {fmt} repeat={repeat+1} seconds={elapsed:.4f} png={width}x{height}", flush=True)
            median = statistics.median(samples)
            print(f"APPLICATION MEDIAN {fmt} seconds={median:.4f} realtime_factor={30/median:.2f}", flush=True)
    print("APPLICATION BENCHMARK: PASS", flush=True)

if __name__ == "__main__":
    main()
