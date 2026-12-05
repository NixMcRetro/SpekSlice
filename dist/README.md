# 📦 Packaging and Release Checklist

SpekSlice has no public binary release yet. The existing platform packaging files are inherited and unvalidated for distribution.

## Before Release

- Complete the remaining stability and interactive application tests in the [roadmap](../docs/ROADMAP.md).
- Verify the current macOS packaging process, architecture, minimum deployment target, file associations, and artwork.
- Verify shipped dependency versions, source availability, copyright notices, and licence compliance using the [third-party release checklist](../docs/THIRD-PARTY-NOTICES.md).
- Update the application version, user manual, translations, README, and changelog to match actual behaviour.
- Test the source distribution and resulting binaries on supported platforms before publishing.
- Publish only verified release artefacts and their required corresponding source.

## Platform Files

| Platform | Status |
| --- | --- |
| [macOS](osx/README.md) | Development build validated; inherited packaging requires review |
| [Windows](win/README.md) | Inherited, unvalidated packaging |
| Debian / Linux | Inherited packaging and copyright notices retained |

The original [release checklist](../docs/archive/RELEASE-CHECKLIST.md) is archived for reference.
