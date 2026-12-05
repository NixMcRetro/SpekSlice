# Expanded Spek Fork Research

5 December 2026 - research only; alpha feature freeze retained.

This register supplements, not replaces, the 179-record upstream audit in [UPSTREAM.md](UPSTREAM.md). It covers a targeted search of public forks and alternatives, not every fork or branch. GitHub fork enumeration was unavailable through the connector; repository search and pinned commit/tree/file inspection were used instead. No external code was imported or executed. No claim of independently validated numerical accuracy or successful external CI.

## Pinned Primary Candidates

| ID | Repository and Reviewed Revision | Licence Evidence | Open Issues/PRs Seen |
| --- | --- | --- | --- |
| F01 | [goodnightcitizen/spek](https://github.com/goodnightcitizen/spek/tree/44887248b4caf105a496d21aea304fd4813b43dd) | Root GPLv3 text | 0 |
| F02 | [templarundead/spek](https://github.com/templarundead/spek/tree/936922ed9383307f4411c63423f7fc6efd7c2901) | Root GPLv3 text, GPLv3-or-later headers in inspected CLI/build files | 0 |
| F03 | [bertonumber1/Spek-tro](https://github.com/bertonumber1/Spek-tro/tree/bea56faba7a9ad90d2ee39db62dd15272276a18e) | Root GPLv3 text | 0 |
| F04 | [Greedysky/QtSpek](https://github.com/Greedysky/QtSpek/tree/57448970c35e436fd95342316b014e68e670742f) | README declares GPLv3; root LICENSE present | 0 |

Open-count snapshot only. Root licence is not a per-file provenance or dependency compatibility determination. Inspect original commits, notices, third-party assets, and applicable terms before copying anything. Prefer independently implemented design improvements where appropriate.

## Findings and Decisions

| ID | Evidence | Finding | SpekSlice Disposition |
| --- | --- | --- | --- |
| F01-A | [commit](https://github.com/goodnightcitizen/spek/commit/8484b58856f0), src/spek-spectrogram.cc | Crosshair and cursor frequency/time readout | Post-alpha high priority; map pointer through current plot geometry and exclude transient hover from PNG by default. |
| F01-B | [commit](https://github.com/goodnightcitizen/spek/commit/e1bf1f0aba83), src/spek-analysis.cc, tests/test-analysis.cc | 100 Hz bands, percentile spectrum and cutoff/bit-depth heuristics; tests for walls, natural rolloff and dither | Research only; separate authenticity analysis from display, report evidence/uncertainty, no definitive bitrate or origin claims. |
| F01-C | src/spek-check-cli.cc | Parallel folder checks and tabular output | Feed design into #42; require escaped structured output, bounded jobs and failure reporting. |
| F01-D | [commit](https://github.com/goodnightcitizen/spek/commit/ccc96f505bba), dist/osx/bundle.sh | Dependency rewriting and ad-hoc signing; skips unresolved paths during copy, then checks external references | Compare with existing stricter closure inventory; no evidence to replace current packaging. Ad-hoc signing is not notarisation. |
| F01-E | README, commits 6498073029dd, 9cf9ffd1b998, 0189262231f3 | Blackman-Harris, channel offsets and FFmpeg 8 compatibility patches | Already independently addressed or covered by existing regression suites; no duplicate patch. |
| F02-A | src/cli/spek-cli.cc, src/core/spek-full-image.cc, tests/test-full-image.cc, .github/workflows/build.yml | Headless path bypasses wxEntry; separate rendering core and shared ruler selection, full PNG rendering tests | Highest-priority design reference for #42. No need to migrate build system or language standard solely for this. |
| F02-B | src/cli/spek-cli.cc output_path(), src/core/spek-png.cc spek_png_write() | Batch output flattens input names; identical basenames from different folders may collide. PNG writer opens with std::ios::out, no exclusive-create guard in inspected path. Explicit output could overwrite existing files. | Static safety finding, not run/reproduced. Do not import writer. Preserve relative paths, preflight all collisions, source identity checks and exclusive creation. |
| F02-C | commits 315c601de93f, aec402215496, bdf23eb8f79c, tests/test-static-init.cc | Coalesced open/resize, asynchronous GUI startup and platform initialization fixes | Compare cancellation/event ownership; current native GUI stable in observed tests. No pre-alpha defect demonstrated. |
| F03-A | src/spek-gate.cc, src/spek-gate-decode.cc, tests/crossvalidate.py, .github/workflows/build.yml | Separate double-precision fixed FFT, cutoff/wall/above-band/side-channel evidence, effective bits; Python reference is external and CI uses synthetic round trips | Research measurement design; independently calibrate against diverse known provenance. Fixed confidence scores are not calibrated probabilities. |
| F03-B | src/spek-gate-scan.cc | Folder results, JSON reports, quarantine/delete and copy-overwrite fallback | Adopt only non-destructive reporting ideas; no audio move, delete, or overwrite functionality. |
| F03-C | commits 5635dd62cdce, a5453adf7b95, 315c735b0189 | Scan callback/folder fixes, replacement display FFT | Useful regression scenarios for future batch UI; retain validated RDFT rather than swapping transforms. |
| F04-A | commits 02cf4ced31f2, 17f67b3d940d, 0120abe06356 | Modern FFT API, palette and painter improvements in Qt port | Secondary rendering reference; no Qt migration. Actual numerical equivalence not yet checked. |

## Secondary Candidates (Discovery Only)

| Project | Potential Value | Status |
| --- | --- | --- |
| [Lichtenshtein/spek](https://github.com/Lichtenshtein/spek) | Fonts, window preferences, upper range control | README/commit discovery; macOS relevance limited |
| [ls-aur-repo/spek-X](https://github.com/ls-aur-repo/spek-X) | Updated dependencies, Escape close | README/commit discovery; overlapping |
| [Mustaali256/spek](https://github.com/Mustaali256/spek) | Frequency reference | README/commit discovery; caution against bitrate inference |
| [spek-updates](https://github.com/Wffv9FNa/spek-updates) | Windows portable build | Deferred |
| [spek-rs](https://github.com/patryk-ku/spek-rs) | FFmpeg showspectrumpic front end | Independent Rust alternative; comparison only |
| [Spektra](https://github.com/rarepops/Spektra) | Library audit and comparisons | Independent .NET alternative; restrictive PolyForm Perimeter licence, design reference only |
| [FlacCompagnon](https://github.com/craft-and-code/FlacCompagnon) | Statistical authenticity evidence and FLAC integrity | Independent Rust alternative, MIT app/MPL-2.0 core per README; licence review required |

## Proposed Post-Alpha Order

1. Cursor measurement and optional frequency/time readouts (small, display-only).
2. Safe headless and batch export (#42), initially one worker, deterministic paths, dry run and structured results.
3. Zoom/pan and comparison workflow; keep numerical rendering and UI state independent.
4. Read-only authenticity metrics with independently validated controls: known encodes, deliberate mastering low-pass, band-limited originals, vinyl/noise, different rates, silence, padded and dithered bit depths, and mixed tracks. Report measured features and uncertainty, not a guaranteed fake/real label.

Pre-alpha: no new reproducible SpekSlice bug established in this research pass. Preserve existing candidate and complete #44/#46 native acceptance, same-byte independent portability, and distribution compliance. No version bump, dependency change, or production source edits. Historical register and attribution remain intact.
