# Apple Silicon Development Baseline

This is an unbundled development build, not a public release. It retains upstream Spek-X branding and the unmodified analysis engine. Homebrew versions may change; the log records actual versions for comparison. A macOS 26 CI pass does not establish macOS 27 runtime compatibility.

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

The script creates a separate temporary build directory, checks architecture, records dependencies and commit, compiles and runs the inherited tests. No system-wide application installation, source cleanup, or release packaging is performed. Autotools may create generated files in the checkout.

If tests fail, keep the complete output, including the printed test logs; failures are evidence, not grounds to relax assertions. If successful, launch the printed executable path from Terminal and try an ordinary local WAV or FLAC. Confirm window drawing, file opening and spectrogram export. This is not an accuracy certification.

The current CI is deliberately limited to a single standard Apple Silicon macOS 26 runner. The previous cross-platform packaging workflow remains available in Git history. Windows caching is manual-only. No release artifacts are distributed. Restore cross-platform checks when appropriate and audit packaging independently.

## Known Outstanding Issues

Channel selection, Nyquist output, Blackman-Harris window, decoding and thread safety require separate fixes and regression tests. Public binary distribution requires the release checklist in THIRD-PARTY-NOTICES.md.
