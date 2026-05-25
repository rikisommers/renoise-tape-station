#include "DrumPadSound.h"

DrumPadSound::DrumPadSound (const PadConfig& cfg)
    : midiNote   (cfg.midiNote),
      chokeGroup (cfg.chokeGroup)
{
    // Decode WAV from BinaryData into an AudioBuffer<float>
    juce::MemoryInputStream mis (cfg.data, static_cast<size_t> (cfg.size), false);
    juce::WavAudioFormat    wavFmt;

    std::unique_ptr<juce::AudioFormatReader> reader (
        wavFmt.createReaderFor (&mis, false));

    if (reader != nullptr)
    {
        buffer.setSize ((int) reader->numChannels, (int) reader->lengthInSamples);
        reader->read (&buffer, 0, (int) reader->lengthInSamples, 0, true, true);
    }
}

bool DrumPadSound::appliesToNote (int midiNoteNumber)
{
    return midiNoteNumber == midiNote;
}
