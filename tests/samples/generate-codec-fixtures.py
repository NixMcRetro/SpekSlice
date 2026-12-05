#!/usr/bin/env python3
"""Generate disposable codec regression fixtures in a new build directory.

Lossless references are mathematical PCM, not decoded by the implementation
under test. Lossy references are FFmpeg CLI decoded float samples; these
verify SpekSlice's integration, channel selection and trimming, not FFmpeg
itself. No original audio files or downloads.
"""
import math
import pathlib
import struct
import subprocess
import sys
import wave
import zlib

root = pathlib.Path(sys.argv[1])
root.mkdir()
rate = 48000
frames = 4800
def run(*args):
    subprocess.run(["ffmpeg", "-nostdin", "-hide_banner", "-loglevel", "error",
                    "-n", *map(str, args)], check=True)

# Different channel tones, asymmetric beginning and end, and nonzero low bits
# in the 32-bit signal. No silence-only fixtures.
def samples(bits, channel):
    peak = (1 << (bits - 1)) - 1
    result = [round(0.25 * peak * math.sin(2 * math.pi *
                 (1000 if channel == 0 else 7000) * i / rate))
              for i in range(frames)]
    result[0] = peak // (3 if channel == 0 else -5)
    result[1] = -peak // 7
    result[-1] = peak // (9 if channel == 0 else -11)
    if bits == 32:
        result[2] = 12345 if channel == 0 else -98765
    return result

for bits in (16, 32):
    channels = [samples(bits, c) for c in range(2)]
    code = "h" if bits == 16 else "i"
    with wave.open(str(root / f"pcm{bits}.wav"), "wb") as f:
        f.setparams((2, bits // 8, rate, 0, "NONE", "not compressed"))
        f.writeframes(b"".join(struct.pack("<" + code * 2, *v)
                               for v in zip(*channels)))
    # Reference uses SpekSlice's documented signed-integer normalisation.
    for c, data in enumerate(channels):
        (root / f"pcm{bits}-{c}.f32").write_bytes(
            struct.pack("<" + "f" * len(data),
                        *(v / ((1 << (bits - 1)) - 1) for v in data)))

src = root / "pcm16.wav"
tag = ["-metadata", "title=Tagged audio", "-metadata", "artist=SpekSlice",
       "-metadata", "comment=Metadata must not change samples"]
run("-i", src, "-c:a", "copy", *tag, root / "tagged.wav")
# AIFF uses big-endian PCM. ID3 tag writing is explicit.
run("-i", src, "-c:a", "pcm_s16be", root / "plain.aiff")
run("-i", src, "-c:a", "pcm_s16be", "-write_id3v2", "1", *tag,
    root / "tagged.aiff")
run("-i", src, "-c:a", "flac", root / "plain.flac")

# Minimal original 2x2 RGB PNG, included as an attached-picture stream.
def chunk(kind, data):
    return (struct.pack(">I", len(data)) + kind + data +
            struct.pack(">I", zlib.crc32(kind + data) & 0xffffffff))
png = (b"\x89PNG\r\n\x1a\n" +
       chunk(b"IHDR", struct.pack(">IIBBBBB", 2, 2, 8, 2, 0, 0, 0)) +
       chunk(b"IDAT", zlib.compress(b"\0\xff\0\0\0\xff\0" * 2)) +
       chunk(b"IEND", b""))
(root / "cover.png").write_bytes(png)
run("-i", src, "-i", root / "cover.png", "-map", "0:a", "-map", "1:v",
    "-c:a", "flac", "-c:v", "copy", "-disposition:v", "attached_pic",
    *tag, root / "cover.flac")

run("-i", root / "pcm32.wav", "-c:a", "flac", "-sample_fmt", "s32",
    "-bits_per_raw_sample", "32", "-strict", "experimental", root / "pcm32.flac")
probe = subprocess.check_output(["ffprobe", "-v", "error", "-select_streams",
    "a:0", "-show_entries", "stream=bits_per_raw_sample",
    "-of", "default=nw=1:nk=1", str(root / "pcm32.flac")], text=True).strip()
if probe != "32":
    raise RuntimeError("Fixture is not genuine 32-bit FLAC: " + probe)

run("-i", src, "-c:a", "libopus", "-b:a", "128k", root / "priming.opus")
for c in range(2):
    run("-i", root / "priming.opus", "-map", "0:a:0", "-af",
        f"pan=mono|c0=c{c}", "-c:a", "pcm_f32le", "-f", "f32le",
        root / f"opus-{c}.f32")
    if (root / f"opus-{c}.f32").stat().st_size != frames * 4:
        raise RuntimeError("Opus CLI reference has unexpected sample count")
print("CODEC FIXTURES: READY (tagged WAV/AIFF, FLAC cover art, 32-bit FLAC, Opus)")
