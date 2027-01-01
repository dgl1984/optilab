# OptiLab Core 2.0.0

OptiLab Core is a free, accessible broadcast and mastering processor from Lanes Audio. Choose a **Mode**, decide how hard to feed it with **Input Drive**, and turn **Auto-Adapt** until the result is where you want it. There is no magic percentage that is right for every recording.

[**Download OptiLab Core 2.0.0 for Windows**](https://github.com/dgl1984/optilab/releases/download/v2.0.0/OptiLab-Core-2.0.0-Windows.zip) | [**Download the Mac development build**](https://github.com/dgl1984/optilab/releases/download/v2.0.0/OptiLab-Core-2.0.0-macOS-Universal-Development.dmg) | [User guide](docs/USER_GUIDE.md) | [All releases](https://github.com/dgl1984/optilab/releases)

## Available formats

The Windows ZIP includes 64-bit VST3 and CLAP, 32-bit Winamp DSP, and one foobar2000 component for both 32-bit and 64-bit hosts.

The Mac development build includes Audio Unit, VST3 and CLAP for Apple Silicon and Intel Macs running macOS 12 or later. The installer is unsigned and hasn't been notarized. We haven't tested it in a Mac DAW or with VoiceOver yet.

The REAPER JSFX is included in the source package and awaits separate release validation.

## Upgrading from 1.6

Core has been extensively reworked since 1.6. Auto-Adapt coordinates the processing stages as their authority increases. The three controls are familiar, but the same values can produce a different sound and latency, especially in Podcast / Talk Radio.

Back up your projects and presets, keep the previous version available, and review the sound and monitoring delay before upgrading. See the [release notes](RELEASE_NOTES.md) and [changelog](CHANGELOG.md).

## Why I created Core

I created Core because I was tired of the sound I kept hearing from a lot of default processing, especially on online streams: loud and controlled, but too often flatter, harsher, smaller, or simply less interesting than the material deserved.

Core is my answer to that. Instead of asking you to adjust each stage separately, it lets you work with the overall behavior of the processor. I also use it as a tool to learn, experiment, and teach—to explore what processing does to sound without requiring every individual decision to be made separately.

The processor coordinates the details. You still decide what sounds good.

If a program does more than say “Hello, world!” and/or looks well-designed visually, every line responsible for such elevated standards was coded by AI—but the design is mine. The user guide includes a fuller answer about the human and AI contributions to OptiLab.

## Modes and controls

**Stream polish** is the default. Use it when you want a bigger, more controlled sound across mixed content such as music, games, speech, streams and radio. At 0% Auto-Adapt it already has a useful processing sound; higher settings explore more intense voicings. It starts Input Drive at 0 dB.

**Podcast / Talk Radio** is for a flatter, more consistent sound that helps very different voices and sources feel as though they belong in the same program. Its overall approach is similar in spirit to modern talk-station processing. It is designed around speech, but try it on other material too. It starts Input Drive at +3.5 dB.

**Smooth Limiter** is for already reasonably balanced material when you mainly want smooth loudness and peak control. It starts Input Drive at 0 dB and expects you to use Input Drive to decide how hard the material hits the limiter.

All three modes share final peak protection, but differ in how they shape and control audio before it.

Fresh instances start on **Stream polish**, with Input Drive at 0 dB and Auto-Adapt at 0%.

For practical guidance on the controls, the three voicings, and how Auto-Adapt changes each one, read the [user guide](docs/USER_GUIDE.md).

## Installation

- **VST3:** copy the complete `OptiLab Core.vst3` bundle to your VST3 folder and rescan.
- **CLAP:** copy `OptiLab Core.clap` to your CLAP folder and rescan. Read the [CLAP upgrade note](CHANGELOG.md#clap-upgrade-note) before replacing the 1.4 CLAP plugin.
- **Winamp-compatible hosts:** copy `dsp_optilab_core.dll` to the host's DSP plugin folder. The classic DSP interface expects integer PCM, not 32-bit floating-point samples.
- **foobar2000:** install `foo_optilab_core-2.0.0.fb2k-component` through **Preferences > Components**. The installer selects the appropriate architecture; do not copy the archive or a loose DLL into `user-components`.
- **JSFX (source package only):** the companion retains existing slider/session meanings, not the exact 1.6 sound. See [JSFX notes and validation](docs/JSFX.md) for installation and compatibility details.

## First use

1. Insert Core on a track or bus and start with **Stream polish**.
2. Begin at 0 dB **Input Drive** and 0% **Auto-Adapt** while checking your source level.
3. Raise Auto-Adapt gradually and compare at a similar listening level.
4. Try Podcast / Talk Radio for consistent speech, or Smooth Limiter for material
   that mainly needs peak control. Each mode has its own fresh Input Drive default.

## Accessibility

The shared AU, VST3 and CLAP editor provides named controls, keyboard operation, visible focus, and exact value entry. Generic host parameter access remains available. See [keyboard and accessibility guidance](docs/CLAP_ACCESSIBILITY.md).

Winamp-compatible hosts and foobar2000 use native Windows settings dialogs.

## Build from source

[Download the curated source package](https://github.com/dgl1984/optilab/releases/download/v2.0.0/OptiLab-Core-2.0.0-Source.zip) for the source, build scripts, tests and checksum manifest. GitHub also generates ZIP and tar.gz snapshots of the tagged repository. These include the GitHub Actions workflows, which the curated package omits.

See [Windows build instructions](docs/BUILDING.md) and [macOS build instructions](docs/MACOS.md). Run `BUILD_WINDOWS.bat` to build the Windows native formats and stage verified native artifacts in `dist-native`. Run `bash BUILD_MACOS.sh` on a Mac to build the universal native formats. Neither installs anything automatically. The JSFX companion has a separate numerical and host validation procedure. Native Windows, Mac and companion downloads may be made available separately. See [TESTING.md](TESTING.md) for the public verification contract and the [release procedure](RELEASING.md) for validation and publication requirements.

## License and contact

See [LICENSE](LICENSE), [NOTICE](NOTICE), and [third-party notices](Licenses/THIRD_PARTY_NOTICES.txt). Dependency licenses remain unchanged.

Donations: https://paypal.me/dgl1984
Contact: info@lanesaudio.com

