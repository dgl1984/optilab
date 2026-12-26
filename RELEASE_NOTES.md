# OptiLab Core 2.0.0

Version 2.0 marks a substantial change in the way Core processes audio since 1.6. Some earlier regressions caused the processor to drift from my original idea of Auto-Adapt. Instead of gradually replacing one type of processing with another, 2.0 lets the stages work together as their authority increases.

## What's new

- **Stream polish:** a gentler starting point, restored adaptive bass, coordinated leveling, smoother introduction of multiband processing and peak rounding with Airwindows PurestDrive. Higher settings retain the more assertive broadcast sound.
- **Podcast / Talk Radio:** a reworked approach to leveling speech, controlling bass and restoring clarity. This mode now prioritizes the sound over the original minimum-latency design.
- **Smooth Limiter:** revised musical peak control and shared final delivery protection, from gentle limiting to more aggressive processing.
- **Across Core:** processing efficiency and stability work, plus an updated REAPER JSFX companion. Special thanks to [Gianluca Apollaro (@GianlucaApollaro)](https://github.com/GianlucaApollaro) for the extensive native performance optimization.

## Upgrading from 1.6

Core still has the same three controls: Mode, Input Drive and Auto-Adapt. Existing settings may recall correctly yet sound different, and processing latency can change. There is no single conversion between 1.6 and 2.0 settings. Keep the old version and project backups, and listen again before replacing a working setup. Maximum Auto-Adapt is intentionally aggressive, not a quality setting.

See the [user guide](docs/USER_GUIDE.md) for getting started and the [changelog](CHANGELOG.md) for details and acknowledgments. Check the published downloads for available formats.
