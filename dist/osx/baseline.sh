#!/bin/bash
# Development build only: run baseline regression tests.
set -euo pipefail

if [ "$(uname -s)" != Darwin ] || [ "$(uname -m)" != arm64 ]; then
    echo "Run in a native Apple Silicon macOS terminal." >&2
    exit 1
fi
command -v brew >/dev/null || { echo "Homebrew is required." >&2; exit 1; }
xcode-select -p >/dev/null || { echo "Install Xcode Command Line Tools: xcode-select --install" >&2; exit 1; }
for formula in autoconf automake libtool gettext intltool pkgconf ffmpeg wxwidgets; do
    brew list --versions "$formula" >/dev/null 2>&1 || {
        echo "Missing dependency: $formula (see docs/BUILD.md)" >&2
        exit 1
    }
done

root="$(cd "$(dirname "$0")/../.." && pwd -P)"
wx="$(brew --prefix wxwidgets)"
av="$(brew --prefix ffmpeg)"
gt="$(brew --prefix gettext)"
export PATH="$wx/bin:$gt/bin:$(brew --prefix)/bin:$PATH"
export PKG_CONFIG_PATH="$av/lib/pkgconfig${PKG_CONFIG_PATH:+:$PKG_CONFIG_PATH}"
export ACLOCAL_PATH="$wx/share/aclocal:$wx/share/wx/$(wx-config --release)/aclocal:$gt/share/gettext/m4:$gt/share/aclocal${ACLOCAL_PATH:+:$ACLOCAL_PATH}"
export CXX=/usr/bin/clang++
export CC=/usr/bin/clang
# Development libraries are supplied by native Homebrew, not a portable SDK.
export MACOSX_DEPLOYMENT_TARGET="${MACOSX_DEPLOYMENT_TARGET:-$(sw_vers -productVersion | cut -d. -f1).0}"

build_root="${SPEKSLICE_BUILD_ROOT:-${TMPDIR:-/tmp}}"
mkdir -p "$build_root"
build="$(mktemp -d "$build_root/spekslice-baseline.XXXXXX")"
echo "Build directory: $build"
exec > >(tee "$build/baseline.log") 2>&1
echo "=== Baseline environment ==="
git -C "$root" rev-parse HEAD
sw_vers
echo "MACOSX_DEPLOYMENT_TARGET=$MACOSX_DEPLOYMENT_TARGET"
uname -m
"$CXX" --version
wx-config --version
pkg-config --modversion libavformat libavcodec libavutil
brew list --versions autoconf automake libtool gettext intltool pkgconf ffmpeg wxwidgets

cd "$build"
"$root/autogen.sh" --disable-valgrind --with-wx-config="$wx/bin/wx-config"
make -j"$(sysctl -n hw.logicalcpu)"
file src/spek
lipo src/spek -verify_arch arm64
otool -L src/spek
echo "=== Synthetic codec and metadata fixtures ==="
export SPEKSLICE_CODEC_FIXTURES="$build/codec-fixtures"
python3 "$root/tests/samples/generate-codec-fixtures.py" "$SPEKSLICE_CODEC_FIXTURES"
echo "=== Upstream and added regression tests ==="
if make check; then
    echo "BASELINE TESTS: PASS"
    # The serial test harness prints benchmark results directly to stdout.
else
    echo "BASELINE TESTS: FAIL (retain test output; do not suppress failures)"
    find "$build/tests" -name '*.log' -type f -exec cat {} \;
    exit 1
fi
# Exercise the actual app on hosted macOS and when explicitly requested locally.
if [ "${GITHUB_ACTIONS:-false}" = true ] || [ "${SPEKSLICE_TEST_EXPORT_APP:-0}" = 1 ]; then
    echo "=== Application export safety (synthetic fixtures only) ==="
    python3 "$root/dist/osx/test-export.py" "$build/src/spek"
    echo "=== Application export timing (informational, no speed threshold) ==="
    python3 "$root/dist/osx/benchmark.py" "$build/src/spek" "$SPEKSLICE_CODEC_FIXTURES"
fi
if [ "${GITHUB_ACTIONS:-false}" = true ] || [ "${SPEKSLICE_TEST_LOCAL_BUNDLE:-0}" = 1 ]; then
    echo "=== Local macOS bundle smoke test (not for distribution) ==="
    SPEKSLICE_BUNDLE_TEST_EXPORT=1 bash "$root/dist/osx/package-local.sh" "$build"
fi
echo "BASELINE BUILD: PASS"
echo "Development executable: $build/src/spek"
echo "Build log: $build/baseline.log"
