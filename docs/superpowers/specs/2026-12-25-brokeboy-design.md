# Brokeboy — design

Approved 2026-12-25.

## Intent
Brokeboy is a personal multi-effect VST3 plugin for FL Studio on Windows. It's used on the
owner's own beats and vocals and should sound **dark and aggressive**. The owner doesn't code:
Claude writes everything and GitHub builds the plugin.

## Goals
- Four original effects in one plugin: Delay, Saturate, Pitch, Crush.
- Each effect can be switched on/off and the chain reordered in one window.
- Each effect has 4 main knobs plus an advanced panel.
- Bold, colorful look on near-black; each effect its own color.
- Settings save with the FL Studio project (host state).
- Delivered in releases, in this order: (1) shell + Delay, (2) Saturate, (3) Pitch, (4) Crush.

## Non-goals (v1)
- Preset browser, mac/Linux builds, AU/AAX, low-latency pitch for live monitoring,
  selling/distribution (personal use only → JUCE free/personal licensing is fine).

## Anti-goals
- Not a copy of any existing product (names, looks, algorithms marketed as clones).
- No clicks/zipper noise when turning knobs or toggling/reordering effects.
- Must never output NaN/inf or blow up (feedback, drive) — hard safety limiting in loops.

## Constraints
- JUCE (C++), CMake, VST3, Windows x64. Built by GitHub Actions (windows-latest);
  `.vst3` downloaded from the workflow run artifact.
- Owner tests in FL Studio only; Claude verifies DSP in this Linux container with
  offline tests before each push.

## Approaches considered
1. **GitHub Actions build (picked)** — no install for the owner, ~10 min per build.
2. Visual Studio locally — faster iteration but 10+ GB install and owner relays errors.
Pitch engine: **Signalsmith Stretch (MIT, picked)** — good quality pitch + independent formant;
~30 ms latency acceptable because pitch is only used on recorded vocals (reported to host).
Alternatives (own PSOLA, phase vocoder from scratch) rejected: more work, worse formants.

## Effects
| Effect | Color | Main knobs | Advanced |
|---|---|---|---|
| Delay | cyan | Time (tempo-synced divisions incl. dotted/triplet), Feedback, Dirt, Mix | Free-ms mode + ms, ping-pong, wobble (wow/flutter), low cut, high cut, ducking |
| Saturate | orange | Drive, Tone (dark↔bright tilt), Character (tape→hard clip→fold), Mix | pre low/high cut, output, oversampling |
| Pitch | magenta | Pitch ±12 st, Formant ±12 st, Mix | fine cents, quality |
| Crush | acid green | Smash (threshold+ratio macro), Punch, Dirt, Mix (parallel) | attack, release, ratio, sidechain HPF, output |

Delay character: inside the feedback loop each repeat passes a low-pass (darker each pass,
controlled by Dirt + high cut) and a soft saturator (dirtier), plus optional wobble.

## UI
Top row: chain tiles in processing order — drag to reorder, square button = on/off, click tile
to select. Master OUT knob on the right. Below: the selected effect's 4 big knobs and an
"ADVANCED" toggle that reveals extra controls. Effects not yet built show "coming soon".

## Left to the builder
Exact DSP math, knob ranges/defaults, smoothing times, fonts, sizes, code layout.
