#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "MidiMaps.h"

//==============================================================================
// Hardware-style rectangular drum pad with LED-lit look
//==============================================================================
class DrumPadComponent : public juce::Component
{
public:
    DrumPadComponent (const DrumVoice& voice);

    void paint (juce::Graphics& g) override;
    void resized() override {}

    void mouseDown (const juce::MouseEvent&) override;
    void mouseUp   (const juce::MouseEvent&) override;

    void setVoice (const DrumVoice& v) { voice = v; repaint(); }
    void setSelected (bool sel) { isSelected = sel; repaint(); }
    bool getSelected() const { return isSelected; }

    // Callback:  (midiNote, velocity, isNoteOn)
    std::function<void (int, int, bool)> onPadEvent;

    // Call to briefly flash the pad (e.g. from the sequencer)
    void flash();

private:
    DrumVoice voice;
    bool      isPressed  = false;
    bool      isFlashing = false;
    bool      isSelected = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DrumPadComponent)
};
