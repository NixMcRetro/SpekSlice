# SpekSlice Roadmap

Updated 5 December 2026. Phases 1-6 engine work complete; Phase 7 interface changes merged. Phase 8A inventory and 8B private portable staging merged. Phase 8C native automated acceptance passed; final GUI and independent portability remain pending. Later feature families retain their historical planning numbers.

## Scope

Free, open-source acoustic spectrum analyser, primarily for macOS 27 on Apple Silicon. Retain C++, wxWidgets and FFmpeg initially; preserve other platforms where practical. Accuracy, stability, simplicity, and heritage before new features. Develop with GitHub pull requests and native local tests. No paid tools or scheduled workflows required.

## Baseline

Forked from Spek-X at `780e2042d8e669cd4ce2f568e2170454ed635f80`. See HERITAGE.md. GPLv3 and inherited terms retained; binary redistribution audit remains outstanding. Phase 2 merged in `e95153b434890cf8f8167dfa935f3e69fe827400`. Native M5 macOS 27.2.1 and hosted macOS 26.7.2 ARM64 builds passed 504 assertions; local GUI smoke tests and FFT benchmarks passed. Modern RDFT uses double precision and correct Nyquist indexing (credit hannesbraun, original Spek #338). No release yet.

## Current Alpha Checkpoint

SpekSlice 0.1.0-alpha is merged; PRs #25-31 cover header, Analysis controls, resize preview, local bundle, unified status, modifier symbols and offline keyboard help. Latest PR #31 passed 1,571 assertions and both standalone and bundled export tests. Earlier native M5 builds and screenshots validate local launch, alpha branding, long-path layout and spectral output; the final Phase 7C native batch and fixture checksum remain pending. See the [Phase 7D upstream evidence review](UPSTREAM.md#phase-7d-evidence-review---5-december-2026) for scoped bug dispositions and targeted fixture work. The local bundle is not portable. No public release or upstream issue closure.

## Phase 8C-8E Release Preparation

The exact native candidate at `f72e9a1e95d6494784bde33b34429b189d26d806` is retained: 2,076 assertions, 30 packaged libraries, and seven original fixture hashes passed as recorded in the handover. Hosted count 2,077 includes one CI-only assertion. Complete the existing native GUI checklist, then independent clean-Mac testing, dependency licence and corresponding-source review, distribution trust decisions, and alpha preparation. No public release, no version change, and no unnecessary native rebuild. See [release evidence](RELEASE-EVIDENCE.md).

## Historical Work Queue

1. Complete: provenance, licence and attribution documents.
2. Complete: native ARM64 development baseline and FFT accuracy correction; macOS 26 hosted CI passed.
3. Complete: interleaved channel selection correction from original Spek PR #321, Sami Farin (Safari77), commit `193a9b54f84fadb84e80199f78805b20455b0c74`. Test-only commit `e14d3f6971be23d6d57a3e227d961ca0661695f7` adds deterministic WAV and ALAC channel fixtures and 84 new assertions. Six expected pre-fix failures reproduced and 588/588 passed on both corrected hosted CI runs. Merged in `d6659a340255f6f59d2ee96b08b96516c3005ba6`; post-merge CI passed. Planar channel safety was subsequently corrected in Phase 6.
4. Complete: correct Blackman-Harris window periodicity (original Spek PR #346, headdirt, commit `2066bdc266d2ed05dac863199a1b4cf47fc0d3f2`). Test-only commit `5adbc720114c76671abd1b3cab6b323f6fbbf0a9` extracts the existing calculations unchanged and adds 108 reference, symmetry and endpoint assertions for Hann, Hamming and Blackman-Harris across FFT sizes 16-32768. 31 targeted pre-fix failures reproduced; 696/696 passed on both corrected CI runs. Merged in `13551d1228fc0bb91f36b422134d132931b6d454`; post-merge CI passed.
5. Complete: FFT reference audit. Phase 2 already corrected modern RDFT stride, precision and Nyquist layout (PR #338, hannesbraun). Add independent direct DFT comparisons (N=16-1024), Parseval energy, impulse, shifted impulse, mixed tones, off-bin tone, irregular input, silence and plan reuse across N=16-32768. Explicitly reject NaN in inherited checks; preserve thresholds. Both hosted runs passed 879/879 assertions. Merged in `8ad266e80c532633cff9ada70e11f90260170329`. No FFT engine or normalisation changes. Legacy FFmpeg remains unvalidated.
6. In progress: planar channel safety merged in `58503fdb8d9e692ee4cf598ea3780eaffd910da6` after reproducing a ninth-channel crash and passing 940 assertions. Decoder start validation merged in `5218670cf97ce28f3fb605fc74e5f67952ba84b8` after a reproduced abort and 967 passing assertions. Malformed-input audit merged in `2c97746c9dfbd7f86e01c54d234061a6ee065b30` with 1045 passing assertions and no decoder changes. Packet-state correction merged in `29809a050828746ce5bdd22399c2ed92a7893e8f` after both CI runs passed 1,072 assertions. Source-safe PNG export (Spek-X #30, reported by EriksR1; original Spek #110, reported by lszommer1) merged in `0bc88352cd4083c978ec011c380f52394f3e3e28` after 1,101 assertions and application export safety tests passed. It requires a new PNG destination and exclusive creation for GUI and CLI. Existing images are intentionally not overwritten; batch export requests remain separate. The [upstream register](UPSTREAM.md) was merged in `31b134d10302cd1fbd5db4f5d8d5f78627049479`. Remaining: 6E allocation and frame validation, 6F cancellation and thread safety, 6G final stability testing. Repository housekeeping (6H) merged in `73132f87aa32a6ca8865d6f18faecd97894eb0d4`. Decoder frame and allocation safety merged in `560877b6a1866be1b12c6370bd5d753f6b1d74b8` with 1,130 assertions and real application export tests. Pipeline allocation and FFT size safety merged in `9b0670d5a255bcdb132e203e20ec44e491d35fae` with 1,165 assertions and application malformed-input export validation. Timing arithmetic merged in `d692a0716a9a55726b5240f43e9a12d559f015da` with 1,235 assertions. Lifecycle merged in `7a749e540ab4e20c21bd721013f4a16d2eb2eea1` with 1,378 assertions. Slice scheduling merged in `d1e76860f1b9119e57f3f825304a25b53b4a3039` after eight targeted pre-fix failures and 1,414 passing assertions with independent DFT references. Decoder interruption merged in `d251e08d3327c9fb7df150bee66e3245462a3f07` with 1,437 assertions. Duration mismatch merged in `b7ce72c0627e0c5346fd5323ebf30ad4544802ee` with 1,499 assertions. Callback failure safety merged in `24f58871104f32f4d2b72ae0ac5dae05a65180e2` with 1,533 assertions. Phase 6G native M5 macOS 27.2.1 build, complete automated suite, export safety, and visual spectral checks passed on that commit. PNG filename and collision retry improvements merged in `f02f7f0bc0c5c0396ec1e369b80d816647467b4d` with 1,539 hosted assertions. Remaining native checks: post-GUI fixture checksums, invalid-file error presentation, deliberate active-analysis cancellation, and revised save dialog. Unsupported blocking operations remain a limitation.
7. Modernise macOS packaging, Finder integration, Retina and appearance. Add discoverable Analysis controls and visible shortcuts; address grey flashes during resizing with debouncing and a clearly identified preview; repair native toolbar appearance. Header layout candidate reserves measured version width, middle-ellipsises paths, bounds detail text, and places duration warnings above the plot. Native visual verification pending. Verify dependency licences and corresponding source before public binaries.
8. Interactive spectrograms: selective zoom, pan, scales, and cursor improvements.
9. File management and comparison.
10. Advanced analysis.
11. Batch processing and export. [Approved batch spectrogram export design (#42)](https://github.com/NixMcRetro/SpekSlice/issues/42): deterministic directory/explicit-file processing, separate output root, optional recursion, dry-run, safe collision handling, progress/cancellation, and machine-readable results. Preserve the existing single-file CLI; defer implementation until alpha acceptance and distribution preparation unless explicitly reprioritised.
12. Performance, caching, compatibility, and final polish.

## Release Gates

Native macOS 27.2.1 compilation, automated regression and export safety, and spectral GUI checks passed on the Phase 6G candidate; no claim of comprehensive compatibility or portable binary distribution. No public binary release until source/notice obligations and artwork provenance are resolved. Review tests before merging functional changes. Maintain this checkpoint as decisions change.

## References

- https://github.com/alexkay/spek/pull/321
- https://github.com/alexkay/spek/pull/346
- https://github.com/alexkay/spek/pull/338

Preserve original authorship and attribution. Phase 3 applies the original #321 one-line correction with source commit attribution; the connector cannot set original Git author or cherry-pick directly. The Phase 2 #338 reference informed an adapted RDFT correction rather than a wholesale patch. Phase 4 adapts the original #346 correction in the extracted window helper, with attribution and independent tests.

## Expanded Fork Research

See [FORK-RESEARCH.md](FORK-RESEARCH.md) for the separate pinned research register and post-alpha design priorities. This does not reopen the alpha feature freeze or replace the 179-record upstream audit.
