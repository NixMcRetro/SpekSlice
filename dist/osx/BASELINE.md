# Apple Silicon Development Baseline

This is an unbundled development build, not a public release. It retains upstream Spek-X branding and the baseline analysis engine with proposed FFT accuracy corrections. Homebrew versions may change; the log records actual versions for comparison. A macOS 26 CI pass does not establish macOS 27 runtime compatibility.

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

If tests fail, keep the complete output, including the printed test logs; failures are evidence, not grounds to relax assertions. If successful, launch the printed executable path from Terminal and try an ordinary local WAV or FLAC. Confirm window drawing, file opening and spectrogram export. This is not an accuracy certification.

The current CI is deliberately limited to a single standard Apple Silicon macOS 26 runner. The previous cross-platform packaging workflow remains available in Git history. Windows caching is manual-only. No release artifacts are distributed. Restore cross-platform checks when appropriate and audit packaging independently.

## Known Outstanding Issues

The proposed modern FFmpeg double-precision RDFT and Nyquist correction must pass the inherited tests and new Nyquist regression tests. Channel selection, Blackman-Harris window, decoding and thread safety require separate fixes and regression tests. Public binary distribution requires the release checklist in THIRD-PARTY-NOTICES.md.
