#!/bin/bash
# Development build only: retain upstream branding and DSP for baseline tests.
set -euo pipefail

if [ "$(uname -s)" != Darwin ] || [ "$(uname -m)" != arm64 ]; then
    echo "Run in a native Apple Silicon macOS terminal." >&2
    exit 1
fi
command -v brew >/dev/null || { echo "Homebrew is required." >&2; exit 1; }
xcode-select -p >/dev/null || { echo "Install Xcode Command Line Tools: xcode-select --install" >&2; exit 1; }
for formula in autoconf automake libtool gettext intltool pkgconf ffmpeg wxwidgets; do
    brew list --versions "$formula" >/dev/null 2>&1 || {
        echo "Missing dependency: $formula (see dist/osx/BASELINE.md)" >&2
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
export MACOSX_DEPLOYMENT_TARGET=12.0

build="$(mktemp -d "${TMPDIR:-/tmp}/spekslice-baseline.XXXXXX")"
echo "Build directory: $build"
exec > >(tee "$build/baseline.log") 2>&1
echo "=== Baseline environment ==="
git -C "$root" rev-parse HEAD
sw_vers
uname -m
"$CXX" --version
wx-config --version
pkg-config --modversion libavformat libavcodec libavutil
brew list --versions autoconf automake libtool gettext intltool pkgconf ffmpeg wxwidgets

cd "$build"
"$root/autogen.sh" --disable-valgrind --with-wx-config="$wx/bin/wx-config"
make -j"$(sysctl -n hw.logicalcpu)"
file src/spek
lipo -verify_arch arm64 src/spek
otool -L src/spek
echo "=== Existing upstream tests ==="
if make check; then
    echo "BASELINE TESTS: PASS"
else
    echo "BASELINE TESTS: FAIL (retain test output; do not suppress failures)"
    find "$build/tests" -name '*.log' -type f -exec cat {} \;
    exit 1
fi
echo "BASELINE BUILD: PASS"
echo "Development executable: $build/src/spek"
echo "Build log: $build/baseline.log"
