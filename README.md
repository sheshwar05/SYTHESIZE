# SYTHESIZE

Polyphonic analog-modeled VST3 synthesizer plugin built with **C++17**, **JUCE 8**, and **CMake**, compiled in the cloud via **GitHub Actions** (`windows-latest` / MSVC) so no local compiler or SDK installation is required.

- **Manufacturer:** Sheshwar
- **Version:** `0.2.0`
- **Format:** VST3 (Windows x64)
- **Pinned JUCE Version:** `8.0.12` (shallow clone via `FetchContent`)

---

## Features

All controls are bound via `AudioProcessorValueTreeState` (APVTS) for real-time audio shaping, DAW automation, and project state recall:

- **01 / Oscillator & Amp ADSR** — Dual PolyBLEP oscillators (`Sine`, `Saw`, `Square`, `Triangle`), Mix, OSC 2 Semitone offset (`-24` to `+24 st`), Unison (`1–4` voices), Detune, Stereo Spread, Sub oscillator, Air/Noise layer, and full Attack / Decay / Sustain / Release envelope.
- **02 / Filter** — Per-voice stereo Zero-Delay-Feedback TPT Low-Pass Filter with Cutoff, Resonance, pre-filter analog Drive, and bipolar Filter Envelope Amount.
- **03 / LFO** — Global modulator (`Sine`, `Tri`, smooth random `Drift`) with Rate, Depth, and Target routing (`Cutoff`, `Pitch`, `Both`).
- **04 / FX Rack** — Warm Distortion/Drive, Stereo Chorus/Width, Stereo Dotted Ping-Pong Delay (Time, Feedback, Mix), Stereo Reverb (Size, Mix), and Master Gain with soft safety limiting.
- **05 / Prompt Input** — Editable prompt bar + `GENERATE` button powered by `Source/PromptInterpreter.*`. Interprets natural-language descriptions strictly as abstract acoustic and technical dimensions (warmth, brightness, harmonic richness, tonal density, stereo width, transient sharpness, modulation movement, saturation, spatial depth, vintage drift, air/texture, sub weight, sustain length, resonance character) with **no artist names or hardcoded preset shortcuts**, automatically updating every real synth knob.

---

## Build & Install

1. Every push to `main` runs **Build SYTHESIZE VST3 (Windows)** in GitHub Actions:
   https://github.com/sheshwar05/SYTHESIZE/actions
2. Download the **`SYTHESIZE-Windows-VST3`** artifact from the completed run.
3. Extract and copy **`SYTHESIZE.vst3`** into `C:\Program Files\Common Files\VST3\`.
4. In **REAPER**, go to **Options -> Preferences -> Plug-ins -> VST -> Re-scan**, add a track (`Ctrl+T`), and insert **`VST3i: SYTHESIZE (Sheshwar)`**.
5. Arm the track with **Record Monitoring** enabled and play via a MIDI controller or REAPER's Virtual MIDI Keyboard (`Alt+B`).
