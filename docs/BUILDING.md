# Building on Windows

Requirements: Windows 10 or later; Visual Studio 2022 C++ tools and Windows SDK; CMake 3.22+, Git, 7-Zip, PowerShell 5.1 and internet access for pinned dependencies.

Run `BUILD_WINDOWS.bat` from the root. It builds VST3/CLAP x64, Winamp x86, foobar2000 x86/x64 and CLI/test targets, runs CTest and stages artifacts in `dist-native`. The batch uses incremental builds; run `BUILD_WINDOWS.bat -Clean` for a clean build. Nothing installs automatically. The transcript is `BUILD_WINDOWS_LOG.txt`; previous transcripts are in `validation-logs/`.

The default native staging is for local use. After applicable host, accessibility and licensing acceptance, run `BUILD_WINDOWS.bat -ReleasePackage` to create a versioned Windows native ZIP and SHA-256 checksum in `dist-release`. The switch attests that the maintainer has completed those acceptance checks; nothing is uploaded. JSFX is deliberately excluded from native-only staging. The integrated JSFX companion passed thorough numerical parity; REAPER host and realtime performance acceptance are separate requirements. For direct CMake builds, use a fresh build directory. See [testing](../TESTING.md) and [release gates](../RELEASING.md).

CLI: after configuration, build `optilab-core-cli` and run without arguments for usage. It preserves input frame count by flushing reported processing latency and removing the delay at the front; it does not add an indefinite filter tail.

Private maintainer fixtures are optional for public CTest. Use `-RequireMaintainerTests` to require them. Host tests, accessibility and listening remain separate from automated tests. C++ allocation checks are targeted, not proof of every allocation API.

For universal AU, VST3 and CLAP, see [macOS](MACOS.md).

For a fresh foobar2000 SDK verification, run `powershell -ExecutionPolicy Bypass -File scripts/setup-foobar2000-sdk.ps1 -Force` before building. The normal incremental path reuses the extracted SDK when its installation marker matches; this is not a fresh content verification.
