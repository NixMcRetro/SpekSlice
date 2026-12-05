#!/usr/bin/env python3
"""Regenerate the original synthetic channel-selection test fixtures.

Run manually if needed; neither Python nor the FFmpeg CLI is required by make check.
"""
import math
from pathlib import Path
import struct
import subprocess
import wave

ROOT = Path(__file__).resolve().parent
FIXTURES = {
    "channel-mono.wav": (1,),
    "channel-stereo.wav": (1, 7),
    "channel-left-silent.wav": (0, 7),
    "channel-right-silent.wav": (1, 0),
    "channel-four.wav": (1, 3, 5, 7),
}
for name, frequencies in FIXTURES.items():
    with wave.open(str(ROOT / name), "wb") as out:
        out.setparams((len(frequencies), 2, 48000, 0, "NONE", "not compressed"))
        out.writeframes(b"".join(
            struct.pack("<h", round(12000 * math.sin(2 * math.pi * f * (i % 48) / 48)))
            for i in range(96) for f in frequencies
        ))
subprocess.run([
    "ffmpeg", "-hide_banner", "-loglevel", "error", "-y",
    "-i", str(ROOT / "channel-stereo.wav"), "-c:a", "alac",
    "-map_metadata", "-1", "-fflags", "+bitexact", "-flags:a", "+bitexact",
    str(ROOT / "channel-stereo.m4a"),
], check=True)
