#!/usr/bin/env python3
"""Exercise the actual Spek executable with disposable synthetic audio only."""

import math
import os
from pathlib import Path
import struct
import subprocess
import sys
import tempfile
import wave


def tone(path, frequency):
    with wave.open(str(path), "wb") as file:
        file.setnchannels(1)
        file.setsampwidth(2)
        file.setframerate(48000)
        file.writeframes(b"".join(struct.pack("<h", int(12000 * math.sin(
            2 * math.pi * frequency * sample / 48000))) for sample in range(96000)))


def check(condition, message):
    if not condition:
        raise RuntimeError(message)
    print("PASS:", message, flush=True)


def main():
    if len(sys.argv) != 2:
        raise SystemExit("Usage: python3 test-export.py /absolute/path/to/src/spek")
    executable = Path(sys.argv[1]).resolve(strict=True)
    with tempfile.TemporaryDirectory(prefix="spekslice-export-app-") as directory:
        root = Path(directory)
        env = dict(os.environ, HOME=str(root), XDG_CONFIG_HOME=str(root / "config"))
        source = root / "source.wav"
        second = root / "second.wav"
        disguised = root / "audio.png"
        result = root / "result.png"
        tone(source, 1000)
        tone(second, 7000)
        disguised.write_bytes(second.read_bytes())
        invalid = root / "invalid.wav"
        invalid.write_bytes(b"Not a valid audio recording.")
        originals = {p: p.read_bytes() for p in (source, second, disguised, invalid)}
        hard = root / "hard.png"
        symbolic = root / "symbolic.png"
        dangling = root / "dangling.png"
        os.link(source, hard)
        symbolic.symlink_to(source)
        dangling.symlink_to(root / "absent")

        def run(destination, success, diagnostic=None, input_file=source):
            completed = subprocess.run(
                [str(executable), str(input_file), str(destination), "640", "480"],
                cwd=root, env=env, capture_output=True, timeout=40)
            output = (completed.stdout + completed.stderr).decode("utf-8", "replace")
            if success:
                check(completed.returncode == 0, f"new export succeeded: {output}")
            else:
                check(completed.returncode > 0, f"{destination.name}: rejected with nonzero status: {output}")
                if diagnostic:
                    check(diagnostic in output, f"{destination.name}: expected diagnostic")
            for path, original in originals.items():
                check(path.read_bytes() == original, f"{path.name} unchanged")

        for dest in (source, second, disguised, hard, symbolic, dangling):
            run(dest, False, "PNG output must be a new .png file")
        check(hard.stat().st_ino == source.stat().st_ino, "hard link preserved")
        check(symbolic.is_symlink() and dangling.is_symlink(), "symbolic links preserved")
        check(not (root / "absent").exists(), "dangling target not created")
        run(root / "missing" / "result.png", False, "Cannot save new PNG")
        failed = root / "failed-analysis.png"
        run(failed, False, "Cannot analyse audio", invalid)
        check(not failed.exists(), "invalid input creates no PNG")
        run(result, True)
        png = result.read_bytes()
        check(png.startswith(b"\x89PNG\r\n\x1a\n"), "new output is a PNG")
        check(len(png) > 33 and png[12:16] == b"IHDR", "PNG has image header")
        run(result, False, "PNG output must be a new .png file")
        check(result.read_bytes() == png, "existing PNG unchanged")
    print("APPLICATION EXPORT SAFETY: PASS", flush=True)


if __name__ == "__main__":
    main()
