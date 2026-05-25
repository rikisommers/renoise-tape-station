#include "DrumVoice.h"
#include <cmath>

DrumVoice::DrumVoice (juce::AudioProcessorValueTreeState& apvtsRef)
    : apvts (apvtsRef)
{
}

bool DrumVoice::canPlaySound (juce::SynthesiserSound* sound)
{
    return dynamic_cast<DrumPadSound*> (sound) != nullptr;
}

// -------------------------------------------------------------------------
// prepareToPlay — called by PluginProcessor
// -------------------------------------------------------------------------
void DrumVoice::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate;
    currentBlockSize  = samplesPerBlock;

    adsr.setSampleRate (sampleRate);

    juce::dsp::ProcessSpec spec;
    spec.sampleRate       = sampleRate;
    spec.maximumBlockSize = (juce::uint32) samplesPerBlock;
    spec.numChannels      = 2;
    filter.prepare (spec);
    filter.reset();
}

// -------------------------------------------------------------------------
// startNote
// -------------------------------------------------------------------------
void DrumVoice::startNote (int /*midiNoteNumber*/, float vel,
                            juce::SynthesiserSound* sound,
                            int /*pitchWheelPos*/)
{
    auto* drumSound = dynamic_cast<DrumPadSound*> (sound);
    if (drumSound == nullptr) return;

    activePadIndex = drumSound->getPadIndex();
    sampleBuffer   = &drumSound->getBuffer();
    readPos        = 0.0;
    velocity       = vel;

    // ---- ADSR params ----
    auto paramId = [&] (const char* suffix) {
        return juce::String ("pad") + juce::String (activePadIndex) + "_" + suffix;
    };

    auto* pAttack  = apvts.getRawParameterValue (paramId ("attack"));
    auto* pDecay   = apvts.getRawParameterValue (paramId ("decay"));
    auto* pSustain = apvts.getRawParameterValue (paramId ("sustain"));
    auto* pRelease = apvts.getRawParameterValue (paramId ("release"));

    juce::ADSR::Parameters adsrParams;
    adsrParams.attack  = (pAttack  ? pAttack ->load()  : 0.001f) / 1000.0f;
    adsrParams.decay   = (pDecay   ? pDecay  ->load()  : 600.0f) / 1000.0f;
    adsrParams.sustain = (pSustain ? pSustain->load()  : 1.0f);
    adsrParams.release = (pRelease ? pRelease->load()  : 50.0f)  / 1000.0f;
    adsr.setParameters (adsrParams);
    adsr.noteOn();

    // ---- Playback rate from pitch + fine ----
    auto* pPitch = apvts.getRawParameterValue (paramId ("pitch"));
    auto* pFine  = apvts.getRawParameterValue (paramId ("fine"));
    float semis  = (pPitch ? pPitch->load() : 0.0f) + (pFine ? pFine->load() : 0.0f) / 100.0f;
    playRate = std::pow (2.0, semis / 12.0);

    // ---- Filter state ----
    filter.reset();
    auto* pFcut  = apvts.getRawParameterValue (paramId ("fcut"));
    auto* pFres  = apvts.getRawParameterValue (paramId ("fres"));
    auto* pFtype = apvts.getRawParameterValue (paramId ("ftype"));

    float cutoff = pFcut  ? pFcut ->load() : 20000.0f;
    float res    = pFres  ? pFres ->load() : 0.7f;
    int   ftype  = pFtype ? (int) pFtype->load() : 0;

    filter.setCutoffFrequency (cutoff);
    filter.setResonance (res);
    using Type = juce::dsp::StateVariableTPTFilterType;
    if (ftype == 1)      filter.setType (Type::highpass);
    else if (ftype == 2) filter.setType (Type::bandpass);
    else                 filter.setType (Type::lowpass);
}

// -------------------------------------------------------------------------
// stopNote
// -------------------------------------------------------------------------
void DrumVoice::stopNote (float /*velocity*/, bool allowTailOff)
{
    if (allowTailOff)
        adsr.noteOff();
    else
        clearCurrentNote();
}

// -------------------------------------------------------------------------
// renderNextBlock
// -------------------------------------------------------------------------
void DrumVoice::renderNextBlock (juce::AudioBuffer<float>& outputBuffer,
                                  int startSample, int numSamples)
{
    if (sampleBuffer == nullptr || !adsr.isActive())
    {
        clearCurrentNote();
        return;
    }

    const int numSrcChannels = sampleBuffer->getNumChannels();
    const int numSrcFrames   = sampleBuffer->getNumSamples();
    const int numOutChannels = outputBuffer.getNumChannels();

    // Per-pad params
    auto paramId = [&] (const char* suffix) {
        return juce::String ("pad") + juce::String (activePadIndex) + "_" + suffix;
    };
    auto* pVol = apvts.getRawParameterValue (paramId ("volume"));
    auto* pVel = apvts.getRawParameterValue (paramId ("vel"));
    auto* pPan = apvts.getRawParameterValue (paramId ("pan"));

    float volDb    = pVol ? pVol->load() : -12.0f;
    float volLin   = std::pow (10.0f, volDb / 20.0f);
    float velScale = pVel ? pVel->load() : 0.75f;
    float pan      = pPan ? pPan->load() : 0.0f; // -1..+1

    // Velocity scaling: full vol at vel=1, reduced by (1-velScale) at vel=0
    float velFactor = 1.0f - velScale + velScale * velocity;
    float gainL = volLin * velFactor * std::sqrt (0.5f * (1.0f - pan));
    float gainR = volLin * velFactor * std::sqrt (0.5f * (1.0f + pan));

    // Update filter params each block
    auto* pFcut  = apvts.getRawParameterValue (paramId ("fcut"));
    auto* pFres  = apvts.getRawParameterValue (paramId ("fres"));
    auto* pFtype = apvts.getRawParameterValue (paramId ("ftype"));
    if (pFcut) filter.setCutoffFrequency (pFcut->load());
    if (pFres) filter.setResonance       (pFres->load());
    if (pFtype)
    {
        using Type = juce::dsp::StateVariableTPTFilterType;
        int ftype = (int) pFtype->load();
        if      (ftype == 1) filter.setType (Type::highpass);
        else if (ftype == 2) filter.setType (Type::bandpass);
        else                 filter.setType (Type::lowpass);
    }

    for (int i = 0; i < numSamples; ++i)
    {
        if (!adsr.isActive()) { clearCurrentNote(); break; }

        // Linear interpolation of sample
        int    pos0 = (int) readPos;
        double frac = readPos - pos0;

        if (pos0 >= numSrcFrames) { clearCurrentNote(); break; }

        auto getSample = [&] (int channel, int frame) -> float {
            channel = std::min (channel, numSrcChannels - 1);
            frame   = std::min (frame,   numSrcFrames   - 1);
            return sampleBuffer->getSample (channel, frame);
        };

        float sL = (float) ((1.0 - frac) * getSample (0, pos0) + frac * getSample (0, pos0 + 1));
        float sR = (numSrcChannels > 1)
                   ? (float) ((1.0 - frac) * getSample (1, pos0) + frac * getSample (1, pos0 + 1))
                   : sL;

        // Apply filter (process per-sample on L channel; share result for mono)
        sL = filter.processSample (0, sL);
        sR = (numSrcChannels > 1) ? filter.processSample (1, sR) : sL;

        // ADSR
        float env = adsr.getNextSample();

        // Mix to output
        if (numOutChannels > 0) outputBuffer.addSample (0, startSample + i, sL * gainL * env);
        if (numOutChannels > 1) outputBuffer.addSample (1, startSample + i, sR * gainR * env);

        readPos += playRate;
    }
}
