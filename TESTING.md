# Testing OptiLab Core

OptiLab Core ships public, reproducible tests so another developer can verify the released engine with deterministic fixtures and generated signals.

The public test set is intentionally similar in spirit to Tone Trace and Space Trace: small deterministic fixtures, direct engine tests, wrapper-contract checks, and one clearly documented stress test for behavior that matters at the product boundary.

## 1. Native public regression suite

Configure a build with testing enabled, build it, then run CTest.

On a generic CMake host where JUCE plug-ins and Winamp are not required:

```text
cmake -S native -B build-public -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON -DOPTILAB_BUILD_JUCE_PLUGINS=OFF -DOPTILAB_BUILD_WINAMP=OFF -DOPTILAB_BUILD_FOOBAR2000=OFF
cmake --build build-public --config Release
ctest --test-dir build-public -C Release --output-on-failure
```

On Windows, `BUILD_WINDOWS.bat` is the normal native development path. It builds the supported formats and runs the public native regression tests before native staging.

The native development CTest suite covers:

- Core mode/default/state behavior, safe unprepared calls, mono/stereo buffer handling and restoration of the caller’s floating-point environment;
- public DSP trajectory invariants;
- WAV-file handling used by the CLI;
- Winamp integer-PCM delivery behavior;
- delivery audit WAV and CSV smoke test across all three modes;
- delivery and settings-dependent latency behavior, including 408 actual signal-onset configurations, and live changes of musical planner delay without discarding its history;
- prepared recipe rejection for malformed values and input-drive bounds on the fast path;
- Windows wrapper contracts when those targets are available;
- JUCE wrapper behavior when the JUCE target is available.

A passing CTest run means the tested public contracts pass for the tested candidate. It does not replace host loading, accessibility, or listening checks.

## 2. JSFX parity and state validation

The companion ports the approved Recovery21 native engine. Run the unchanged harness against this source; the release evidence records the tested source hashes and results. Headless parity does not establish post-port REAPER accessibility or playback acceptance.

On Windows, run:

```text
VALIDATE_JSFX.bat
```

For the extended matrix:

```text
VALIDATE_JSFX.bat -Thorough
```

The JSFX gate uses a pinned ysfx runtime and generated signals. It compares the JSFX implementation with native Core across coordinator states, sample rates, drive settings, live updates, saved-state recall, and legacy slider-only session behavior.

See `docs/JSFX.md` for the exact matrix, tolerances, and remaining REAPER acceptance requirements.

## 3. Delivery true-peak stress test

`tests/validate_delivery_truepeak.py` independently checks the shared final delivery limiter. It generates deterministic stereo stress material from 8 kHz through 768 kHz, processes all three modes at 100% Auto-Adapt, reconstructs inter-sample peaks independently, and fails if the measured result exceeds the published threshold.

After building `optilab-core-cli` (on Windows use `build-windows-x64/Release/optilab-core-cli.exe`, or the corresponding Win32 build; it is not staged in `dist-native`):

```text
python tests/validate_delivery_truepeak.py --cli build-public/optilab-core-cli --report delivery-truepeak.tsv
```

Python, NumPy, and SciPy are required for this optional reference test.

The separate adversarial reconstruction suite `tests/validate_delivery_adversarial.py --audit build-public/optilab-delivery-audit --report peak-stress.json` covers additional high-amplitude signals, near-Nyquist cases, rates from 8 to 768 kHz and 84/100% Adapt. On Windows the audit executable is `build-windows-x64/Release/optilab-delivery-audit.exe` (or the Win32 equivalent). Use the actual executable path for your build. Neither test alone establishes sound quality or certified true-peak compliance. See `tests/DELIVERY_TRUEPEAK.md` for scope and interpretation.

## 4. What is deliberately not public

The public tests cover the behavior required to build and maintain Core. Release review also uses maintainer-only listening material and additional regression fixtures that are not part of the public source package.

Those private assets are not required to build Core or run the public suite. Their absence is expected in a public checkout.

## 5. Release acceptance

Passing automated tests is necessary, not sufficient. Each native artifact requires its applicable builds, actual host loading, accessibility, listening acceptance and licensing confirmation as described in `RELEASING.md`. Preserve applicable pre-audit native acceptance when the tested engine and wrapper are unchanged. Mac validation is required before Mac publication; the JSFX runtime and actual-host checks are separate companion release requirements, not blockers for native-only publication.
