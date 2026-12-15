# SpekSlice

**A fresh slice of Spek.**

Ever wondered what's hiding in an audio file? SpekSlice turns sound into colour, so you can peek at the frequencies hiding inside your music, recordings, and assorted digital noise. A filename might say 320 kbps, but the spectrogram may have other ideas!

[![macOS ARM64 CI](https://github.com/NixMcRetro/SpekSlice/actions/workflows/ci.yml/badge.svg?branch=main&event=push)](https://github.com/NixMcRetro/SpekSlice/actions/workflows/ci.yml)
[![Licence: GPLv3](https://img.shields.io/badge/licence-GPLv3-blue.svg)](LICENSE)
![Apple silicon](https://img.shields.io/badge/macOS-Apple%20silicon-555555)
![Status](https://img.shields.io/badge/status-in%20development-orange)

[Build From Source](docs/BUILD.md) | [Roadmap](docs/ROADMAP.md) | [Report an Issue](https://github.com/NixMcRetro/SpekSlice/issues)

## Features

| Feature | What It Does |
| --- | --- |
| **Spectrograms** | See how frequencies and their levels change over time |
| **Audio Decoding** | Open WAV, FLAC, MP3, and other supported formats through FFmpeg |
| **Analysis Menu** | Select individual channels and streams, FFT sizes, window functions, palettes, and dBFS limits |
| **Window Functions** | Hann, Hamming, and Blackman-Harris for spectral analysis |
| **FFT Accuracy** | Double-precision modern RDFT, corrected Nyquist handling, and independent reference tests |
| **Image Export** | Save a spectrogram as a PNG, with explicit replacement of verified PNGs on macOS |
| **Apple Silicon** | Native ARM64 development builds on macOS |

A spectrogram can reveal suspicious frequency cut-offs and other interesting patterns. It cannot, by itself, tell you the complete encoding history of a file or prove that a recording is lossless.

## Small App, Plenty of Maths

SpekSlice is an independent continuation of Spek-X, with Apple silicon and modern macOS as the primary development targets. The idea is to get the maths right before adding more buttons to press.

| Verified Environment | Result |
| --- | --- |
| macOS 26, ARM64, hosted CI | 2,658 assertions on the accepted source revision; application export and private portable bundle checks passed |
| macOS 27.2.1, M5 MacBook Air | 2,657 assertions, export safety, and a private bundle with 30 libraries passed |
| macOS 27.2.1, independent Apple silicon Mac | Bundle integrity and signature verified; Gatekeeper blocked automated launch |

Earlier native spectral checks confirmed channel selection, silence, short and long tones, and unequal-duration streams. The independent Mac test still needs a successful runtime dependency trace, PNG export, and GUI acceptance. Other platforms, the legacy FFmpeg transform path, and the minimum supported macOS version remain unverified.

## Have a Tinker

**Development source only. There is no SpekSlice binary release yet.** The development executable is named `spek`, but displays SpekSlice branding. A local macOS bundle requires installed Homebrew libraries. A private portable bundle has passed build-host relocation tests, but is not approved for distribution. See the [release gates](dist/README.md).

On an Apple silicon Mac with Homebrew and Xcode Command Line Tools:

```sh
git clone https://github.com/NixMcRetro/SpekSlice.git
cd SpekSlice
brew install autoconf automake libtool gettext intltool pkgconf ffmpeg wxwidgets wavpack
bash dist/osx/baseline.sh
```

The script prints the path to the built executable and runs the regression suite. See the [development build guide](docs/BUILD.md) for details, including the optional build directory setting.

## What's Next?

- Preserve the original history, licences, and contributor credits.
- Establish a native Apple silicon baseline.
- Correct FFT precision, channel selection, and Blackman-Harris window calculations.
- Check the modern FFT against independent mathematical references.
- Protect source files from accidental image export overwrites.
- Complete targeted decoder, allocation, timing, and callback safety tests.
- Finish independent portability and remaining native interaction checks.
- Complete the source build instructions, third-party notices, and distribution signing review.
- Keep new features on hold until alpha release preparation is complete.

## The Useful Bits

- [Development build guide](docs/BUILD.md) - get it running
- [Manual](docs/MANUAL.md) - inherited controls and usage
- [Changelog](CHANGELOG.md) - what's changed in SpekSlice
- [Roadmap](docs/ROADMAP.md) - current development and planned phases
- [Upstream register](docs/UPSTREAM.md) - related issues and feature ideas
- [Installation](INSTALL.md) - supported development setup
- [Contributing](CONTRIBUTING.md) - fixes, tests, and new ideas
- [Security](SECURITY.md) - reporting security issues
- [Historical documentation](docs/archive/README.md) - original Spek-X guides and translations

## Source and Credits

SpekSlice is maintained by Nix McRetro and builds on the work of Alexander Kojevnikov and the original Spek contributors, withmorten and Spek-alternative, Mike Wang and Spek-X, and the wider community. Thanks to Safari77, headdirt, and hannesbraun for the upstream corrections and investigations that informed this work.

The project uses [FFmpeg](https://ffmpeg.org/) and [wxWidgets](https://www.wxwidgets.org/). See the [heritage](docs/HERITAGE.md), [full credits](CREDITS.md), [licence](LICENSE), [inherited notices](LICENCE.md), and [third-party release compliance](docs/THIRD-PARTY-NOTICES.md). The original Git history and licence grants are preserved.

The independent SpekSlice development version is `0.1.0-alpha`, based on Spek-X 0.9.4. This is not a public binary release.

SpekSlice is free software under the inherited GNU GPLv3 terms, including applicable later-version grants. It is not an official Spek or Spek-X release.
