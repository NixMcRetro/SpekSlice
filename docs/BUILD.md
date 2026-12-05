# Build SpekSlice From Source

This is an unbundled development build, not a public release. It retains upstream Spek-X branding and the baseline analysis engine with validated FFT accuracy corrections. Homebrew versions may change; the log records actual versions for comparison. Phase 2 was also built and exercised on an M5 Mac running macOS 27.2.1; later changes have been validated in hosted macOS 26 CI, not yet in a fresh macOS 27 GUI test.

## Prerequisites

Native Apple Silicon terminal, Xcode Command Line Tools, and Homebrew. Install missing tools if needed:

```sh
xcode-select --install
brew install autoconf automake libtool gettext intltool pkgconf ffmpeg wxwidgets
```

From the repository root:

```sh
bash dist/osx/baseline.sh
```

Set `SPEKSLICE_BUILD_ROOT` to keep builds in a chosen directory. By default the build uses a temporary directory. The deployment target defaults to the running macOS major version, not an older distribution target.

The script creates a separate build directory, checks architecture, records dependencies and commit, compiles and runs the inherited tests. No system-wide application installation, source cleanup, or release packaging is performed. Autotools may create generated files in the checkout.

To also run the application export smoke tests locally using disposable synthetic files:

```sh
SPEKSLICE_TEST_EXPORT_APP=1 bash dist/osx/baseline.sh
```

If tests fail, keep the complete output, including the printed test logs; failures are evidence, not grounds to relax assertions. If successful, launch the printed executable path from Terminal and try a disposable synthetic WAV or FLAC. Confirm window drawing, file opening and spectrogram export. This is not an accuracy certification.

The current CI is deliberately limited to a single standard Apple Silicon macOS 26 runner. The previous cross-platform packaging workflow remains available in Git history. The unused upstream Windows caching workflow has been retired; its history remains available. No release artifacts are distributed. Restore cross-platform checks when appropriate and audit packaging independently.

## Known Outstanding Issues

The modern FFmpeg double-precision RDFT and Nyquist correction, interleaved channel selection, and Blackman-Harris harmonic period correction have passed the expanded regression suite. The hosted suite has passed 1,101 assertions, including planar channel safety, decoder packet state, malformed input, and actual application export safety tests. Legacy FFmpeg, remaining allocation and frame validation, thread safety, and interactive GUI validation remain outstanding. Public binary distribution requires the [release checklist](THIRD-PARTY-NOTICES.md).
