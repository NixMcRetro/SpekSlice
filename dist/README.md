# Packaging and Release Checklist

SpekSlice 0.1.0-alpha has no public binary release. The accepted private native candidate is based on `3190ec1a138d944ccec4488e839a10b4970cdbaa`. The candidate is not approved for redistribution.

## Release Gates

| Gate | Status |
| --- | --- |
| Native automated build and source integrity | Recorded pass: 2,657 assertions, 30 bundled libraries, seven original audio hashes unchanged |
| Hosted automated validation | 2,658 assertions recorded on the accepted source revision; one hybrid-fixture assertion is CI-only |
| Native GUI acceptance | Pending final checklist, screenshots where useful, and post-GUI hashes |
| Independent portability | Independent Mac integrity and signature passed; automated launch blocked by Gatekeeper. Runtime trace, export, GUI, and clean-host validation remain open |
| Licence and corresponding source | Private source and notice assembly and targeted modified LAME/mpg123 replacement passed; full build instructions and final notices remain open |
| Distribution trust | Pending signing/notarisation decision and verification of the final artefact |
| Alpha publication | Blocked until applicable gates pass and publication is approved |

## Phase 8D - Distribution Preparation

See [third-party notices](../docs/THIRD-PARTY-NOTICES.md) and [release evidence](../docs/RELEASE-EVIDENCE.md). Preserve the original build, source revision, historical assets, and upstream register. Do not change the version or rebuild the native candidate merely to update documentation.

## Phase 8E - Alpha Preparation

Prepare release notes, tested platform requirements, user instructions, exact corresponding source, and final artefact SHA-256 checksums. A candidate archive is not a release. Re-run applicable acceptance checks on any changed or re-signed final candidate, and keep the release unpublished until all required evidence is reviewed.

| Platform | Status |
| --- | --- |
| [macOS](osx/README.md) | Native ARM64 development and private relocated bundle validated on build hosts; independent test pending |
| [Windows](win/README.md) | Inherited, unvalidated packaging |
| Debian / Linux | Inherited packaging and copyright notices retained; unvalidated |

The original [release checklist](../docs/archive/RELEASE-CHECKLIST.md) is archived for reference.
