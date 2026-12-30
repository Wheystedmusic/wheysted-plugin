# ROIDED v0.9

Free hybrid bass resampling instrument by Wheysted Music (Patreon giveaway when finished).
Synplant-for-dubstep-basses direction: drop a bass, generate Bass 1-5
(var1 safest/closest -> var5 furthest), tearout / dubstep / riddim,
one-shot or 2-bar loop flows, cross-genre conversion.

JUCE VST3 + AU + Standalone, Windows + Mac. MIDI root C3 trigger with
key tracking, click slot to preview, lock slots, GENERATE rerolls
unlocked, drag big waveform out as normalized WAV, session recall.

Build: cmake -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build --config Release
CI: GitHub Actions macOS + Windows artifacts. Not released yet.

Mac is first test target. Sub Mono is on/off only. GENERATE NEW autoplays Bass 1.
