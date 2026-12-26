# Releasing OptiLab Core

Version 2.0.0 builds on the December 14, 2026 listening candidate, with subsequent native efficiency work including the December 26 optimization. Validate the final candidate, not an earlier build. Keep the tested DSP, native wrappers, accessible editor, parameter IDs and saved-state formats frozen unless a reproduced defect requires a correction. Release preparation is not publication. Windows native, macOS native and JSFX companion artifacts may be published independently.

## Acceptance checklist

- Native Windows: build x64 and Win32, including both foobar2000 architectures and Winamp x86; run CTest. Verify host playback, offline rendering, project recall, latency changes, automation, CPU and keyboard/screen-reader behavior. Preserve the maintainer's listening approval; recheck if audio code changes.
- Mac: build universal AU/VST3/CLAP; verify both slices, run CTest, check actual hosts, validators and VoiceOver (see [Mac checklist](docs/MACOS_PORTING.md)). Prior universal-build results are not host acceptance.
- JSFX: run `VALIDATE_JSFX.bat -Thorough` against final source and retain the generated validation JSON. Confirm saved projects, playback, automation, screen-reader access, transport/PDC and realtime CPU in REAPER. Do not bundle the companion in native-only downloads. Source includes the companion, but its presence does not announce a separately supported companion binary/download.
- Before distributing JUCE-built binaries, confirm and document a licensing route compatible with the intended distribution and the project's Apache-2.0 with Commons Clause terms. Retained notices alone do not establish entitlement. Do not change project licensing without the maintainer's approval.

## Stage artifacts locally

Once applicable checks and licensing are confirmed:

- Windows: `BUILD_WINDOWS.bat -ReleasePackage` builds and tests both architectures, stages native formats and creates a versioned ZIP plus checksum in `dist-release`. Without the switch it only stages `dist-native` for local use. Use `-Clean` to rebuild from scratch.
- Mac: `bash BUILD_MACOS.sh --release` builds, tests and packages the universal native formats under `build-macos/release`. Use the default command for local development packages. Document signing/notarization status; unsigned or ad hoc builds may require extra Gatekeeper steps. Set Developer ID and notarization credentials when available.
- Source: `powershell -ExecutionPolicy Bypass -File scripts/package-public-source.ps1 -Release` creates a versioned source ZIP from the explicit allowlist and verifies its contents. `-Candidate` remains available for local review staging. Choose an empty output directory using `-OutputDirectory` when restaging. Both switches stage locally only.
- JSFX: after its acceptance checks, distribute the exact tested `Effects/optilab_core.jsfx` alongside applicable project license and notices. Retain its separate checksum and validation evidence.

The release switches are explicit maintainer attestations that the applicable manual checks have been completed; they cannot run host/accessibility checks or determine license entitlement. No script publishes or installs anything automatically.

## Final publication

Audit the source allowlist, verify hashes and archive integrity, and keep private research, recordings, optional maintainer fixtures, generated artifacts and validation logs outside public source. Record the exact approved source and artifact hashes; tag the tested source and upload only approved formats to the release page. Distinguish available formats from those still in validation. Keep the previous published release available and recheck uploaded download hashes. Preserve all historical credits and notices.
