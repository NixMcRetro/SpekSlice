# 📝 Changelog

SpekSlice development history. Upstream release notes are preserved in the [original Spek-X README](README-SPEK-X.md).

## Unreleased

There is no public SpekSlice binary release yet. The changes below are development milestones, not versioned releases.

### 5 December 2026
- 🧬 **Heritage:** Preserved the inherited Git history, licences, and notices. Established a separate SpekSlice project ([PR #1](https://github.com/NixMcRetro/SpekSlice/pull/1)).
- 🍎 **Apple Silicon:** Established a native Homebrew development build and macOS ARM64 CI. Corrected modern FFmpeg RDFT precision, stride, and Nyquist layout; 504 regression assertions passed ([PR #2](https://github.com/NixMcRetro/SpekSlice/pull/2)).
- 🎚️ **Channel Selection:** Corrected the interleaved sample offset. Added packed and planar lossless test fixtures covering mono, stereo, asymmetric silence, and four-channel PCM; 588 assertions passed ([PR #3](https://github.com/NixMcRetro/SpekSlice/pull/3)).
- 📐 **Window Accuracy:** Corrected the Blackman-Harris harmonic period. Added independent coefficient, symmetry, and endpoint checks for all three window functions; 696 assertions passed ([PR #4](https://github.com/NixMcRetro/SpekSlice/pull/4)).
- 🔬 **FFT Reference Audit:** Added independent DFT comparisons, Parseval energy checks, and repeated-transform tests; 879 assertions passed without changing the production FFT engine ([PR #5](https://github.com/NixMcRetro/SpekSlice/pull/5)).
- 🎚️ **Planar Channel Safety:** Fixed a crash when selecting the ninth or later planar audio channel; all ten channels in a synthetic lossless PCM fixture passed, with 940 assertions in total ([PR #8](https://github.com/NixMcRetro/SpekSlice/pull/8)).
- 🛠️ **Decoder Initialisation:** Reject invalid channels and analysis sizes, and preserve failed-open errors. All 967 assertions passed ([PR #9](https://github.com/NixMcRetro/SpekSlice/pull/9)).

- 🧪 **Malformed Audio:** Added six damaged and non-audio fixtures and 16 recovery cycles. All 1,045 assertions passed ([PR #10](https://github.com/NixMcRetro/SpekSlice/pull/10)).

See [HERITAGE.md](HERITAGE.md) for upstream commit attribution, and [PROJECT.md](PROJECT.md) for outstanding work.
