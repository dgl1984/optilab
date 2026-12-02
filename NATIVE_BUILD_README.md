# OptiLab Core 1.7 native development build

Run BUILD_WINDOWS.bat from the source root. It reuses the x64 and x86 build trees, uses the same native engine in both, builds VST3, CLAP, Winamp and both foobar2000 architectures, and runs native tests. Run `BUILD_WINDOWS.bat -Clean` for a clean build. Close hosts that may lock plugin files first.

After successful tests, dist-native contains the plugins, documentation and checksums. The foobar2000 component contains `foo_optilab_core.dll` (x86) and `x64/foo_optilab_core.dll` (x64), with explicit ZIP entry names and architecture and content verification. Nothing installs automatically. Do not use dist or partially built binaries. JSFX is excluded from native-only staging pending post-port host acceptance and release approval. For a direct CMake build, use a fresh build directory.

On macOS, run bash BUILD_MACOS.sh for the universal AU/VST3/CLAP development build. See docs/MACOS.md; macOS execution and host validation are pending.

Before unattended use, keep a known-good plugin and back up settings. Test the actual host, uninterrupted audio, levels, CPU, and all controls. See docs/USER_GUIDE.md for use and docs/CLAP_ACCESSIBILITY.md for keyboard behavior.
