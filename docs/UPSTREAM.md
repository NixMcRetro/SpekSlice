# Upstream Issue and Feature Register

Snapshot: 5 December 2026. This is a tracking register, not a promise to implement every request or a claim that a reported defect has been reproduced.

## Sources

| Source Key | Repository | Open Issues | Open PRs | Licence Evidence |
|---|---|---:|---:|---|
| S | [Spek](https://github.com/alexkay/spek) | 135 | 17 | GitHub identifies GPL-3.0; verify source notices before importing |
| A | [Spek-alternative](https://github.com/withmorten/spek-alternative) | 13 | 0 | GitHub NOASSERTION; inspect actual licence and file notices before importing |
| X | [Spek-X](https://github.com/MikeWang000000/spek-X) | 12 | 2 | GitHub NOASSERTION; inherited SpekSlice history/licences retained; verify each new change |
| T | [Spek-Xtra](https://github.com/ChefSourOG/spek-Xtra) | 0 | 0 | LICENSE.md reported GPLv3 in previous audit; verify code and asset provenance |
| **Total** | | **160** | **19** | |

## Review Rules

- One row per upstream report or PR; group related requests without removing original authors or links.
- Priority P0 = release blocker; P1 = stability/accuracy investigation; P2 = selective feature; P3 = untriaged or further evidence required.
- A source PR author is not necessarily every commit author. PR head SHAs are snapshot references, not necessarily the exact imported patch commits. Record exact source commits and original contributors before integration; pending entries are intentionally not guessed. Issue reporters receive credit, not code authorship.
- A GitHub repository-level licence classification is not a file-level licence audit. Do not import unverified code or assets. Preserve original Git history and notices, and link the exact patch/source commit and tests in the resolution.
- No mass issue creation or upstream closure. Pending or partial is not fixed. Separate application-level validation from unit and hosted checks.
- Prioritise P0 source protection, then Phase 6 stability, Phase 7 packaging, Phase 8 interaction, Phase 9 file management, Phase 10 analysis, Phase 11 export, and Phase 12 performance and compatibility.

## Feature Families

The following related reports are consolidated for planning, not discarded.

| Feature Family | Planned Phase | Source Reports |
|---|---|---|
| Zoom and Pan | 8 | S3, S355 |
| Frequency Range and Log Scale | 8 | S356, S311, S186, S71, S11, A14, X31 |
| Cursor Coordinates | 8 | S15 |
| Palette and Preferences | 7-8 | S283, S293, S279, S40, A10, X34 |
| Window Geometry | 7 | S296, S272, S163, S19, X33 |
| Batch PNG | 11 | S343, S320, S131, S9, S250, S247, X25, X9 |
| Machine-Readable CLI | 11 | S169, S211, S319 |
| Raw Data Export | 11 | S225, S23 |
| Image Dimensions and Vector Export | 11 | S10, S8 |
| Multi-File Comparison | 9 | S103, S54, S144 |
| Metadata and Bitrate | 10 | S174, S67, S43, S5 |
| Waveform | 10 | S287 |
| Peak and RMS | 10 | S42 |
| Mid/Side | 10 | S294 |
| Dynamic Range | 8 | S350 |
| Cutoff and Contour | 10 | S14, S25, S299 |
| Frequency Distribution | 10 | S12, S331 |
| Stop Analysis | 6 | S47 |
| Cache and Resize | 12 | S130, S29, S30 |
| Escape Close | 7 | S58, X32 |
| Drag-Drop and Associations | 7-9 | S86, S85, S41 |
| Help and Rulers | 7-8 | S95, S68, S73, S329 |
| Codec Support | 6-12 | S315, S125, S99, S70, S34, X37 |
| Hash | 10 | S185 |

## Source Records

### alexkay/spek

| Source | Type | Original Reporter / PR Author | Title | Family / Disposition | Priority | Phase | SpekSlice Evidence / Resolution | Source Commit |
|---|---|---|---|---|---|---|---|---|
| [S3](https://github.com/alexkay/spek/issues/3) | Issue | alexkay | Zooming and scrolling | Zoom and Pan | P2 | 8 | Pending review | N/A - report |
| [S5](https://github.com/alexkay/spek/issues/5) | Issue | alexkay | Show encoding parameters | Metadata and Bitrate | P2 | 10 | Pending review | N/A - report |
| [S8](https://github.com/alexkay/spek/issues/8) | Issue | alexkay | Save as SVG | Image Dimensions and Vector Export | P2 | 11 | Pending review | N/A - report |
| [S9](https://github.com/alexkay/spek/issues/9) | Issue | alexkay | Batch process files | Batch PNG | P2 | 11 | Pending review | N/A - report |
| [S10](https://github.com/alexkay/spek/issues/10) | Issue | alexkay | Add more options for the image size in the save dialog | Image Dimensions and Vector Export | P2 | 11 | Pending review | N/A - report |
| [S11](https://github.com/alexkay/spek/issues/11) | Issue | alexkay | Use logarithmic scale for frequency | Frequency Range and Log Scale | P2 | 8 | Pending review | N/A - report |
| [S12](https://github.com/alexkay/spek/issues/12) | Issue | alexkay | Frequency / Spectral Density graph | Frequency Distribution | P2 | 10 | Pending review | N/A - report |
| [S13](https://github.com/alexkay/spek/issues/13) | Issue | alexkay | Equal-loudness contours | Pending assessment | P3 | TBD | Pending review | N/A - report |
| [S14](https://github.com/alexkay/spek/issues/14) | Issue | alexkay | Show the frequency cut off | Cutoff and Contour | P2 | 10 | Pending review | N/A - report |
| [S15](https://github.com/alexkay/spek/issues/15) | Issue | alexkay | Show the frequency/time/SPL the mouse is at | Cursor Coordinates | P2 | 8 | Pending review | N/A - report |
| [S16](https://github.com/alexkay/spek/issues/16) | Issue | alexkay | Calculate effective bits per sample | Effective bits per sample - assess | P2 | 10 | Pending review | N/A - report |
| [S19](https://github.com/alexkay/spek/issues/19) | Issue | alexkay | Remember widow size and position | Window Geometry | P2 | 7 | Pending review | N/A - report |
| [S20](https://github.com/alexkay/spek/issues/20) | Issue | alexkay | No output when running from command line in Windows | Outside current Mac target; retain for compatibility | P3 | TBD | Windows-specific CLI report; Mac CLI verified, Windows not tested. | N/A - report |
| [S22](https://github.com/alexkay/spek/issues/22) | Issue | alexkay | Tray icon | Pending assessment | P3 | TBD | Pending review | N/A - report |
| [S23](https://github.com/alexkay/spek/issues/23) | Issue | alexkay | Export raw data | Raw Data Export | P2 | 11 | Pending review | N/A - report |
| [S25](https://github.com/alexkay/spek/issues/25) | Issue | alexkay | High frequency contour | Cutoff and Contour | P2 | 10 | Pending review | N/A - report |
| [S27](https://github.com/alexkay/spek/issues/27) | Issue | alexkay | Show BPM | Pending assessment | P3 | TBD | Pending review | N/A - report |
| [S29](https://github.com/alexkay/spek/issues/29) | Issue | alexkay | Decode once | Cache and Resize | P2 | 12 | Pending review | N/A - report |
| [S30](https://github.com/alexkay/spek/issues/30) | Issue | alexkay | FFT in multiple threads | Cache and Resize | P2 | 12 | Pending review | N/A - report |
| [S34](https://github.com/alexkay/spek/issues/34) | Issue | alexkay | Open .cue files | Codec Support | P2 | 6-12 | Pending review | N/A - report |
| [S40](https://github.com/alexkay/spek/issues/40) | Issue | alexkay | Save spectrum preferences | Palette and Preferences | P2 | 7-8 | Pending review | N/A - report |
| [S41](https://github.com/alexkay/spek/issues/41) | Issue | alexkay | Change current dir after DnD | Drag-Drop and Associations | P2 | 7-9 | Pending review | N/A - report |
| [S42](https://github.com/alexkay/spek/issues/42) | Issue | alexkay | Show peak and RMS signal level | Peak and RMS | P2 | 10 | Pending review | N/A - report |
| [S43](https://github.com/alexkay/spek/issues/43) | Issue | alexkay | Show overall bitrate for lossless formats | Metadata and Bitrate | P2 | 10 | Pending review | N/A - report |
| [S45](https://github.com/alexkay/spek/issues/45) | Issue | alexkay | Pixelated toolbar icons on retina-based macs | Implemented; native or specific regression pending | P1 | 6-7 / 12 | PR #28 uses native toolbar art and bitmap bundles; Retina visual check pending. | N/A - report |
| [S46](https://github.com/alexkay/spek/issues/46) | Issue | alexkay | Drag'n'drop issues | Targeted reproduction or benchmark needed | P1 | 6-7 / 12 | Original iTunes drag and possible Mp3Tag removal; ordinary Finder drop observed, app-specific drag sources not tested. Use disposable files. | N/A - report |
| [S47](https://github.com/alexkay/spek/issues/47) | Issue | alexkay | Add a button to stop decoding/analysis | Implemented; native or specific regression pending | P1 | 6 | PRs #18-22 internal cooperative cancellation and callback tests; no explicit Stop button yet, active GUI cancellation not observed. | N/A - report |
| [S49](https://github.com/alexkay/spek/issues/49) | Issue | shaahin5 | Tagged ".wav" files cannot open | Synthetic regression passed; original unverified | P1 | 6-7 / 12 | PR #33 synthetic tagged WAV and untagged 16-bit PCM match every decoded sample, count and duration on both ARM64 CI runs. Original report file unavailable. | N/A - report |
| [S50](https://github.com/alexkay/spek/issues/50) | Issue | shaahin5 | Support drag and drop ".lnk" shortcut | Pending assessment | P3 | TBD | Pending review | N/A - report |
| [S53](https://github.com/alexkay/spek/issues/53) | Issue | dorzip | Spek doesn't work on Windows 8 with an RTL locale | Outside current Mac target; retain for compatibility | P3 | TBD | Windows 8 RTL locale; outside current Mac target. | N/A - report |
| [S54](https://github.com/alexkay/spek/issues/54) | Issue | goetzibubu | Cannot open multiple windows | Multi-File Comparison | P2 | 9 | Pending review | N/A - report |
| [S58](https://github.com/alexkay/spek/issues/58) | Issue | 7Two1 | Request use of escape key to quit | Escape Close | P2 | 7 | Pending review | N/A - report |
| [S61](https://github.com/alexkay/spek/issues/61) | Issue | krnsniper | Spek does not show in "Open with" context menu in Windows 8.1  | Outside current Mac target; retain for compatibility | P3 | TBD | Windows 8.1 context menu; Mac Finder support separate. | N/A - report |
| [S63](https://github.com/alexkay/spek/issues/63) | Issue | ghost | osx: quicklook plugin | Finder Quick Look - assess | P2 | 7 | Pending review | N/A - report |
| [S64](https://github.com/alexkay/spek/issues/64) | Issue | paskugomez | Spek does not work on Mavericks | Outside current Mac target; retain for compatibility | P3 | TBD | Mavericks is outside current macOS 27 target; no legacy installer claim. | N/A - report |
| [S67](https://github.com/alexkay/spek/issues/67) | Issue | hiqbal | Bit Rate for FLAC | Metadata and Bitrate | P2 | 10 | Pending review | N/A - report |
| [S68](https://github.com/alexkay/spek/issues/68) | Issue | audiomuze | Ability to toggle auto-fitting time, frequency and spectral density rulers. | Help and Rulers | P2 | 7-8 | Pending review | N/A - report |
| [S70](https://github.com/alexkay/spek/issues/70) | Issue | schnapper1920 | DTS-HD Master Audio | Codec Support | P2 | 6-12 | Pending review | N/A - report |
| [S71](https://github.com/alexkay/spek/pull/71) | PR | PanderMusubi | implement scaling frequency with debuging, stuck at segfault | Frequency Range and Log Scale | P2 | 8 | Pending review | PR head `e4fac71b14ab42e0769e0df02402bf0fb7e85760`; patch attribution pending |
| [S73](https://github.com/alexkay/spek/issues/73) | Issue | WeirDave | Colors and what they mean | Help and Rulers | P2 | 7-8 | Pending review | N/A - report |
| [S75](https://github.com/alexkay/spek/issues/75) | Issue | duenni | Spek does not show in "Open with" context menu in OSX | Implemented; native or specific regression pending | P1 | 6-7 / 12 | PR #28 adds MacOpenFiles and alternate viewer bundle metadata; Finder Open With on installed app pending. | N/A - report |
| [S85](https://github.com/alexkay/spek/issues/85) | Issue | Doezer | Add a "Open with Spek" or "Decode with Spek" option for supported files | Implemented; native or specific regression pending | P2 | 7-9 | PR #28 alternate viewer declaration; Finder integration pending. | N/A - report |
| [S86](https://github.com/alexkay/spek/issues/86) | Issue | B-RS | Spek & file associations | Implemented; native or specific regression pending | P2 | 7-9 | PR #28 alternate viewer declaration; do not make default associations automatically. Finder verification pending. | N/A - report |
| [S92](https://github.com/alexkay/spek/issues/92) | Issue | Mjoedvitnir | Audio file cuts off the first samples / delivers some dummy data | Implemented; native or specific regression pending | P1 | 6-7 / 12 | PR #33 asymmetric boundary samples match mathematical PCM in WAV, AIFF, FLAC and CLI-decoded Opus, both channels. Original Windows/FFmpeg legacy case untested. | N/A - report |
| [S95](https://github.com/alexkay/spek/issues/95) | Issue | alexkay | Help overlay | Implemented; native or specific regression pending | P2 | 7-8 | PR #31 adds offline Help > Keyboard Shortcuts; not an actual spectrogram overlay. | N/A - report |
| [S98](https://github.com/alexkay/spek/issues/98) | Issue | iondissonance | Please, add realtime analyzing from soundcard/microphone (like spectrum3d) | Pending assessment | P3 | TBD | Pending review | N/A - report |
| [S99](https://github.com/alexkay/spek/issues/99) | Issue | VioletGiraffe | Support for iso.wv images | Codec Support | P2 | 6-12 | Pending review | N/A - report |
| [S101](https://github.com/alexkay/spek/issues/101) | Issue | jackyxinli | static/share library support | Pending assessment | P3 | TBD | Pending review | N/A - report |
| [S103](https://github.com/alexkay/spek/issues/103) | Issue | sorinmisu | Be able to load two audio files  | Multi-File Comparison | P2 | 9 | Pending review | N/A - report |
| [S105](https://github.com/alexkay/spek/pull/105) | PR | bernhardu | Add option to record from default microphone. | Pending assessment | P3 | TBD | Pending review | PR head `f1921821d807ab42d80c55de4d24e3664e00d982`; patch attribution pending |
| [S106](https://github.com/alexkay/spek/issues/106) | Issue | nevesnunes | Spectrogram's background not being painted | Outside current Mac target; retain for compatibility | P1 | 6-7 / 12 | Original report is wxGTK3 transparent background; native screenshots show black background, but GTK path not certified. | N/A - report |
| [S110](https://github.com/alexkay/spek/issues/110) | Issue | lszommer1 | Overwrites file without warning! | Implemented; native or specific regression pending | P0 (gate) | 6 | PR #12 exclusive PNG writer, PR #23 numbered filename suggestions, PR #29 status/save guards; current app export CI passes, all seven earlier native fixture hashes matched. Deliberate interactive collision retry still pending. | N/A - report |
| [S113](https://github.com/alexkay/spek/issues/113) | Issue | jlbrad1984 | Can not view kHz menu | Outside current Mac target; retain for compatibility | P1 | 6-7 / 12 | Original report explicitly Windows 10; native screenshots show kHz ruler. Windows issue not reproduced or fixed. | N/A - report |
| [S121](https://github.com/alexkay/spek/issues/121) | Issue | colin-marshall | Album art adds silence to the end of spectrogram | Synthetic regression passed; original unverified | P1 | 6/10 | PR #34 identical MP3 pair with/without ~3 MiB artwork matched duration and 4,800 decoded frames/channel; PR #33 FLAC artwork passed. PR #36 cover MP3/FLAC pipeline comparison passed both channels. Original file and GUI pixels unverified. | N/A - report |
| [S125](https://github.com/alexkay/spek/issues/125) | Issue | euNor-OSL | Please support the ofr format | Codec Support | P2 | 6-12 | Pending review | N/A - report |
| [S130](https://github.com/alexkay/spek/issues/130) | Issue | grenzor | Resize spek window without reloading graph | Implemented; native or specific regression pending | P2 | 12 | PR #27 retains labelled preview, debounces width, height-only resize does not restart; PR #29 channel preview. Width change still reanalyses; full cache feature not done. | N/A - report |
| [S131](https://github.com/alexkay/spek/issues/131) | Issue | Sonicpromo | Batch | Batch PNG | P2 | 11 | Pending review | N/A - report |
| [S137](https://github.com/alexkay/spek/issues/137) | Issue | todehefa | aiff - The file contains no audio streams - ODD tags only | Synthetic regression passed; original unverified | P1 | 6-7 / 12 | PR #33 tagged and untagged AIFF match mathematical PCM, duration and stream count in both CI runs; exact original tags untested. | N/A - report |
| [S144](https://github.com/alexkay/spek/issues/144) | Issue | todehefa | Open files in same window of SPEK | Multi-File Comparison | P2 | 9 | Pending review | N/A - report |
| [S146](https://github.com/alexkay/spek/pull/146) | PR | Arlon1 | Minor improvements | Pending assessment | P3 | TBD | Pending review | PR head `e784ce1c4162393c1cb90b35d2592ecc75150001`; patch attribution pending |
| [S154](https://github.com/alexkay/spek/issues/154) | Issue | Chocolateiro | Incorrect spectrum with OPUS files | Synthetic regression passed; original unverified | P1 | 6-7 / 12 | PR #33 Opus waveform/count matches FFmpeg CLI; PR #36 both channels match reference PCM through production pipeline at 37 columns, FFT 256, Hann (0 dB compared difference above -100 dBFS). Original file and GUI rendering unverified; not independent codec certification. | N/A - report |
| [S158](https://github.com/alexkay/spek/issues/158) | Issue | campbellyamane | What codec is used to scrape the frequencies from the audio files? | Pending assessment | P3 | TBD | Pending review | N/A - report |
| [S163](https://github.com/alexkay/spek/issues/163) | Issue | Fironet | Remembering last window size on re-launch | Window Geometry | P2 | 7 | Pending review | N/A - report |
| [S169](https://github.com/alexkay/spek/issues/169) | Issue | RudeySH | Command Line Interface (cli) for automation purposes? | Machine-Readable CLI | P2 | 11 | Pending review | N/A - report |
| [S174](https://github.com/alexkay/spek/issues/174) | Issue | LuckyLuciano13 | Show FLAC Bitrate | Metadata and Bitrate | P2 | 10 | Pending review | N/A - report |
| [S176](https://github.com/alexkay/spek/issues/176) | Issue | ashprice | GLib-GObject-WARNING | Outside current Mac target; retain for compatibility | P1 | 6-7 / 12 | GLib/GObject report concerns GTK stack; current native Cocoa target does not establish Linux resolution. | N/A - report |
| [S185](https://github.com/alexkay/spek/issues/185) | Issue | se7enf98 | Add a checksum (hash) generator for analyzed spectrogram | Hash | P2 | 10 | Pending review | N/A - report |
| [S186](https://github.com/alexkay/spek/issues/186) | Issue | dcnicholls | Logarithmic frequency scale? | Frequency Range and Log Scale | P2 | 8 | Pending review | N/A - report |
| [S190](https://github.com/alexkay/spek/issues/190) | Issue | scrutie | future additions | Pending assessment | P3 | TBD | Pending review | N/A - report |
| [S192](https://github.com/alexkay/spek/issues/192) | Issue | bnzf | .dsf files do not work on Mac but well on ubuntu 18 | Synthetic regression passed; original unverified | P1 | 6-7 / 12 | PR #34 DSD64 DSF, 352,800 Hz and 12,288 decoded frames/channel match CLI; PR #36 both-channel pipeline spectra match reference PCM. Original Mac 10.9.5 and native M5 GUI unverified. | N/A - report |
| [S204](https://github.com/alexkay/spek/issues/204) | Issue | MaximusPanin | Context menu  "To open with" no program visible | Pending assessment | P3 | TBD | Pending review | N/A - report |
| [S211](https://github.com/alexkay/spek/issues/211) | Issue | tathastu871 | Immediate feature requirement: Output peak frequency as text rather than image | Machine-Readable CLI | P2 | 11 | Pending review | N/A - report |
| [S212](https://github.com/alexkay/spek/issues/212) | Issue | GuzMan2019 | Translation into Brazilian Portuguese Language | Pending assessment | P3 | TBD | Pending review | N/A - report |
| [S216](https://github.com/alexkay/spek/issues/216) | Issue | tathastu871 | Compiled on termux | Pending assessment | P3 | TBD | Pending review | N/A - report |
| [S221](https://github.com/alexkay/spek/issues/221) | Issue | Eladossa | Doesn't show processed image and more ! | Targeted reproduction or benchmark needed | P1 | 6-7 / 12 | Vague missing-image report; valid native PNG and spectrum observed, but original failure needs reproducer. | N/A - report |
| [S225](https://github.com/alexkay/spek/issues/225) | Issue | pokibg | Export Spectrogram to CSV | Raw Data Export | P2 | 11 | Pending review | N/A - report |
| [S234](https://github.com/alexkay/spek/issues/234) | Issue | bryc | 32-bit Lossy WavPack incorrectly rendered | Synthetic regression passed; original unverified | P1 | 6-7 / 12 | PR #34 genuine 32-bit hybrid integer/float WavPack without correction files and lossless reference pass decode checks; PR #36 all six channel spectra match reference within 0.05 dB above -100 dBFS. Original recording and GUI pixels unverified. | N/A - report |
| [S235](https://github.com/alexkay/spek/issues/235) | Issue | Djo34 | No such file or directory | Synthetic regression passed; original unverified | P1 | 6-7 / 12 | PR #35 actual hosted macOS standalone and bundled exports passed Unicode, long/relative paths, missing and broken inputs and fresh-process recovery; source bytes preserved. Original report unverified. | N/A - report |
| [S239](https://github.com/alexkay/spek/issues/239) | Issue | onmyouji | Option to display file name only at the top (without full directory path) | Implemented; native or specific regression pending | P3 | TBD | Inherited filename-only preference and render path confirmed in source; native toggle test pending. | N/A - report |
| [S246](https://github.com/alexkay/spek/issues/246) | Issue | 1wojak | Speck and flac 32 bit | Synthetic regression passed; original unverified | P1 | 6-7 / 12 | PR #33 genuine 32-bit FLAC decoded floats match mathematical reference within 1e-7; PR #36 both-channel pipeline spectra match within 0.0000992 dB above -100 dBFS. Not a bit-perfect integer verifier. | N/A - report |
| [S247](https://github.com/alexkay/spek/issues/247) | Issue | tathastu871 | save spectrum | Batch PNG | P2 | 11 | Pending review | N/A - report |
| [S250](https://github.com/alexkay/spek/issues/250) | Issue | Barough | [Req] Option to auto-save Spectrum analyser image | Batch PNG | P2 | 11 | Pending review | N/A - report |
| [S259](https://github.com/alexkay/spek/issues/259) | Issue | Barough | [REQ] New options | Pending assessment | P3 | TBD | Pending review | N/A - report |
| [S261](https://github.com/alexkay/spek/issues/261) | Issue | fleggios | Unreadable characters | Implemented; native or specific regression pending | P1 | 6-7 / 12 | PR #35 actual executable accepted composed/decomposed Unicode, CJK and emoji paths in both builds; font and locale rendering remain native visual checks. | N/A - report |
| [S268](https://github.com/alexkay/spek/pull/268) | PR | sylikc | GitHub Action to automatically generate a ZIP with the files+MSI every push | Pending assessment | P3 | TBD | Pending review | PR head `c6e264988306ce4fc0d065ae27c845b7a4b058cb`; patch attribution pending |
| [S271](https://github.com/alexkay/spek/pull/271) | PR | samuello1228 | GitHub Action to build for macOS | Verified on current Mac target | P3 | TBD | Native ARM64 CI implemented in PR #2; current PR #31 both actual logs pass. Independent implementation, not an import of this source PR. | PR head `cf9a668b3a70598383effd5946e60f09ea091d2c`; patch attribution pending |
| [S272](https://github.com/alexkay/spek/issues/272) | Issue | ghost | Change Default Window Size and Default Directory | Window Geometry | P2 | 7 | Pending review | N/A - report |
| [S274](https://github.com/alexkay/spek/issues/274) | Issue | LudwigBau | There is no icon displayed to drag into application folder when installing on Mac  | Implemented; native or specific regression pending | P1 | 6-7 / 12 | PR #28 local app icon generated and signature verified; no distributable installer or drag-to-Applications image yet. | N/A - report |
| [S278](https://github.com/alexkay/spek/issues/278) | Issue | MaximusPanin | The path to the file | Pending assessment | P3 | TBD | Pending review | N/A - report |
| [S279](https://github.com/alexkay/spek/issues/279) | Issue | taninke | Ability to save preferences | Palette and Preferences | P2 | 7-8 | Pending review | N/A - report |
| [S280](https://github.com/alexkay/spek/issues/280) | Issue | Divzed | Change the upper limit of the dynamic range in dBFS ("U" KEYBIND) does not work. | Implemented; native or specific regression pending | P1 | 6-7 / 12 | Both U/u handlers and bounded upper-range setter present; PR #26 direct chooser, #30 hints. Default 0 dBFS cannot increase; verify decrease with Shift-U then increase with U. Separate palette persistence remains open. | N/A - report |
| [S283](https://github.com/alexkay/spek/issues/283) | Issue | stvv0000 | palette by default | Palette and Preferences | P2 | 7-8 | Pending review | N/A - report |
| [S286](https://github.com/alexkay/spek/issues/286) | Issue | pgera | icon.IsOk() asserts | Outside current Mac target; retain for compatibility | P1 | 6-7 / 12 | Original Fedora invalid icon assertion; current native app runs, but Linux icon provider path remains unverified. | N/A - report |
| [S287](https://github.com/alexkay/spek/issues/287) | Issue | birdie-github | Waveform | Waveform | P2 | 10 | Pending review | N/A - report |
| [S288](https://github.com/alexkay/spek/issues/288) | Issue | YutMarma | Add Spek to right-click context menu in Windows Explorer? | Pending assessment | P3 | TBD | Pending review | N/A - report |
| [S291](https://github.com/alexkay/spek/issues/291) | Issue | shockergit | Please create an android version | Pending assessment | P3 | TBD | Pending review | N/A - report |
| [S293](https://github.com/alexkay/spek/issues/293) | Issue | Perplexer1 | Old settings + saving preferences | Palette and Preferences | P2 | 7-8 | Pending review | N/A - report |
| [S294](https://github.com/alexkay/spek/issues/294) | Issue | notcharldeon | Implement center removal to check stereo image (mid/side) | Mid/Side | P2 | 10 | Pending review | N/A - report |
| [S295](https://github.com/alexkay/spek/issues/295) | Issue | tkp206093 | I don’t know why I can’t see any information in this .flac file. | Implemented; native or specific regression pending | P1 | 6-7 / 12 | Ordinary 16/24-bit FLAC and PR #33 32-bit/artwork fixtures pass; PR #36 artwork and 32-bit pipeline comparisons pass both channels. Original missing-information failure unavailable; native visual recovery pending. | N/A - report |
| [S296](https://github.com/alexkay/spek/issues/296) | Issue | tkp206093 | Cannot remember window position and size | Window Geometry | P2 | 7 | Pending review | N/A - report |
| [S297](https://github.com/alexkay/spek/issues/297) | Issue | lsahnicne | Cannot install from tarball - dependency package 'libavformat' doesn't exist | Pending assessment | P3 | TBD | Pending review | N/A - report |
| [S298](https://github.com/alexkay/spek/issues/298) | Issue | sivkm | channel selection not working | Implemented; native or specific regression pending | P3 | TBD | PRs #3, #8 and #26 channel fixes/controls; Phase 6G native stereo 1/7 kHz and unequal streams validated. Exact upstream file and final shortcut test pending. | N/A - report |
| [S299](https://github.com/alexkay/spek/issues/299) | Issue | Joan | [Feature request] Add common bitrates to frequencies scale | Cutoff and Contour | P2 | 10 | Pending review | N/A - report |
| [S300](https://github.com/alexkay/spek/issues/300) | Issue | Barough | [REQ] Update FFmpeg to v8.x | Verified on current Mac target | P3 | TBD | Native M5 FFmpeg 9.1 build passed 1,571 assertions (Phase 7B); current hosted suite passes. No exact upstream patch claim. | N/A - report |
| [S302](https://github.com/alexkay/spek/issues/302) | Issue | ruribe284 | Cannot Install - MacBook Pro M2 macOS Sonoma 14.3  | Portable release gate; not resolved | P1 | 6-7 / 12 | Local M5 bundle runs on macOS 27; Sonoma M2 installation not verified. Deployment target and Homebrew-free test required. | N/A - report |
| [S303](https://github.com/alexkay/spek/issues/303) | Issue | gitivn93 | Monkey's Audio file format not supported | Targeted reproduction or benchmark needed | P1 | 6-7 / 12 | APE 16/24-bit fixtures pass current audio tests; broad lack of APE support ruled out for those samples only. Original variant not reproduced. | N/A - report |
| [S305](https://github.com/alexkay/spek/issues/305) | Issue | vamsikrishna71 | Spek has shortcut keys | Implemented; native or specific regression pending | P3 | TBD | PRs #26, #30, #31 visible controls, modifier symbols and offline reference; final GUI keyboard behaviour pending. | N/A - report |
| [S306](https://github.com/alexkay/spek/issues/306) | Issue | TheJollyRancher | Spek for Android | Pending assessment | P3 | TBD | Pending review | N/A - report |
| [S308](https://github.com/alexkay/spek/issues/308) | Issue | bgermann | ARM 32 bit: double free or corruption | Outside current Mac target; retain for compatibility | P1 | 6-7 / 12 | ARM32 corruption is not covered by ARM64 safety tests. Retain for later platform compatibility. | N/A - report |
| [S309](https://github.com/alexkay/spek/issues/309) | Issue | matteobin | Fix ftbfs after successful build | Pending assessment | P3 | TBD | Pending review | N/A - report |
| [S311](https://github.com/alexkay/spek/issues/311) | Issue | nahkampf | [REQ] Start/stop frequency range | Frequency Range and Log Scale | P2 | 8 | Pending review | N/A - report |
| [S312](https://github.com/alexkay/spek/issues/312) | Issue | khenarghot | In Makefile dose not use AVUTIL_CFLAGS variable | Verified on current Mac target | P1 | 6-7 / 12 | configure.ac includes AVUTIL_CFLAGS globally and src/Makefile.am uses it for libspek; modern Homebrew build passes. Other toolchains not certified. | N/A - report |
| [S314](https://github.com/alexkay/spek/issues/314) | Issue | HubbiOnGit | Win7 - 32bit | Pending assessment | P3 | TBD | Pending review | N/A - report |
| [S315](https://github.com/alexkay/spek/issues/315) | Issue | Caivin2015 |  add support for xHE-AAC format? | Codec Support | P2 | 6-12 | Pending review | N/A - report |
| [S316](https://github.com/alexkay/spek/issues/316) | Issue | paulc811 | Spek 0.8.5 Wont install on Mac Sonoma 14.5 | Portable release gate; not resolved | P1 | 6-7 / 12 | Sonoma installation not verified. Current local bundle is ad-hoc signed, not portable. | N/A - report |
| [S317](https://github.com/alexkay/spek/issues/317) | Issue | R3iN3X | Spek will not pin to taskbar on Windows 11 | Pending assessment | P3 | TBD | Pending review | N/A - report |
| [S318](https://github.com/alexkay/spek/issues/318) | Issue | cesarlacerda | Spek won't install on MacOS Sequoia 15.0.1 | Portable release gate; not resolved | P1 | 6-7 / 12 | Sequoia installation not verified. Current local bundle is ad-hoc signed, not portable. | N/A - report |
| [S319](https://github.com/alexkay/spek/issues/319) | Issue | JuliusNmn | Extract Frequency data directly from mp3 | Machine-Readable CLI | P2 | 11 | Pending review | N/A - report |
| [S320](https://github.com/alexkay/spek/issues/320) | Issue | kikoreis | Command-line option to process batch of images | Batch PNG | P2 | 11 | Pending review | N/A - report |
| [S321](https://github.com/alexkay/spek/pull/321) | PR | Safari77 | fix non-planar sample offset calculation | Phase 3 verified | Resolved | 3 | PR #3; 588/588, six pre-fix failures | 193a9b54f84fadb84e80199f78805b20455b0c74 |
| [S322](https://github.com/alexkay/spek/pull/322) | PR | joshua-stone | Add a NEWS file for tracking major changes across versions | Verified on current Mac target | P3 | TBD | CHANGELOG.md exists with development history; equivalent feature, not imported patch. | PR head `c6395edcfebea14ffcb9a68b5ad6ba2771381b09`; patch attribution pending |
| [S323](https://github.com/alexkay/spek/pull/323) | PR | joshua-stone | Add metainfo file | Pending assessment | P3 | TBD | Pending review | PR head `ca4d72cfc3221aadbade8f4cf2c947db4c1b6471`; patch attribution pending |
| [S324](https://github.com/alexkay/spek/issues/324) | Issue | softnoiz | macOS 15.2 Sequoia malware check fails | Portable release gate; not resolved | P1 | 6-7 / 12 | Gatekeeper malware check for public downloads not verified. Signing/notarisation and quarantine tests required. | N/A - report |
| [S326](https://github.com/alexkay/spek/issues/326) | Issue | NostalgiaRealm | Spek Flatpak opens with locale warning | Pending assessment | P3 | TBD | Pending review | N/A - report |
| [S327](https://github.com/alexkay/spek/issues/327) | Issue | seniordevel | "Open other locations" does not allow to open files on other drives | Outside current Mac target; retain for compatibility | P1 | 6-7 / 12 | Original Manjaro Flatpak other-drive access; unrelated to Cocoa sandbox/volume behaviour. Native external-drive test useful independently. | N/A - report |
| [S328](https://github.com/alexkay/spek/issues/328) | Issue | hoodwill | Spectrum does not update when next channel is selected | Implemented; native or specific regression pending | P3 | TBD | PR #29 retains labelled previous channel and guards stale export; prior native correct 1/7 kHz output. Final no-flash rapid switch pending. | N/A - report |
| [S329](https://github.com/alexkay/spek/issues/329) | Issue | HumbleDeer | Help / F1 links to broken page | Implemented; native or specific regression pending | P2 | 7-8 | Help now targets project docs/MANUAL.md (PR #28); F1 browser launch pending native check. | N/A - report |
| [S331](https://github.com/alexkay/spek/issues/331) | Issue | K4sum1 | [Request] Add bitrate distrubition graph | Frequency Distribution | P2 | 10 | Pending review | N/A - report |
| [S332](https://github.com/alexkay/spek/issues/332) | Issue | ahankins | Apple Silicon Support? | Verified on current Mac target | P3 | TBD | Native ARM64 M5 build and local app smoke tests passed; portable distribution pending. | N/A - report |
| [S333](https://github.com/alexkay/spek/pull/333) | PR | bjornfor | Fix build with recent autotools | Build / packaging / translation review | P2 | 7 | Pending review | PR head `e20ce13a5305327b7dfec9303f1487520095f36d`; patch attribution pending |
| [S334](https://github.com/alexkay/spek/issues/334) | Issue | Enissay | Provide a self-contained AppImage | Pending assessment | P3 | TBD | Pending review | N/A - report |
| [S335](https://github.com/alexkay/spek/issues/335) | Issue | Cyborgscode | Build: 0.8.5 is no longer compatible to ffmpeg 7+ devel include layout | Outside current Mac target; retain for compatibility | P3 | TBD | Linux distribution/toolchain compatibility not established by modern native Mac FFmpeg build. | N/A - report |
| [S336](https://github.com/alexkay/spek/issues/336) | Issue | Cyborgscode | Readme: RPMFusion has removed package long ago - pls remove obsolete links | Pending assessment | P3 | TBD | Pending review | N/A - report |
| [S337](https://github.com/alexkay/spek/pull/337) | PR | hannesbraun | Add missing cstdint include | Pending assessment | P3 | TBD | Pending review | PR head `2627007c1b9eebe58431b8c455c2e9f2c1c8cee1`; patch attribution pending |
| [S338](https://github.com/alexkay/spek/pull/338) | PR | hannesbraun | Fix compatibility with FFmpeg 8 | Adapted; modern RDFT only | Resolved | 2 | PR #2; 504/504; legacy path unvalidated | PR head `df8402575f1550d79c751051e9006fd3b7fa0fe0`; patch attribution pending |
| [S339](https://github.com/alexkay/spek/issues/339) | Issue | portablevampire | No longer working on Arch | Outside current Mac target; retain for compatibility | P1 | 6-7 / 12 | Arch Linux report; not an ARM64 macOS release gate. | N/A - report |
| [S340](https://github.com/alexkay/spek/issues/340) | Issue | ThePowerTool | gettext--minor compile issue | Pending assessment | P3 | TBD | Pending review | N/A - report |
| [S341](https://github.com/alexkay/spek/issues/341) | Issue | ThePowerTool | fatal error: libavutil/mem.h: No such file or directory--minor compile issue | Pending assessment | P3 | TBD | Pending review | N/A - report |
| [S342](https://github.com/alexkay/spek/issues/342) | Issue | ThePowerTool | CL launch--is spek doing something it shouldn't? (AddIcon()) | Targeted reproduction or benchmark needed | P1 | 6-7 / 12 | Current native unbundled and bundled CLI export tests pass; original AddIcon assertion platform/configuration not established, inspect uninstalled launch separately. | N/A - report |
| [S343](https://github.com/alexkay/spek/issues/343) | Issue | ahankins | Feature Request: Batch Processing for Multiple Audio Files | Batch PNG | P2 | 11 | Pending review | N/A - report |
| [S344](https://github.com/alexkay/spek/pull/344) | PR | chenshuo | Replace avfft.h with libavutil/tx.h for FFT calculation. | Verified on current Mac target | P3 | TBD | Modern libavutil/tx RDFT implemented and independently tested in PRs #2 and #5; not a claim of importing this PR. | PR head `56a71e186a34268b1887cb23cb61fb9cd970403b`; patch attribution pending |
| [S345](https://github.com/alexkay/spek/pull/345) | PR | jakeobsen | Make macOS build work on Apple Silicon (arm64) Homebrew | Verified on current Mac target | P2 | 7 | Native Homebrew build verified on M5 and CI; independent implementation. | PR head `b01b52b5eb60a5dffcf01dfbfd60ded5f3ff73ac`; patch attribution pending |
| [S346](https://github.com/alexkay/spek/pull/346) | PR | headdirt | Fix Blackman-Harris window cosine period | Phase 4 verified | Resolved | 4 | PR #4; 696/696, 31 pre-fix failures | 2066bdc266d2ed05dac863199a1b4cf47fc0d3f2 |
| [S347](https://github.com/alexkay/spek/issues/347) | Issue | paperskyline | Support Ending for Intel-Based Apps | Verified on current Mac target | P3 | TBD | Native ARM64 executable/bundle verified; Intel support and deployment range not certified. | N/A - report |
| [S348](https://github.com/alexkay/spek/pull/348) | PR | DandelionSprout | Hotfixes for nb.po. | Build / packaging / translation review | P2 | 7 | Pending review | PR head `0aed8ded7ef99d3dd940a1a5bb9569ced18fe60c`; patch attribution pending |
| [S349](https://github.com/alexkay/spek/issues/349) | Issue | T-o-m-H-u | negative window content padding cuts of diagram | Outside current Mac target; retain for compatibility | P1 | 6-7 / 12 | Original Arch Linux Wayland/XWayland 4K padding report; bounded header layout and native screenshot do not certify Linux. | N/A - report |
| [S350](https://github.com/alexkay/spek/issues/350) | Issue | e-pirate | [FR] Implement dynamic range (DR14) analysis | Dynamic Range | P2 | 8 | Pending review | N/A - report |
| [S352](https://github.com/alexkay/spek/issues/352) | Issue | jularnaud | Spek 0.8.5 won't compile on ubuntu 26.04 because of missing libavcodec/avfft.h in new version ffmpeg 8 | Outside current Mac target; retain for compatibility | P3 | TBD | Ubuntu FFmpeg 8 build report; modern RDFT and current macOS build verified, Ubuntu toolchain not tested. | N/A - report |
| [S353](https://github.com/alexkay/spek/issues/353) | Issue | hardBSDk | Add up-to-date screenshots in README | Pending assessment | P3 | TBD | Pending review | N/A - report |
| [S354](https://github.com/alexkay/spek/pull/354) | PR | Mr-Bossman | Collection of bug fixes to build successfully on FFmpeg 8 | Build / packaging / translation review | P2 | 7 | Pending review | PR head `87756dd30d6cdcf2b2e615c1853d437bf3618dce`; patch attribution pending |
| [S355](https://github.com/alexkay/spek/pull/355) | PR | finvarg | Feature/time axis zoom pr | Zoom and Pan | P2 | 8 | Pending review | PR head `2d6fc0fe4889ff337b2bbecae5c17b509591de56`; patch attribution pending |
| [S356](https://github.com/alexkay/spek/issues/356) | Issue | AncientPiano | The spectrum is difficult to read when identifying DSD/DSF formats; it is recommended to scale it down to 60 kHz. | Frequency Range and Log Scale | P2 | 8 | Pending review | N/A - report |

### withmorten/spek-alternative

| Source | Type | Original Reporter / PR Author | Title | Family / Disposition | Priority | Phase | SpekSlice Evidence / Resolution | Source Commit |
|---|---|---|---|---|---|---|---|---|
| [A2](https://github.com/withmorten/spek-alternative/issues/2) | Issue | SquashingBugs | Fixing Spek for 4k displays | Targeted reproduction or benchmark needed | P1 | 6-7 / 12 | Original 4K report retained; test native Retina and external display scaling. Original platform not established from title alone. | N/A - report |
| [A3](https://github.com/withmorten/spek-alternative/issues/3) | Issue | lucaorio | Homebrew Cask | Pending assessment | P3 | TBD | Pending review | N/A - report |
| [A4](https://github.com/withmorten/spek-alternative/issues/4) | Issue | Jieiku | Building from git on unix / linux / ubuntu | Pending assessment | P3 | TBD | Pending review | N/A - report |
| [A7](https://github.com/withmorten/spek-alternative/issues/7) | Issue | savchenko | Compiling on Windows under MSYS2/MINGW64 | Pending assessment | P3 | TBD | Pending review | N/A - report |
| [A8](https://github.com/withmorten/spek-alternative/issues/8) | Issue | henriqueelder | Flatpak | Pending assessment | P3 | TBD | Pending review | N/A - report |
| [A10](https://github.com/withmorten/spek-alternative/issues/10) | Issue | ghost | Save spectrum config | Palette and Preferences | P2 | 7-8 | Pending review | N/A - report |
| [A11](https://github.com/withmorten/spek-alternative/issues/11) | Issue | absolutelynothinghere | Linux binary? | Pending assessment | P3 | TBD | Pending review | N/A - report |
| [A12](https://github.com/withmorten/spek-alternative/issues/12) | Issue | DaarkWel | Can't build on linux | Pending assessment | P3 | TBD | Pending review | N/A - report |
| [A13](https://github.com/withmorten/spek-alternative/issues/13) | Issue | eandmsz | Porting macOS Spek to Apple Silicon | Verified on current Mac target | P3 | TBD | Native ARM64 M5 build and local app smoke tests passed; portable distribution pending. | N/A - report |
| [A14](https://github.com/withmorten/spek-alternative/issues/14) | Issue | iwanko | Logarithmic scale for frequency? | Frequency Range and Log Scale | P2 | 8 | Pending review | N/A - report |
| [A15](https://github.com/withmorten/spek-alternative/issues/15) | Issue | tbqdrn | Fails to build against ffmpeg-5.0 | Outside current Mac target; retain for compatibility | P3 | TBD | FFmpeg 5.0-specific build not verified; current native FFmpeg 9.1 baseline is newer. | N/A - report |
| [A16](https://github.com/withmorten/spek-alternative/issues/16) | Issue | NomarCub | Status update? | Pending assessment | P3 | TBD | Pending review | N/A - report |
| [A17](https://github.com/withmorten/spek-alternative/issues/17) | Issue | alexjcode | metadata/headers are affecting the look of the spectrograms | Implemented; native or specific regression pending | P1 | 6/10 | PR #21 generic duration handling and PR #33 tagged WAV/AIFF/FLAC sample and duration invariance verified for synthetic cases. Original metadata variant untested. | N/A - report |

### MikeWang000000/spek-X

| Source | Type | Original Reporter / PR Author | Title | Family / Disposition | Priority | Phase | SpekSlice Evidence / Resolution | Source Commit |
|---|---|---|---|---|---|---|---|---|
| [X9](https://github.com/MikeWang000000/spek-X/issues/9) | Issue | Barough | [Req] Option to auto-save Spectrum analyser image | Batch PNG | P2 | 11 | Pending review | N/A - report |
| [X12](https://github.com/MikeWang000000/spek-X/issues/12) | Issue | marillat | Rename binary and data files to spek-x ? | Pending assessment | P3 | TBD | Pending review | N/A - report |
| [X20](https://github.com/MikeWang000000/spek-X/issues/20) | Issue | megapro17 | almost two times slower than original | Targeted reproduction or benchmark needed | P1 | 6-7 / 12 | Phase 2 isolated double-precision FFT approximately 1.92-2.06x slower than inherited float kernel. PR #36 actual 30 s WAV/FLAC/MP3 exports median 0.4448-0.8356 s across both hosted runs; historical equivalent workload and M5 comparison remain unverified. | N/A - report |
| [X22](https://github.com/MikeWang000000/spek-X/issues/22) | Issue | FabianLoRs | Edit: [req] Ubuntu and Appimage | Pending assessment | P3 | TBD | Pending review | N/A - report |
| [X25](https://github.com/MikeWang000000/spek-X/issues/25) | Issue | ghost | Auto-create an entire folder | Batch PNG | P2 | 11 | Pending review | N/A - report |
| [X30](https://github.com/MikeWang000000/spek-X/issues/30) | Issue | EriksR1 | Opening multiple audio files overwrites one of them to an image | Implemented; native or specific regression pending | P0 (gate) | 6 | PR #12 exclusive PNG writer and actual app tests reject audio/occupied destinations and preserve bytes/links; GUI collision retry pending. | N/A - report |
| [X31](https://github.com/MikeWang000000/spek-X/issues/31) | Issue | lgafcg | [Req] Option for logarithmic frequency scale | Frequency Range and Log Scale | P2 | 8 | Pending review | N/A - report |
| [X32](https://github.com/MikeWang000000/spek-X/issues/32) | Issue | r5to | [Req] Close by Esc | Escape Close | P2 | 7 | Pending review | N/A - report |
| [X33](https://github.com/MikeWang000000/spek-X/issues/33) | Issue | tkp206093 | Can't remember window position and size | Window Geometry | P2 | 7 | Pending review | N/A - report |
| [X34](https://github.com/MikeWang000000/spek-X/issues/34) | Issue | arpw3 | Settings of preferences -file? Default palette | Palette and Preferences | P2 | 7-8 | Pending review | N/A - report |
| [X37](https://github.com/MikeWang000000/spek-X/issues/37) | Issue | Adamillo | [Feature Request] Add support for xHE-AAC | Codec Support | P2 | 6-12 | Pending review | N/A - report |
| [X38](https://github.com/MikeWang000000/spek-X/pull/38) | PR | sgn | build: Get rid of intltool | Build / packaging / translation review | P2 | 7 | Pending review | PR head `551efe487ce1caec84046fa2cec635d3781a1c79`; patch attribution pending |
| [X39](https://github.com/MikeWang000000/spek-X/pull/39) | PR | Carlos-Juann | feat(win): add Explorer right-click menu entry to analyze a file with… | Pending assessment | P3 | TBD | Pending review | PR head `f4a553549fdfea47471154e1dccff59c21d2f4c7`; patch attribution pending |
| [X40](https://github.com/MikeWang000000/spek-X/issues/40) | Issue | jota726 | Spek x release | Pending assessment | P3 | TBD | Pending review | N/A - report |


## Phase 7D Evidence Review - 5 December 2026

Reviewed against main `10b6c11d2f25b833168f4ee3f887f587e8577063` (PR #31; both actual CI logs and post-merge workflow passed, 1,571 assertions on the PR, standalone and bundled export smoke tests). Native evidence is from earlier Phase 6G and 7B M5 builds and the supplied Phase 7B screenshots, not a native test of the latest menu changes. This is a scoped evidence update, not a fresh upstream census, not an upstream closure, and not a claim every original file has been reproduced.

| Evidence Disposition | Updated Records | Originally Explicit Bug Candidates |
|---|---:|---:|
| Verified on current Mac target | 9 | 1 |
| Implemented; native or specific regression pending | 18 | 4 |
| Outside current Mac target; retain for compatibility | 15 | 8 |
| Targeted reproduction or benchmark needed | 16 | 16 |
| Portable release gate; not resolved | 4 | 4 |
| **Total** | **62** | **33** |

The historical snapshot below counted 36 preliminary bug/compatibility candidates; the actual register contains 33 rows explicitly labelled Bug candidate - investigate before this review. Special rows (source protection and duration/metadata) were tracked separately. Keep historical counts distinct from current evidence dispositions. Unchanged rows retain their earlier dispositions and attribution.

### Next Targeted Tests

| Test Family | Reports | Evidence Needed |
|---|---|---|
| Metadata and duration | S49, S121, S137, A17 | Same samples with and without tags/cover art; decoded count and spectral comparison |
| Codec and bit depth | S154, S192, S234, S246, S295, S303 | Opus, DSF, 32-bit FLAC and lossy WavPack, APE variants; supported decode versus accurate output |
| Initial samples | S92 | Known impulse/tone with codec priming, padding and decoded-reference comparison |
| File paths and input | S46, S221, S235, S261 | Unicode, spaces, missing files, external drive, safe disposable drag sources and failure recovery |
| Native UI | S45, S75, S95, S130, S239, S280, S298, S305, S328, S329, A2 | Existing Phase 7C GUI batch, especially Shift-U then U, long paths, Retina and Finder; no duplicate rebuild |
| Portable application | S274, S302, S316, S318, S324 | Actual minimum OS, standalone dependencies, quarantine/Gatekeeper and clean Mac tests |
| Performance | X20 | End-to-end timed decode/render at controlled width/FFT; do not confuse isolated FFT with app performance |


## Phase 7E Codec Evidence - 5 December 2026

PR #33 merged at `8de4df125c1ef3536dd0346e7cd6ce23797268d6` after both actual CI runs passed 1,783 assertions (212 added). The nine generated files passed sample-by-sample checks in both channels. These are scoped synthetic regressions, not reproduction of the original files or independent validation of FFmpeg's lossy decoder. Eight records updated above; Phase 7D tally is historical, not a current count. Phase 7F proposes actual MP3 artwork, DSF and 32-bit lossless/hybrid WavPack fixtures; do not mark them passed until CI evidence is available.

## Phase 7F Extended Codec Evidence - 5 December 2026

PR #34 merged at `7a11e4dfff0399a9e35b0d3387d660bccd1706cf` after both actual CI runs passed 1,917 assertions (134 added), including verified hybrid integer and float WavPack fixtures. The synthetic DSD64, MP3 artwork pair, lossless/hybrid 32-bit WavPack tests passed. This verifies decoder integration and sample handling for the tested variants, not bit-perfect integer output or every codec or GUI rendering case. Phase 7G adds actual executable path and failure/recovery tests, not yet verified. All historical snapshots retained.

## Phase 7G Path Evidence - 5 December 2026

PR #35 merged at `31bce6ceb63eb1c53c7ecc421836dc8ae5f1e265` after both actual logs passed 1,917 assertions and standalone/bundled path and export checks. Earlier symlink failure was a test-path comparison error; canonicalised paths and strengthened link identity checks passed. Phase 7H adds spectral integration comparisons and informational timings; no performance claims before results. All 179 original records retained.

## Phase 7I Final Alpha Bug Reassessment - 5 December 2026

PR #36 merged at `f123709fdb8a8d1e4754a7e17d0a9b88e3063844`. Both actual macOS ARM64 CI logs ([push](https://github.com/NixMcRetro/SpekSlice/actions/runs/47492501641/job/145588194693), [PR](https://github.com/NixMcRetro/SpekSlice/actions/runs/47492506300/job/145588209197)) passed 2,077 assertions, sixteen channel comparisons across eight codec fixtures (maximum difference 0.0000992 dB, tolerance 0.05 dB, floor -100 dBFS), six pipeline medians each, application benchmarks, standalone and bundled export/path checks, and local bundle signature/version. Shared production pipeline comparison is not independent codec/FFT certification or pixel-level GUI validation. Historical performance comparison X20 remains open.

All 179 unique source records, links, authors, titles, priority/phase fields, and attribution fields retained; seven evidence rows revised. Current dispositions: 8 synthetic passes (original unverified), 20 implemented with native/specific validation pending, 6 targeted reproduction/benchmark, 4 portable gates, 15 outside current Mac target, 9 verified current Mac target. Other classifications and historical tallies retained.

### Remaining Alpha Gates

- S110 (P0): automated source/collision safety passed; interactive collision retry and fixture hashes remain native acceptance gates.
- Consolidate native acceptance: S45/S75/S95/S130/S239/S261/S280/S298/S305/S328/S329/A2, including Retina, shortcuts, same-window recovery, Finder, preview and resize. S46 application-specific drag sources only with disposable files; S47 cooperative cancellation implemented but no explicit Stop button.
- S221 vague missing image, S303 original APE variant, and S342 original AddIcon environment require specific reproducers; existing tested variants are not evidence of universal resolution. X20 historical comparative timing is deferred pending equivalent build/workload, not an alpha speed threshold.
- S274/S302/S316/S318/S324: portable packaging, minimum OS, clean-Mac launch, and distribution trust remain open. Do not distribute local ad-hoc bundle as portable.
- No new reproducible production defect established in Phase 7H. Do not repeat completed synthetic investigations or close upstream reports. Keep feature requests and non-target platform cases in the register.

## Snapshot Triage

| Category | Source Records |
|---|---:|
| Covered or Partial | 17 |
| Bug Candidates | 36 |
| Feature Family Members | 72 |
| Other / Pending Assessment | 54 |
| **Total** | **179** |

The classification reflects preliminary handover triage. Some special-priority rows refine the initial categories without changing source counts. Spek-Xtra has no open items in this snapshot; its implementation candidates (zoom, cursor, palettes, recent files, metadata, log scale, PNG dimensions, queue, and comparison) remain implementation research, not invented issue records.
