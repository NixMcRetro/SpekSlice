# macOS Development Packaging

For current Apple silicon build instructions, see [BUILD.md](../../docs/BUILD.md).

After a successful build, run `bash dist/osx/package-local.sh /path/to/build` with the printed build directory. The resulting `SpekSlice.app` is for local development only, requires installed Homebrew libraries, and is not a public binary release.

The inherited `bundle.sh`, `bundle_universal.sh`, `install_deps.sh`, `Info.plist.in`, and original artwork are preserved for historical reference. They are not a verified SpekSlice portable release process. See [release compliance](../../docs/THIRD-PARTY-NOTICES.md) before distributing any binary.

[Historical Simplified Chinese build instructions](README-zh_CN.md).
