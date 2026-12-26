# JSFX companion

The companion ports the 2.0 native engine, including fractional Auto-Adapt interpolation, the shared limiter and settings-dependent latency. Its public sliders and graphical interface are preserved from 1.6; the same saved values may sound different. Run VALIDATE_JSFX.bat against the current source for 705 standard audio comparisons or add -Thorough for 1,275 comparisons. Both runs also check 27 legacy recalls and 324 coordinator states. The validation harness records the exact native and JSFX source hashes; results from earlier source revisions do not establish parity for this revision. Actual REAPER host and realtime performance acceptance remain separate companion-specific release gates; they do not block a native-only release.

Copy the file to the `Effects` folder in the REAPER resource directory. In
REAPER, use **Options > Show REAPER resource path in explorer/finder** to find
that directory. The effect opens on Stream polish, Input Drive 0 dB and
Auto-Adapt 0%.

The JSFX Mode values retain their existing session meaning: 0 is Podcast
Leveler, 1 is Stream polish, and 2 is Smooth Limiter. Native formats list Stream
first. Selecting a mode restores that mode's Input Drive default; loading saved
JSFX state preserves its saved drive. The companion keeps the same three public controls;
its coordinator scratch state is an implementation detail rather than a published control map.

The companion's internal memory arenas (numeric base offsets for filters,
rings and endpoint tables) are documented in [the JSFX memory map](JSFX_MEMORY_MAP.md).

## Reproducible validation

Run `VALIDATE_JSFX.bat` for the normal gate or add `-Thorough` for the extended
matrix. The thorough gate expands the standard matrix. Run it against the final native reference without weakening tests or tolerances. The runtime is pinned to ysfx revision
`8077347ccf4115567aed81400281dca57acbb0cc`; it is a build/test dependency and is
not included in the plugin payload. Tests use generated signals and native Core
output as their reference, without private recordings or named parameter maps.

The standard gate checks 324 coordinator settings, 705 audio/state cases, and
27 legacy slider-only session recalls into an already-running different mode.
The thorough gate checks 1,275 audio cases: 486 rate/drive comparisons, 120
longer mixed, bass-heavy, bright and silent signals, 63 live-update/state cases (42 state-transition cases plus 21 direct UI-write cases),
and 606 bidirectional slider-sweep cases. The same 27 legacy-session cases also run, for 1,302 audio comparisons
in total. Rates span 8 kHz to 768 kHz. Both absolute sample error and normalized
RMS error must remain at or below 0.000001; reported latency must match exactly.
These are numerical regression limits, not a claim of bit identity for every
possible input or host. For before/after cleanup comparisons, the built
`optilab-jsfx-regression` executable also accepts `--capture FILE` alongside
`--thorough`. It records output samples and latency in a binary stream. Run the
same executable and options against both scripts and compare the captures
byte-for-byte; this establishes exact equality for those fixtures only.

## Release acceptance

Earlier native listening and REAPER acceptance does not establish acceptance of the current port. Verify the port in REAPER with saved 1.6 projects, keyboard and screen reader, live automation, playback, rendering, realtime CPU/dropouts and changing PDC as described in [the release procedure](../RELEASING.md). Publish the companion only after its separate acceptance checks pass. As in the native adapter, unsupported rates outside 8-768 kHz bypass processing and report zero latency.

## Distribution

The source package includes `Effects/optilab_core.jsfx`; Windows and Mac native binary packages omit it. Run the numerical parity gate against the integrated Stream coordinator and engine changes; verify REAPER host behavior and realtime CPU before companion publication. Private validation logs and research data are kept outside the distributable source and Windows ZIP.
