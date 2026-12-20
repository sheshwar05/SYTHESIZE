# SYTHESIZE

Starter VST3 polyphonic synthesizer plugin built with **C++17**, **JUCE 8**, and **CMake**, compiled in the cloud via **GitHub Actions** (`windows-latest` / MSVC) so no local compiler or SDK installation is required.

- **Manufacturer:** Sheshwar
- **Format:** VST3 (Windows x64)
- **Pinned JUCE Version:** `8.0.12` (shallow clone via `FetchContent`)

---

## Project Layout

```text
SYTHESIZE/
├── .github/workflows/build.yml   # Windows x64 VST3 cloud build, verification, and artifact upload
├── .gitignore                    # Excludes build/dist/IDE outputs to keep the repo clean
├── CMakeLists.txt                # JUCE FetchContent setup + VST3-only plugin target
├── README.md                     # Build, install, and REAPER testing instructions
└── Source/
    ├── DSP/
    │   ├── SineVoice.h / .cpp    # Polyphonic sine oscillator voice + per-voice ADSR
    │   └── SynthEngine.h / .cpp  # Isolated 8-voice juce::Synthesiser wrapper
    ├── Prompt/
    │   └── README.md             # Architectural boundary for future prompt interpretation
    ├── PluginProcessor.h / .cpp  # JUCE AudioProcessor bridge (MIDI/audio -> SynthEngine)
    └── PluginEditor.h / .cpp     # Matte charcoal studio hardware UI shell
```

### Module Separation

- **DSP (`Source/DSP/`)**: Pure synthesis engine using `juce_audio_basics`. Knows nothing about the UI or future prompt logic. Pre-allocated voices, zero allocations in the audio callback.
- **Processor (`Source/PluginProcessor.*`)**: Bridges host MIDI/audio callbacks to `SynthEngine` and exposes read-only atomic/constexpr metadata to the editor.
- **UI (`Source/PluginEditor.*`)**: Studio hardware-inspired dark monochrome shell reserving bays for Oscillator, Filter, LFO, FX, and Prompt Input without unfinished/fake controls.
- **Prompt (`Source/Prompt/`)**: Reserved directory for future off-audio-thread prompt interpretation.

---

## Build in GitHub Actions (No Local Compiler Required)

1. Initialize a Git repository (if not already done) and push this folder to GitHub:
   ```powershell
   git init
   git add .
   git commit -m "Initial SYTHESIZE VST3 starter"
   git branch -M main
   git remote add origin https://github.com/<your-username>/SYTHESIZE.git
   git push -u origin main
   ```
2. Open your repository on GitHub and click the **Actions** tab.
3. Select the **Build SYTHESIZE VST3 (Windows)** workflow run (you can also trigger it manually via **Run workflow**).
4. Once it completes, scroll to the **Artifacts** section at the bottom of the run summary and download **`SYTHESIZE-Windows-VST3`**.

The workflow verifies that `SYTHESIZE.vst3/Contents/x86_64-win/SYTHESIZE.vst3` exists before uploading the artifact.

---

## Install on Windows

1. Extract the downloaded `SYTHESIZE-Windows-VST3.zip`.
2. Inside the extracted folder you will see the `SYTHESIZE.vst3` bundle folder.
3. Copy the entire `SYTHESIZE.vst3` folder into the standard Windows VST3 directory:
   ```text
   C:\Program Files\Common Files\VST3\
   ```
   *(Administrator permission is required to copy into `Program Files`. Do not rename the folder or remove files inside `Contents/`.)*
4. If you want to save disk space, you can delete the downloaded zip and extracted copy after moving `SYTHESIZE.vst3` into place.

---

## Test in REAPER

1. Open **REAPER**.
2. Rescan VST plugins:
   - Go to **Options -> Preferences -> Plug-ins -> VST**.
   - Confirm `C:\Program Files\Common Files\VST3` is in the **VST plug-in paths** list.
   - Click **Re-scan** -> **Re-scan VST paths for new/modified plug-ins**.
3. Create a track and load the instrument:
   - Press `Ctrl+T` to insert a new track.
   - Click **FX**, search for **`SYTHESIZE`**, and insert **`VST3i: SYTHESIZE (Sheshwar)`**.
4. Confirm the UI opens:
   - You should see the matte charcoal hardware shell displaying `SYTHESIZE`, `MIDI READY`, `01 / OSCILLATOR` (`SINE ACTIVE`), and the live host sample rate under `ENGINE / SPEC`.
5. Play MIDI notes to verify polyphonic sine audio:
   - Arm the track for recording (click the red circle button) and enable **Record Monitoring** (speaker icon).
   - Either play a MIDI keyboard, or open REAPER's built-in Virtual MIDI Keyboard with **`Alt+B`** (set track input to **Input: MIDI -> Virtual MIDI Keyboard -> All Channels**).
   - Play single notes and chords (up to 8 simultaneous voices) to verify clean attack/release envelopes, velocity response, and no clipping or clicks.
