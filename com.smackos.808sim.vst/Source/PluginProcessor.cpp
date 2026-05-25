#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "PadConfig.h"

// ---------------------------------------------------------------------------
// Parameter layout — 34 pads × 13 params = 442 total
// ---------------------------------------------------------------------------
juce::AudioProcessorValueTreeState::ParameterLayout
Smackos808Processor::createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    int padCount = 0;
    const PadConfig* pads = getPads (padCount);

    for (int i = 0; i < padCount; ++i)
    {
        auto pre = juce::String ("pad") + juce::String (i) + "_";

        layout.add (std::make_unique<juce::AudioParameterFloat> (
            pre + "pitch",  "Pad " + juce::String(i) + " Pitch",
            juce::NormalisableRange<float> (-24.0f, 24.0f, 1.0f), float (pads[i].defaultTranspose)));

        layout.add (std::make_unique<juce::AudioParameterFloat> (
            pre + "fine",   "Pad " + juce::String(i) + " Fine",
            juce::NormalisableRange<float> (-50.0f, 50.0f, 1.0f), float (pads[i].defaultFinetune)));

        layout.add (std::make_unique<juce::AudioParameterFloat> (
            pre + "volume", "Pad " + juce::String(i) + " Volume",
            juce::NormalisableRange<float> (-36.0f, 6.0f, 0.1f), pads[i].defaultVolume));

        layout.add (std::make_unique<juce::AudioParameterFloat> (
            pre + "vel",    "Pad " + juce::String(i) + " Vel",
            juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f), pads[i].defaultVelScale));

        layout.add (std::make_unique<juce::AudioParameterFloat> (
            pre + "pan",    "Pad " + juce::String(i) + " Pan",
            juce::NormalisableRange<float> (-1.0f, 1.0f, 0.01f), pads[i].defaultPan));

        layout.add (std::make_unique<juce::AudioParameterInt> (
            pre + "choke",  "Pad " + juce::String(i) + " Choke",
            -1, 7, pads[i].chokeGroup));

        layout.add (std::make_unique<juce::AudioParameterFloat> (
            pre + "attack", "Pad " + juce::String(i) + " Attack",
            juce::NormalisableRange<float> (0.1f, 500.0f, 0.1f, 0.3f), 0.1f));

        layout.add (std::make_unique<juce::AudioParameterFloat> (
            pre + "decay",  "Pad " + juce::String(i) + " Decay",
            juce::NormalisableRange<float> (1.0f, 5000.0f, 1.0f, 0.3f), 600.0f));

        layout.add (std::make_unique<juce::AudioParameterFloat> (
            pre + "sustain","Pad " + juce::String(i) + " Sustain",
            juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f), 1.0f));

        layout.add (std::make_unique<juce::AudioParameterFloat> (
            pre + "release","Pad " + juce::String(i) + " Release",
            juce::NormalisableRange<float> (1.0f, 2000.0f, 1.0f, 0.3f), 50.0f));

        layout.add (std::make_unique<juce::AudioParameterFloat> (
            pre + "fcut",   "Pad " + juce::String(i) + " Cutoff",
            juce::NormalisableRange<float> (20.0f, 20000.0f, 1.0f, 0.3f), 20000.0f));

        layout.add (std::make_unique<juce::AudioParameterFloat> (
            pre + "fres",   "Pad " + juce::String(i) + " Resonance",
            juce::NormalisableRange<float> (0.1f, 10.0f, 0.01f), 0.7f));

        layout.add (std::make_unique<juce::AudioParameterInt> (
            pre + "ftype",  "Pad " + juce::String(i) + " Filter Type",
            0, 2, 0));
    }

    return layout;
}

// ---------------------------------------------------------------------------
// Constructor / Destructor
// ---------------------------------------------------------------------------
Smackos808Processor::Smackos808Processor()
    : AudioProcessor (BusesProperties()
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "Smackos808", createParameterLayout())
{
    int padCount = 0;
    const PadConfig* pads = getPads (padCount);

    // Load sounds
    for (int i = 0; i < padCount; ++i)
    {
        auto* sound = new DrumPadSound (pads[i]);
        sound->setPadIndex (i);
        synth.addSound (sound);
    }

    // Add voices (64 polyphonic voices)
    for (int v = 0; v < 64; ++v)
        synth.addVoice (new DrumVoice (apvts));
}

Smackos808Processor::~Smackos808Processor() {}

// ---------------------------------------------------------------------------
// Preparation
// ---------------------------------------------------------------------------
void Smackos808Processor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    synth.setCurrentPlaybackSampleRate (sampleRate);

    for (int v = 0; v < synth.getNumVoices(); ++v)
        if (auto* voice = dynamic_cast<DrumVoice*> (synth.getVoice (v)))
            voice->prepareToPlay (sampleRate, samplesPerBlock);
}

void Smackos808Processor::releaseResources() {}

bool Smackos808Processor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

// ---------------------------------------------------------------------------
// processBlock
// ---------------------------------------------------------------------------
void Smackos808Processor::processBlock (juce::AudioBuffer<float>& buffer,
                                         juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();

    // Handle choke groups: scan incoming note-ons and silence same-group voices
    for (const auto metadata : midiMessages)
    {
        const auto msg = metadata.getMessage();
        if (msg.isNoteOn() && msg.getVelocity() > 0)
        {
            int note = msg.getNoteNumber();
            // Find which pad this note triggers
            for (int s = 0; s < synth.getNumSounds(); ++s)
            {
                auto* sound = dynamic_cast<DrumPadSound*> (synth.getSound (s).get());
                if (sound && sound->getMidiNote() == note)
                    applyChokeGroups (sound->getPadIndex());
            }
        }
    }

    synth.renderNextBlock (buffer, midiMessages, 0, buffer.getNumSamples());
}

void Smackos808Processor::applyChokeGroups (int triggeringPadIndex)
{
    // Find the choke group of the triggering pad
    int padCount = 0;
    const PadConfig* pads = getPads (padCount);
    if (triggeringPadIndex < 0 || triggeringPadIndex >= padCount) return;

    // Read live choke value (user may change it)
    auto chokeId = juce::String ("pad") + juce::String (triggeringPadIndex) + "_choke";
    auto* chokeParam = apvts.getRawParameterValue (chokeId);
    int chokeGroup = chokeParam ? (int) chokeParam->load() : pads[triggeringPadIndex].chokeGroup;

    if (chokeGroup < 0) return; // no choke

    // Stop all active voices whose sound belongs to the same choke group
    for (int v = 0; v < synth.getNumVoices(); ++v)
    {
        auto* voice = dynamic_cast<DrumVoice*> (synth.getVoice (v));
        if (!voice || !voice->isVoiceActive()) continue;
        int activePad = voice->getActivePadIndex();
        if (activePad < 0 || activePad >= padCount) continue;

        auto chkId = juce::String ("pad") + juce::String (activePad) + "_choke";
        auto* cp   = apvts.getRawParameterValue (chkId);
        int   cg   = cp ? (int) cp->load() : pads[activePad].chokeGroup;

        if (cg == chokeGroup && activePad != triggeringPadIndex)
            voice->stopNote (0.0f, false);
    }
}

// ---------------------------------------------------------------------------
// State persistence
// ---------------------------------------------------------------------------
void Smackos808Processor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void Smackos808Processor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml (getXmlFromBinary (data, sizeInBytes));
    if (xml && xml->hasTagName (apvts.state.getType()))
        apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

// ---------------------------------------------------------------------------
// Entry point
// ---------------------------------------------------------------------------
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new Smackos808Processor();
}
