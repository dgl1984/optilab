# Releasing OptiLab Core

1.7 is an unpublished release review candidate. Use evidence for the exact candidate source and distinguish pre-audit host acceptance from acceptance of the new JSFX port. Keep archived checkpoints outside the public tree. The current `scripts/package-public-source.ps1` permits local review staging only with `-Candidate`; its default release path remains disabled. The native Windows build has no public-release branch. Re-enable audited publication tooling only after the gates applicable to the specific release artifact are satisfied and the maintainer authorizes publication. Native formats are the first release priority; JSFX acceptance is companion-specific. A Windows native release may be approved independently of the Mac and JSFX artifacts; do not advertise unvalidated formats as released. Do not remove notices, licenses or historical contributor credits.

## Source and documentation gates

Restart the coding audit after each correction. Review initialization, DSP state and realtime allocations, wrappers, host state, build scripts and packaging from the beginning. Keep private research, tuning interfaces not required by Core, fixtures, recordings and generated artifacts out of the public package. Review README, release notes, user guide, testing, build and accessibility documents together; verify local links and version strings. Keep the historical changelog distinct from current release claims.

The 1.6 accessible GUI is the protected baseline. Preserve editor source, layout, focus, keyboard shortcuts, labels, parameter ranges/IDs and saved-state format. Do not alter the GUI for DSP cleanup. Any necessary accessibility fix requires a reproduced issue, explicit review and real-host regression checks. Settings-dependent latency must be correctly reported.

## Native release gates

Build all Windows formats with the same new engine, both foobar2000 architectures and Winamp x86 included. Run CTest, extended DSP/peak/latency/allocation tests, CPU measurements, and listening across all three modes. Test in actual hosts including native dialogs and uninterrupted playback. Verify automation, project recall, rate changes, latency reporting, offline rendering and instance lifecycle. Run actual screen-reader and keyboard tests. Keep a working fallback binary for unattended playback.

For the Mac native release, build universal AU/VST3/CLAP from the same engine and verify both slices, test actual host use, validators and VoiceOver against 1.6. Record what was and was not executed. See [Mac checklist](docs/MACOS_PORTING.md). Mac remains a required project deliverable, but unvalidated Mac artifacts must not be included in a Windows-only release.

## Separate JSFX companion gates

The integrated candidate passed thorough numerical parity against the native engine. Any later source change requires validation against its exact bytes. For a JSFX release, verify coordinator, audio, latency and legacy-state tests against the exact candidate, retaining the existing harness and tolerances. Test saved 1.6 projects, keyboard and screen reader, live automation, transport, playback, offline rendering, multiple instances, PDC resynchronization and realtime CPU/dropouts in REAPER. The observed headless CPU cost is a reason to require actual-host testing. JSFX remains out of native-only staging and must not be published until its own host acceptance and release approval. This does not hold native publication.

## Packaging and publication

Before distributing JUCE-built binaries, confirm and document a JUCE licensing route that permits the intended distribution under the project's terms. The maintainer requested retention of the 1.6 licensing assets; those assets are retained. No confirmed JUCE entitlement was supplied during this audit. Copying JUCE and VST3 SDK notices is necessary but does not itself resolve licensing.

After the applicable gates are approved, stage the approved native Windows ZIP and/or Mac universal installer with documentation, licenses and checksums. Stage JSFX separately after its own gates pass, or include it in a combined package only after approval. Preserve the previous published release and distinguish companion availability from native availability. Inspect architecture and plugin bundles, verify hashes and archive CRCs, and audit public source staging. Tag the exact tested source and publish only with maintainer approval. No automatic publication is implied by the development scripts. Recheck downloads against the approved hashes. Keep the prior release accessible.

A combined private review ZIP may include the JSFX before companion host acceptance for audition only. This does not authorize public distribution.
