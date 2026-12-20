#pragma once

#include <juce_core/juce_core.h>

#include <vector>

namespace sythesize
{

struct ParameterAssignment
{
    const char* paramId = nullptr;
    float       value   = 0.0f;
};

struct PromptPatchResult
{
    bool                                valid = false;
    juce::String                        summary;
    std::vector<ParameterAssignment>    assignments;
};

/**
 * Abstract sonic-descriptor-to-patch interpreter.
 *
 * Maps natural-language acoustic and technical descriptors (warmth, darkness,
 * harmonic richness, tonal density, transient sharpness, modulation movement,
 * saturation, spatial depth, stereo width, vintage drift, air/texture, sub weight,
 * sustain length, resonance character) into an original multi-layer parameter set.
 *
 * Intentionally contains zero artist/track/preset shortcut tables and has no
 * dependency on DSP or UI components.
 */
class PromptInterpreter final
{
public:
    static PromptPatchResult interpret (const juce::String& rawPrompt);
};

} // namespace sythesize
