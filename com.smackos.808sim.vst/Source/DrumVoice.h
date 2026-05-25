#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_dsp/juce_dsp.h>
#include "DrumPadSound.h"

/**
 * DrumVoice — full DSP pipeline for one drum pad trigger:
 *   readPos → linear interp → ADSR → StateVariable filter → gain/pan → out
 *
 * Reads per-pad parameters live from an AudioProcessorValueTreeState
 * so knob changes take effect immediately.
 */
class DrumVoice : public juce::SynthesiserVoice
{
public:
    explicit DrumVoice (juce::AudioProcessorValueTreeState& apvts);

    bool canPlaySound (juce::SynthesiserSound* sound) override;

    void startNote (int midiNoteNumber, float velocity,
                    juce::SynthesiserSound* sound,
                    int currentPitchWheelPosition) override;

    void stopNote (float velocity, bool allowTailOff) override;

    void pitchWheelMoved (int) override {}
    void controllerMoved  (int, int) override {}

    void renderNextBlock (juce::AudioBuffer<float>& outputBuffer,
                          int startSample, int numSamples) override;

    void prepareToPlay (double sampleRate, int samplesPerBlock);

    int getActivePadIndex() const { return activePadIndex; }

private:
    juce::AudioProcessorValueTreeState& apvts;

    // Current sample being played
    const juce::AudioBuffer<float>* sampleBuffer = nullptr;
    double readPos    = 0.0;
    double playRate   = 1.0;
    float  velocity   = 1.0f;
    int    activePadIndex = -1;

    juce::ADSR                                   adsr;
    juce::dsp::StateVariableTPTFilter<float>     filter;

    double currentSampleRate = 44100.0;
    int    currentBlockSize  = 512;
};
