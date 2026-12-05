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

No binaries have been approved by this preliminary audit.
