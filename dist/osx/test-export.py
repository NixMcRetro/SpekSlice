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
import zlib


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
        root = Path(directory).resolve(strict=True)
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

        def run(destination, success, diagnostic=None, input_file=source, options=()):
            completed = subprocess.run(
                [str(executable), *options, str(input_file), str(destination), "640", "480"],
                cwd=root, env=env, capture_output=True, timeout=40)
            output = (completed.stdout + completed.stderr).decode("utf-8", "replace")
            if success:
                check(completed.returncode == 0, f"new export succeeded: {output}")
            else:
                check(completed.returncode > 0, f"{Path(destination).name}: rejected with nonzero status: {output}")
                if diagnostic:
                    check(diagnostic in output, f"{Path(destination).name}: expected diagnostic")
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

        # Exercise wx argv parsing, UTF-8 conversion, the decoder and PNG
        # writer together. All paths and copies are inside the private tempdir.
        deep = root
        for i in range(5):
            deep = deep / (f"level-{i}-" + "a" * 50)
        deep.mkdir(parents=True)
        path_cases = [
            (root / "Café — 音楽 🎵.wav", root / "結果 🎵.png"),
            (root / "Cafe\u0301 decomposed.wav", root / "décomposé.png"),
            (root / "spaces [mix] & 100% 'take'.wav", root / "spaces [mix] & 100%.png"),
            (root / "-leading-dash.wav", root / "-leading-dash.png"),
            (root / "audio without extension", root / "extensionless.png"),
            (deep / "long audio.wav", deep / "long spectrum.png"),
        ]
        check(len(os.fsencode(path_cases[-1][0])) > 255, "long input path exceeds 255 bytes")
        for input_path, destination in path_cases:
            input_path.write_bytes(originals[source])
            originals[input_path] = originals[source]
            # Relative paths with ./ preserve a leading dash as a filename
            # instead of an option. All other paths are absolute.
            if input_path.name.startswith("-"):
                run("./" + destination.name, True, input_file="./" + input_path.name)
            else:
                run(destination, True, input_file=input_path)
            data = destination.read_bytes()
            check(data.startswith(b"\x89PNG\r\n\x1a\n") and data[12:16] == b"IHDR",
                  f"{destination.name}: PNG header")
            check(struct.unpack(">II", data[16:24]) == struct.unpack(">II", png[16:24]),
                  f"{destination.name}: same spectrogram dimensions as reference")
            run(destination, False, "PNG output must be a new .png file", input_path)
            check(destination.read_bytes() == data, f"{destination.name}: collision preserved output")

        alias = root / "audio alias.wav"
        alias.symlink_to(source)
        alias_before = alias.lstat()
        alias_target = os.readlink(alias)
        alias_output = root / "alias.png"
        run(alias_output, True, input_file=alias)
        check(alias_output.read_bytes().startswith(b"\x89PNG\r\n\x1a\n"), "symlink input exported")
        check(alias.is_symlink() and os.readlink(alias) == alias_target
              and alias.lstat().st_ino == alias_before.st_ino
              and alias.lstat().st_dev == alias_before.st_dev
              and alias.resolve(strict=True) == source.resolve(strict=True),
              "input symlink preserved")

        missing = root / "missing 音楽.wav"
        broken_input = root / "broken input.wav"
        broken_input.symlink_to(missing)
        input_directory = root / "folder.wav"
        input_directory.mkdir()
        for i, bad_input in enumerate((missing, broken_input, input_directory)):
            destination = root / f"bad-input-{i}.png"
            run(destination, False, input_file=bad_input)
            check(not destination.exists(), "missing or non-file input creates no PNG")
        check(not missing.exists(), "missing input not created")
        check(broken_input.is_symlink() and not broken_input.exists(), "broken input symlink preserved")
        check(input_directory.is_dir() and not list(input_directory.iterdir()), "input directory unchanged")

        recovery = root / "recovery.png"
        run(recovery, True, input_file=source)
        check(recovery.read_bytes().startswith(b"\x89PNG\r\n\x1a\n"), "valid CLI export after failed inputs")
        # Isolated preferences: CLI defaults must ignore the saved GUI setting.
        def pixels(path):
            data = path.read_bytes()
            offset, chunks = 8, []
            while offset < len(data):
                length = struct.unpack_from(">I", data, offset)[0]
                if data[offset + 4:offset + 8] == b"IDAT":
                    chunks.append(data[offset + 8:offset + 8 + length])
                offset += length + 12
            return data[16:29], zlib.decompress(b"".join(chunks))
        prefs = root / "config" / "spek" / "preferences"
        prefs.parent.mkdir(parents=True, exist_ok=True)
        prefs.write_text("[view]\nfrequency_gridlines=1\n")
        plain_on = root / "plain-pref-on.png"
        grid_on = root / "grid-pref-on.png"
        run(plain_on, True)
        run(grid_on, True, options=("--gridlines",))
        prefs.write_text("[view]\nfrequency_gridlines=0\n")
        plain_off = root / "plain-pref-off.png"
        grid_off = root / "grid-pref-off.png"
        run(plain_off, True)
        run(grid_off, True, options=("--gridlines",))
        check(pixels(plain_on) == pixels(plain_off), "CLI plain output ignores GUI preference")
        check(pixels(grid_on) == pixels(grid_off), "CLI grid option ignores GUI preference")
        check(pixels(grid_on)[0] == pixels(plain_on)[0], "grid does not change image geometry")
        check(pixels(grid_on)[1] != pixels(plain_on)[1], "grid option changes rendered PNG pixels")
        run(grid_on, False, "PNG output must be a new .png file", options=("--gridlines",))
        check(pixels(grid_on) == pixels(grid_off), "grid export collision preserves image")
        print("APPLICATION FREQUENCY GRIDLINES: PASS", flush=True)
        print("APPLICATION PATH REGRESSIONS: PASS", flush=True)
    print("APPLICATION EXPORT SAFETY: PASS", flush=True)


if __name__ == "__main__":
    main()
