# Third-Party Notices and Release Compliance

This is an initial inventory, not a completed redistribution audit. Do not treat it as approval to publish binaries.

The inherited project declares GNU GPLv3 in [LICENCE.md](../LICENCE.md); the complete licence is preserved in [LICENSE](../LICENSE) and [lic/GPL](../lic/GPL). Original Spek's Debian copyright metadata declares GPL-3+. Preserve existing grants, including any later-version options, and review terms for individually imported changes before adoption.

| Component | Initial licence evidence |
| --- | --- |
| FFmpeg | Spek-X macOS build script enables GPL and version 3; actual compiled configuration must be checked. |
| wxWidgets | Inherited wxWindows Library Licence notice. |
| libpng, libtiff, zlib, Expat, IJG JPEG, regex | Inherited notices under `lic/`; verify actual shipped libraries and versions. |
| Artwork / icons | Inherited attribution in LICENCE.md; verify individual assets before redistribution, replace uncertain assets with documented original artwork. |

## Public Release Checklist

- Inventory all shipped libraries, executable code, and assets, including transitive dependencies.
- Record exact versions, build flags, sources, patches, and notices. Avoid FFmpeg non-free configurations.
- Provide complete corresponding source, including applicable bundled library source and modifications, and scripts controlling compilation and installation, alongside binaries or via a GPL-compliant distribution method.
- Preserve required notices in the repository and app bundle, and mark modified works appropriately.
- Verify licence compatibility and asset provenance. Resolve outstanding uncertainties before release.

## Local Development Bundle

The local-only packaging script copies the SpekSlice executable, project licence and credits, and inherited licence notices. It generates a new original spectrogram-slice icon using `dist/osx/make-icon.py`; that source is retained under the project licence. It uses standard wxWidgets toolbar art on macOS rather than copying the inherited Dropline Neu! toolbar PNGs or Spek icon. Historical artwork and its attribution remain in Git and the source tree.

The local app still links to installed Homebrew FFmpeg and wxWidgets libraries. The packaging script records direct Mach-O library dependencies; these are **not** a complete transitive inventory or a corresponding-source archive. A public binary requires a separately reviewed portable build, complete dependency/source inventory and applicable licence compliance, and signing/notarisation decisions. Do not reuse the historical bundler as a release approval.

No binaries have been approved for public distribution by this preliminary audit.

## Phase 8D - Actual Private Candidate

The Phase 8C native candidate has 30 bundled dylibs in addition to the application executable. The historical notices above are not a complete list of those libraries. The actual candidate's inventory, FFmpeg linked-library configuration, formula metadata, and installation receipts are required before completing the component-level review. Follow the [release evidence register](RELEASE-EVIDENCE.md); do not infer a licence from a library name or use the current Homebrew formula as proof of an older bottle's exact source. No binary distribution approval is implied.
