# Prompt Interpretation Module (Reserved)

This directory marks the strict architectural boundary for future natural-language
prompt-to-parameter interpretation.

Design rules when this module is introduced in a later milestone:

1. **No audio-thread work**: Parsing, validation, and any model/API calls run strictly
   off the audio thread (message thread or dedicated worker thread).
2. **One-way typed output**: Prompt logic must emit plain, clamped parameter snapshots
   (for example, via a lock-free queue or JUCE APVTS atomic parameter updates) that the
   processor/DSP layer consumes safely.
3. **Zero reverse coupling**: `Source/DSP/` must never include headers from
   `Source/Prompt/` or depend on networking, JSON, or UI types.

No source files are compiled from this directory in the current starter milestone.
