# SpekSlice — Permanent Project Checkpoint

Updated 5 December 2026. Phase 1: establishment.

## Scope

Free, open-source acoustic spectrum analyser, primarily for macOS 27 on Apple Silicon. Retain C++, wxWidgets and FFmpeg initially; preserve other platforms where practical. Accuracy, stability, simplicity and heritage before new features. Use regular Chat and GitHub, with local tests on the user's Mac. No paid tools or scheduled workflows required.

## Baseline

Forked from Spek-X at `780e2042d8e669cd4ce2f568e2170454ed635f80`. See HERITAGE.md. GPLv3 and inherited terms retained; binary redistribution audit remains outstanding. No changes to the audio engine during establishment.

## Work Queue

1. Establish provenance, licence and attribution documents.
2. Establish reproducible native ARM64 baseline build and run existing tests; inspect inherited CI before enabling workflows.
3. Fix interleaved channel selection (original Spek PR #321, Safari77); add distinct left/right tone tests for packed and planar formats.
4. Correct Blackman-Harris window periodicity (PR #346, headdirt); verify reference coefficients.
5. Audit FFT API stride and Nyquist output (PR #338, hannesbraun, as reference); test silence, DC, Nyquist and known sine frequencies against a reference.
6. Audit decoder handling, allocation failures, multichannel access, and cancellation/thread safety. Add targeted regression tests.
7. Modernise macOS packaging, Finder integration, Retina and appearance. Verify dependency licences and corresponding source before public binaries.
8. Review selective Spek-Xtra improvements (zoom/pan, metadata, comparison and export) only after analysis correctness is established.

## Release Gates

No claim of macOS 27 compatibility until compiled and exercised on macOS 27. No public binary release until source/notice obligations and artwork provenance are resolved. Review tests before merging functional changes. Maintain this checkpoint as decisions change.

## References

- https://github.com/alexkay/spek/pull/321
- https://github.com/alexkay/spek/pull/346
- https://github.com/alexkay/spek/pull/338

Original patches are not yet incorporated. Record authors and commit identifiers when importing.
