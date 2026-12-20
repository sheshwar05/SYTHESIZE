#include "DSP/SineVoice.h"

#include <cmath>

namespace sythesize::dsp
{

SineVoice::SineVoice()
{
    adsrParams.attack  = kDefaultAttackSeconds;
    adsrParams.decay   = kDefaultDecaySeconds;
    adsrParams.sustain = kDefaultSustainLevel;
    adsrParams.release = kDefaultReleaseSeconds;

    adsr.setSampleRate (sampleRateHz);
    adsr.setParameters (adsrParams);
}

bool SineVoice::canPlaySound (juce::SynthesiserSound* sound)
{
    return dynamic_cast<SineSound*> (sound) != nullptr;
}

void SineVoice::setCurrentPlaybackSampleRate (double newRate)
{
    juce::SynthesiserVoice::setCurrentPlaybackSampleRate (newRate);

    if (newRate > 0.0)
    {
        sampleRateHz = newRate;
        adsr.setSampleRate (newRate);
    }
}

void SineVoice::startNote (int midiNoteNumber,
                           float velocity,
                           juce::SynthesiserSound* /*sound*/,
                           int /*currentPitchWheelPosition*/)
{
    const double rate        = getSampleRate() > 0.0 ? getSampleRate() : sampleRateHz;
    const double frequencyHz = juce::MidiMessage::getMidiNoteInHertz (midiNoteNumber);

    phaseIncrement = juce::MathConstants<double>::twoPi * frequencyHz / rate;
    currentPhase   = 0.0;
    noteGain       = velocity * kVoiceHeadroomGain;

    adsr.noteOn();
}

void SineVoice::stopNote (float /*velocity*/, bool allowTailOff)
{
    if (allowTailOff)
    {
        adsr.noteOff();
    }
    else
    {
        adsr.reset();
        clearCurrentNote();
        phaseIncrement = 0.0;
        currentPhase   = 0.0;
        noteGain       = 0.0f;
    }
}

void SineVoice::pitchWheelMoved (int /*newPitchWheelValue*/)
{
}

void SineVoice::controllerMoved (int /*controllerNumber*/, int /*newControllerValue*/)
{
}

void SineVoice::renderNextBlock (juce::AudioBuffer<float>& outputBuffer,
                                 int startSample,
                                 int numSamples)
{
    if (! isVoiceActive())
        return;

    if (! adsr.isActive())
    {
        clearCurrentNote();
        phaseIncrement = 0.0;
        currentPhase   = 0.0;
        noteGain       = 0.0f;
        return;
    }

    const int numChannels = outputBuffer.getNumChannels();

    for (int sampleIndex = 0; sampleIndex < numSamples; ++sampleIndex)
    {
        const float envValue    = adsr.getNextSample();
        const float sampleValue = static_cast<float> (std::sin (currentPhase)) * noteGain * envValue;

        for (int channel = 0; channel < numChannels; ++channel)
            outputBuffer.addSample (channel, startSample + sampleIndex, sampleValue);

        currentPhase += phaseIncrement;
        if (currentPhase >= juce::MathConstants<double>::twoPi)
            currentPhase -= juce::MathConstants<double>::twoPi;

        if (! adsr.isActive())
        {
            clearCurrentNote();
            phaseIncrement = 0.0;
            currentPhase   = 0.0;
            noteGain       = 0.0f;
            break;
        }
    }
}

} // namespace sythesize::dsp
