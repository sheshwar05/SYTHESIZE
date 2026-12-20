#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

namespace sythesize::params
{

// 01 / Oscillator & Amp Envelope
inline constexpr auto kOsc1Wave     = "osc1Wave";
inline constexpr auto kOsc2Wave     = "osc2Wave";
inline constexpr auto kOscMix       = "oscMix";
inline constexpr auto kOsc2Semi     = "osc2Semi";
inline constexpr auto kUnisonVoices = "unisonVoices";
inline constexpr auto kUnisonDetune = "unisonDetune";
inline constexpr auto kStereoSpread = "stereoSpread";
inline constexpr auto kSubLevel     = "subLevel";
inline constexpr auto kNoiseLevel   = "noiseLevel";
inline constexpr auto kPlayMode     = "playMode";
inline constexpr auto kGlideTime    = "glideTime";

inline constexpr auto kAmpAttack    = "ampAttack";
inline constexpr auto kAmpDecay     = "ampDecay";
inline constexpr auto kAmpSustain   = "ampSustain";
inline constexpr auto kAmpRelease   = "ampRelease";

// 02 / Filter
inline constexpr auto kFilterCutoff = "filterCutoff";
inline constexpr auto kFilterRes    = "filterRes";
inline constexpr auto kFilterDrive  = "filterDrive";
inline constexpr auto kFilterEnvAmt = "filterEnvAmt";

// 03 / LFO
inline constexpr auto kLfoRate      = "lfoRate";
inline constexpr auto kLfoDepth     = "lfoDepth";
inline constexpr auto kLfoTarget    = "lfoTarget";
inline constexpr auto kLfoWave      = "lfoWave";

// 04 / FX
inline constexpr auto kFxDistort       = "fxDistort";
inline constexpr auto kFxChorus        = "fxChorus";
inline constexpr auto kFxDelayTime     = "fxDelayTime";
inline constexpr auto kFxDelayFeedback = "fxDelayFeedback";
inline constexpr auto kFxDelayMix      = "fxDelayMix";
inline constexpr auto kFxReverbSize    = "fxReverbSize";
inline constexpr auto kFxReverbMix     = "fxReverbMix";

// Master
inline constexpr auto kMasterGain = "masterGain";

juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

} // namespace sythesize::params
