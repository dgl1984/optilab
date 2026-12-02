# OptiLab Core 1.7.0 — release review candidate

The new native engine is available for evaluation. This is not a release announcement.

## What to listen for

Stream polish develops from its familiar starting sound toward increasingly dense broadcast processing. The strongest settings are intended for competitive loudness, not to make every recording sound identical. Adaptive Bass restores existing low-frequency content without synthesizing bass. The final stages prioritize musical control before delivery peak protection.

Podcast / Talk Radio (formerly Podcast Leveler) provides stronger automatic leveling, with progressively fuller body and adaptive clarity and presence. Higher settings develop a stronger broadcast speech character. Other modes remain valid choices for speech. Smooth Limiter keeps automatic leveling and adaptive bass balancing off; use Input Drive to determine how hard the transient and limiting stages work.

## Compatibility and installation

The three controls, established accessibility behavior and native plugin identities are retained. The native speech mode has a new display name; its saved numeric mode identifier and default input drive are unchanged. Latency may change with processing settings. Keep previous binaries and important projects available while evaluating 1.7. See the [user guide](docs/USER_GUIDE.md) and [accessibility reference](docs/CLAP_ACCESSIBILITY.md).

Windows native builds produce VST3, CLAP, Winamp DSP and dual-architecture foobar2000. Universal Mac AU/VST3/CLAP builds passed all 10 native tests and both architecture checks. Actual host use and VoiceOver verification remain pending. The JSFX now ports the approved native DSP while preserving 1.6 controls and session identifiers. Native-only build staging omits it; the combined Windows review ZIP includes it for local testing while post-port REAPER acceptance and release approval remain pending.

## Validation status

Earlier Windows builds and delivery audits passed their recorded validation suites. This candidate revises Stream Polish gain coordination and nonlinear participation across the upper Auto-Adapt range to address early level loss and the midrange plateau. Relative to the November 29 development baseline, the 0–25% Stream behavior and the other two modes are preserved. This comparison is between 1.7 candidates, not a claim that their processing is identical to release 1.6. Stream develops its approved upper-range character by 80% Auto-Adapt; above that, coordinated upstream gain raises the endpoint loudness without pushing the final stage harder. This is not a strictly rising loudness curve: some material dips at intermediate settings, including above 80%. Compare adjacent settings while listening. The JSFX mirrors the native parameter trajectory and passes the exact numerical parity suite. The final Windows format build passed 12/12 x64 tests and 11/11 Win32 tests. The separate thorough JSFX run passed 324 coordinator states, 1,275 audio comparisons and 27 legacy session-recall cases. Private maintainer validation, further listening, REAPER host acceptance, and macOS host/accessibility checks remain outstanding. These checks do not establish universal true-peak compliance or final release approval. See [testing](TESTING.md) and [release](RELEASING.md) for the remaining gates. Previous published release history remains in [CHANGELOG.md](CHANGELOG.md).
