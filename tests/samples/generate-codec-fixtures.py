#!/usr/bin/env python3
"""Generate disposable codec regression fixtures in a new build directory.

Lossless references are mathematical PCM, not decoded by the implementation
under test. Lossy references are FFmpeg CLI decoded float samples; these
verify SpekSlice's integration, channel selection and trimming, not FFmpeg
itself. No original audio files or downloads.
"""
import math
import pathlib
import os
import random
import shutil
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

# Extended codec tests. DSD is generated as a one-bit sigma-delta signal
# with standard DSF channel blocks. The reference is the FFmpeg PCM decode,
# not a claim that DSD reconstruction itself is independently verified.
def cli_reference(source, prefix, count):
    for c in range(2):
        target = root / f"{prefix}-{c}.f32"
        run("-i", source, "-map", "0:a:0", "-af", f"pan=mono|c0=c{c}",
            "-c:a", "pcm_f32le", "-f", "f32le", target)
        if target.stat().st_size != count * 4:
            raise RuntimeError(f"Unexpected decoded frame count: {source}, channel {c}")

dsd_rate = 2822400
block = 4096
blocks = 3
dsd_samples = block * 8 * blocks
dsd_channels = []
for frequency in (1000, 7000):
    error = 0.0
    data = bytearray(dsd_samples // 8)
    for i in range(dsd_samples):
        error += 0.35 * math.sin(2 * math.pi * frequency * i / dsd_rate)
        bit = error >= 0
        error -= 1 if bit else -1
        if bit:
            data[i // 8] |= 1 << (i % 8)
    dsd_channels.append(data)
payload = b"".join(c[i*block:(i+1)*block]
                   for i in range(blocks) for c in dsd_channels)
fmt = b"fmt " + struct.pack("<QIIIIIIQII", 52, 1, 0, 2, 2,
                             dsd_rate, 1, dsd_samples, block, 0)
dsf = root / "stereo.dsf"
dsf.write_bytes(b"DSD " + struct.pack("<QQQ", 28, 28+52+12+len(payload), 0)
                + fmt + b"data" + struct.pack("<Q", 12+len(payload)) + payload)
cli_reference(dsf, "dsf", dsd_samples // 8)

# The original album-art report was about MP3, not FLAC. Use ~3 MiB
# of deterministic synthetic artwork and identical encoder settings.
rng = random.Random(2026)
raw = b"".join(b"\0" + rng.randbytes(3072) for _ in range(1024))
art = root / "large-cover.png"
art.write_bytes(b"\x89PNG\r\n\x1a\n" +
    chunk(b"IHDR", struct.pack(">IIBBBBB", 1024, 1024, 8, 2, 0, 0, 0)) +
    chunk(b"IDAT", zlib.compress(raw)) + chunk(b"IEND", b""))
if art.stat().st_size < 3 * 1024 * 1024:
    raise RuntimeError("MP3 artwork fixture unexpectedly small")
run("-i", src, "-c:a", "libmp3lame", "-b:a", "128k", root / "plain.mp3")
run("-i", src, "-i", art, "-map", "0:a", "-map", "1:v",
    "-c:a", "libmp3lame", "-b:a", "128k", "-c:v", "copy",
    "-disposition:v", "attached_pic", root / "cover.mp3")
cli_reference(root / "plain.mp3", "mp3", frames)
cli_reference(root / "cover.mp3", "mp3-cover", frames)
for c in range(2):
    if (root / f"mp3-{c}.f32").read_bytes() != (root / f"mp3-cover-{c}.f32").read_bytes():
        raise RuntimeError("MP3 fixture pair differs in decoded samples")
run("-i", root / "pcm32.wav", "-c:a", "wavpack", "-sample_fmt", "s32p",
    root / "lossless32.wv")
probe = subprocess.check_output(["ffprobe", "-v", "error", "-select_streams",
    "a:0", "-show_entries", "stream=bits_per_raw_sample",
    "-of", "default=nw=1:nk=1", str(root / "lossless32.wv")], text=True).strip()
if probe != "32":
    raise RuntimeError("WavPack fixture is not 32-bit integer: " + probe)

# FFmpeg's encoder is lossless only; use the actual WavPack CLI for
# hybrid lossy samples. CI explicitly requires this test-only tool.
encoder = shutil.which("wavpack")
if encoder:
    run("-i", root / "pcm32.wav", "-c:a", "pcm_f32le", root / "float32.wav")
    for kind, source in (("int", "pcm32.wav"), ("float", "float32.wav")):
        target = root / f"hybrid-{kind}.wv"
        subprocess.run([encoder, "-q", "-b4", str(root / source),
                        "-o", str(target)], check=True)
        header = target.read_bytes()[:32]
        if len(header) != 32 or header[:4] != b"wvpk":
            raise RuntimeError("Invalid WavPack fixture header")
        flags = struct.unpack_from("<I", header, 24)[0]
        # WavPack block flags: 4 bytes/sample, hybrid bit, float bit.
        if flags & 3 != 3 or not flags & 8 or bool(flags & 128) != (kind == "float"):
            raise RuntimeError(f"Unexpected WavPack hybrid flags: {flags:#x}")
        cli_reference(target, f"hybrid-{kind}", frames)
    (root / "hybrid-ready").write_text("32-bit integer and float hybrid fixtures\n")
    print("HYBRID WAVPACK: READY (integer and float, no correction file)")
elif os.environ.get("GITHUB_ACTIONS") == "true":
    raise RuntimeError("CI requires wavpack CLI for hybrid regression fixtures")
else:
    print("HYBRID WAVPACK: NOT REQUESTED (optional local wavpack CLI absent)")
print("EXTENDED CODEC FIXTURES: READY (DSF, MP3 artwork, 32-bit WavPack)")

# 30 seconds, stereo, fixed known frequencies, no external media.
run("-f", "lavfi", "-i",
    "aevalsrc=0.2*sin(2*PI*1000*t)|0.2*sin(2*PI*7000*t):s=48000:d=30",
    "-c:a", "pcm_s16le", root / "benchmark.wav")
run("-i", root / "benchmark.wav", "-c:a", "flac", root / "benchmark.flac")
run("-i", root / "benchmark.wav", "-c:a", "libmp3lame", "-b:a", "192k",
    root / "benchmark.mp3")
print("PERFORMANCE FIXTURES: READY (30 s stereo WAV, FLAC, MP3)")

# S354: retain decoder gapless semantics and independently measure the actual
# CLI-decoded count, rather than assume container duration equals PCM length.
# Non-frame-aligned durations and asymmetric boundaries expose trimming errors.
manifest = []
for hz in (44100, 48000):
    for label, count in (("short", hz // 10 + 17), ("long", hz * 3 + 53)):
        stem = f"gapless-{hz}-{label}"
        source = root / f"{stem}.wav"
        with wave.open(str(source), "wb") as f:
            f.setparams((2, 2, hz, 0, "NONE", "not compressed"))
            pcm = bytearray()
            for i in range(count):
                # Distinct channel tones and distinct start/end regions.
                left = round(8000 * math.sin(2 * math.pi * (1200 if i < count // 2 else 2700) * i / hz))
                right = round(6500 * math.sin(2 * math.pi * (5300 if i < count // 2 else 7200) * i / hz))
                if i == 0:
                    left, right = 16000, -12000
                if i == count - 1:
                    left, right = -9000, 14000
                pcm.extend(struct.pack("<hh", left, right))
            f.writeframes(pcm)
        for kind, ext, opts in (
            ("cbr", "mp3", ["-c:a", "libmp3lame", "-b:a", "192k"]),
            ("vbr", "mp3", ["-c:a", "libmp3lame", "-q:a", "2"]),
            ("aac", "m4a", ["-c:a", "aac", "-b:a", "192k"]),
        ):
            prefix = f"{stem}-{kind}"
            target = root / f"{prefix}.{ext}"
            run("-i", source, *opts, target)
            counts = []
            for c in range(2):
                ref = root / f"{prefix}-{c}.f32"
                run("-i", target, "-map", "0:a:0", "-af", f"pan=mono|c0=c{c}",
                    "-c:a", "pcm_f32le", "-f", "f32le", ref)
                size = ref.stat().st_size
                if size % 4 or not size:
                    raise RuntimeError(f"Invalid decoded reference: {ref}")
                counts.append(size // 4)
            if counts[0] != counts[1] or abs(counts[0] - count) > 4096:
                raise RuntimeError(f"Unexpected gapless reference count: {target}: {counts}")
            manifest.append(f"{target.name} {prefix} {counts[0]} {hz} {count}\n")
            print(f"GAPLESS REFERENCE: {target.name} source={count} decoded={counts[0]} rate={hz}")
(root / "gapless-cases.txt").write_text("".join(manifest), encoding="ascii")
print("GAPLESS FIXTURES: READY (12 MP3 CBR/VBR and AAC cases)")
