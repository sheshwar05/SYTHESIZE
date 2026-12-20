#include "Parameters.h"

namespace sythesize::params
{

juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> layout;
    layout.reserve (32);

    const juce::StringArray waveChoices   { "SINE", "SAW", "SQUARE", "TRI" };
    const juce::StringArray playModes     { "POLY", "MONO", "LEGATO" };
    const juce::StringArray lfoTargets    { "CUTOFF", "PITCH", "BOTH" };
    const juce::StringArray lfoWaves      { "SINE", "TRI", "DRIFT" };

    // 01 / Oscillator
    layout.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { kOsc1Wave, 1 }, "OSC 1 Wave", waveChoices, 1));
    layout.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { kOsc2Wave, 1 }, "OSC 2 Wave", waveChoices, 0));
    layout.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { kOscMix, 1 }, "OSC Mix",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.35f));
    layout.push_back (std::make_unique<juce::AudioParameterInt> (
        juce::ParameterID { kOsc2Semi, 1 }, "OSC 2 Semitone", -24, 24, 0));
    layout.push_back (std::make_unique<juce::AudioParameterInt> (
        juce::ParameterID { kUnisonVoices, 1 }, "Unison Voices", 1, 4, 2));
    layout.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { kUnisonDetune, 1 }, "Unison Detune",
        juce::NormalisableRange<float> (0.0f, 60.0f, 0.1f, 0.7f), 12.0f));
    layout.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { kStereoSpread, 1 }, "Stereo Spread",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.45f));
    layout.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { kSubLevel, 1 }, "Sub Level",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.20f));
    layout.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { kNoiseLevel, 1 }, "Noise Level",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.04f));
    layout.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { kPlayMode, 1 }, "Play Mode", playModes, 0));
    layout.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { kGlideTime, 1 }, "Glide",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f, 0.45f), 0.0f));

    // Amp ADSR
    layout.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { kAmpAttack, 1 }, "Attack",
        juce::NormalisableRange<float> (0.001f, 4.0f, 0.001f, 0.35f), 0.015f));
    layout.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { kAmpDecay, 1 }, "Decay",
        juce::NormalisableRange<float> (0.005f, 5.0f, 0.001f, 0.35f), 0.28f));
    layout.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { kAmpSustain, 1 }, "Sustain",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.68f));
    layout.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { kAmpRelease, 1 }, "Release",
        juce::NormalisableRange<float> (0.005f, 6.0f, 0.001f, 0.35f), 0.38f));

    // 02 / Filter
    layout.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { kFilterCutoff, 1 }, "Filter Cutoff",
        juce::NormalisableRange<float> (25.0f, 18000.0f, 0.1f, 0.28f), 3800.0f));
    layout.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { kFilterRes, 1 }, "Filter Resonance",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.18f));
    layout.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { kFilterDrive, 1 }, "Filter Drive",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.12f));
    layout.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { kFilterEnvAmt, 1 }, "Filter Env Amount",
        juce::NormalisableRange<float> (-1.0f, 1.0f, 0.001f), 0.35f));

    // 03 / LFO
    layout.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { kLfoRate, 1 }, "LFO Rate",
        juce::NormalisableRange<float> (0.05f, 18.0f, 0.01f, 0.38f), 1.20f));
    layout.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { kLfoDepth, 1 }, "LFO Depth",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.18f));
    layout.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { kLfoTarget, 1 }, "LFO Target", lfoTargets, 0));
    layout.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { kLfoWave, 1 }, "LFO Wave", lfoWaves, 0));

    // 04 / FX
    layout.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { kFxDistort, 1 }, "Distortion",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.08f));
    layout.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { kFxChorus, 1 }, "Chorus",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.22f));
    layout.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { kFxDelayTime, 1 }, "Delay Time",
        juce::NormalisableRange<float> (0.02f, 0.90f, 0.001f, 0.6f), 0.32f));
    layout.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { kFxDelayFeedback, 1 }, "Delay Feedback",
        juce::NormalisableRange<float> (0.0f, 0.85f, 0.001f), 0.28f));
    layout.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { kFxDelayMix, 1 }, "Delay Mix",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.16f));
    layout.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { kFxReverbSize, 1 }, "Reverb Size",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.45f));
    layout.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { kFxReverbMix, 1 }, "Reverb Mix",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.18f));

    // Master
    layout.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { kMasterGain, 1 }, "Master Gain",
        juce::NormalisableRange<float> (0.0f, 1.5f, 0.001f), 0.78f));

    return { layout.begin(), layout.end() };
}

} // namespace sythesize::params
