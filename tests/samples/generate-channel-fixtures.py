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

# NUT supports lossless planar PCM with more than eight channels.
# Write a temporary WAV, then preserve only the encoded planar fixture.
import tempfile

with tempfile.TemporaryDirectory() as directory:
    source = Path(directory) / "ten.wav"
    with wave.open(str(source), "wb") as out:
        out.setparams((10, 2, 48000, 0, "NONE", "not compressed"))
        out.writeframes(b"".join(
            struct.pack("<h", round(12000 * math.sin(2 * math.pi * f * (i % 48) / 48)))
            for i in range(96) for f in range(1, 11)
        ))
    subprocess.run([
        "ffmpeg", "-hide_banner", "-loglevel", "error", "-y",
        "-i", str(source), "-c:a", "pcm_s16le_planar", "-f", "nut",
        str(ROOT / "channel-ten-planar.nut"),
    ], check=True)

# Deliberately malformed inputs; keep declared WAV length unchanged.
stereo = (ROOT / "channel-stereo.wav").read_bytes()
assert stereo[:4] == b"RIFF" and stereo[36:40] == b"data"
(ROOT / "malformed-empty.wav").write_bytes(b"")
(ROOT / "malformed-header.wav").write_bytes(stereo[:12])
(ROOT / "malformed-text.bin").write_bytes(b"This is not audio.\n")
(ROOT / "no-audio.srt").write_bytes(b"1\n00:00:00,000 --> 00:00:01,000\nNo audio here.\n")
(ROOT / "truncated-stereo.wav").write_bytes(stereo[:44 + 48 * 4])
(ROOT / "truncated-stereo-tail.wav").write_bytes(stereo[:44 + 48 * 4 + 1])
