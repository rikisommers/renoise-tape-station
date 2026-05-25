#include "PluginEditor.h"
#include "PadConfig.h"

static const char* NOTE_NAMES[] = {
    "C","C#","D","D#","E","F","F#","G","G#","A","A#","B"
};

static juce::String midiNoteName (int note)
{
    int octave = note / 12 - 2;  // Renoise C-2 = MIDI 36
    return juce::String (NOTE_NAMES[note % 12]) + "-" + juce::String (octave);
}

// ---------------------------------------------------------------------------
Smackos808Editor::Smackos808Editor (Smackos808Processor& p)
    : AudioProcessorEditor (&p), processor (p)
{
    setSize (600, 500);

    // ---- Pad grid ----
    int padCount = 0;
    const PadConfig* pads = getPads (padCount);

    for (int i = 0; i < NUM_PADS; ++i)
    {
        padButtons[i].setButtonText (juce::String (pads[i].name));
        padButtons[i].addListener (this);
        addAndMakeVisible (padButtons[i]);
    }

    // ---- Controls ----
    auto setupSlider = [&] (juce::Slider& s, juce::Label& l, const char* name,
                             juce::Slider::SliderStyle style = juce::Slider::RotaryVerticalDrag)
    {
        s.setSliderStyle (style);
        s.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 60, 16);
        addAndMakeVisible (s);
        l.setText (name, juce::dontSendNotification);
        l.setJustificationType (juce::Justification::centred);
        l.setFont (juce::Font (11.0f));
        addAndMakeVisible (l);
    };

    setupSlider (sldPitch,   lblPitch,   "Pitch");
    setupSlider (sldFine,    lblFine,    "Fine");
    setupSlider (sldVolume,  lblVolume,  "Volume");
    setupSlider (sldVel,     lblVel,     "Vel");
    setupSlider (sldPan,     lblPan,     "Pan");
    setupSlider (sldAttack,  lblAttack,  "Attack");
    setupSlider (sldDecay,   lblDecay,   "Decay");
    setupSlider (sldSustain, lblSustain, "Sustain");
    setupSlider (sldRelease, lblRelease, "Release");
    setupSlider (sldFcut,    lblFcut,    "Cutoff");
    setupSlider (sldFres,    lblFres,    "Res");

    // Filter type combo
    cmbFtype.addItem ("LP", 1);
    cmbFtype.addItem ("HP", 2);
    cmbFtype.addItem ("BP", 3);
    addAndMakeVisible (cmbFtype);
    lblFtype.setText ("Type", juce::dontSendNotification);
    lblFtype.setFont (juce::Font (11.0f));
    addAndMakeVisible (lblFtype);

    // Choke combo (display only; choke is an int param, we use a slider for it)
    // We expose choke as a plain label + slider for simplicity
    lblChoke.setText ("Choke", juce::dontSendNotification);
    lblChoke.setFont (juce::Font (11.0f));
    addAndMakeVisible (lblChoke);

    // Selected pad label
    lblSelected.setFont (juce::Font (13.0f, juce::Font::bold));
    addAndMakeVisible (lblSelected);

    selectPad (0);
}

Smackos808Editor::~Smackos808Editor()
{
    for (int i = 0; i < NUM_PADS; ++i)
        padButtons[i].removeListener (this);
}

// ---------------------------------------------------------------------------
void Smackos808Editor::buttonClicked (juce::Button* btn)
{
    for (int i = 0; i < NUM_PADS; ++i)
        if (&padButtons[i] == btn)
            selectPad (i);
}

// ---------------------------------------------------------------------------
void Smackos808Editor::selectPad (int padIndex)
{
    selectedPad = padIndex;

    int padCount = 0;
    const PadConfig* pads = getPads (padCount);
    if (padIndex < 0 || padIndex >= padCount) return;

    auto& apvts = processor.getAPVTS();
    auto pre    = juce::String ("pad") + juce::String (padIndex) + "_";

    // Detach old attachments before creating new ones
    aPitch.reset();  aFine.reset();   aVolume.reset(); aVel.reset();  aPan.reset();
    aAttack.reset(); aDecay.reset();  aSustain.reset(); aRelease.reset();
    aFcut.reset();   aFres.reset();   aFtype.reset();

    aPitch   = std::make_unique<SliderAttach> (apvts, pre + "pitch",   sldPitch);
    aFine    = std::make_unique<SliderAttach> (apvts, pre + "fine",    sldFine);
    aVolume  = std::make_unique<SliderAttach> (apvts, pre + "volume",  sldVolume);
    aVel     = std::make_unique<SliderAttach> (apvts, pre + "vel",     sldVel);
    aPan     = std::make_unique<SliderAttach> (apvts, pre + "pan",     sldPan);
    aAttack  = std::make_unique<SliderAttach> (apvts, pre + "attack",  sldAttack);
    aDecay   = std::make_unique<SliderAttach> (apvts, pre + "decay",   sldDecay);
    aSustain = std::make_unique<SliderAttach> (apvts, pre + "sustain", sldSustain);
    aRelease = std::make_unique<SliderAttach> (apvts, pre + "release", sldRelease);
    aFcut    = std::make_unique<SliderAttach> (apvts, pre + "fcut",    sldFcut);
    aFres    = std::make_unique<SliderAttach> (apvts, pre + "fres",    sldFres);
    aFtype   = std::make_unique<ComboAttach>  (apvts, pre + "ftype",   cmbFtype);

    lblSelected.setText (
        juce::String ("Selected: ") + pads[padIndex].name
            + "  (" + midiNoteName (pads[padIndex].midiNote) + ")",
        juce::dontSendNotification);

    // Highlight active button
    for (int i = 0; i < NUM_PADS; ++i)
        padButtons[i].setColour (juce::TextButton::buttonColourId,
            i == padIndex ? juce::Colours::orange
                          : juce::Colours::darkgrey);

    repaint();
}

// ---------------------------------------------------------------------------
void Smackos808Editor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff1e1e1e));

    // Title bar
    g.setColour (juce::Colour (0xff2a2a2a));
    g.fillRect (0, 0, getWidth(), 28);
    g.setColour (juce::Colours::white);
    g.setFont (juce::Font (14.0f, juce::Font::bold));
    g.drawText ("SMACKOS 808 SIMULATOR", 8, 0, getWidth() - 16, 28,
                juce::Justification::centredLeft);

    // Controls area background
    g.setColour (juce::Colour (0xff252525));
    g.fillRect (0, 160, getWidth(), getHeight() - 160);
}

// ---------------------------------------------------------------------------
void Smackos808Editor::resized()
{
    // Pad grid: 34 pads arranged in 4 rows
    // Row sizes: 9, 9, 9, 7 pads
    const int PAD_ROWS     = 4;
    const int PADS_PER_ROW = 9;
    const int PAD_Y0       = 30;
    const int PAD_H        = 30;
    const int PAD_W        = getWidth() / PADS_PER_ROW;

    for (int i = 0; i < NUM_PADS; ++i)
    {
        int row = i / PADS_PER_ROW;
        int col = i % PADS_PER_ROW;
        padButtons[i].setBounds (col * PAD_W, PAD_Y0 + row * PAD_H, PAD_W - 2, PAD_H - 2);
    }

    layoutControls();
}

void Smackos808Editor::layoutControls()
{
    // Controls start at y=162
    const int CY   = 162;
    const int CW   = 60;
    const int CH   = 60;
    const int LH   = 16;
    const int GAP  = 4;

    lblSelected.setBounds (8, CY, getWidth() - 16, 18);

    // Row 1: Pitch, Fine, Volume, Vel, Pan
    int x = 8;
    int y = CY + 22;
    for (auto* pair : std::vector<std::pair<juce::Slider*, juce::Label*>>{
            {&sldPitch, &lblPitch}, {&sldFine, &lblFine},
            {&sldVolume, &lblVolume}, {&sldVel, &lblVel}, {&sldPan, &lblPan}})
    {
        pair->second->setBounds (x, y, CW, LH);
        pair->first->setBounds  (x, y + LH, CW, CH);
        x += CW + GAP;
    }

    // Row 2: ADSR
    x = 8;
    y += CH + LH + GAP + 4;
    for (auto* pair : std::vector<std::pair<juce::Slider*, juce::Label*>>{
            {&sldAttack, &lblAttack}, {&sldDecay, &lblDecay},
            {&sldSustain, &lblSustain}, {&sldRelease, &lblRelease}})
    {
        pair->second->setBounds (x, y, CW, LH);
        pair->first->setBounds  (x, y + LH, CW, CH);
        x += CW + GAP;
    }

    // Row 3: Filter
    x = 8;
    y += CH + LH + GAP + 4;
    lblFcut.setBounds  (x, y, CW, LH);
    sldFcut.setBounds  (x, y + LH, CW, CH);
    x += CW + GAP;

    lblFres.setBounds  (x, y, CW, LH);
    sldFres.setBounds  (x, y + LH, CW, CH);
    x += CW + GAP;

    lblFtype.setBounds (x, y, CW, LH);
    cmbFtype.setBounds (x, y + LH + 8, CW, 24);
}

// ---------------------------------------------------------------------------
// Editor factory in PluginProcessor
// ---------------------------------------------------------------------------
juce::AudioProcessorEditor* Smackos808Processor::createEditor()
{
    return new Smackos808Editor (*this);
}
