# Alpha Release Evidence

5th December 2026 - historical preparation record, not release approval.

## Current Candidate - 16th December 2026

The retained private candidate is 0.1.0-alpha at `3190ec1a138d944ccec4488e839a10b4970cdbaa` (PR #49). Native automated checks passed 2,657 assertions, three gridline/path/export test sets, and source integrity checks. Hosted testing of that revision passed 2,658 assertions. Its 30-library native bundle has an observed closure minimum of macOS 27.2, not a certified support floor. PR #50 subsequently changed only test arithmetic; the accepted application bytes remain frozen.

Private source and notice assembly passed. The modified LAME and mpg123 shared-library test passed on the build host, including MP3 export and runtime loading from the bundle or system. On an independent Apple silicon Mac running macOS 27.2.1 with Homebrew installed, two copies passed integrity checks but Gatekeeper rejected automated launch and the CLI terminated with signal 9. Manual launch after individual approval was reported. Runtime trace, PNG export, and GUI acceptance remain pending; this is not a clean-host pass. Continue only with the existing approved copy, not a fresh extraction. Do not change Gatekeeper or quarantine attributes.

Full dependency build instructions, the WebP/TIFF bootstrap, IJG historical attribution, complete embedded notices, final signing, and applicable modified-library compatibility remain open. No public binary or tag is approved. The following sections preserve earlier candidate history and the release requirements.

## Earlier Candidate Identity

- Version: 0.1.0-alpha.
- Tested source: `f72e9a1e95d6494784bde33b34429b189d26d806` (PR #39 merge).
- Native M5 build: 2,076 assertions, application path/export safety, and relocated private package with 30 libraries. All seven original fixture hashes passed before final GUI testing, as recorded in the project handover.
- Hosted: 2,077 assertions; the difference is the CI-only hybrid readiness assertion.
- Native closure minimum: macOS 27.2. Hosted observed closure minimum: macOS 26.0. These are different builds; neither value establishes a published minimum.
- Retain exact candidate, full build logs, source/portable inventories, FFmpeg configuration, Homebrew receipts/formula metadata, and original fixtures privately. Do not distribute personal paths, private recordings, or unreviewed build logs.

## Phase 8C - Acceptance Evidence

Use the existing native checklist and disposable fixtures, not a fresh build. Record pass, fail, or not observed for each interaction. Preserve source hashes and pre-existing PNGs, and return final checksum evidence. Do not mark a fast analysis cancellation as passed unless it is observed.

Independent portability requires the **same candidate bytes** copied to a separate clean Apple silicon Mac or VM at the proposed supported macOS version, with no installed Homebrew or equivalent dependency tree, and no DYLD overrides. Removing Homebrew from PATH on the original host is not sufficient. Do not uninstall or rename the developer's Homebrew installation.

On the independent machine, record OS version/build, CPU architecture, whether Homebrew or other third-party library trees exist, and the transferred archive SHA-256 (compare against the originating host). Extract into a new location with spaces using Archive Utility or ditto. Record signature assessment, launch from Finder, open a disposable WAV/FLAC, inspect spectral output, export a fresh PNG, verify collision rejection and original bytes, and quit/relaunch. If tools are present, run the existing test-export.py against the exact bundled executable using Python 3, not against a separately rebuilt binary. A missing test prerequisite is not a pass. Record all failures, launch diagnostics, and unobserved checks. Repeat on the proposed minimum OS before making a support claim. Do not disable system-wide security settings. A Gatekeeper rejection is separate from a dependency/loader failure.

## Phase 8D - Dependency and Source Register

The closure contains 31 Mach-O images, not 30 independent packages. Group the original library paths by exact Homebrew formula/version from the candidate receipts, then map each to its rewritten portable file and hashes. Do not substitute current formula metadata for the historical bottle recipe; resolve discrepancies against exact receipt, formula revision, and source records.

For every shipped component, record:

| Field | Evidence Required |
| --- | --- |
| Identity | Exact version, formula revision or source commit, original and bundled paths, SHA-256 |
| Licence | Actual applicable licence(s), copyright and required notices, compatibility decision |
| Source | Exact upstream source archive/commit and verified digest; applicable patches and recipe |
| Build | Configuration, compilation and installation scripts, dependency versions, relevant toolchain settings |
| Resources | Runtime-loaded modules, translations, artwork, configuration, and other shipped resources |
| Review | Reviewer, evidence location, unresolved questions, and accepted/blocked status |

Review actual FFmpeg library configuration and licence strings for avformat, avcodec, and avutil, not just the installed command-line tool. Reject non-free configurations; absence of non-free flags alone is not a complete compatibility finding. Review OpenSSL and every other transitive library against its actual version and terms. Retain inherited notices and include complete applicable new notices, including those for wxWidgets and generated/embedded resources.

For a network-distributed GPL binary, prepare exact corresponding source and applicable build/install scripts, available without additional charge alongside the binary or via a compliant equivalent access arrangement. GitHub's automatically generated project archive alone does not establish coverage of bundled dependencies. Preserve full source and patches, include applicable licence texts, and test the documented source build independently. If exact dependency source or compatibility cannot be established, hold the binary or prepare a separately validated controlled build; do not silently remove codec functionality.

References: [GPLv3 sections 1 and 6](https://www.gnu.org/licenses/gpl-3.0.en.html), [FFmpeg licensing guidance](https://www.ffmpeg.org/legal.html), and [Apple distribution guidance](https://developer.apple.com/documentation/security/notarizing-macos-software-before-distribution).

## Phase 8E - Candidate Release Materials

Proposed artefacts, not yet generated or published:

| Artefact | Requirement |
| --- | --- |
| SpekSlice-0.1.0-alpha-macos-arm64.zip | Exact accepted app, reviewed notices and installation information |
| SpekSlice-0.1.0-alpha-corresponding-source.tar.gz | Exact applicable source, patches, build and installation scripts, licences |
| SHA256SUMS.txt | Final archive hashes after all signing and packaging |
| Release notes | Verified minimum OS, tested architecture, known limitations, source and trust status |

Ad-hoc signatures validate code integrity but do not establish Developer ID identity or notarisation. For ordinary direct distribution, plan Developer ID signing and notarisation, and verify the final downloaded archive's Gatekeeper behaviour. No paid account or credential is assumed. If unavailable, hold public binary distribution and consider a source-only alpha separately. Do not instruct users to disable Gatekeeper globally.

Draft release notes: SpekSlice is an independent continuation of Spek-X for Apple silicon, with modern RDFT accuracy corrections, channel/stream controls, improved analysis menus and status, safer PNG export, and native interface refinements. This is an alpha; spectrograms do not prove encoding history. Other platforms, the legacy transform path, and minimum OS support remain unverified. Replace outstanding validation statements only with reviewed evidence.
