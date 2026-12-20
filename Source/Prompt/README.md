# Legacy Prompt Boundary Note

The active, decoupled prompt-to-patch interpreter lives at:
- `Source/PromptInterpreter.h`
- `Source/PromptInterpreter.cpp`

It maps natural-language sonic descriptions strictly onto abstract acoustic and
technical dimensions (no artist shortcuts or preset tables), emits clamped parameter
assignments on the message thread, and never touches audio-thread DSP objects directly.
