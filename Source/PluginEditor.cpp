#include "PluginEditor.h"

//==============================================================================
// Helper: style a label like orange silkscreen text on the hardware
//==============================================================================
static void styleSilkscreen (juce::Label& lbl, float fontSize = 10.0f)
{
    lbl.setColour (juce::Label::textColourId, juce::Colour (0xFFCC6611));
    lbl.setFont (juce::FontOptions (fontSize).withStyle ("Bold"));
    lbl.setJustificationType (juce::Justification::centredLeft);
}

//==============================================================================
LMDrumControllerEditor::LMDrumControllerEditor (LMDrumControllerProcessor& p)
    : AudioProcessorEditor (p), proc (p)
{
    setSize (1350, 780);

    //-- Machine selector ----------------------------------------------------
    machineLabel.setText ("MACHINE", juce::dontSendNotification);
    styleSilkscreen (machineLabel);
    addAndMakeVisible (machineLabel);

    machineSelector.addItem ("LM DRUM", 1);
    machineSelector.addItem ("RD-9",    2);
    machineSelector.setSelectedId (proc.getMachine() == LMDrumControllerProcessor::Machine::LMDrum ? 1 : 2,
                                   juce::dontSendNotification);
    machineSelector.setColour (juce::ComboBox::backgroundColourId,  juce::Colour (HW::panelMid));
    machineSelector.setColour (juce::ComboBox::textColourId,        juce::Colour (HW::orange));
    machineSelector.setColour (juce::ComboBox::outlineColourId,     juce::Colour (HW::orangeDim));
    machineSelector.onChange = [this]
    {
        proc.setMachine (machineSelector.getSelectedId() == 1
                            ? LMDrumControllerProcessor::Machine::LMDrum
                            : LMDrumControllerProcessor::Machine::RD9);
        rebuildUI();
    };
    addAndMakeVisible (machineSelector);

    //-- MIDI channel selector -----------------------------------------------
    channelLabel.setText ("MIDI CH", juce::dontSendNotification);
    styleSilkscreen (channelLabel);
    addAndMakeVisible (channelLabel);

    for (int ch = 1; ch <= 16; ++ch)
        channelSelector.addItem (juce::String (ch), ch);
    channelSelector.setSelectedId (proc.getMidiChannel(), juce::dontSendNotification);
    channelSelector.setColour (juce::ComboBox::backgroundColourId,  juce::Colour (HW::panelMid));
    channelSelector.setColour (juce::ComboBox::textColourId,        juce::Colour (HW::orange));
    channelSelector.setColour (juce::ComboBox::outlineColourId,     juce::Colour (HW::orangeDim));
    channelSelector.onChange = [this] { proc.setMidiChannel (channelSelector.getSelectedId()); };
    addAndMakeVisible (channelSelector);

    //-- MIDI output device selector -----------------------------------------
    midiOutLabel.setText ("MIDI OUT", juce::dontSendNotification);
    styleSilkscreen (midiOutLabel);
    addAndMakeVisible (midiOutLabel);

    midiOutputSelector.addItem ("(none)", 1);
    auto midiOutputs = proc.getMidiOutputList();
    for (int i = 0; i < midiOutputs.size(); ++i)
        midiOutputSelector.addItem (midiOutputs[i], i + 2);

    // Select current device
    auto currentOut = proc.getSelectedMidiOutput();
    if (currentOut.isNotEmpty())
    {
        int idx = midiOutputs.indexOf (currentOut);
        if (idx >= 0)
            midiOutputSelector.setSelectedId (idx + 2, juce::dontSendNotification);
    }
    else
    {
        midiOutputSelector.setSelectedId (1, juce::dontSendNotification);
    }

    midiOutputSelector.setColour (juce::ComboBox::backgroundColourId,  juce::Colour (HW::panelMid));
    midiOutputSelector.setColour (juce::ComboBox::textColourId,        juce::Colour (HW::orange));
    midiOutputSelector.setColour (juce::ComboBox::outlineColourId,     juce::Colour (HW::orangeDim));
    midiOutputSelector.onChange = [this, midiOutputs]
    {
        int sel = midiOutputSelector.getSelectedId();
        if (sel <= 1)
            proc.setMidiOutput ("");
        else
            proc.setMidiOutput (midiOutputs[sel - 2]);
    };
    addAndMakeVisible (midiOutputSelector);

    //-- Transport -----------------------------------------------------------
    playButton.setColour (juce::TextButton::buttonColourId, juce::Colour (HW::panelMid));
    playButton.setColour (juce::TextButton::textColourOffId, juce::Colour (HW::green));
    playButton.onClick = [this] { proc.getSequencer().setPlaying (true); };
    addAndMakeVisible (playButton);

    stopButton.setColour (juce::TextButton::buttonColourId, juce::Colour (HW::panelMid));
    stopButton.setColour (juce::TextButton::textColourOffId, juce::Colour (HW::red));
    stopButton.onClick = [this] { proc.getSequencer().setPlaying (false); };
    addAndMakeVisible (stopButton);

    // Sync mode toggle: Internal clock vs Host (DAW) sync
    syncButton.setColour (juce::TextButton::buttonColourId, juce::Colour (HW::panelMid));
    syncButton.setColour (juce::TextButton::textColourOffId, juce::Colour (HW::orange));
    syncButton.onClick = [this]
    {
        auto& seq = proc.getSequencer();
        if (seq.getSyncMode() == StepSequencer::SyncMode::Internal)
        {
            seq.setSyncMode (StepSequencer::SyncMode::HostSync);
            syncButton.setButtonText ("SYNC: HOST");
            syncButton.setColour (juce::TextButton::buttonColourId, juce::Colour (HW::orange).withAlpha (0.3f));
            // Disable manual play/stop and BPM — host controls these now
            playButton.setEnabled (false);
            stopButton.setEnabled (false);
            bpmSlider.setEnabled (false);
        }
        else
        {
            seq.setSyncMode (StepSequencer::SyncMode::Internal);
            syncButton.setButtonText ("SYNC: INT");
            syncButton.setColour (juce::TextButton::buttonColourId, juce::Colour (HW::panelMid));
            playButton.setEnabled (true);
            stopButton.setEnabled (true);
            bpmSlider.setEnabled (true);
        }
    };
    addAndMakeVisible (syncButton);

    bpmLabel.setText ("TEMPO", juce::dontSendNotification);
    styleSilkscreen (bpmLabel);
    addAndMakeVisible (bpmLabel);

    bpmSlider.setRange (20.0, 300.0, 1.0);
    bpmSlider.setValue (proc.getSequencer().getBPM(), juce::dontSendNotification);
    bpmSlider.setSliderStyle (juce::Slider::LinearHorizontal);
    bpmSlider.setTextBoxStyle (juce::Slider::TextBoxRight, false, 40, 18);
    bpmSlider.setColour (juce::Slider::trackColourId,           juce::Colour (HW::orange));
    bpmSlider.setColour (juce::Slider::backgroundColourId,      juce::Colour (HW::panelMid));
    bpmSlider.setColour (juce::Slider::thumbColourId,           juce::Colour (HW::orange));
    bpmSlider.setColour (juce::Slider::textBoxTextColourId,     juce::Colour (HW::orange));
    bpmSlider.setColour (juce::Slider::textBoxBackgroundColourId, juce::Colour (HW::panelDark));
    bpmSlider.setColour (juce::Slider::textBoxOutlineColourId,  juce::Colours::transparentBlack);
    bpmSlider.onValueChange = [this] { proc.getSequencer().setBPM (bpmSlider.getValue()); };
    addAndMakeVisible (bpmSlider);

    swingLabel.setText ("SWING", juce::dontSendNotification);
    styleSilkscreen (swingLabel);
    addAndMakeVisible (swingLabel);

    swingSlider.setRange (0.0, 0.75, 0.01);
    swingSlider.setValue (proc.getSequencer().getSwing(), juce::dontSendNotification);
    swingSlider.setSliderStyle (juce::Slider::LinearHorizontal);
    swingSlider.setTextBoxStyle (juce::Slider::TextBoxRight, false, 40, 18);
    swingSlider.setColour (juce::Slider::trackColourId,           juce::Colour (HW::orange));
    swingSlider.setColour (juce::Slider::backgroundColourId,      juce::Colour (HW::panelMid));
    swingSlider.setColour (juce::Slider::thumbColourId,           juce::Colour (HW::orange));
    swingSlider.setColour (juce::Slider::textBoxTextColourId,     juce::Colour (HW::orange));
    swingSlider.setColour (juce::Slider::textBoxBackgroundColourId, juce::Colour (HW::panelDark));
    swingSlider.setColour (juce::Slider::textBoxOutlineColourId,  juce::Colours::transparentBlack);
    swingSlider.onValueChange = [this] { proc.getSequencer().setSwing ((float) swingSlider.getValue()); };
    addAndMakeVisible (swingSlider);

    stepsLabel.setText ("STEPS", juce::dontSendNotification);
    styleSilkscreen (stepsLabel);
    addAndMakeVisible (stepsLabel);

    stepsSelector.addItem ("8",  8);
    stepsSelector.addItem ("16", 16);
    stepsSelector.addItem ("32", 32);
    stepsSelector.addItem ("64", 64);
    stepsSelector.setSelectedId (proc.getSequencer().getNumSteps(), juce::dontSendNotification);
    stepsSelector.setColour (juce::ComboBox::backgroundColourId,  juce::Colour (HW::panelMid));
    stepsSelector.setColour (juce::ComboBox::textColourId,        juce::Colour (HW::orange));
    stepsSelector.setColour (juce::ComboBox::outlineColourId,     juce::Colour (HW::orangeDim));
    stepsSelector.onChange = [this]
    {
        proc.getSequencer().setNumSteps (stepsSelector.getSelectedId());
        displayNumSteps = stepsSelector.getSelectedId();
        rebuildUI();
    };
    addAndMakeVisible (stepsSelector);

    //-- Pattern buttons (1–16) — styled like hardware step buttons ----------
    for (int i = 0; i < 16; ++i)
    {
        auto* btn = new juce::TextButton (juce::String (i + 1));
        btn->setRadioGroupId (1001);
        btn->setClickingTogglesState (true);
        btn->setColour (juce::TextButton::buttonColourId,   juce::Colour (HW::panelMid));
        btn->setColour (juce::TextButton::buttonOnColourId, juce::Colour (HW::orange));
        btn->setColour (juce::TextButton::textColourOffId,  juce::Colour (HW::silkscreen));
        btn->setColour (juce::TextButton::textColourOnId,   juce::Colours::white);
        btn->onClick = [this, i]
        {
            proc.getSequencer().setPatternIndex (i);
            updateSequencerGrid();
        };
        addAndMakeVisible (btn);
        patternButtons.add (btn);
    }
    patternButtons[proc.getSequencer().getPatternIndex()]->setToggleState (true, juce::dontSendNotification);

    //-- Build everything ----------------------------------------------------
    rebuildUI();
    startTimerHz (30);
}

//==============================================================================
void LMDrumControllerEditor::rebuildUI()
{
    const auto& map = proc.getDrumMap();
    displayNumVoices = (int) map.voices.size();
    displayNumSteps  = proc.getSequencer().getNumSteps();

    //-- Rebuild drum pads (2 rows of 8 like hardware) -----------------------
    drumPads.clear();
    for (int i = 0; i < displayNumVoices; ++i)
    {
        auto* pad = new DrumPadComponent (map.voices[(size_t) i]);
        pad->onPadEvent = [this, i] (int note, int vel, bool isOn)
        {
            if (isOn)
            {
                proc.triggerNote (note, vel);
                selectVoice (i);
            }
        };
        addAndMakeVisible (pad);
        drumPads.add (pad);
    }
    if (selectedVoice < drumPads.size())
        drumPads[selectedVoice]->setSelected (true);

    //-- Rebuild tune knobs --------------------------------------------------
    rebuildTuneKnobs();

    //-- Filter cutoff knob --------------------------------------------------
    knobFilterCutoff.reset();
    knobFilterCutoff = std::make_unique<CCKnobComponent> ("CUTOFF", map.ccFilterCutoff,
                                                           juce::Colour (HW::orange));
    knobFilterCutoff->onCCChanged = [this] (int cc, int val) { proc.sendCC (cc, val); };
    knobFilterCutoff->setEnabled (map.ccFilterCutoff >= 0);
    addAndMakeVisible (*knobFilterCutoff);

    //-- Voice select buttons ------------------------------------------------
    voiceSelectButtons.clear();
    for (int i = 0; i < displayNumVoices; ++i)
    {
        auto* btn = new juce::TextButton (map.voices[(size_t) i].name.substring (0, 4).toUpperCase());
        btn->setColour (juce::TextButton::buttonColourId,   juce::Colour (HW::panelMid));
        btn->setColour (juce::TextButton::buttonOnColourId, juce::Colour (HW::orange));
        btn->setColour (juce::TextButton::textColourOffId,  juce::Colour (HW::silkscreenDim));
        btn->setColour (juce::TextButton::textColourOnId,   juce::Colours::white);
        btn->setRadioGroupId (2001);
        btn->setClickingTogglesState (true);
        btn->onClick = [this, i] { selectVoice (i); };
        if (i == selectedVoice) btn->setToggleState (true, juce::dontSendNotification);
        addAndMakeVisible (btn);
        voiceSelectButtons.add (btn);
    }

    //-- Mixer faders --------------------------------------------------------
    mixerFaders.clear();
    mixerLabels.clear();
    for (int i = 0; i < displayNumVoices; ++i)
    {
        auto* fader = new juce::Slider();
        fader->setSliderStyle (juce::Slider::LinearVertical);
        fader->setTextBoxStyle (juce::Slider::NoTextBox, true, 0, 0);
        fader->setRange (0.0, 127.0, 1.0);
        fader->setValue (100.0, juce::dontSendNotification);
        fader->setColour (juce::Slider::trackColourId,      juce::Colour (HW::faderTrack));
        fader->setColour (juce::Slider::backgroundColourId, juce::Colour (HW::panelDark));
        fader->setColour (juce::Slider::thumbColourId,      juce::Colour (HW::faderThumb));

        // Fader controls sequencer velocity for this voice
        fader->onValueChange = [this, i, fader]
        {
            int vel = (int) fader->getValue();
            auto& seq = proc.getSequencer();
            for (int s = 0; s < seq.getNumSteps(); ++s)
                if (seq.getStep (i, s))
                    seq.setStep (i, s, true, vel);
        };
        addAndMakeVisible (fader);
        mixerFaders.add (fader);

        auto* lbl = new juce::Label ({}, map.voices[(size_t) i].name.substring (0, 4).toUpperCase());
        lbl->setColour (juce::Label::textColourId, juce::Colour (HW::silkscreen));
        lbl->setFont (juce::Font (juce::FontOptions (8.0f)));
        lbl->setJustificationType (juce::Justification::centredTop);
        addAndMakeVisible (lbl);
        mixerLabels.add (lbl);
    }

    //-- Rebuild sequencer grid ----------------------------------------------
    seqButtons.clear();
    voiceLabels.clear();

    for (int v = 0; v < displayNumVoices; ++v)
    {
        auto* lbl = new juce::Label ({}, map.voices[(size_t) v].name.substring (0, 5).toUpperCase());
        lbl->setColour (juce::Label::textColourId, juce::Colour (HW::silkscreen));
        lbl->setFont (juce::Font (juce::FontOptions (9.0f).withStyle ("Bold")));
        addAndMakeVisible (lbl);
        voiceLabels.add (lbl);

        auto voiceColour = juce::Colour (map.voices[(size_t) v].padColourARGB);

        for (int s = 0; s < displayNumSteps; ++s)
        {
            auto* btn = new juce::TextButton();
            btn->setClickingTogglesState (true);

            bool isActive = proc.getSequencer().getStep (v, s);
            btn->setToggleState (isActive, juce::dontSendNotification);

            btn->setColour (juce::TextButton::buttonColourId,   juce::Colour (HW::seqStepOff));
            btn->setColour (juce::TextButton::buttonOnColourId, voiceColour.withAlpha (0.9f));
            btn->setColour (juce::TextButton::textColourOffId,  juce::Colours::transparentBlack);
            btn->setColour (juce::TextButton::textColourOnId,   juce::Colours::transparentBlack);

            btn->onClick = [this, v, s] { proc.getSequencer().toggleStep (v, s); };
            addAndMakeVisible (btn);
            seqButtons.add (btn);
        }
    }

    resized();
}

//==============================================================================
void LMDrumControllerEditor::rebuildTuneKnobs()
{
    tuneKnobs.clear();
    const auto& map = proc.getDrumMap();

    for (int i = 0; i < (int) map.voices.size(); ++i)
    {
        const auto& v = map.voices[(size_t) i];
        auto* knob = new CCKnobComponent (v.name.substring (0, 5).toUpperCase(),
                                           v.ccTuning, juce::Colour (HW::orange));
        knob->onCCChanged = [this] (int cc, int val) { proc.sendCC (cc, val); };
        knob->setEnabled (v.ccTuning >= 0);
        addAndMakeVisible (knob);
        tuneKnobs.add (knob);
    }
}

void LMDrumControllerEditor::selectVoice (int index)
{
    if (index < 0 || index >= drumPads.size()) return;

    // Deselect old
    if (selectedVoice >= 0 && selectedVoice < drumPads.size())
        drumPads[selectedVoice]->setSelected (false);

    selectedVoice = index;
    drumPads[index]->setSelected (true);

    if (index < voiceSelectButtons.size())
        voiceSelectButtons[index]->setToggleState (true, juce::dontSendNotification);
}

void LMDrumControllerEditor::updateSequencerGrid()
{
    int idx = 0;
    for (int v = 0; v < displayNumVoices; ++v)
        for (int s = 0; s < displayNumSteps; ++s)
        {
            if (idx < seqButtons.size())
                seqButtons[idx]->setToggleState (proc.getSequencer().getStep (v, s),
                                                  juce::dontSendNotification);
            ++idx;
        }
}

//==============================================================================
void LMDrumControllerEditor::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds();

    //-- Main panel background -----------------------------------------------
    g.fillAll (juce::Colour (HW::panelDark));

    //-- Wood side panels (left + right) -------------------------------------
    int woodW = 18;
    {
        // Left wood panel
        auto leftWood = bounds.removeFromLeft (woodW).toFloat();
        g.setGradientFill (juce::ColourGradient (
            juce::Colour (HW::woodDark), leftWood.getX(), leftWood.getY(),
            juce::Colour (HW::woodLight), leftWood.getRight(), leftWood.getY(), false));
        g.fillRoundedRectangle (leftWood, 4.0f);
        // Wood grain lines
        g.setColour (juce::Colour (HW::woodDark).withAlpha (0.3f));
        for (float y = leftWood.getY() + 8; y < leftWood.getBottom(); y += 12.0f)
            g.drawLine (leftWood.getX() + 3, y, leftWood.getRight() - 3, y + 2, 0.5f);
    }
    {
        // Right wood panel
        auto rightWood = bounds.removeFromRight (woodW).toFloat();
        g.setGradientFill (juce::ColourGradient (
            juce::Colour (HW::woodLight), rightWood.getX(), rightWood.getY(),
            juce::Colour (HW::woodDark), rightWood.getRight(), rightWood.getY(), false));
        g.fillRoundedRectangle (rightWood, 4.0f);
        g.setColour (juce::Colour (HW::woodDark).withAlpha (0.3f));
        for (float y = rightWood.getY() + 8; y < rightWood.getBottom(); y += 12.0f)
            g.drawLine (rightWood.getX() + 3, y, rightWood.getRight() - 3, y + 2, 0.5f);
    }

    //-- Top header strip (title bar) ----------------------------------------
    auto headerBounds = juce::Rectangle<float> ((float) woodW, 0.0f,
                                                 (float)(getWidth() - woodW * 2), 50.0f);
    g.setColour (juce::Colour (HW::panelMid));
    g.fillRect (headerBounds);

    // "Lm Drum" logo — italic script style
    g.setColour (juce::Colour (HW::orange));
    g.setFont (juce::Font (juce::FontOptions (28.0f).withStyle ("Bold Italic")));
    g.drawText ("Lm Drum", headerBounds.withLeft (headerBounds.getX() + 12).withWidth (160),
                juce::Justification::centredLeft);

    // Subtitle
    g.setColour (juce::Colour (HW::silkscreenDim));
    g.setFont (juce::Font (juce::FontOptions (9.0f)));
    g.drawText ("HYBRID 8/12-BIT SAMPLING DRUM MACHINE",
                headerBounds.withLeft (headerBounds.getX() + 175).withWidth (300),
                juce::Justification::centredLeft);

    // "behringer" logo on the right
    g.setColour (juce::Colours::white.withAlpha (0.7f));
    g.setFont (juce::Font (juce::FontOptions (16.0f).withStyle ("Bold")));
    g.drawText ("behringer",
                headerBounds.withRight (headerBounds.getRight() - 10).withWidth (120)
                    .withX (headerBounds.getRight() - 130),
                juce::Justification::centredRight);

    //-- Horizontal divider lines (orange, like the hardware) ----------------
    float divY1 = 50.0f;
    float divY2 = 50.0f + 2.0f;
    g.setColour (juce::Colour (HW::orange));
    g.fillRect (juce::Rectangle<float> ((float) woodW, divY1, (float)(getWidth() - woodW * 2), 2.0f));

    //-- Section labels (silkscreen text) ------------------------------------
    float labelY = 56.0f;
    g.setColour (juce::Colour (HW::silkscreen));
    g.setFont (juce::Font (juce::FontOptions (9.0f).withStyle ("Bold")));
    g.drawText ("TUNE", woodW + 520, (int) labelY, 80, 12, juce::Justification::centredLeft);
    g.drawText ("ANALOG FILTER", woodW + 520 + 400, (int) labelY, 100, 12, juce::Justification::centredLeft);
    g.drawText ("MIXER", woodW + 520 + 500, (int) labelY, 80, 12, juce::Justification::centredLeft);

    //-- Pad section label ---------------------------------------------------
    g.drawText ("STEPS / PADS", woodW + 10, 265, 120, 12, juce::Justification::centredLeft);

    //-- Orange rule above pattern selector -----------------------------------
    g.setColour (juce::Colour (HW::orange).withAlpha (0.5f));
    g.fillRect (juce::Rectangle<float> ((float) woodW, 410.0f, (float)(getWidth() - woodW * 2), 1.0f));
}

//==============================================================================
void LMDrumControllerEditor::resized()
{
    int woodW = 18;
    auto inner = getLocalBounds().reduced (woodW, 0);

    //-- Top header (50px) ---------------------------------------------------
    inner.removeFromTop (52);

    //-- Control strip (transport + settings) — 36px -------------------------
    auto controlStrip = inner.removeFromTop (36).reduced (8, 4);

    machineLabel.setBounds   (controlStrip.removeFromLeft (55));
    machineSelector.setBounds (controlStrip.removeFromLeft (90));
    controlStrip.removeFromLeft (10);

    channelLabel.setBounds   (controlStrip.removeFromLeft (50));
    channelSelector.setBounds (controlStrip.removeFromLeft (50));
    controlStrip.removeFromLeft (10);

    midiOutLabel.setBounds     (controlStrip.removeFromLeft (52));
    midiOutputSelector.setBounds (controlStrip.removeFromLeft (120));
    controlStrip.removeFromLeft (10);

    playButton.setBounds  (controlStrip.removeFromLeft (50));
    controlStrip.removeFromLeft (4);
    stopButton.setBounds  (controlStrip.removeFromLeft (50));
    controlStrip.removeFromLeft (4);
    syncButton.setBounds  (controlStrip.removeFromLeft (80));
    controlStrip.removeFromLeft (10);

    bpmLabel.setBounds    (controlStrip.removeFromLeft (40));
    bpmSlider.setBounds   (controlStrip.removeFromLeft (130));
    controlStrip.removeFromLeft (10);

    swingLabel.setBounds  (controlStrip.removeFromLeft (42));
    swingSlider.setBounds (controlStrip.removeFromLeft (110));
    controlStrip.removeFromLeft (10);

    stepsLabel.setBounds  (controlStrip.removeFromLeft (38));
    stepsSelector.setBounds (controlStrip.removeFromLeft (50));

    //-- Middle section: Pads (left) | Tune knobs (center) | Filter + Mixer (right)
    auto middleSection = inner.removeFromTop (210).reduced (8, 4);

    //-- Right side: mixer faders (takes ~280px) ----------------------------
    auto mixerArea = middleSection.removeFromRight (280);
    {
        // Filter cutoff knob in the top-left of mixer area
        if (knobFilterCutoff)
            knobFilterCutoff->setBounds (mixerArea.getX(), mixerArea.getY(), 60, 80);

        auto faderArea = mixerArea.withTrimmedLeft (70);
        int numFaders = mixerFaders.size();
        if (numFaders > 0)
        {
            int faderW = juce::jmin (faderArea.getWidth() / numFaders, 18);
            for (int i = 0; i < numFaders; ++i)
            {
                int x = faderArea.getX() + i * faderW;
                mixerFaders[i]->setBounds (x, faderArea.getY(), faderW - 1, faderArea.getHeight() - 16);
                if (i < mixerLabels.size())
                    mixerLabels[i]->setBounds (x - 2, faderArea.getBottom() - 16, faderW + 4, 14);
            }
        }
    }

    //-- Center: tune knobs (takes ~320px) -----------------------------------
    auto tuneArea = middleSection.removeFromRight (330);
    {
        int numKnobs  = tuneKnobs.size();
        int cols      = 8;
        int rows      = (numKnobs + cols - 1) / cols;
        int knobW     = tuneArea.getWidth() / cols;
        int knobH     = tuneArea.getHeight() / juce::jmax (rows, 1);

        for (int i = 0; i < numKnobs; ++i)
        {
            int c = i % cols;
            int r = i / cols;
            tuneKnobs[i]->setBounds (tuneArea.getX() + c * knobW,
                                      tuneArea.getY() + r * knobH,
                                      knobW, knobH);
        }
    }

    //-- Left side: drum pads (2 rows of 8) ----------------------------------
    auto padArea = middleSection;
    {
        int numPads = drumPads.size();
        int cols    = 8;
        int rows    = (numPads + cols - 1) / cols;
        int padW    = padArea.getWidth() / cols;
        int padH    = padArea.getHeight() / juce::jmax (rows, 1);

        for (int i = 0; i < numPads; ++i)
        {
            int c = i % cols;
            int r = i / cols;
            drumPads[i]->setBounds (padArea.getX() + c * padW,
                                     padArea.getY() + r * padH,
                                     padW, padH);
        }
    }

    //-- Voice select buttons row (below pads) — 28px -----------------------
    auto voiceSelRow = inner.removeFromTop (24).reduced (8, 0);
    {
        int numBtns = voiceSelectButtons.size();
        int btnW    = juce::jmin (voiceSelRow.getWidth() / juce::jmax (numBtns, 1), 50);
        for (int i = 0; i < numBtns; ++i)
            voiceSelectButtons[i]->setBounds (voiceSelRow.getX() + i * btnW, voiceSelRow.getY(),
                                               btnW - 2, voiceSelRow.getHeight());
    }

    //-- Spacer for labels ---------------------------------------------------
    inner.removeFromTop (20);

    //-- Pattern selector row (28px) -----------------------------------------
    auto patRow = inner.removeFromTop (26).reduced (8, 0);
    {
        int patBtnW = juce::jmin (patRow.getWidth() / 16, 55);
        for (int i = 0; i < patternButtons.size(); ++i)
            patternButtons[i]->setBounds (patRow.getX() + i * patBtnW, patRow.getY(),
                                           patBtnW - 2, patRow.getHeight());
    }

    inner.removeFromTop (6);

    //-- Sequencer grid (remaining space) ------------------------------------
    auto seqArea = inner.reduced (8, 0);
    if (displayNumVoices <= 0 || displayNumSteps <= 0) return;

    int labelW = 60;
    int gridX  = seqArea.getX() + labelW;
    int gridW  = seqArea.getWidth() - labelW;
    int cellW  = gridW / displayNumSteps;
    int cellH  = juce::jmin (seqArea.getHeight() / displayNumVoices, 19);

    int idx = 0;
    for (int v = 0; v < displayNumVoices; ++v)
    {
        int y = seqArea.getY() + v * cellH;

        if (v < voiceLabels.size())
            voiceLabels[v]->setBounds (seqArea.getX(), y, labelW - 2, cellH);

        for (int s = 0; s < displayNumSteps; ++s)
        {
            if (idx < seqButtons.size())
                seqButtons[idx]->setBounds (gridX + s * cellW, y, cellW - 1, cellH - 1);
            ++idx;
        }
    }
}

//==============================================================================
void LMDrumControllerEditor::timerCallback()
{
    int step = proc.getSequencer().getCurrentStep();
    if (step != lastDisplayedStep)
    {
        lastDisplayedStep = step;

        const auto& map = proc.getDrumMap();
        int numVoices = juce::jmin ((int) map.voices.size(), displayNumVoices);

        // Flash active pads
        for (int v = 0; v < numVoices; ++v)
            if (proc.getSequencer().getStep (v, step) && v < drumPads.size())
                drumPads[v]->flash();

        // Highlight playhead column in sequencer grid
        int totalIdx = 0;
        for (int v = 0; v < displayNumVoices; ++v)
        {
            for (int s = 0; s < displayNumSteps; ++s)
            {
                if (totalIdx < seqButtons.size())
                {
                    auto* btn = seqButtons[totalIdx];
                    bool isCurrent = (s == step && proc.getSequencer().isPlaying());

                    if (isCurrent)
                    {
                        // Bright yellow playhead marker
                        btn->setColour (juce::TextButton::textColourOffId, juce::Colour (HW::seqPlayhead));
                        btn->setColour (juce::TextButton::textColourOnId,  juce::Colour (HW::seqPlayhead));
                    }
                    else
                    {
                        btn->setColour (juce::TextButton::textColourOffId, juce::Colours::transparentBlack);
                        btn->setColour (juce::TextButton::textColourOnId,  juce::Colours::transparentBlack);
                    }
                }
                ++totalIdx;
            }
        }
    }
}
