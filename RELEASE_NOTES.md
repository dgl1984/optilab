# OptiLab Core 1.7.0

While I've been pleased with what previous versions of Core were capable of, some regressions that escaped my attention caused the processor to gradually stray from my original design.

One particularly significant mistake on my part resulted in adaptive bass restoration gradually being reduced as other forms of processing were introduced. Auto-Adapt was never intended to be a crossfade between one type of processing and another, but rather a way of progressively introducing more processing, with each stage working in conjunction with the others.

Version 1.7 returns to that philosophy while building upon many of the improvements introduced along the way.

## What's new

- **Stream polish:** improved automatic leveling, restored adaptive bass processing and better handling of bright or harsh recordings. Cleaner sustained vocals and speech at higher processing intensities, while preserving percussion impact.
- **Podcast / Talk Radio:** formerly known as Podcast Leveler, with improved leveling of speakers and recordings with widely varying volumes. A fuller, warmer sound at higher Auto-Adapt settings, with improved clarity and presence that adapts to the incoming audio.
- **Smooth Limiter:** improved peak control while preserving musical detail and dynamics, better handling of demanding bass and percussion, and a wider range from gentle mastering to more aggressive processing.
- **General improvements:** cleaner results when Core is driven hard, processing efficiency and stability improvements, and an updated REAPER JSFX version with the processing improvements introduced in 1.7.

The familiar three controls remain. See the [changelog](CHANGELOG.md) for the full notes and acknowledgments, and the [user guide](docs/USER_GUIDE.md) for more about using Core. Check the published downloads for available formats; technical compatibility and validation details are in the [testing documentation](TESTING.md) and [release procedure](RELEASING.md).
