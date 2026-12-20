#pragma once

#include <array>
#include <cstdint>

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_dsp/juce_dsp.h>

#include "DSP/SynthParams.h"

namespace sythesize::dsp
{

class SynthVoice;

/**
 * Self-contained polyphonic synthesis engine and global stereo FX rack.
 * Strictly separated from UI, APVTS, and PromptInterpreter logic.
 * Zero heap allocations and zero locks inside the audio callback.
 */
class SynthEngine final
{
public:
    static constexpr int kNumVoices    = 16;
    static constexpr int kNoteStackCap = 16;

    SynthEngine();

    void prepare (double sampleRate, int maxBlockSize);
    void reset();

    void updateParameters (const SynthParams& newParams) noexcept;

    /** Real-time safe: sample-accurate MIDI dispatch, voice rendering, and stereo FX. */
    void process (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages);

    static constexpr int getVoiceCount() noexcept { return kNumVoices; }

    /** Lightweight read-only voice telemetry for headless DSP testing. */
    int getActiveVoiceCount() const noexcept;

private:
    float advanceLfo (int numSamples) noexcept;
    void  renderVoices (juce::AudioBuffer<float>& buffer, int startSample, int numSamples) noexcept;
    void  processFxChain (juce::AudioBuffer<float>& buffer) noexcept;

    void handleMidiMessage (const juce::MidiMessage& msg) noexcept;
    void handleNoteOn (int midiNote, float velocity) noexcept;
    void handleNoteOff (int midiNote) noexcept;
    void handleSustainPedal (bool isDown) noexcept;
    void handleAllNotesOff (bool allowTailOff) noexcept;
    void handleModeChange (int newMode) noexcept;

    int  allocatePolyVoice (int midiNote) noexcept;
    void pushMonoNote (int midiNote, float velocity) noexcept;
    void removeMonoNote (int midiNote) noexcept;
    int  findHighestStackIndexWithHeldNote() const noexcept;

    SynthParams activeParams;
    int         currentPlayMode = static_cast<int> (PlayMode::Poly);
    float       currentLfoValue = 0.0f;

    juce::Synthesiser                     synth;
    std::array<SynthVoice*, kNumVoices>   voices {};
    std::array<std::uint64_t, kNumVoices> voiceStartOrder {};
    std::array<bool, kNumVoices>          voiceSustained {};
    std::uint64_t                         noteOrderCounter = 0;

    // Fixed-size last-note-priority stack for Mono / Legato modes (zero heap allocations).
    std::array<int, kNoteStackCap>   monoNoteStack {};
    std::array<float, kNoteStackCap> monoNoteVel {};
    int                              monoNoteCount = 0;

    // Sustain pedal (CC64) state across all modes.
    bool                  sustainPedalDown = false;
    std::array<bool, 128> physicallyHeldNotes {};
    std::array<bool, 128> sustainedNotes {};

    int    currentPitchWheel = 8192;
    double lastPlayedFreqHz  = 0.0;
    double sampleRateHz      = 44100.0;

    // Global LFO state
    double        lfoPhase     = 0.0;
    float         driftTarget  = 0.0f;
    float         driftCurrent = 0.0f;
    std::uint32_t lfoRngState  = 0x9e3779b9u;

    // Global FX state
    juce::dsp::Chorus<float> chorus;
    juce::Reverb             reverb;

    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Linear> delayL { 96000 };
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Linear> delayR { 96000 };

    float smoothedDelayTime  = 0.32f;
    float smoothedMasterGain = 0.78f;
    float delayLpStateL      = 0.0f;
    float delayLpStateR      = 0.0f;
};

} // namespace sythesize::dsp
