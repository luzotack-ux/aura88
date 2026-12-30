# 0.6.0 audit
- Actual source audited: 0.5.0 GitHub-ready ZIP. No native Windows binaries modified.
- Added trained procedural material classifier and shared MaterialStats; profile-specific protection, optional one-band tone proposal. All feature extraction/inference runs on analyzer worker, not sample processing callback. No measured native CPU overhead claim.
- Fixed high harmonic-family false positives observed in streaming tests; extended harmonic evidence, low-frequency abstention on unknown sources.
- Fixed learning deadline with intermittent silence (20 seconds received audio, preserve old result on insufficient active input).
- Tone inserted as a static automatic Bell and controlled by Clean/Amount. Tone is permission for the next analysis, not a bypass for already learned boosts. Old A/B snapshots with different parameter count are invalidated.
- Six portable CTest targets pass; separate Chromium smoke pass. The model's held-out score is on procedural examples only. No human listening or real corpus training performed. A real music validation corpus, expert labels, calibrated out-of-distribution testing, Windows build, pluginval and DAW test remain required.


## 0.6.1 maintenance
Release notes overlay only; unchanged DSP sources. Seven portable CTest suites passed. Browser smoke test uses a storage double because navigation is restricted; native JUCE GUI/Windows host tests pending.

## 0.6.2 localization audit
- Added UI-only language dictionary and persistent preference; no DSP, model, parameter IDs or session format changes.
- All eight portable CTest suites passed. Browser UI regression and locale smoke tests passed. Browser persistence tested with a storage double because navigation is restricted.
- Native JUCE/Windows build, actual Cyrillic rendering and persistence in DAW remain unverified.

## Windows build hotfix (0.6.2)
MSVC reported C2039/C3861 for std::to_string in tests/release_tests.cpp. Added explicit <string> and <stdexcept> includes in the test, and <string> in ReleaseNotes.h. No DSP, parameter, locale or version changes. Windows revalidation pending.
