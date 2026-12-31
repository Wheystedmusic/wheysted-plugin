# ROIDED — Plugin Spec v15 (Kurt layout + decisions, Dec 30 2026)

Free JUCE resampling tool — **given away free on Patreon once finished/finalized (Kurt Dec 30)**. **Windows + Mac, all DAWs eventually: VST3 (Windows/Mac) + AU (Mac/Logic) first; AAX (Pro Tools) later if demand — needs Avid developer/PACE signing, so not MVP.** **Public GitHub repo for free Mac builds (Kurt Dec 30: 'free coding')** — private repo blocked Mac runners on billing; public = free Actions Mac+Windows, code visible, acceptable since plugin is free anyway. Drag in a bass, generate 5 new basses with style DNA, pick one, play it on MIDI, drag it out as WAV.
Reference DNA: `RESEARCH_BASS_STYLES.md` (2024+ tracks only, 47 research profiles — internal DNA only, NO artist preset names in product (Kurt Dec 30)).

## Layout (matches Kurt sketch exactly)
- Top-left: **ROIDED** title + WHEYSTED logo, with **`BPM 150 • DAW SYNC` pill below the logo, above the Original panel** (v13). Below: **ORIGINAL SOUND WAVEFORM** — drag-and-drop audio in (also click to browse).
- Tabs **TEAROUT | DUBSTEP | RIDDIM** (DUBSTEP = brostep DNA) sit ON TOP of the New Generated Waveform panel, attached to its top edge like folder tabs (Kurt Dec 30), each with 4 corner dots (Kurt liked). Above tabs: elongated Serum-style **PRESET bar** spanning TEAROUT→RIDDIM width — `‹ PRESET [preset name] › ▾`, generic name shown (e.g. GUN CHOP HEAVY), arrows step presets, ▾ opens browser (Kurt Dec 30). Right of tabs: **empty space — OLD–NEW morph slider REMOVED in UI v16** (Kurt Dec 30: slider felt predetermined/not working; the 5 generated options cover diversity). Top-right: expanded wider **1-SHOT | LOOP** segmented control (not squashed; selected glows) + **MIDI – C3 TRIGGER** (generated sound only; NO C3 label in Original — it's an audio source, MIDI irrelevant there).
- Center: big rectangle waveform labeled **BASS 1 — NEW GENERATED WAVEFORM** (Kurt Dec 30) — label updates with selection (BASS 2 — …, etc.), shows selected slot's waveform, drag-out handle.
- Middle row: generated slots labeled **BASS 1, BASS 2, BASS 3, BASS 4, BASS 5** (Kurt Dec 30). Click = select: that bass loads to big waveform (big label updates to match, e.g. BASS 3 — NEW GENERATED WAVEFORM) + preview play. Selected slot glows orange, waveform bright Tron blue; unselected dim.
- **EFFECTS** panel (Kurt Dec 30, v9): 4 big effect circles boxed in a labeled panel like the ADSR box, labeled EFFECTS (top-center), corner dots, gold border. Knobs = v3 style (reverted from 45 lb plates), shrunk slightly in v8 to fit ADSR: double-ring circle, arc indicator, label+value+ON/OFF inside; click once = on/off, on = warm gold-orange glow, off = dim grey:
  1. **PITCH** — frequency shifter ±500 Hz (Hz, not semitones), default 0.
  2. **CMB FILTER** — comb filter, one knob = frequency only (Kilohearts-style), fixed musical feedback.
  3. **SUB MONO** — on/off, everything below 150 Hz mono.
  4. **STRETCH 0–200%** — pitch-preserved time-stretch, default 100% (no stretch); >100% longer, <100% shorter.
- **ADSR** group (Kurt Dec 30, v8): 4 small knobs in a labeled panel immediately RIGHT of STRETCH and LEFT of undo/redo — **A**ttack (default 5 ms), **D**ecay (280 ms), **S**ustain (70%), **R**elease (180 ms), each with letter in knob, full label + value below. Amplitude envelope applied to selected bass playback (MIDI note on/off + preview): attack fades in, decay falls to sustain level while held, release fades out on note-off. In one-shot mode with short samples, envelope still shapes hit/tail; drag-out bakes ADSR in (what you hear is what you drag).
- Bottom-right: small **↩ UNDO / ↪ REDO** arrow buttons **vertically stacked** immediately LEFT of, and OUTSIDE, **GENERATE NEW** (less crowded, Kurt Dec 30) (rerolls all 5). Small **alpha** bottom-right corner.

## Generation (plain language)
Same core sound, 5 different effect recipes per tab. Recipes = constrained random chains from style DNA, seeded so undo/redo and recall work:
- **Tearout:** gun chops 1/16–1/32, FM bite, fold/clip multiband distortion, comb/phaser, OTT 40–50%, pitch-env transient, silence gaps.
- **Dubstep/brostep:** talking vowel growl (OO/OH/AH/EH/EE morph), FM 20–80%, LFO rate changes, call/response gestures.
- **Riddim:** one motif repeated, square-ify + comb/notch drift, 1/8T stabs 100–150 ms, tiny variation, silence.
**No slider (Kurt Dec 30, UI v16):** OLD–NEW morph slider removed (supersedes v15; SAFE–DESTROYED before it also gone). Diversity comes from the 5 generated Bass 1–5 options themselves — each slot a distinct recipe. No blend % in presets/session/drag-out.
Shared: split ~120 Hz → clean mono sub untouched + destroyed mid/high; width only >150 Hz; level-matched ±1 dB; soft-clip/limiter last, no clipping surprises.

## Input modes
- **Bass One-Shot:** single hit, generate 5 one-shots.
- **Bass Loop:** up to 4 bars @150 BPM = **6.4 s** (accept longer, trim/loop to host tempo), generate 5 bass *flows* — chop/rearrange/gate the loop into call-response patterns per tab. Host BPM sync; stretch knob still applies.
- Accept WAV/AIFF/MP3/FLAC, mono/stereo, any sample rate (resample internally). Auto-trim silence, detect root pitch for key tracking.

## Playback / MIDI
- Click Bass 1–5: preview + load to big waveform; big label mirrors selected bass number.
- **C3 triggers selected bass** at original pitch; other notes pitch it (key tracking built in — formants/comb track note, sub regenerated clean per note).
- Velocity → level (+ slight drive). Mono/legato glide option later.

## Drag-out / export
- Drag big waveform (or slot) into DAW → WAV file (24-bit, host sample rate, named `ROIDED_Tearout_03.wav` etc.). Also right-click slot → Save WAV. Bakes in knob settings (pitch/CMB/sub mono/stretch/ADSR) — what you hear is what you drag.

## Undo/redo
- Small ↩/↪ arrow buttons vertically stacked just left of GENERATE NEW, outside the button (Kurt Dec 30). ~20 generations history. Cheap: store recipe seed + settings, re-render audio on recall (not 20 audio copies). Ctrl/Cmd+Z / Shift+Ctrl/Cmd+Z too. Grey out when nothing to undo/redo.

## Preset library (Kurt Dec 30: yes; NO artist preset names)
What it takes — **low-to-medium effort**, because a preset is just saved settings, not audio:
- **Format:** one small JSON file per preset (`.roidedpreset`): tab/mode, recipe seed + all recipe parameters (FM/formant/distortion/LFO ranges), 4 knob values + on/off states, ADSR values, stretch, root note. A few KB each. Does NOT embed the input sample (option later: "save with sample" embeds WAV, bigger file).
- **Factory presets:** generic descriptive names only — e.g. Tearout: "Gun Chop Heavy", "Metal Grind", "Pit Bounce"; Dubstep: "Talking Growl", "Scream Stack", "Laser Lead"; Riddim: "Trench Hammer", "Rubber Bounce", "Dry Chop". Derived from research DNA ranges, no artist names/branding.
- **User presets:** Save / Save As / rename / delete, stored in user folder (`~/Documents/Wheysted/ROIDED/Presets/` Mac, equivalent Windows), survive updates. Favorites + search + category filter (Tearout/Dubstep/Riddim/User).
- **Import/export:** drag preset files in/out, share a folder/zip of presets; version field in JSON so old presets still load after updates (missing fields = defaults).
- **UI:** elongated preset bar above tabs (mock v10, Serum-style: ‹ PRESET [name] › ▾) shows current preset name; ▾ opens browser panel: categories left, list center, load on click (applies recipe to current input + regenerates 5), save button. Loading a preset is undoable.
- **Effort:** JSON save/load + factory list = low (days, mostly naming/tuning presets by ear — Kurt's ear time is the real cost); browser UI + search/favorites = medium; cloud sharing = later/V3. Recommend MVP: factory + user save/load; browser polish V2.

## UI states
Empty (drop prompt, pulsing border) → Loaded (original waveform, Generate enabled) → Generating (slots fill left→right, progress shimmer) → Ready (Bass 1 auto-selected to big, label reads BASS 1 — NEW GENERATED WAVEFORM) → Playing (playhead sweep on big + slot) → Knob off (dim) / on (gold glow). Tab switch keeps each tab's last 5 (no forced reroll). Error state: unsupported file / too long → plain message, keep previous sound.

## Style (v16 — Kurt Dec 30)
Premium hardware (`UI_MOCK_v16.png`, 1600×1000; v16 = OLD–NEW slider removed, empty space right of RIDDIM tab, `v0.7` bottom-right, rest of v15 unchanged, Kurt Dec 30): deep black panels, **warm amber gold with a hint of orange** (original ROIDED idea, ~#EDA33D/#FFB84D — not yellow, not dull bronze) double borders, 4 corner dots on tabs/panels, faint grid, **waveforms only in Tron blue (#35C4FF; unselected slots dim blue)** — original + big generated + slots; everything else gold/orange unchanged, ROIDED title + WHEYSTED logo, cream secondary labels. Tabs attached to top edge of generated-waveform panel. Selected/on = amber-orange glow; unselected/off = dim grey. Decoration only at frame edges — labels readable at real size. Alpha bottom-right.


## v12 additions (Kurt Dec 30)
- **BPM control:** small `BPM 150 • DAW SYNC` pill above the Original waveform panel, below the WHEYSTED logo/title (moved in v13, Kurt Dec 30; was top-right of big waveform in v12). Reads host/DAW tempo automatically (JUCE playhead); click to toggle DAW SYNC on/off, drag/type manual BPM when off. **Default 150 BPM** if host gives none. Used for loop grid/chops/LFO sync; changing BPM does not silently reroll, applies next Generate / re-grid.
- **Lock slot:** small padlock top-right of each Bass 1–5 (mock: Bass 3 locked, glowing). Click lock toggles; GENERATE NEW rerolls only unlocked slots ("reroll unlocked"), locked bass audio+recipe kept. Not complicated: one bool per slot. Locks saved in session/preset, undoable.
- **Click = auto-play:** clicking Bass 1–5 selects, loads big waveform, and immediately previews in-plugin. No spacebar needed (spacebar/1–5 keys optional later, not required).
- **Limiter ceiling:** final soft-clip/true-peak limiter, ceiling **-0.3 dBTP**, on preview, MIDI playback and drag-out — no clipping surprises.
- **Normalize drag-out:** exported WAV peak-normalized to ceiling (-0.3 dBTP) after limiter, consistent loudness; toggle in right-click export menu later if Kurt wants raw.
- **Root-note edit:** `ROOT C3 ✎ edit` under Original waveform; auto-detected, click to change note/octave if detection wrong. Drives key tracking.
- **Session recall (required):** DAW project state stores input sample audio (embedded), Bass 1–5 rendered audio + recipe seeds/params, locks, tab, preset name, BPM mode/value, effects knobs on/off, ADSR, root note, selected slot. Reopen project = everything back, no re-drop. Version field for compatibility; missing fields = defaults.
- **Offline render generation:** GENERATE renders 5 basses in background thread (seconds), UI stays responsive, progress shimmer; playback then plays finished audio = near-zero CPU, no spikes. Knob tweaks that need re-render debounce/offline too.
- **Stretch algorithm:** recommend **Signalsmith Stretch (MIT)** primary — cohesive bass, simultaneous pitch/time spectral, permissive license for free Patreon plugin; best ~0.75–1.5x, extreme 0–200% will artifact (test). **Rubber Band R3** alternative for transient-heavy, but GPL/commercial license — only if Kurt buys license or accepts GPL. Ableton Texture/Tone are zplane Elastique (paid SDK) — not used. Add internal modes: Tone (spectral smooth) / Texture (granular, grain size) approximating Ableton feel; A/B on training basses, Kurt ear decides default.
- **Mac signing (free plugin still needs it for smooth install):** 1) Join Apple Developer Program **$99/yr** (Kurt account). 2) Create Developer ID Application certificate (+ Installer if .pkg). 3) Sign AU+VST3 bundles inside-out, hardened runtime + timestamp (`codesign --options runtime --timestamp`). 4) Notarize zip/pkg via `xcrun notarytool submit`, staple ticket. 5) CI: store cert/app-specific password as GitHub secrets, sign in Actions. Unsigned = Gatekeeper warning / Logic may not list AU; users right-click Open workaround. Windows signing optional later.

## MVP vs later
**MVP:** drag-in, BPM DAW-sync/manual (default 150), lock slots, click auto-play, limiter ceiling + normalize drag-out, root-note edit, session recall, offline render, 3 tabs × 5 distinct recipe variations (offline/fast, no slider), slot select/preview, 4 bottom knobs with click on/off glow + ADSR envelope knobs, MIDI C3 + key tracking, drag-out WAV, one-shot mode, undo/redo, preset recall in DAW session, factory+user preset save/load (JSON).
**V2:** Loop mode bass flows, preset browser polish (search/favorites), A/B/C/D gesture sequencing (brostep), granular resample generations.
**V3:** spectral HQ mode, morph between slots (Melda Morph inspiration), Synplant-style branch view, cloud preset sharing.

## Test basses (Kurt to upload)
Kurt will upload 3–5 one-shots per category (Dec 30): **5 growls, 5 bass loops, 5 one-shots, 5 screamer basses, 5 sustains** (~25 files). Drop in Dropbox `/Wheysted Uploads/Inbox` or upload in chat, WAV preferred. Use: tune/validate each tab's recipes at SAFE / middle / DESTROYED, check identity retention vs style DNA, level-match, loop-flow chopping. Reference target = full research DNA (47 profiles, 2024+), NOT one track per style — recipes sample the whole range so output doesn't collapse toward a single sound; Kurt's ear on generated examples is final judge.

## Validation plan (Kurt rule: validate, fix, revalidate)
- DSP: crossover sum flat, no DC/NaN, feedback stability (CMB max), alias check on distortion, mono compatibility, sub phase, level-match 5 slots ±1 dB, stretch artifacts at 25%/200%, freq-shift ±500 Hz no wrap clicks.
- Host: VST3 (Ableton/FL) + AU (Logic) load, MIDI pitch/key tracking across C1–C5, drag-out into Ableton/FL/Logic, session recall (input + recipes + knobs), undo/redo 20 steps, CPU/latency reported honestly.
- UI: screenshot every state at real size, labels readable, glow states obvious, 5 slots + big waveform sync.
- Build: GitHub Actions Mac+Windows green before Kurt tests (public repo per Kurt Dec 30 for free Mac builds — flip before first engine build; verify Actions Mac+Windows green).

## Suggestions (for Kurt, before coding)
1. ~~Lock slot~~ — **adopted v12, in MVP.**
2. ~~Intensity/morph slider~~ — **REMOVED Dec 30 (UI v16): SAFE–DESTROYED (v10) and OLD–NEW morph (v15) both gone; 5 options cover diversity.**
3. ~~Artist preset names~~ — **rejected by Kurt Dec 30.** Generic factory preset names only (see Preset library).
4. ~~Normalize + true-peak ceiling~~ — **adopted v12.**
5. ~~Root-note display/edit~~ — **adopted v12.**
6. Spacebar/1–5 keys optional later — click slot auto-plays (v12).

## Versioning + decisions (Kurt Dec 30)
- Start **v0.1**, +0.1 each version until stable **1.0**. UI shows version.
- JUCE free tier; upgrade only if revenue. Trademark search ROIDED before release. Training samples internal only, never shipped. Simple installer (zip+instructions) first. Crash guard on bad files. Patreon updates, free giveaway.
- Hybrid approach: analyze DNA (f0/harmonics/formants/envelope/rhythm) + resynth layer blended with effects — "Synplant for dubstep basses", no months training. Real-time waveform redraw (ADSR/effects shave/shape big waveform live). Apple Developer signing before release.
- **v0.1 offline prototype done Dec 30:** `prototype_v0.1/roided_prototype.py`, 3 training inputs (sustain/growl/loop) × tearout/dubstep/riddim × safe/mid/destroyed = 27 WAVs, validated peak -0.3dB, DC<0.01, durations preserved. Examples zip in Dropbox `/Wheysted Uploads/Processed/ROIDED_v0.1_examples.zip` for Kurt ear check. Not published.
- **v0.2 reference-tuned prototype Dec 30:** Kurt good examples via shared link (3/style tearout/dubstep/riddim; Reference Tracks folder empty), analyzed spectral bands/centroid/crest/decay/width (`prototype_v0.2/reference_analysis.json`, refs internal only, not in zip). Kurt v0.1 feedback: safe good but too original, mid/destroyed bad. Fixes: wet 52/70/84%, SSB freq-shift wet layer, oversampled soft distortion, capped comb/gate/FM, zero-phase crossover, anti-harsh lowpass, transient preserved, gentle tilt to ref median bands, no glue crush. 27 examples same inputs for A/B, validated peak -0.3dB, RMS -7.0 to -10.7dB, corr-to-original safe 0.92-0.97 / destroyed 0.78-0.91. Zip Dropbox `/Wheysted Uploads/Processed/ROIDED_v0.2_examples.zip` (11,282,599 bytes verified). Kurt ear gate next.

## v0.3 FLOW engine (Dec 30, Kurt feedback v0.2 = mostly pitching)
New flows on BPM 150 grid, each style weighted to RESEARCH_BASS_STYLES.md DNA; cross-genre conversion is the shine (riddim in -> tearout gun out).
- Tearout: 1/16-1/32 gun bursts, silence, +12st/60ms pitch-env transient + click layer, fold/clip + comb, reverse-tail fills, slice jumps.
- Dubstep: A/B/C/D gestures, 2-beat call/response, vowel morph OO/OH/AH/EH/EE (2 formant peaks), vowel rate changes bar 2, legato.
- Riddim: one motif repeated 1/8T triplet, 100-150ms decay, square-ify, slow comb drift, tiny bar-2 variation, silence, mostly mono.
- Shared: clean mono sub <120Hz follows same rhythm, width >150Hz, loudness-matched RMS ~-9/-10dB, limiter -0.3dB.
- Examples: 35 WAVs (27 core + 8 CROSS cross-genre), Dropbox Processed/ROIDED_v0.3_examples.zip. Kurt ear gate: flow audible? cross-genre convincing?

## v0.4 quality+flow, same rhythm (Dec 30, Kurt feedback v0.3)
- **No sustains** in training/examples going forward (Kurt: messing with quality).
- **Safe/mid/destroyed = identical rhythm/flow events** per triplet; only bass timbre changes, destroyed = less original (wet 45/68/88%). SAFE–DESTROYED slider is timbre intensity, not rhythm change.
- v0.2 quality timbre (dry-anchored, oversampled soft sat, SSB blended not replacing, capped comb/FM/resynth, anti-harsh LP, RMS-matched) + v0.3 flow patterns/DNA + cross-genre.
- Examples: 30 WAVs (growl+loop core x3 styles x3 intensities + 4 CROSS triplets), `prototype_v0.4/`, Dropbox Processed/ROIDED_v0.4_examples.zip. Validated: identical event hash per triplet, envelope corr safe↔destroyed 0.944–1.0, RMS -10.66 to -11.91dB (triplet-matched), peak ≤-0.3dB, DC<0.01. Kurt ear gate.

## v0.5 bass sound quality only (Dec 30, Kurt feedback v0.4: rhythm chaotic, sounds unimpressive)
- No flow/chopping. One simple sustained hit (1.6s) per file; OLD-NEW morph triplets: old000 original / morph050 50-50 equal-power / new100 100% new, level-matched.
- Diagnosis v0.4 weak: RMS -10.7..-11.9dB vs refs -4.5/-8.7/-7.7, crest ~10 vs 4.6-8.7, thin sine-FM resynth + SSB pitchiness.
- v0.5: additive bandlimited unison oscillator bank per style (tearout inharmonic partials +12st pitch-env + fold/comb/click; dubstep vowel morph OO-AH-EH-EE formant gains; riddim square-4 odd harmonics + comb drift), FM, original character layer tucked under, clean mono sub dominant, multiband staged distortion, OTT-style band staging to ref medians, soft-knee limiter -0.3dB, RMS tearout -6.5/dubstep -7.5/riddim -7.2dB. No sustains. Cross-genre triplets included.
- Examples: 30 WAVs (growl+loop x3 styles + 4 CROSS, each old/morph/new), `prototype_v0.5/`, Dropbox Processed/ROIDED_v0.5_examples.zip (7,603,170 bytes verified). Validated peak <=-0.3dB, DC<0.01, NEW onsets <=2 (single hit), crest ~4.9-5.9dB, morph corr sits between old/new. Kurt ear gate: impressive? weight/harsh/thin? strongest style?

## v0.6 no-flanger generation (Dec 30, Kurt feedback v0.5: NEWs sound like flanger)
- **Comb is a user EFFECTS knob (CMB FILTER), NOT generation** (Kurt Dec 30). CMB knob stays in UI/effects exactly as spec'd; generation recipes must never use comb/phaser/flanger/chorus/unison-detune.
- v0.5 root causes removed: feedback comb on every style, wide detuned unison voices, random-phase additive bank.
- Bass character ONLY from Kurt list: pitch, envelope pitching (tearout +12st drop, dubstep +3st, riddim rubber bend; sub follows 60%), formant (2 broad peaking biquads, slow one-pass travel + resonant LP), FM (tearout 1.5 / dubstep 2.0 index-LFO growl / riddim 1.0), distortion (oversampled staged tanh/fold/clip multiband), oscillators (single coherent-phase mono voice: tearout FM+saw, dubstep saw+FM, riddim square+FM), slight stretching/warping (original identity layer varispeed-warped by pitch env x stretch 1.10/1.00/0.94, single-hit 0.22s slice, envelope-flattened).
- Simple hits 1.6s, old000/morph050/new100, cross-genre, no sustains. Examples 30 WAVs `prototype_v0.6/`, Dropbox Processed/ROIDED_v0.6_examples.zip.
- Validated (fix/revalidate x3: brightness, char slice bumps, FM beating onsets): peak <=-0.3dB, DC<0.01, NEW onsets <=3, RMS -6.5/-7.5/-7.2dB by style, crest 4.9-5.9dB, stereo corr >0.98 (no chorus width), spectral ripple median NEW 6.08 vs v0.5 6.54, morph corr sits between old/new. Caveat: centroid ~2.7-3.4kHz still below dubstep/riddim ref medians (4.7/5.4kHz) - if dark, brightness next. Kurt ear gate: flanger gone?

## v0.7 no slider, 5 variations, back to v0.2 clean (Dec 30, Kurt feedback v0.6)
- **OLD–NEW slider removed** (Kurt: predetermined, not working). The 5 generated options cover diversity; UI v16 slider area empty. No blend % anywhere.
- **Cleanest so far = v0.2** (Kurt), so generation returns to v0.2 chain: original always anchored (wet 44-70%), oversampled soft distortion, SSB freq-shift wet layer, capped FM oscillator layer, zero-phase crossover, anti-harsh LP 7.5kHz, transient preserved, gentle spectral tilt to reference medians, clean mono sub.
- Removed since v0.2: comb in generation (CMB = user EFFECTS knob only), gate/flow chopping, sustains training, morph triplets.
- Character only from Kurt list, spread across 5 recipes/style: pitch (SSB shift -90..+220Hz), envelope pitching (tearout +12st drop etc. via varispeed warp), formant (broad static vowel peaks OO/OH/AH/EH/EE), FM (ratio 1.0-3.01, index 0.7-2.4), distortion (drive/fold), oscillators (saw/square/FM-sine single coherent voice), slight stretch/warp (0.90-1.14).
- Examples: 60 WAVs = 10 sets (growl+loop x3 styles + 4 CROSS) x (original + var1-5), simple hits 1.6s level-matched, `prototype_v0.7/`, Dropbox Processed/ROIDED_v0.7_examples.zip.
- Validated: 60/60 peak <=-0.3dB, DC<0.01, RMS tearout ~-7.5/dubstep ~-8.5/riddim ~-8.2dB, diversity proof per set (var pairwise corr max 0.45-0.96, centroid spread >15%), corr-to-original var 0.25-0.97 (cross-genre furthest). Stereo width = original's own, sub mono. Kurt ear gate: best var per set? clean like v0.2? spread enough?

## v0.8 gradient + modes (Dec 30, Kurt feedback v0.7: better; weak CROSS_dubsteploop_to_riddim_var4)
- **Gradient slots (UI note):** Bass 1 = safest/closest to original → Bass 5 = furthest/newest, every Generate. Label slots `BASS 1 · SAFE` … `BASS 5 · FURTHEST` (small sub-labels under slots in JUCE UI; mock v16 layout unchanged, version label → v0.8). No slider — gradient is built into the 5 recipes: wet, SSB shift, drive/fold, FM index, formant gain, envelope-pitch depth, stretch deviation, osc mix and original-anchor blend (55/68/80/90/100% new) all interpolate monotonically var1→var5.
- **Modes (UI note):** `1-SHOT` toggle = generates one-shots only; `LOOP` toggle = generates **2-bar bass-loop flows** at project BPM (default 150 → 3.2s; bars scale with BPM pill). Loop flows are simple/repetitive per style (tearout quarter hits + 1/16 gun burst end of bar 2; dubstep half-note call/response; riddim one motif on 1/8T grid repeated, tiny last-hit variation), **same rhythm var1–5**, only bass timbre gradients. Drag-out/MIDI/duration follow mode.
- **Weak var4 fix:** v0.7 CROSS dubstep-loop→riddim var4 was an extreme recipe (wet .66, +130Hz shift, drive 2.5, stretch .90). v0.8 var4 is a true 75% gradient step; riddim shift capped (+110Hz max at var5), sub_gain 1.08, RMS/sub-band guards asserted for every var (no weak slots).
- **Sub regeneration:** if source sub is weak/absent (riddim loop source measured -33dB sub band), a clean sine sub at detected f0 following the envelope is added to reach ~-3.5dB sub band — vars never inherit a missing sub. Presence lift grows with gradient so var5 isn't just darker.
- Clean v0.2 chain, character list only (pitch/envelope pitch/formant/FM/distortion/oscillators/stretch-warp), no comb in generation (CMB = user knob), no sustains, no slider.
- Examples: 60 WAVs = 10 sets (growl ONESHOT + loop LOOP ×3 styles + 4 CROSS) × (original + var1-5); ONESHOT 1.6s, LOOP 3.2s, level-matched, `prototype_v0.8/`, Dropbox Processed/ROIDED_v0.8_examples.zip.
- Validated: 60/60 peak <=-0.3dB, DC<0.01, RMS within 0.75dB of style target, crest <=9dB, var sub band >=-5dB, durations exact by mode; hit corr-to-original var1>var5 in all 10 sets, strictly monotonic 9/10 (riddim→tearout var1/var2 within 0.01 due to sub regeneration). Kurt ear gate: gradient feel? loop flows musical? sweet-spot var per style?

## v0.9 different rhythm every var (Dec 30, Kurt feedback v0.8: rhythm changed var1 only, var2-5 just pitch climbing)
- **Every LOOP variation = different style rhythm** (5 patterns/style, 2 bars @150 BPM): tearout quarters+gun / long+double-stab / gallop / call-silence-stab / dense gun bursts; dubstep half-note call-response / long+late answer / dotted bounce / A-B-C-D gestures / rate-doubles bar 2; riddim straight motif / silence gaps / dotted bounce / motif->half-time answer / dense triplet+fill. var1 simplest/closest rhythm -> var5 furthest/densest. Supersedes v0.8 same-rhythm loops.
- **Hits change throughout the loop:** A/B/C/D hit bank per var (different source slice, vowel/formant, oscillator, FM index, drive, envelope-pitch per hit); deviation scales with gradient so var1 hits stay close, var5 hits roam. Not just pitch.
- **Pitch does not climb var1->5:** SSB shift + stretch are non-monotonic sequences per style (tearout +25/-35/+70/-55/+135Hz, dubstep +15/+55/-30/+70/-115, riddim +10/-25/+45/-40/+90); **var5 pitch = furthest/most risk** (largest |shift| + stretch deviation). Gradient closeness still var1 safest -> var5 furthest via wet/drive/FM/formant/anchor blend (55/68/80/90/100% new).
- Clean v0.2 chain, character list only, no comb in generation (CMB = user knob), no sustains, no slider. ONESHOT 1.6s / LOOP 3.2s.
- Examples: 60 WAVs = 10 sets (growl ONESHOT + loop LOOP x3 styles + 4 CROSS) x (original + var1-5), `prototype_v0.9/`, Dropbox Processed/ROIDED_v0.9_examples.zip.
- Validated: 60/60 peak <=-0.3dB, DC<0.01, RMS within 0.75dB of style target, crest <=9dB, var sub>=-5dB, durations exact; rhythm fingerprint (50ms bins) min pairwise Hamming 7-16 per loop set (every var rhythm measurably distinct; riddim var4 reworked half-time after first pass scored 3), hit-bank A-D used in loops, var5 segment centroid CV 0.09-0.37 (hits change), hit corr var1>var5 all sets (monotonic 9/10, cross riddim->tearout var1/var2 within 0.01), shift seq asserted non-monotonic + var5 riskiest. Kurt ear gate: rhythm different every var? hits changing? musical not chaotic?

## JUCE plugin code started (Dec 30, Kurt workout window)
- v0.9 engine ported to JUCE in Source/ (PluginProcessor/Editor), UI v16 layout 1280x800 gold/black, Tron-blue waveforms, no slider.
- Implemented: drag-in/browse original (WAV/AIFF/MP3/FLAC, crash-guarded), gradient Bass1-5, tearout/dubstep/riddim tabs, 1-SHOT / LOOP 2-bar (5 rhythms/style, A/B/C/D hit bank), cross-genre via tab choice, clean v0.2 chain, character pitch(SSB)/env-pitch/formant/FM/distortion/osc/stretch-warp, no comb in generation.
- UI: BPM pill DAW-sync/manual (default 150), preset bar generic names (9 factory), lock slots, click slot = select+autoplay, EFFECTS pitch +-500Hz/CMB freq/sub mono<150/stretch click on/off glow, ADSR knobs, undo/redo stacked left of GENERATE NEW (rerolls unlocked), root note edit, status line, v0.9 label.
- Playback: MIDI root C3 original pitch + key tracking, velocity, ADSR envelope, limiter -0.3dB. Drag big waveform out = normalized 24-bit WAV with effects+ADSR baked. Session recall embeds original+slots+locks+params. Real-time big waveform redraws with effects + ADSR attack shaving front.
- Known simplifications vs prototype: stretch effect = resample (pitch shifts; Signalsmith pitch-preserved stretch still TODO), generation synchronous on UI thread (background render TODO), preset browser = cycle-through bar (full browser V2), unsigned builds.
- Local syntax validation passed against JUCE 8.0.10 headers; full local build blocked (Linux VM missing X11 dev libs). GitHub Actions Mac/Windows is the build gate.

- Kurt 2026-12-30: Mac first test target; Sub Mono on/off only (no level knob); GENERATE NEW autoplays Bass 1.

## Claude audit fixes (Dec 30, ROIDED_AUDIT.md)
- P0-1 CI: Mac bundles ad-hoc signed + ditto-zipped in workflow before upload-artifact (permissions preserved); collect from build/ROIDED_artefacts; runner macos-15-intel synced local/remote.
- P0-2 threading: stateLock = model only (never audio); playLock SpinLock guards processedSelected swap, audio try-locks; voices audio-thread only, preview via atomic flag, hostBpm atomic, sample-accurate MIDI + All Notes/Sound Off, per-sample limiter.
- P0-3 locked slots never regenerated (tab/mode/preset/load included, not just reroll).
- P0-4 drag-out exports unique filenames in ~/Music/Wheysted/ROIDED/Exports, never overwrite.
- DSP toward Python (SOUND CHANGE - Kurt ear check before keeping): zero-phase 4th-order Butterworth LP/HP (crossover flat at 120Hz, Sub Mono actually mono), FFT analytic SSB freq shift (was ring-mod-like Hilbert FIR).
