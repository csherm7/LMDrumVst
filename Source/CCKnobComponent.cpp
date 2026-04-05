#include "CCKnobComponent.h"

namespace HWCol
{
    static const juce::Colour orange     { 0xFFE8751A };
    static const juce::Colour labelText  { 0xFFCC6611 };
    static const juce::Colour knobBody   { 0xFF2A2A2A };
    static const juce::Colour knobRing   { 0xFF3A3A3A };
}

CCKnobComponent::CCKnobComponent (const juce::String& label, int ccNumber, juce::Colour colour)
    : nameText (label), ccNum (ccNumber), knobColour (colour)
{
    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::NoTextBox, true, 0, 0);
    slider.setRange (0.0, 127.0, 1.0);
    slider.setValue (64.0, juce::dontSendNotification);

    // Dark knob body with orange fill arc
    slider.setColour (juce::Slider::rotarySliderFillColourId,       HWCol::orange);
    slider.setColour (juce::Slider::rotarySliderOutlineColourId,    HWCol::knobRing);
    slider.setColour (juce::Slider::thumbColourId,                  HWCol::orange.brighter (0.2f));
    slider.setColour (juce::Slider::backgroundColourId,             HWCol::knobBody);

    slider.onValueChange = [this]
    {
        currentValue = (int) slider.getValue();
        if (onCCChanged)
            onCCChanged (ccNum, currentValue);
    };
    addAndMakeVisible (slider);
}

void CCKnobComponent::resized()
{
    auto b = getLocalBounds();
    // Reserve bottom for label painted in paint()
    slider.setBounds (b.withTrimmedBottom (18));
}

void CCKnobComponent::paint (juce::Graphics& g)
{
    // Draw the silkscreen-style label below the knob
    auto labelArea = getLocalBounds().removeFromBottom (18);
    g.setColour (HWCol::labelText);
    g.setFont (juce::Font (juce::FontOptions (10.0f).withStyle ("Bold")));
    g.drawText (nameText.toUpperCase(), labelArea, juce::Justification::centredTop);

    // Draw current value in the center of the knob area
    auto knobArea = getLocalBounds().withTrimmedBottom (18);
    g.setColour (HWCol::orange.withAlpha (0.7f));
    g.setFont (juce::Font (juce::FontOptions (11.0f)));
    g.drawText (juce::String (currentValue), knobArea, juce::Justification::centred);
}

void CCKnobComponent::setEnabled (bool enabled)
{
    slider.setEnabled (enabled);
    setAlpha (enabled ? 1.0f : 0.25f);
}
