# Credits

SpekSlice is derived from Spek-X, Spek-alternative, and the original Spek. The original copyright notices and contributor, translator, and artwork acknowledgements are preserved in [LICENCE.md](LICENCE.md). Inherited Git commits retain their authorship.

## Project Lineage

- Alexander Kojevnikov and the original Spek contributors - creation and development of Spek.
- withmorten and Spek-alternative contributors - continuation and maintenance.
- Mike Wang and Spek-X contributors - modernisation, dependency updates, and architecture support.
- Nix McRetro - SpekSlice maintenance.

## Accuracy Improvements

- hannesbraun - modern RDFT layout investigation ([original Spek PR #338](https://github.com/alexkay/spek/pull/338)).
- Sami Farin (Safari77) - interleaved audio channel correction ([original Spek PR #321](https://github.com/alexkay/spek/pull/321)).
- headdirt - Blackman-Harris harmonic period correction ([original Spek PR #346](https://github.com/alexkay/spek/pull/346)).

See the import ledger in [HERITAGE.md](docs/HERITAGE.md) for the original commit references and SpekSlice changes.

## Source File Protection

- EriksR1 - reported accidental audio overwrites when opening multiple files ([Spek-X #30](https://github.com/MikeWang000000/spek-X/issues/30)).
- lszommer1 - reported unprompted image overwrites ([Spek #110](https://github.com/alexkay/spek/issues/110)).

Both reports informed the exclusive-create export correction in [PR #12](https://github.com/NixMcRetro/SpekSlice/pull/12).

## Artwork and Translations

Original artwork by Olga Vasylevska and toolbar icons from Dropline Neu! by Silvestre Herrera are acknowledged in the inherited [LICENCE.md](LICENCE.md). All inherited translator credits remain applicable. Additional historical contributors not enumerated in that file are credited through the preserved Git history; the list can be expanded after review.

## Related Work

ChefSourOG and Spek-Xtra contributors are acknowledged for their related work. No Spek-Xtra changes have been incorporated at establishment; specific credits will be added if their changes are adopted.

Thanks to the FFmpeg, wxWidgets, and other library teams.

See [HERITAGE.md](docs/HERITAGE.md) for provenance and [THIRD-PARTY-NOTICES.md](docs/THIRD-PARTY-NOTICES.md) for release compliance.
