# Contributing to SpekSlice

Found something odd in a spectrogram, a troublesome audio file, or a particularly useful little improvement? Contributions are welcome.

## Report a Problem

Open an [issue](https://github.com/NixMcRetro/SpekSlice/issues) with the commit or version, operating system, steps to reproduce the problem, and what you expected to happen. If audio is involved, a small synthetic or freely shareable sample is much more useful than an entire music collection. Please don't upload private recordings.

For a security vulnerability, see [SECURITY.md](SECURITY.md) instead.

## Make a Change

1. Fork the repository if needed, and create a small branch from current main.
2. Follow the [development build guide](docs/BUILD.md).
3. For a correctness fix, add a regression test that reproduces the problem and show that it passes after the correction.
4. Run the complete suite, and open a pull request explaining what changed and why.

Keep unrelated changes separate. Preserve existing behaviour unless the change is intentional, and don't relax test thresholds merely to obtain a green check. Use a normal merge commit to preserve the history of reviewed changes.

## A Few House Rules

- Use Australian English, Oxford commas, Title Case headings, and ordinary hyphens in new documentation. Use ordinal dates in prose, avoid decorative separators and emoji, and reserve code formatting for actual commands, paths, and code. Give every Markdown table meaningful, nonempty column headings.
- Be curious, clear, and conversational. A little personality is welcome; invented results aren't.
- Keep original authorship, licence grants, and copyright notices intact. Link upstream commits and credit their authors when adapting changes.
- Keep additions practical. New infrastructure, dependencies, and features should earn their keep.

Contributions must be compatible with the existing project licensing. See [LICENSE](LICENSE), [LICENCE.md](LICENCE.md), and [HERITAGE.md](docs/HERITAGE.md).

Thanks for helping keep SpekSlice ticking along!
