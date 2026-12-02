# OptiLab Core

I created Core because I was tired of the sound I kept hearing from a lot of default processing, especially on online streams: loud and controlled, but too often flatter, harsher, smaller, or simply less interesting than the material deserved.

Core is my answer to that. Instead of asking you to adjust each stage separately, it lets you work with the overall behavior of the processor. I also use it as a tool to learn, experiment, and teach—to explore what processing does to sound without requiring every individual decision to be made separately.

The processor coordinates the details. You still decide what sounds good.

If a program does more than say “Hello, world!” and/or looks well-designed visually, every line responsible for such elevated standards was coded by AI—but the design is mine. The user guide includes a fuller answer about the human and AI contributions to OptiLab.

OptiLab Core is a free, accessible broadcast and mastering processor from Lanes Audio. Choose a **Mode**, decide how hard to feed it with **Input Drive**, and turn **Auto-Adapt** until the result is where you want it. There is no magic percentage that is right for every recording.

[**Published downloads**](https://github.com/dgl1984/optilab/releases) · [**Read the user guide**](docs/USER_GUIDE.md)

## Version 1.7.0 — release review candidate

The 1.7 native engine revises the final processing and the three mode recipes while keeping the familiar three-control interface. Stream develops toward stronger musical broadcast loudness, Podcast emphasizes automatic voice leveling and separated bands, and Smooth Limiter responds to input drive without automatic loudness makeup.

This is a development candidate, not a public 1.7 release. See the [current notes](RELEASE_NOTES.md), [change history](CHANGELOG.md), and [user guide](docs/USER_GUIDE.md).

## Formats

| Format | Platform and status |
|---|---|
| VST3 and CLAP | Windows 64-bit; native development build |
| Winamp-compatible DSP | Windows 32-bit; native development build |
| foobar2000 | Windows 32-bit and 64-bit; native development build |
| Audio Unit, VST3, CLAP | macOS universal candidate; 10 native tests passed, host/VoiceOver acceptance pending |
| JSFX | Included in the Windows review ZIP; numerical validation passed, post-port REAPER acceptance pending |

## Modes and controls

**Stream polish** is the default. Use it when you want a bigger, more controlled sound across mixed content such as music, games, speech, streams and radio. At 0% Auto-Adapt it already has a useful processing sound; higher settings explore more intense voicings. It starts Input Drive at 0 dB.

**Podcast / Talk Radio** is for a flatter, more consistent sound that helps very different voices and sources feel as though they belong in the same program. Its overall approach is similar in spirit to modern talk-station processing. It is designed around speech, but try it on other material too. It starts Input Drive at +3.5 dB.

**Smooth Limiter** is for already reasonably balanced material when you mainly want smooth loudness and peak control. It starts Input Drive at 0 dB and expects you to use Input Drive to decide how hard the material hits the limiter.

All three native modes now finish through the same reconstruction-aware delivery limiter. The modes still sound different because the processing before that limiter is different; the final limiter itself is deliberately shared.

Fresh instances start on **Stream polish**, with Input Drive at 0 dB and Auto-Adapt at 0%.

For practical guidance on the controls, the three voicings, and how Auto-Adapt changes each one, read the [user guide](docs/USER_GUIDE.md).

## Installation

- **VST3:** copy the complete `OptiLab Core.vst3` bundle to your VST3 folder and rescan.
- **CLAP:** copy `OptiLab Core.clap` to your CLAP folder and rescan. Read the [CLAP upgrade note](CHANGELOG.md#clap-upgrade-note) before replacing the 1.4 CLAP plugin.
- **Winamp-compatible hosts:** copy `dsp_optilab_core.dll` to the host's DSP plugin folder. The classic DSP interface expects integer PCM, not 32-bit floating-point samples.
- **foobar2000:** install `foo_optilab_core-1.7.0.fb2k-component` through **Preferences > Components**. The installer selects the appropriate architecture; do not copy the archive or a loose DLL into `user-components`.

- **JSFX:** the included source ports the approved native engine and preserves existing slider/session meanings. See [JSFX notes and validation](docs/JSFX.md) before testing this unpublished candidate.

## First use

1. Insert Core on a stereo track or bus and start with **Stream polish**.
2. Begin at 0 dB **Input Drive** and 0% **Auto-Adapt** while checking your source level.
3. Raise Auto-Adapt gradually and compare at a similar listening level.
4. Try Podcast / Talk Radio for consistent speech, or Smooth Limiter for material
   that mainly needs peak control. Each mode has its own fresh Input Drive default.

The [user guide](docs/USER_GUIDE.md) walks from installation and finding your way around to the controls, each Mode, and what to listen for.
Back up important projects and read the [CLAP upgrade note](CHANGELOG.md#clap-upgrade-note)
before replacing an older installation.

## Accessibility

The shared JUCE AU, VST3 and CLAP editor provides named controls, keyboard operation, visible focus, and exact value entry. Generic host parameter access remains available. See [keyboard and accessibility guidance](docs/CLAP_ACCESSIBILITY.md).

Winamp-compatible hosts and foobar2000 use native Windows settings dialogs.

## Build from source

See [Windows build instructions](docs/BUILDING.md) and [macOS build instructions](docs/MACOS.md). Run `BUILD_WINDOWS.bat` to build the new native Windows engine and stage verified native artifacts in `dist-native`. Run `bash BUILD_MACOS.sh` on a Mac to attempt the universal native build. Neither installs anything automatically. The current JSFX candidate passed thorough numerical validation; post-port host and realtime performance acceptance remain pending. Native and companion publication may be approved separately. See [TESTING.md](TESTING.md) for the public verification contract and the [release procedure](RELEASING.md) for validation and publication requirements.

## License and contact

See [LICENSE](LICENSE), [NOTICE](NOTICE), and [third-party notices](Licenses/THIRD_PARTY_NOTICES.txt). Dependency licenses remain unchanged.

Donations: https://paypal.me/dgl1984
Contact: info@lanesaudio.com

The combined Windows review ZIP includes JSFX for local REAPER testing; native-only development staging remains unchanged.
