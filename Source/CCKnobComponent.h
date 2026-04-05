#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

//==============================================================================
// Hardware-style rotary knob with orange indicator and silkscreen label
//==============================================================================
class CCKnobComponent : public juce::Component
{
public:
    CCKnobComponent (const juce::String& label, int ccNumber, juce::Colour colour);

    void resized() override;
    void paint (juce::Graphics& g) override;

    void setCCNumber (int cc) { ccNum = cc; }
    int  getCCNumber() const  { return ccNum; }
    int  getValue() const     { return currentValue; }

    void setEnabled (bool enabled);

    // Callback: (ccNumber, value 0-127)
    std::function<void (int, int)> onCCChanged;

private:
    juce::Slider slider;
    juce::String nameText;
    int          ccNum;
    int          currentValue = 64;
    juce::Colour knobColour;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CCKnobComponent)
};
