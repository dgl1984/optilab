# OptiLab Core on macOS

The Mac development build includes Audio Unit, VST3 and CLAP for Apple Silicon and Intel Macs running macOS 12 or later. The installer is unsigned and hasn't been notarized. We haven't tested it in a Mac DAW or with VoiceOver yet.

[Download the Mac build](https://github.com/dgl1984/optilab/releases/tag/v2.0.0). The [Mac checks](https://github.com/dgl1984/optilab/actions/runs/53203652139) verified both architecture slices and tested the installed AU, VST3 and CLAP. The editor tests cover accessible names, control order, values and exact entry. The CLAP validator warned that the wrapper reported success on random state data. Core ignores data without a valid state header.

## Build

Install Xcode command-line tools, CMake 3.22+ and Python 3, then run `bash BUILD_MACOS.sh` from the source root. The entry point uses the pinned archive dependency fetcher, builds the universal bundles, runs CTest and verifies both executable slices with lipo. It stages the bundles and builds a development DMG/PKG in `build-macos/release`. Staging refuses an existing portable directory; move the old staging/release directories aside before rerunning. No installation happens automatically.

The Mac development installer contains AU, VST3 and CLAP only, not the separately validated JSFX companion. Signing defaults to ad hoc for bundles and an unsigned installer. Optional Developer ID and notarization settings are documented in `scripts/package_macos.py`. The default build produces a development disk image. After Mac host, accessibility and licensing acceptance, use `bash BUILD_MACOS.sh --release` to produce a publication-ready disk image; nothing is published automatically. The installer restarts the AudioComponentRegistrar process to refresh Audio Unit discovery.

## Install and use after a successful build

Open the generated disk image and run Install OptiLab Core.pkg, choosing the formats your host uses. The bundles go to `/Library/Audio/Plug-Ins/Components`, `/Library/Audio/Plug-Ins/VST3` and `/Library/Audio/Plug-Ins/CLAP`. Rescan the host. Use AU in Logic or GarageBand and VST3 or CLAP in compatible hosts. To uninstall, remove the installed bundle. Keep the previous version available during testing.

The shared editor retains Mode, Input Drive and Auto-Adapt, Tab traversal and Enter/F2 exact value entry. See [keyboard guidance](CLAP_ACCESSIBILITY.md). Actual VoiceOver announcements, focus, keyboard operation and project recall require verification in Mac hosts. See [validation checklist](MACOS_PORTING.md).

The Mac installer and build layout were adapted from Victor Tsaran's Tone Trace macOS port.
