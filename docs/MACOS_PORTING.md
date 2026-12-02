# macOS 1.7 validation checklist

The existing JUCE build already includes Apple targets and AU. Use `BUILD_MACOS.sh`, not a new GUI implementation. The dependency fetcher uses SHA-256-pinned archives. The build must select the same native engine as Windows.

Preserve the shared JUCE editor, control labels, keyboard behavior and layout; preserve bundle ID `com.lanesaudio.optilabcore`, manufacturer `LnAu`, plug-in code `OpCr`, CLAP ID `com.lanesaudio.optilab-core`, parameter IDs and saved-state format. Accessibility changes require a reproduced defect and explicit review.

After building, record Xcode/macOS version and architecture, CTest, lipo checks for arm64 and x86_64, AU validation (`auval -v aufx OpCr LnAu` after installation), VST3 and CLAP validator results when available, actual host playback, latency changes, saved projects and automation. Check VoiceOver names, values, traversal, exact entry and focus recovery against 1.6. Test Apple Silicon CPU at low signal levels as well as sustained processing. A universal file does not mean both architectures have executed the tests.

A prior universal build reports passing CTest and lipo checks. Those results do not replace actual Mac host, validator and VoiceOver checks; confirm them before publishing Mac artifacts. See [macOS build](MACOS.md) and [release procedure](../RELEASING.md). The build and installer work follows Victor Tsaran's earlier Mac port.
