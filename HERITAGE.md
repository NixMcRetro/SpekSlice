# SpekSlice Heritage

SpekSlice is an independent continuation of Spek-X, not an official release of Spek or its predecessors.

## Lineage

- [Spek](https://github.com/alexkay/spek) — Alexander Kojevnikov and contributors; original development began in 2010.
- [Spek-alternative](https://github.com/withmorten/spek-alternative) — withmorten and contributors; continued development on the `alternative` branch.
- [Spek-X](https://github.com/MikeWang000000/spek-X) — Mike Wang and contributors; modern dependencies, ARM64 builds and other improvements.
- [Spek-Xtra](https://github.com/ChefSourOG/spek-Xtra) — ChefSourOG and contributors; an additional reference for potential interface improvements. No Spek-Xtra changes have been imported into SpekSlice at establishment.

## Verified Baseline (5 December 2026)

| Repository / branch | Commit |
| --- | --- |
| Spek / master | `b1600d9926fa434330171cbebb407d2d0ccdcf03` |
| Spek-alternative / alternative | `4f40627e0a146d16eaa74dfe297366b8eb83f3bf` |
| Spek-X / main (SpekSlice fork point) | `780e2042d8e669cd4ce2f568e2170454ed635f80` |
| Spek-Xtra / main (reference only) | `fa2a5d4fc5ff4885d2f583e91cff2427aae2d106` |

Shared historical commits verified by GitHub comparison and commit-list intersection:
- Spek and Spek-alternative: `f071c2956176ad53c7c8059e5c00e694ded31ded`.
- Spek-alternative and Spek-X: `084ce47e340b9a799fc62099cb91a7fb605203cc`.

Spek-Xtra's inspected main history contains 20 commits and starts at the parentless commit `8d36295bcf78e4c830855f9eb4bf0344262f8a37` (20 June 2026). No common ancestor with Spek-X main or v0.9.4 was returned by the GitHub comparison API. This is a provenance finding, not a claim of licence infringement.

## Preservation Policy

- Preserve inherited commits, authorship, copyright notices, and translations.
- Do not rewrite or squash upstream history.
- Prefer cherry-picking reviewed community commits with source references (`git cherry-pick -x`) where practical; preserve author attribution and document adaptations.
- If an imported feature has disconnected history, record its original repository, commit, author, licence and exact changes. Do not invent ancestry.
- Credit original and subsequent authors; retain existing licence notices. Offer broadly useful fixes upstream where practical.

## Import Ledger

No external patches or Spek-Xtra features imported at establishment. Update this ledger as changes are adopted.

See [CREDITS.md](CREDITS.md), [LICENCE.md](LICENCE.md), and [THIRD-PARTY-NOTICES.md](THIRD-PARTY-NOTICES.md).
