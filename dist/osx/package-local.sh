#!/bin/bash
# Local development only. No dependency redistribution, no installation.
set -euo pipefail

if [ "$(uname -s)" != Darwin ] || [ "$(uname -m)" != arm64 ]; then
    echo "Run on a native Apple silicon Mac." >&2
    exit 1
fi
if [ "$#" -lt 1 ] || [ "$#" -gt 2 ]; then
    echo "Usage: bash dist/osx/package-local.sh BUILD-DIRECTORY [OUTPUT-DIRECTORY]" >&2
    exit 1
fi
root="$(cd "$(dirname "$0")/../.." && pwd -P)"
build="$(cd "$1" && pwd -P)"
binary="$build/src/spek"
template="$build/dist/osx/SpekSlice-Info.plist"
[ -x "$binary" ] && [ -f "$template" ] || {
    echo "Use a successful current SpekSlice baseline build directory." >&2
    exit 1
}
lipo "$binary" -verify_arch arm64
out="${2:-$build}"
mkdir -p "$out"
out="$(cd "$out" && pwd -P)"
work="$(mktemp -d "$out/SpekSlice-local.XXXXXX")"
echo "Local bundle directory: $work"
app="$work/SpekSlice.app"
resources="$app/Contents/Resources"
mkdir -p "$app/Contents/MacOS" "$resources"
cp "$binary" "$app/Contents/MacOS/SpekSlice"
cp "$template" "$app/Contents/Info.plist"
plist="$app/Contents/Info.plist"
# Record the actual deployment target, not the inherited portable-build target.
minos="$(otool -l "$binary" | awk '/cmd LC_BUILD_VERSION/{found=1} found && $1=="minos" && !printed {print $2; printed=1; found=0}')"
[ -n "$minos" ] || { echo "Cannot determine Mach-O minimum OS." >&2; exit 1; }
plutil -insert LSMinimumSystemVersion -string "$minos" "$plist"
plutil -lint "$plist"
cp "$root/LICENSE" "$root/LICENCE.md" "$root/CREDITS.md" "$root/docs/HERITAGE.md" "$root/docs/THIRD-PARTY-NOTICES.md" "$resources/"
cp -R "$root/lic" "$resources/lic"
# Preserve available translations from this build; do not copy legacy artwork.
for mo in "$build"/po/*.gmo; do
    [ -f "$mo" ] || continue
    lang="$(basename "$mo" .gmo)"
    mkdir -p "$resources/$lang.lproj"
    cp "$mo" "$resources/$lang.lproj/spek.mo"
done

master="$work/icon-master.png"
iconset="$work/SpekSlice.iconset"
mkdir "$iconset"
python3 "$root/dist/osx/make-icon.py" "$master"
for points in 16 32 128 256 512; do
    sips -z "$points" "$points" "$master" --out "$iconset/icon_${points}x${points}.png" >/dev/null
    pixels=$((points * 2))
    sips -z "$pixels" "$pixels" "$master" --out "$iconset/icon_${points}x${points}@2x.png" >/dev/null
done
iconutil -c icns "$iconset" -o "$resources/SpekSlice.icns"
[ -s "$resources/SpekSlice.icns" ]
rm "$master"
rm -r "$iconset"

# Direct linkage inventory for this local build, not a release dependency audit.
otool -L "$app/Contents/MacOS/SpekSlice" | tee "$work/linked-libraries.txt"
codesign --force --sign - "$app"
codesign --verify --strict --verbose=2 "$app"
[ "$(plutil -extract CFBundleIdentifier raw -o - "$plist")" = io.github.nixmcretro.spekslice ]
[ "$(plutil -extract CFBundleExecutable raw -o - "$plist")" = SpekSlice ]
[ "$(plutil -extract NSHighResolutionCapable raw -o - "$plist")" = true ]
[ "$(plutil -extract CFBundleDocumentTypes.0.LSHandlerRank raw -o - "$plist")" = Alternate ]
version="$("$app/Contents/MacOS/SpekSlice" --version)"
echo "$version"
full_version="$(plutil -extract SpekSliceVersion raw -o - "$plist")"
numeric_version="${full_version%%-*}"
[ "$version" = "SpekSlice version $full_version" ]
[ "$(plutil -extract CFBundleShortVersionString raw -o - "$plist")" = "$numeric_version" ]
[ "$(plutil -extract CFBundleVersion raw -o - "$plist")" = "$numeric_version" ]
echo "Bundle version matches application: $full_version"
if [ "${SPEKSLICE_BUNDLE_TEST_EXPORT:-0}" = 1 ]; then
    python3 "$root/dist/osx/test-export.py" "$app/Contents/MacOS/SpekSlice"
fi
if [ "${GITHUB_ACTIONS:-false}" = true ] || [ "${SPEKSLICE_INVENTORY:-0}" = 1 ]; then
    python3 "$root/dist/osx/inventory-dependencies.py" --self-test
    python3 "$root/dist/osx/inventory-dependencies.py" "$app/Contents/MacOS/SpekSlice" > "$work/Dependency-Inventory.json"
    cat "$work/Dependency-Inventory.json"
fi
echo "LOCAL BUNDLE: PASS"
if [ "${GITHUB_ACTIONS:-false}" = true ] || [ "${SPEKSLICE_TEST_PORTABLE:-0}" = 1 ]; then
    python3 "$root/dist/osx/package-portable.py" "$app"
fi
echo "Local app: $app"
echo "Local Homebrew dependencies required. Not a portable or approved public release."
