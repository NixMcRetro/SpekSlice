# macOS Development Packaging

For current Apple silicon build instructions, see [BUILD.md](../../docs/BUILD.md).

After a successful build, run `bash dist/osx/package-local.sh /path/to/build` with the printed build directory. The resulting `SpekSlice.app` is for local development only, requires installed Homebrew libraries, and is not a public binary release.

The inherited `bundle.sh`, `bundle_universal.sh`, `install_deps.sh`, `Info.plist.in`, and original artwork are preserved for historical reference. They are not a verified SpekSlice portable release process. See [release compliance](../../docs/THIRD-PARTY-NOTICES.md) before distributing any binary.

[Historical Simplified Chinese build instructions](README-zh_CN.md).

## Private Portable Candidate

Phase 8B adds `package-portable.py` to stage and relocate a separate private bundle from a reviewed local app. Phase 8C native packaging passed with 30 libraries and an observed macOS 27.2 closure minimum. This is not the supported release minimum. Reuse the retained candidate for native GUI and independent clean-Mac acceptance; no rebuild is necessary for documentation-only changes. See [portability](../../docs/PORTABILITY.md) and [release evidence](../../docs/RELEASE-EVIDENCE.md).
