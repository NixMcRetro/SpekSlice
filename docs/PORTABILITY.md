# Portable macOS Dependency Inventory

Phase 8A - 5 December 2026. Development-only, no redistribution approval.

PR #36 hosted ARM64 executable and local bundle directly link three FFmpeg dylibs (avformat 63, avcodec 63, avutil 61) and seven wxWidgets 3.3 dylibs under /opt/homebrew/opt, plus Apple system libraries/frameworks. This is ten direct non-system libraries, not the full dependency closure. The earlier native development build linked libraries targeting macOS 27.0; setting a lower executable deployment target does not lower the minimum of a dependency.

Run `python3 dist/osx/inventory-dependencies.py /path/to/SpekSlice.app/Contents/MacOS/SpekSlice` on the exact reviewed build. The inventory recursively reads ARM64 Mach-O load commands, records resolved files, SHA-256, architectures, install IDs, runpaths, load edges, and maximum observed minimum OS. Ambiguous or unresolved non-system dependencies fail the inventory rather than assuming resolution. System libraries are supplied by macOS. Static inspection does not establish runtime-loaded resources, all dyld search behaviour, licence compatibility, or clean-machine operation.

## Before Portable Packaging

- Capture the inventory on both hosted macOS and native M5, plus exact Homebrew formula versions, receipts, licence metadata, FFmpeg build flags, and library source references. Do not infer licence from a filename or copy all Homebrew libraries blindly.
- Establish which libraries, resources, and translations must ship. Reject non-free FFmpeg configurations and review transitive licences and corresponding source obligations.
- Phase 8B: stage only reviewed dependency closure in a new app; rewrite non-system install names and runpaths inside the bundle, reject collisions and unresolved paths, sign nested code before the app, and retain source and historical builds. Do not modify the local original or installed libraries.
- Phase 8C: re-inventory staged bundle, test relocation, CLI exports and GUI launch with Homebrew unavailable, and test the minimum supported macOS on a separate clean machine or VM. An ad-hoc signature is not notarisation or public Gatekeeper acceptance.

The existing local packaging path remains unchanged for local use. No public binary until complete corresponding-source, attribution, licence, signing, and validation gates are satisfied.

## Phase 8A Hosted Findings

PR #38 corrected push and PR logs both passed 2,077 assertions and recursive inventory: 31 images (one executable and 30 dylibs), 261 unique load edges (88 non-system), no unresolved references, all ARM64, all minimum macOS 26.0. Hosted FFmpeg 9.1 and wxWidgets 3.3.4 link a broader Homebrew closure, including OpenSSL, video encoders, and compression/image libraries. This is not a release compatibility floor or licence approval.

## Phase 8B Private Staging Candidate

`python3 dist/osx/package-portable.py /path/to/local/SpekSlice.app` stages a new private copy of the exact resolved Homebrew closure; no binary upload, installation, or redistribution. It records actual FFmpeg library configuration/licence, Homebrew receipts and formula metadata for later compliance review, rejects non-free FFmpeg, collisions and unsupported edges, copies hash-verified dylibs, rewrites load references to loader-relative paths, removes old runpaths, signs nested code before the app, and verifies the relocated closure and CLI export regression tests. Source application and original libraries are hash-checked. The minimum OS is taken from all staged images. Source/build/notice review remains mandatory before public redistribution. Build-host relocation is not a clean-Mac test. A narrower controlled source-built dependency set may be needed for older macOS or simpler distribution; no codec support is removed in this candidate.

## Phase 8G - Independent Portability

The accepted private candidate at `3190ec1a138d944ccec4488e839a10b4970cdbaa` passed build-host relocation and targeted modified-library loading. On an independent Apple silicon Mac with Homebrew installed, both retained copies passed file integrity and signature checks, but automated launch was blocked. Manual launch after individual approval was reported. The next test must identify and reuse that exact application, record actual runtime-loaded images and PNG export, and complete GUI acceptance. The independent clean-host and minimum-OS gates remain open. Do not rebuild or modify the accepted candidate, remove quarantine, or disable Gatekeeper.
