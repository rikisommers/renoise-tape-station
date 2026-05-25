#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"

/**
 * PluginEditor — 600×500 UI
 *
 * Layout:
 *   Row 0 (y=0..30)    : title bar
 *   Row 1 (y=30..150)  : pad grid (34 pads, 4 rows of ~9)
 *   Row 2 (y=150..500) : per-pad controls (shown for selected pad)
 */
class Smackos808Editor : public juce::AudioProcessorEditor,
                          private juce::Button::Listener
{
public:
    explicit Smackos808Editor (Smackos808Processor&);
    ~Smackos808Editor() override;

    void paint   (juce::Graphics&) override;
    void resized () override;

private:
    Smackos808Processor& processor;

    // --- Pad grid buttons ---
    static constexpr int NUM_PADS = 34;
    juce::TextButton padButtons[NUM_PADS];
    int selectedPad = 0;

    // --- Per-pad parameter controls ---
    // Knobs / sliders
    juce::Slider sldPitch, sldFine, sldVolume, sldVel, sldPan;
    juce::Slider sldAttack, sldDecay, sldSustain, sldRelease;
    juce::Slider sldFcut, sldFres;
    juce::ComboBox cmbFtype, cmbChoke;

    juce::Label lblPitch, lblFine, lblVolume, lblVel, lblPan;
    juce::Label lblAttack, lblDecay, lblSustain, lblRelease;
    juce::Label lblFcut, lblFres, lblFtype, lblChoke;
    juce::Label lblSelected;

    // APVTS attachments (recreated when selected pad changes)
    using SliderAttach = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ComboAttach  = juce::AudioProcessorValueTreeState::ComboBoxAttachment;

    std::unique_ptr<SliderAttach> aPitch, aFine, aVolume, aVel, aPan;
    std::unique_ptr<SliderAttach> aAttack, aDecay, aSustain, aRelease;
    std::unique_ptr<SliderAttach> aFcut, aFres;
    std::unique_ptr<ComboAttach>  aFtype;

    void buttonClicked (juce::Button*) override;
    void selectPad (int padIndex);
    void layoutControls();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Smackos808Editor)
};
