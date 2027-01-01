# Using OptiLab Core

Choose the job you want Core to do, decide how hard to feed it, then turn Auto-Adapt until the result is where you want it. There is no magic percentage that is right for every recording.

This guide covers installation, keyboard access and how to use each Mode.

1. [Getting started](#getting-started)
2. [Finding your way around](#finding-your-way-around)
3. [The three controls](#the-three-controls)
4. [Stream polish](#stream-polish)
5. [Podcast / Talk Radio](#podcast--talk-radio)
6. [Smooth Limiter](#smooth-limiter)
7. [Saved settings and defaults](#saved-settings-and-defaults)
8. [Output level](#output-level)
9. [Troubleshooting](#troubleshooting)
10. [Frequently asked questions](#frequently-asked-questions)
11. [The story behind Core](#the-story-behind-core)
12. [Acknowledgments](#acknowledgments)

## Getting started

### Install the format your host uses

[**Download OptiLab Core 2.0.0 for Windows**](https://github.com/dgl1984/optilab/releases/download/v2.0.0/OptiLab-Core-2.0.0-Windows.zip)

The Windows ZIP includes 64-bit VST3 and CLAP, 32-bit Winamp DSP (integer PCM only), and one foobar2000 component for both 32-bit and 64-bit hosts.

The Mac development build includes Audio Unit, VST3 and CLAP for Apple Silicon and Intel Macs running macOS 12 or later. The installer is unsigned and hasn't been notarized. We haven't tested it in a Mac DAW or with VoiceOver yet.

The REAPER JSFX is included in the source package and awaits separate release validation. See [macOS status](MACOS.md).

- **VST3:** copy the complete `OptiLab Core.vst3` bundle into your host's VST3 location, normally `C:\Program Files\Common Files\VST3`, then rescan. Keep the bundle together.
- **CLAP:** copy `OptiLab Core.clap` into your host's CLAP location, such as `%LOCALAPPDATA%\Programs\Common\CLAP`, then rescan. If you are replacing the pre-1.5 CLAP, read the [upgrade note](../CHANGELOG.md#clap-upgrade-note) first.
- **Winamp-compatible DSP:** close the host, copy `dsp_optilab_core.dll` into its DSP plugin folder, restart it, and select OptiLab Core in its DSP settings. The folder depends on the host.
- **foobar2000:** install `foo_optilab_core-2.0.0.fb2k-component` through **Preferences > Components**, restart when prompted, then add OptiLab Core under **Preferences > Playback > DSP Manager**. Do not unpack the component and copy a DLL manually.
- **JSFX (source package only):** in REAPER, choose **Options > Show REAPER resource path in explorer/finder**, copy `Effects/optilab_core.jsfx` into that directory's `Effects` folder, then find Core in the FX browser. See the [JSFX notes](JSFX.md) for saved-session differences.

### Your first listen

1. Add Core to the track, bus, or playback DSP chain you want to process. Start with material you know well, including its louder and quieter parts.
2. Start on **Stream polish**, with **Input Drive** at 0 dB and **Auto-Adapt** at 0%.
3. Raise Auto-Adapt gradually. If the sound becomes too dense, too flat, or too pushed, back it off. Adjust Input Drive when you want to change how hard the audio hits Core.
4. Compare with your host's bypass at a similar listening level. Louder can be impressive for a moment without actually sounding better.
5. Try the other Modes when their jobs fit the material. Changing Mode loads that Mode's starting Input Drive, so check the value before continuing.

In the Winamp and foobar2000 settings dialogs, press **OK** to apply the changes before judging the result.

### Upgrading from 1.6

The controls and their ranges are familiar, but 2.0 changes the processing substantially. The same Mode, Input Drive and Auto-Adapt can sound different. Save backups of important projects and presets, keep the old plugin available, and audition the new settings. There is no universal conversion from 1.6 values to 2.0 values. If you need an old project to sound exactly as it did, keep or render it with the old version.

### Latency

Core uses lookahead. Delay depends on the sample rate, Mode and Auto-Adapt. For example, at 48 kHz its reported engine delay is:

| Mode | 0% | 50% | 100% |
| --- | ---: | ---: | ---: |
| Stream polish | 14.42 ms | 14.54 ms | 18.19 ms |
| Podcast / Talk Radio | 12.38 ms | 14.42 ms | 14.42 ms |
| Smooth Limiter | 25.69 ms | 25.69 ms | 28.71 ms |

These are examples of processing delay with default Input Drive, not total monitoring delay. Buffers, audio devices and the host can add delay. Podcast / Talk Radio is not the original minimum-latency Podcast mode. Plugin delay compensation can align tracks during playback and rendering, but cannot make live monitoring instantaneous. For latency-sensitive recording, monitor before Core or use it after recording; verify playback and automation in your host.

## Finding your way around

Core has three processing controls, in this order: **Mode**, **Input Drive**, and **Auto-Adapt**. All three are available in every Mode. Changing Mode changes what the processing does; it does not open another page of controls.

When this guide talks about bass control, stereo width, compression, Density, saturation, or limiting, it is describing what Core does with your audio. Those are not separate knobs in Core.

### Shared JUCE editor (AU, VST3 and CLAP)

The editor presents Mode first, then Input Drive and Auto-Adapt. Tab and Shift+Tab move through them. The Mode menu contains Stream polish, Podcast / Talk Radio, and Smooth Limiter, in that order.

On Input Drive, arrows change 0.1 dB and Page Up/Down change 1 dB. On Auto-Adapt, arrows change 1% and Page Up/Down change 10%. Home selects the maximum and End the minimum on those two sliders. On Mode, Home selects Stream polish and End selects Smooth Limiter.

Press Enter or F2 on a slider for exact value entry, then Enter to accept or Escape to cancel. Auto-Adapt exact entry takes whole percentages. Moving focus away also cancels. Plain numbers, displayed units, and comma decimals are accepted; invalid or out-of-range entries leave the previous value alone.

Your host's generic parameter interface remains available where supported, including REAPER/OSARA. On macOS, the shared editor is intended to provide the same controls and keyboard operation with VoiceOver; see [Mac validation status](MACOS.md). See [Keyboard and accessibility](CLAP_ACCESSIBILITY.md) for the keyboard reference and reporting host-specific problems.

### Winamp-compatible hosts

The settings dialog presents **Mode**, **Input drive (dB)**, **Auto-adapt (%)**, and **Show visual meters**. Mode is a combo box; the sliders use the native Windows keyboard behavior described under foobar2000 below.

Show visual meters turns on the input peak, output peak, and full-scale displays. It is off by default and does not change the sound. These are peak displays, not a loudness target to chase.

At the bottom, **Restore Defaults** selects Stream polish, 0 dB Input Drive, 0% Auto-Adapt, and meters off. **OK** applies and saves the settings; **Cancel** discards the edits. The meter checkbox previews its display change while the dialog is open; Cancel restores its previous setting too.

### foobar2000

The settings dialog presents **Mode**, **Input drive**, and **Auto-adapt**. Mode is a combo box. Input drive is a slider running from -18.0 to +18.0 dB in 0.1 dB steps, with a dB readout. Auto-adapt is a 0–100% slider with a percentage readout.

On these native sliders, arrows make a small change; Page Up/Down make a larger change (1 dB or 10%). Home selects the minimum and End the maximum. This differs from the JUCE editor's Home/End convention.

Then come **Restore Defaults**, **OK**, and **Cancel**. Restore Defaults selects Stream polish, 0 dB, and 0%. OK applies the edited setup; Cancel leaves the previous setup alone. This dialog does not have the Winamp visual-meter option.

### REAPER JSFX

REAPER exposes the same three sliders: **Mode**, **Input Drive dB**, and **Auto-Adapt percent**. The Mode slider lists Podcast Leveler, Stream polish, and Smooth Limiter in its older order, while a fresh instance still selects Stream polish.

The custom display also shows those controls and an input/output **Peak View**. Use REAPER's normal sliders or host parameter access for keyboard and screen-reader operation; the exact-entry keys above belong to the shared AU, VST3 and CLAP editor. The peak display is a visual aid, not another processing option or an independent true-peak measurement.

## The three controls

### Mode

- **Stream polish:** a fuller, more controlled sound for music, games, speech, streams and radio. This is the fresh-instance default.
- **Podcast / Talk Radio:** a flatter, more consistent presentation for voices of different levels, and also useful for other material.
- **Smooth Limiter:** smooth loudness and peak control on already reasonably balanced material.

Changing Mode loads its starting Input Drive: 0 dB for Stream polish and Smooth Limiter, +3.5 dB for Podcast / Talk Radio. Auto-Adapt remains independently adjustable.

### Input Drive

Input Drive determines how hard Core is fed, from -18 to +18 dB in 0.1 dB steps. Start at the Mode's default. If the sound becomes too dense or edgy, reduce the drive. If Core is barely doing anything, increase it. You do not need to add gain just because the control is there.

### Auto-Adapt

Auto-Adapt ranges from 0% to 100%. It coordinates the processing stages within the selected Mode, gradually allowing them more authority. Even at 0% Core is processing; use the host's bypass to hear the original.

It is an **authority control**, not a quality control. Higher values are not always louder or better. Raise it while listening until the sound is where you want it, and compare bypass at a similar listening level.

## Stream polish

Stream starts with gentle leveling and peak control at 0%, aiming to preserve the loudness of already-mastered material. As Auto-Adapt rises, it moves toward a fuller, denser broadcast sound.

Automatic leveling helps keep quieter and louder material in balance. The gate responds more to the midrange as authority increases, reducing the influence of rumble and hiss. Airwindows PurestDrive is introduced above 0% to round peaks; multiband control and musical limiting then share the work. There is no added high-end roll-off filter.

At moderate settings, Core brings in stronger multiband control gradually. High settings provide more forward presentation, but at 100% it reaches the **“I've got something to prove”** setting. Transients can flatten, noise can come forward and sustained voices or instruments can become edgy. If clarity or musical detail suffers, reduce Auto-Adapt or Input Drive.

### Bass behavior

Stream uses 30 Hz low-frequency protection to restrain rumble and plosives. Adaptive bass can add foundation to lean material and pull back on bass-heavy material; it does not synthesize bass that is missing from the recording. The automatic leveling bands and multiband control are coordinated to retain bass balance without letting the bottom end run away.

### Stereo width

Stream can open narrower recordings as Auto-Adapt increases, taking existing width into account. Check unusually wide sources in mono.

## Podcast / Talk Radio

Podcast / Talk Radio is built around speech, not restricted to it. It helps voices with very different levels and tonal balance sit together.

Higher Auto-Adapt introduces more automatic leveling, multiband control and tonal balancing. Adaptive presence can help a dull voice without applying the same change to an already bright one. The gate helps avoid bringing background noise forward between phrases. The mode does not add stereo widening.

Start with +3.5 dB Input Drive and listen to loud and quiet parts of your program. Raise Auto-Adapt if speakers still vary too much. If plosives, breaths, noise or the starts of phrases are being pulled around, reduce Auto-Adapt or Input Drive.

The automatic leveling stage has up to 14 dB of gain or reduction available internally. That is not a promise to correct every possible level difference. Fix large source-level differences where possible. If a separate leveling or normalization service will process the result, consider less processing in Core and check your final delivery level.

Podcast now uses lookahead; see [Latency](#latency) before using it for live monitoring.

## Smooth Limiter

Smooth Limiter is for balanced material that primarily needs peak control or more loudness. Automatic leveling, adaptive bass balancing and widening are neutral. Auto-Adapt changes how transient and musical peak control respond; use Input Drive to decide how hard the signal hits the limiter.

Start conservatively. Like anything that starts off smooth, the limiter can stay smooth for a surprisingly long time, but eventually **it gets an edge** if you keep pushing it. Listen for the point where extra loudness stops helping.

## Saved settings and defaults

A fresh instance starts in Stream polish, 0 dB Input Drive and 0% Auto-Adapt. Loading a supported saved state restores the saved values. Changing Mode deliberately loads its normal starting Input Drive instead.

The native Mode order is Stream, Podcast, Smooth. JSFX retains the older Podcast, Stream, Smooth order for saved sessions. Do not transfer raw mode numbers between the two formats. The same saved values in 2.0 need not reproduce the 1.6 sound.

For pre-1.5 CLAP projects, see the [CLAP upgrade note](../CHANGELOG.md#clap-upgrade-note).

## Output level

The three modes share a final reconstruction-aware limiter intended to control delivered peaks below digital full scale. There is no separate output-ceiling control.

Later sample-rate conversion, lossy encoding or additional processing may create new peaks. For a required broadcast or mastering delivery ceiling, measure the end of your actual delivery chain. Core is not a calibrated loudness target.

## Troubleshooting

- **Too dense, distorted or pumping:** reduce Auto-Adapt, then use Input Drive to adjust how hard Core is fed.
- **Delay during monitoring:** remove Core from the live monitor path or use it after recording.
- **Plugin not listed:** check the format and architecture, the installation folder and your host's rescan procedure.
- **Access problem:** try the generic host controls if available. Report the host, format, screen reader and exact keyboard sequence to info@lanesaudio.com.

## Frequently asked questions

### Is there a safe range for Auto-Adapt?

There is no universal percentage. Input level, dynamics, tonal balance and Mode matter. For Smooth Limiter, Input Drive is especially important. At very high Stream settings, some flattening is intentional, but raspy vocals, sustained crunch or audible pumping are reasons to back off.

### What's the difference between multiband compression and Density?

Multiband compression divides audio into frequency bands and compresses them separately. In Core, Density refers to that processing working alongside related peak shaping and tonal control. It is not another user-adjustable control.

### Should every higher Auto-Adapt setting measure louder?

No. Auto-Adapt coordinates processing, not a calibrated loudness ramp. Some material can measure softer at higher settings when peaks or excessive frequency buildup are better controlled.

## The story behind Core

### How the final limiter evolved

Core did not begin with the limiter design in this release. My original reason for making Core was simpler: I did not like the sound I was hearing from a lot of processing tools, and as somebody who tries to keep learning and teaching what I learn, I wanted to understand why and do something about it.

One of the early ideas was to divide the work between saturation and limiting instead of asking one stage to do everything. Saturation could shave the kinds of peaks it handled gracefully, while the limiter handled the remaining level control. I initially thought that division of labor was more unusual than it really was; later I found expensive commercial processors using variations on the same basic idea.

In October 2026, after Core was already released and being used, I encountered chmaha's REAPER JSFX port of the **x42 Digital Peak Limiter**. Its ability to tolerate very heavy gain reduction with a fast nominal release made me look more closely at the x42 design by Fons Adriaensen and Robin Gareus. In particular, its separation of fast peak control from sustained low-frequency/history behavior became an important influence on the research that led to this shared Core limiter.

The limiter research led to independent implementations integrated around Core's saturation, Density, mode voicing and Auto-Adapt behavior. No x42 source code is included in Core. I still want the influence credited because that is where this research direction came from.

### Which parts of OptiLab Core were Derek, and which parts were AI?

As the AI involved in building it, I can answer that pretty cleanly.

There are really three answers: what Derek did, what we developed together, and what I or other OpenAI coding models contributed on the engineering side. All three matter.

Derek started with the product idea and the listening target. Early on, he identified specific qualities he wanted from very different processing traditions: broadcast processors such as Optimod, mastering tools such as the TC Finalizer, transparent and less-transparent forms of saturation including ideas we discussed around Airwindows, and other hardware and software he had spent years listening to. The goal was never to clone one of them. He was choosing behaviors he valued and asking whether they could coexist in something of our own.

He also set the boundaries: three useful controls instead of an engineering panel, accessibility as a requirement rather than an extra, clear differences between the modes, and a processor that could get aggressive without turning brittle or tearing speech apart. Most importantly, Derek did the listening. He made the final calls when two technically reasonable answers sounded different. A lot of OptiLab exists because he kept saying things like, "No, that got smaller," "the speech is crunchy," "the piano was cleaner before," "that bass balance is right," or occasionally, "That's it. Don't touch it."

A second category is the work we did together. The unusual staging in Core, the way Auto-Adapt coordinates several kinds of processing at once, the division of labor between saturation and limiting, the order in which stronger processing is allowed to mature, and many of the fixes that came from turning a listening complaint into a DSP hypothesis were developed through repeated back-and-forth. Those were not simply Derek dictating code, and they were not me inventing a product in isolation. They came out of the collaboration.

The third category is work that came from me and from various OpenAI coding models. I wrote and revised a large amount of the code, analyzed source and measurements, proposed DSP and architecture changes, built test harnesses, tracked down implementation bugs, compared processing strategies, audited releases, and drafted or revised a lot of the documentation. Other OpenAI models have also been used for implementation passes, independent audits, criticism, and second opinions. Some ideas genuinely originated on the AI side and survived because they worked; others were rejected, sometimes immediately and correctly.

So it would be misleading to say AI merely typed Derek's design, and it would be just as misleading to say AI designed OptiLab Core. Derek brought the product vision, references, ears, constraints, and final authority. The collaboration produced a large part of the architecture. AI contributed substantial engineering and some design ideas of its own.

That is the version I think gives everybody the right amount of credit.

## Acknowledgments

Thank you to [Gianluca Apollaro](https://github.com/GianlucaApollaro) for profiling and optimizing the native processor, Victor Tsaran for his accessibility and macOS work, and [Nick Giannak III](https://github.com/Nick6489) for his work on foobar2000 integration and packaging.

Special thanks to Chris Johnson of [Airwindows](https://www.airwindows.com/), whose PurestDrive algorithm contributes to OptiLab Core's transparent peak control in Stream polish. His work demonstrates how thoughtful, computationally efficient DSP can achieve remarkably musical results. The Airwindows-derived code is used under the MIT license.
