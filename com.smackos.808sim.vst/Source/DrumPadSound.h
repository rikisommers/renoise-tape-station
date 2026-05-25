#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "PadConfig.h"

/**
 * DrumPadSound — holds one sample buffer loaded from BinaryData.
 * Responds to exactly one MIDI note.
 */
class DrumPadSound : public juce::SynthesiserSound
{
public:
    explicit DrumPadSound (const PadConfig& cfg);

    bool appliesToNote    (int midiNoteNumber) override;
    bool appliesToChannel (int /*midiChannel*/) override { return true; }

    const juce::AudioBuffer<float>& getBuffer()  const { return buffer; }
    int   getMidiNote()   const { return midiNote; }
    int   getPadIndex()   const { return padIndex; }
    int   getChokeGroup() const { return chokeGroup; }

    // Set after construction so the sound knows its position in the 34-pad array
    void setPadIndex (int idx) { padIndex = idx; }

private:
    juce::AudioBuffer<float> buffer;
    int midiNote   = 36;
    int padIndex   = 0;
    int chokeGroup = -1;
};
