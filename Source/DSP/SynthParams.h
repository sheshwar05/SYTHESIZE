#pragma once

namespace sythesize::dsp
{

enum class Waveform : int
{
    Sine     = 0,
    Saw      = 1,
    Square   = 2,
    Triangle = 3
};

enum class PlayMode : int
{
    Poly   = 0,
    Mono   = 1,
    Legato = 2
};

enum class LfoTarget : int
{
    Cutoff = 0,
    Pitch  = 1,
    Both   = 2
};

enum class LfoWave : int
{
    Sine  = 0,
    Tri   = 1,
    Drift = 2
};

/**
 * Plain POD parameter snapshot consumed by the DSP engine each audio block.
 * Zero heap allocations, zero locks, zero dependency on APVTS, UI, or prompt code.
 */
struct SynthParams
{
    // 01 / Oscillator
    int   osc1Wave     = static_cast<int> (Waveform::Saw);
    int   osc2Wave     = static_cast<int> (Waveform::Sine);
    float oscMix       = 0.35f;
    int   osc2Semi     = 0;
    int   unisonVoices = 2;
    float unisonDetune = 12.0f;
    float stereoSpread = 0.45f;
    float subLevel     = 0.20f;
    float noiseLevel   = 0.04f;
    int   playMode     = static_cast<int> (PlayMode::Poly);
    float glideTime    = 0.0f;

    // Amp ADSR
    float ampAttack    = 0.015f;
    float ampDecay     = 0.28f;
    float ampSustain   = 0.68f;
    float ampRelease   = 0.38f;

    // 02 / Filter
    float filterCutoff = 3800.0f;
    float filterRes    = 0.18f;
    float filterDrive  = 0.12f;
    float filterEnvAmt = 0.35f;

    // 03 / LFO
    float lfoRate      = 1.20f;
    float lfoDepth     = 0.18f;
    int   lfoTarget    = static_cast<int> (LfoTarget::Cutoff);
    int   lfoWave      = static_cast<int> (LfoWave::Sine);

    // 04 / FX
    float fxDistort       = 0.08f;
    float fxChorus        = 0.22f;
    float fxDelayTime     = 0.32f;
    float fxDelayFeedback = 0.28f;
    float fxDelayMix      = 0.16f;
    float fxReverbSize    = 0.45f;
    float fxReverbMix     = 0.18f;

    // Master
    float masterGain = 0.78f;
};

} // namespace sythesize::dsp
