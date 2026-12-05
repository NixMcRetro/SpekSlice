# SpekSlice - Permanent Project Checkpoint

Updated 5 December 2026. Phases 2 and 3 complete; Phase 4 candidate under validation.

## Scope

Free, open-source acoustic spectrum analyser, primarily for macOS 27 on Apple Silicon. Retain C++, wxWidgets and FFmpeg initially; preserve other platforms where practical. Accuracy, stability, simplicity and heritage before new features. Use regular Chat and GitHub, with local tests on the user's Mac. No paid tools or scheduled workflows required.

## Baseline

Forked from Spek-X at `780e2042d8e669cd4ce2f568e2170454ed635f80`. See HERITAGE.md. GPLv3 and inherited terms retained; binary redistribution audit remains outstanding. Phase 2 merged in `e95153b434890cf8f8167dfa935f3e69fe827400`. Native M5 macOS 27.2.1 and hosted macOS 26.7.2 ARM64 builds passed 504 assertions; local GUI smoke tests and FFT benchmarks passed. Modern RDFT uses double precision and correct Nyquist indexing (credit hannesbraun, original Spek #338). No release yet.

## Work Queue

1. Complete: provenance, licence and attribution documents.
2. Complete: native ARM64 development baseline and FFT accuracy correction; macOS 26 hosted CI passed.
3. Complete: interleaved channel selection correction from original Spek PR #321, Sami Farin (Safari77), commit `193a9b54f84fadb84e80199f78805b20455b0c74`. Test-only commit `e14d3f6971be23d6d57a3e227d961ca0661695f7` adds deterministic WAV and ALAC channel fixtures and 84 new assertions. Six expected pre-fix failures reproduced and 588/588 passed on both corrected hosted CI runs. Merged in `d6659a340255f6f59d2ee96b08b96516c3005ba6`; post-merge CI passed. Audit planar >8-channel `extended_data` separately with targeted fixtures.
4. In validation: correct Blackman-Harris window periodicity (original Spek PR #346, headdirt, commit `2066bdc266d2ed05dac863199a1b4cf47fc0d3f2`). Test-only commit `5adbc720114c76671abd1b3cab6b323f6fbbf0a9` extracts the existing calculations unchanged and adds 108 reference, symmetry and endpoint assertions for Hann, Hamming and Blackman-Harris across FFT sizes 16-32768. Verify targeted red regression and 696/696 green before merge.
5. Audit FFT API stride and Nyquist output (PR #338, hannesbraun, as reference); test silence, DC, Nyquist and known sine frequencies against a reference.
6. Audit decoder handling, allocation failures, multichannel access, and cancellation/thread safety. Add targeted regression tests.
7. Modernise macOS packaging, Finder integration, Retina and appearance. Verify dependency licences and corresponding source before public binaries.
8. Review selective Spek-Xtra improvements (zoom/pan, metadata, comparison and export) only after analysis correctness is established.

## Release Gates

Native macOS 27.2.1 compilation and GUI smoke checks passed on the Phase 2 candidate; no claim of comprehensive compatibility or portable binary distribution. No public binary release until source/notice obligations and artwork provenance are resolved. Review tests before merging functional changes. Maintain this checkpoint as decisions change.

## References

- https://github.com/alexkay/spek/pull/321
- https://github.com/alexkay/spek/pull/346
- https://github.com/alexkay/spek/pull/338

Preserve original authorship and attribution. Phase 3 applies the original #321 one-line correction with source commit attribution; the connector cannot set original Git author or cherry-pick directly. The Phase 2 #338 reference informed an adapted RDFT correction rather than a wholesale patch. Phase 4 adapts the original #346 correction in the extracted window helper, with attribution and independent tests.
