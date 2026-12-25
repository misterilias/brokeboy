# Brokeboy Release 1 (shell + Delay) Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** A Windows VST3 "Brokeboy" with the full chain window (4 reorderable, switchable slots) where Delay works and Saturate/Pitch/Crush are pass-through "SOON" slots.

**Architecture:** DSP lives in JUCE-free C++ under `src/dsp/` so it is unit-tested with a plain test executable. The JUCE processor owns parameters (APVTS), the chain order and per-slot crossfades; the editor draws chain tiles and the selected effect's panel. GitHub Actions builds the VST3 on Windows; the container builds the same code on Linux to catch errors first.

**Tech Stack:** C++20, JUCE 9.0.7 (CMake FetchContent), CMake ≥3.22, GitHub Actions `windows-latest` (MSVC).

**Spec:** `docs/superpowers/specs/2026-12-25-brokeboy-design.md`

## Global Constraints
- Plugin: name `Brokeboy`, company `Brokeboy`, manufacturer code `Brkb`, plugin code `Brk1`, format VST3 only, effect (not synth), stereo in/out (mono also accepted).
- Colors: Delay cyan `#00E5FF`, Saturate orange `#FF7A1A`, Pitch magenta `#FF2BD6`, Crush acid green `#B6FF00`, background `#0E0E12`.
- Parameter IDs are permanent once released (FL projects store them) — never rename.
- No clicks when turning knobs, toggling or reordering; never output NaN/inf.
- Settings (all params + chain order) restore with the FL Studio project.

## Review Focus
- No host tempo (FL stopped / other host) → use 120 BPM; tempo change mid-play → delay time glides, no jump. (Task 3 test `tempoChangeGlides`)
- Sample rates 44.1/48/96 kHz and block sizes from 1 to 4096 → same sound, no crash. (Task 3 test `blockSizeIndependent`, Task 4 test `prepareAnyRate`)
- Toggle or reorder while audio plays → output stays continuous (max step small). (Task 4 test `toggleIsClickFree`)
- Feedback and Dirt maxed for 30 s of loud noise → finite, peak < 4.0. (Task 3 test `maxFeedbackStaysBounded`)
- Mono insert (1 channel) → works, no out-of-range access. (Task 4 test `monoBusWorks`)

## File Structure
```
CMakeLists.txt                     project, JUCE fetch, plugin + tests targets
.github/workflows/build.yml        Windows build, runs tests, uploads Brokeboy.vst3
src/dsp/Smoother.h                 one-pole parameter smoother
src/dsp/DelayTime.h                note division → seconds
src/dsp/TapeDelay.h/.cpp           the delay engine
src/dsp/ChainOrder.h               order of 4 slots: move, serialize, parse
src/PluginProcessor.h/.cpp         params, chain, state, tempo
src/Params.h                       parameter IDs + layout
src/ui/Theme.h                     colors, fonts
src/ui/BrokeLookAndFeel.h/.cpp     knob + button drawing
src/ui/ChainStrip.h/.cpp           tiles: select, toggle, drag-reorder
src/ui/EffectPanel.h/.cpp          4 big knobs + advanced area (per effect)
src/PluginEditor.h/.cpp            lays out strip, panel, OUT knob
tests/dsp_tests.cpp                JUCE-free tests (tiny CHECK macro, exit code)
tests/plugin_tests.cpp             JUCE console tests against the processor + editor snapshot PNG
HOW-TO-INSTALL.md                  plain-language steps for the owner
```

---

### Task 1: Skeleton that builds everywhere

**Files:** Create `CMakeLists.txt`, `.github/workflows/build.yml`, `src/PluginProcessor.*`, `src/PluginEditor.*` (pass-through, empty editor), `tests/dsp_tests.cpp` (one trivial passing check), `.gitignore` (`build/`).

- [ ] Step 1: CMake: `FetchContent` JUCE tag `9.0.7`; `juce_add_plugin(Brokeboy ...)` with Global Constraints values, `COPY_PLUGIN_AFTER_BUILD FALSE`; link `juce::juce_audio_utils juce::juce_dsp`; `juce_generate_juce_header` not used. Target `dsp_tests` (plain executable from `tests/dsp_tests.cpp`, includes `src/dsp`), registered with `add_test`. Target `plugin_tests` (`juce_add_console_app`, links `Brokeboy` shared code).
- [ ] Step 2: Workflow on push: `windows-latest`, `cmake -B build -G "Visual Studio 17 2022" -A x64`, `cmake --build build --config Release`, `ctest --test-dir build -C Release --output-on-failure`, upload `build/Brokeboy_artefacts/Release/VST3/Brokeboy.vst3` as artifact `Brokeboy-vst3`.
- [ ] Step 3: Linux: install JUCE deps, configure + build; Expected: `Brokeboy.vst3` exists, `ctest` passes.
- [ ] Step 4: Commit "Project skeleton and Windows build".

### Task 2: Smoother + note division math

**Interfaces — Produces:**
- `struct Smoother { void reset(double sampleRate, double timeSeconds, float initial); void setTarget(float); float next(); float current() const; bool isSmoothing() const; }`
- `enum class Division { d1_32, d1_16T, d1_16, d1_16D, d1_8T, d1_8, d1_8D, d1_4T, d1_4, d1_4D, d1_2, d1_1 }` (this order = choice param index)
- `double divisionSeconds(Division, double bpm)`; `bpm <= 0` or non-finite → treated as 120.

- [ ] Step 1: Tests: `divisionSeconds(d1_8D,120)==0.375`, `(d1_4T,120)≈0.33333`, `(d1_1,120)==2.0`, `(d1_4,0)==0.5`; smoother reaches 99% of target within its time and never overshoots.
- [ ] Step 2: Run → fails to compile. Step 3: implement. Step 4: run → pass. Step 5: commit "Delay time math and smoother".

### Task 3: TapeDelay engine

**Interfaces — Produces:**
```cpp
struct TapeDelayParams { double timeSeconds; float feedback /*0..1*/, dirt /*0..1*/, mix /*0..1*/,
  wobble /*0..1*/, lowCutHz, highCutHz, duck /*0..1*/; bool pingPong; };
class TapeDelay { public:
  void prepare(double sampleRate, int maxBlock, int numChannels); // max time 4.0 s
  void reset();
  void setParams(const TapeDelayParams&);   // smoothed inside, time glide ~150 ms
  void process(float* const* channels, int numChannels, int numSamples); // in place, 1 or 2 ch
};
```
Algorithm (decided): per-channel circular buffer, Hermite-interpolated read at smoothed delay; wobble = 0.4 Hz sine + 5.5 Hz sine (ratio 3:1 depth), total depth up to 2.5 ms × wobble. Feedback path per repeat: high-pass (lowCut, 1-pole) → low-pass (cutoff = highCut × (1 − 0.65·dirt), 2-pole) → soft clip `tanh(x·(1+4·dirt))/(1+4·dirt)^0.5` scaled to unity at small signal → × feedback (cap 0.98 effective after clip). Ping-pong: input summed mono into left line, feedback crosses L↔R. Duck: envelope of dry (10 ms attack, 250 ms release); wet × (1 − duck·min(1, env·4)). Output = dry·(1−mix) + wet·mix with equal-ish law `dry·cos, wet·sin` NOT used — linear so mix 0 is exact dry. Non-finite in buffer → reset().

- [ ] Step 1: Tests (48 kHz, 100 ms, mix 1): `firstEchoAt4800` (peak index 4800±2), `echoesDecay` (echo2 peak < echo1), `echoesGetDarker` (high-freq energy ratio of echo 3 < echo 1, via first-difference energy / energy), `mixZeroIsDry` (exact equality), `silenceStaysSilent` (all 0 after reset, finite), `maxFeedbackStaysBounded` (feedback 1, dirt 1, noise ±1 for 30 s: finite, peak < 4.0), `tempoChangeGlides` (time 0.25→0.5 s mid-sine: max sample-to-sample step < 0.2), `blockSizeIndependent` (block 1 vs 4096 outputs equal within 1e-5), `duckLowersWet` (duck 1 vs 0 with steady input: wet RMS lower by > 6 dB).
- [ ] Step 2: run → fail. Step 3: implement `src/dsp/TapeDelay.{h,cpp}`. Step 4: run → pass. Step 5: commit "Tape delay engine".

### Task 4: Processor — params, chain, state

**Interfaces — Produces:**
- `src/dsp/ChainOrder.h`: `enum Slot { Delay, Saturate, Pitch, Crush }`; `struct ChainOrder { std::array<int,4> slots{0,1,2,3}; void move(int fromIndex, int toIndex); std::string toString() const /* "0,1,2,3" */; static ChainOrder parse(const std::string&) /* invalid → default */; uint32_t pack() const; static ChainOrder unpack(uint32_t); }`
- `Params.h` IDs: `master_out` (−24..+12 dB, 0); per slot `delay_on`, `sat_on`, `pitch_on`, `crush_on` (bool, delay on, others off); `delay_div` (choice per Division, default 1/8D), `delay_feedback` (0–100 %, 45), `delay_dirt` (0–100 %, 35), `delay_mix` (0–100 %, 30), `delay_free` (bool, off), `delay_ms` (10–2000, 375, skewed), `delay_pingpong` (off), `delay_wobble` (0–100 %, 15), `delay_lowcut` (20–1000 Hz, 120), `delay_highcut` (1k–20k Hz, 6k), `delay_duck` (0–100 %, 0).
- `BrokeboyProcessor`: `juce::AudioProcessorValueTreeState apvts`; `ChainOrder getOrder() const; void setOrder(ChainOrder)` (message thread; audio reads `std::atomic<uint32_t>`); order stored as state property `order`.
- Each slot has a 20 ms on/off crossfade; a reorder fades the whole wet chain out 10 ms, swaps, fades in. Tempo from play head, else 120.

- [ ] Step 1: dsp test `chainOrderMoveAndParse` (move(0,3) → "1,2,3,0"; parse("9,x") → default). plugin tests: `stateRoundTrip` (set params + order, getStateInformation → new instance setStateInformation → equal), `prepareAnyRate` (44.1/48/96, blocks 1..4096, no throw, finite), `toggleIsClickFree` (sine through, flip `delay_on` and reorder mid-block: max step < 0.2), `monoBusWorks` (1-channel layout processes).
- [ ] Step 2: run → fail. Step 3: implement. Step 4: run → pass. Step 5: commit "Processor, chain and state".

### Task 5: The window

**Interfaces — Consumes:** Task 4 IDs, `getOrder/setOrder`. Theme colors from Global Constraints.

- Size 820×460. Top: title "BROKEBOY", 4 tiles in chain order (effect color fill when on, outline when off; small square = on/off; click = select; drag horizontally = `setOrder` via `move`), arrows between tiles, OUT knob right. Panel: effect name in its color, 4 big rotary knobs with value text; "ADVANCED" toggle reveals a second row of small controls (delay: Free, ms, Ping-pong, Wobble, Low cut, High cut, Duck). Time knob shows division when not Free, ms when Free. Unbuilt effects show "COMING SOON" in their color.
- All controls use `apvts` attachments.

- [ ] Step 1: plugin test `editorSnapshot` creates editor, writes `build/editor.png`, checks it is non-blank. Step 2: run → fail. Step 3: implement. Step 4: run → pass; look at the PNG. Step 5: commit "Brokeboy window".

### Task 6: Ship release 1
- [ ] `HOW-TO-INSTALL.md`: download artifact from Actions run, unzip, copy `Brokeboy.vst3` to `C:\Program Files\Common Files\VST3`, FL: Options → Manage plugins → Find plugins, add from Effects → Brokeboy.
- [ ] Push `main`; wait for the workflow; Expected: green with artifact `Brokeboy-vst3`.
