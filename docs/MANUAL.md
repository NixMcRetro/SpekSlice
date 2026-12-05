# 🎧 SpekSlice User Guide

This guide covers SpekSlice 0.1.0-alpha, the independent development version based on Spek-X 0.9.4. The executable is named `spek` and displays SpekSlice branding. There is no SpekSlice binary release yet.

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

`--gridlines`
:   Include faint frequency gridlines in automatic PNG exports. By default, CLI exports omit gridlines regardless of the saved interactive preference. When launching an interactive window, this switch enables gridlines for that window.

## Keyboard Shortcuts

### Notes

Open **Help > Keyboard Shortcuts…** for a local reference to the analysis cycling keys and common file shortcuts. No internet connection is needed for this reference.

On macOS, shortcut hints use the native modifier symbols: ⌘ (Command), ⇧ (Shift), ⌃ (Control), and ⌥ (Option). Use ⌘ instead of Ctrl for the menu shortcuts below.

### Menu

`Ctrl-O`
:   Open a new file.

`Ctrl-S`
:   Save the spectrogram as a PNG image. On macOS, intentional replacement is available only for a verified, single-link PNG other than the input audio. The suggested filename retains the source extension with a hyphen (for example, `track-flac.png`). The first save defaults to Downloads (Desktop or home if unavailable), independently of the Open dialog. Subsequent saves remember the selected folder for the current session. Existing suggestions receive a suffix such as `track-flac (1).png`, then `(2)`, and so on. A manually chosen unused PNG name is saved exactly as selected. If the native save dialog offers to replace a file, SpekSlice separately asks Replace, Keep Both, or Cancel for eligible PNGs. Other existing files can only be kept alongside a new copy or left unchanged. Keep Both names the alternative before saving. Replacement stages the new image and atomically swaps it with the approved file on supported macOS filesystems; an unexpected displaced entry is preserved and its recovery path reported. File metadata may change. The CLI remains exclusive-create only. The final filename appears in the status row. A detected concurrent change or failed write is reported; no blind retry occurs. Interactive windows have a 640 × 480 logical-pixel minimum; explicit command-line dimensions are unchanged.

`Ctrl-E`
:   Show the preferences dialog.

`F1`
:   Open this SpekSlice user guide in the browser.

`Shift-F1`
:   Show the about dialog.

### View Menu

**Frequency Gridlines** shows subtle dotted horizontal guides at the labelled frequency ticks. Enabled by default, the setting persists when changed through the View menu. Toggling only redraws the display, without restarting analysis. Interactive PNG exports include the guides exactly when they are enabled on screen.

### Analysis Menu

The Analysis menu displays the current channel, stream, FFT size, window function, colour palette, and dBFS display limits alongside their cycling shortcuts. Select an item to choose a specific value directly. Channel and stream choices are available when there is more than one; changing streams starts at channel 1. The shortcuts below work with the spectrogram focused, without Command or Ctrl. On macOS, a hint such as `C / ⇧C` means press C to cycle forwards or Shift-C to cycle backwards; selecting the menu item still opens the direct chooser.

FFT means Fast Fourier Transform. It separates a short window of audio into frequencies. A smaller FFT window improves time resolution, while a larger window separates nearby frequencies more finely. The default is 2,048 samples; the choice dialog shows the nominal frequency-bin spacing for the current sample rate. Window functions affect spectral leakage and frequency resolution; Hann is the default. Changing any setting reanalyses the file without modifying it.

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

Wait for analysis to finish before saving a new PNG. When resizing a completed spectrogram, the existing image remains visible as a labelled preview until the new analysis completes. A preview cannot be exported. When switching channels within the same stream, a completed image remains visible with its original channel identified until the requested channel finishes. A permanent status row shows idle (grey), completed analysis or export (green), processing and duration warnings (amber), and errors (red). Invalid files leave the plot empty with a non-blocking header diagnostic. Open or drop another file to continue. Export confirmation is not included in PNGs; duration warnings are retained. Automatic command-line export reports failure on standard error. Height-only resizing does not restart analysis; width changes are grouped before restarting. When the container duration differs from the decoded sample count, the displayed duration remains the original estimate and a warning records the decoded duration. A shorter recording may leave grey unanalysed columns; these are not measured silence. A final partially filled interval uses its available audio. Audio beyond the estimated axis is not plotted. A mismatch alone does not imply corruption. Automatic export includes the warning and reports it on standard error; an empty or failed decode is rejected.
