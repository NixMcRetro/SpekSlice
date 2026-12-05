# 🎧 SpekSlice User Guide

This guide covers the current development build. The executable is still named `spek` and displays inherited Spek-X branding. There is no SpekSlice binary release yet.

## Name

SpekSlice - Acoustic Spectrum Analyser

## Synopsis

`spek` [*OPTION* *...*] \[*FILE*] \[*PNG*] \[*WIDTH*] \[*HEIGHT*]

## Description

SpekSlice generates a spectrogram for the input audio file.

## Arguments

`FILE`
:   Audio file to be analysed.

`PNG`
:   Write spectrogram to a **new** `.png` file, then exit. Existing files are never replaced, including existing PNG images, links, and audio files. A failed write may leave a partial newly created file.

`WIDTH`
:   Initial width of the spectrum in pixels.

`HEIGHT`
:   Initial height of the spectrum in pixels.

## Options

`-h`, `--help`
:   Output the help message then quit.

`-V`, `--version`
:   Output version information then quit.

## Keyboard Shortcuts

### Notes

On macOS use the Command key instead of Ctrl.

### Menu

`Ctrl-O`
:   Open a new file.

`Ctrl-S`
:   Save the spectrogram as a new PNG image. Existing files are not replaced. The suggested filename retains the source extension with a hyphen (for example, `track-flac.png`). Existing suggestions receive a numbered suffix. If the native save dialog offers to replace a file, SpekSlice still refuses the existing destination and offers a new filename.

`Ctrl-E`
:   Show the preferences dialog.

`F1`
:   Open the inherited upstream online manual in the browser. This link will be updated during packaging and branding work.

`Shift-F1`
:   Show the about dialog.

### Spectrogram

`c`, `C`
:   Change the audio channel.

`f`, `F`
:   Change the DFT window function.

`l`, `L`
:   Change the lower limit of the dynamic range in dBFS.

`p`, `P`
:   Change the palette.

`s`, `S`
:   Change the audio stream.

`u`, `U`
:   Change the upper limit of the dynamic range in dBFS.

`w`, `W`
:   Change the DFT window size.

## Files

*~/.config/spek/preferences*
:   The inherited configuration file for the development build, stored in a simple INI format.

## Authors

Alexander Kojevnikov <alexander@kojevnikov.com>. Other contributors are listed
in [LICENCE.md](../LICENCE.md) and [CREDITS.md](../CREDITS.md).

## Distribution

SpekSlice source is available from [GitHub](https://github.com/NixMcRetro/SpekSlice). See the [build guide](BUILD.md) for current instructions.

## Analysis Completion and Duration Estimates

Wait for analysis to finish before saving a new PNG. When the container duration differs from the decoded sample count, the displayed duration remains the original estimate and a warning records the decoded duration. A shorter recording may leave grey unanalysed columns; these are not measured silence. A final partially filled interval uses its available audio. Audio beyond the estimated axis is not plotted. A mismatch alone does not imply corruption. Automatic export includes the warning and reports it on standard error; an empty or failed decode is rejected.
