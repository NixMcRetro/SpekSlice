# Build SpekSlice From Source

This is a development build, not a public release. It uses SpekSlice branding and the baseline analysis engine with validated FFT accuracy corrections. Homebrew versions may change; the log records actual versions for comparison. Phase 6G was built and exercised on an M5 Mac running macOS 27.2.1 (26B131), using FFmpeg 9.1, wxWidgets 3.3.4, Apple Clang 21.0.0, and deployment target 27.0.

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

The script creates a separate build directory, checks architecture, records dependencies and commit, compiles and runs the inherited tests. No system-wide application installation, source cleanup, or portable release packaging is performed. Autotools may create generated files in the checkout.

To also run the application export smoke tests locally using disposable synthetic files:

```sh
SPEKSLICE_TEST_EXPORT_APP=1 bash dist/osx/baseline.sh
```

If tests fail, keep the complete output, including the printed test logs; failures are evidence, not grounds to relax assertions. If successful, launch the printed executable path from Terminal and try a disposable synthetic WAV or FLAC. Confirm window drawing, file opening and spectrogram export. This is not an accuracy certification.

The current CI is deliberately limited to a single standard Apple Silicon macOS 26 runner. The previous cross-platform packaging workflow remains available in Git history. The unused upstream Windows caching workflow has been retired; its history remains available. No release artifacts are distributed. Restore cross-platform checks when appropriate and audit packaging independently.

## Local macOS Application Bundle

After a successful development build, pass its printed build directory to:

```sh
bash dist/osx/package-local.sh /path/to/spekslice-baseline.XXXXXX
```

This creates a new unique output directory containing `SpekSlice.app`, with the SpekSlice application identity, original generated icon, ad-hoc signature, Retina capability metadata, and alternate Finder audio/movie viewer declarations. It verifies the executable architecture, plist, signature, and version. It **does not copy any dependency libraries**; it requires the same locally installed Homebrew dependencies. Do not publish or distribute it as a portable release. Existing app bundles and source files are never replaced.

Set `SPEKSLICE_TEST_LOCAL_BUNDLE=1` when running the baseline script to also create and smoke-test the local bundle using synthetic fixtures. This is run on hosted CI. Finder launch, toolbar appearance, icon rendering, and high-DPI visuals still need native interactive validation.

## Known Outstanding Issues

The modern FFmpeg double-precision RDFT and Nyquist correction, interleaved channel selection, and Blackman-Harris harmonic period correction have passed the expanded regression suite. The native build at `24f58871104f32f4d2b72ae0ac5dae05a65180e2` passed 1,533 assertions and application export safety tests. Screenshots confirmed the 1 and 7 kHz stereo channels, two seconds of silence, 60 seconds of 2 kHz, short and longer tones, and unequal FLAC streams with a grey missing-data region. Hosted CI for the subsequent PNG naming change passed 1,539 assertions and application export safety. Native dialog retry, interactive invalid-file error presentation, and deliberate close during active analysis remain unverified. Legacy FFmpeg, other platforms, and uninterruptible I/O remain outside the verified coverage. Public binary distribution requires the [release checklist](THIRD-PARTY-NOTICES.md).
