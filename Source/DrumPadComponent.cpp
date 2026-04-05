#include "DrumPadComponent.h"

// Hardware colour constants
namespace HWColours
{
    static const juce::Colour panelDark   { 0xFF1C1C1C };
    static const juce::Colour padOff      { 0xFF2A2A2A };
    static const juce::Colour padBorder   { 0xFF444444 };
    static const juce::Colour orange      { 0xFFE8751A };
    static const juce::Colour orangeDim   { 0xFF8B4513 };
    static const juce::Colour orangeBright{ 0xFFFF9933 };
    static const juce::Colour labelText   { 0xFFCC6611 };
}

DrumPadComponent::DrumPadComponent (const DrumVoice& v) : voice (v)
{
    setRepaintsOnMouseActivity (true);
}

void DrumPadComponent::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat().reduced (2.0f);

    // Outer bezel — dark inset look
    g.setColour (juce::Colour (0xFF111111));
    g.fillRoundedRectangle (bounds, 3.0f);

    auto inner = bounds.reduced (1.5f);

    // Pad body colour
    juce::Colour padCol = HWColours::padOff;
    if (isPressed || isFlashing)
        padCol = HWColours::orangeBright;
    else if (isSelected)
        padCol = HWColours::orange;
    else if (isMouseOver())
        padCol = HWColours::padOff.brighter (0.15f);

    // Gradient to simulate beveled plastic button
    g.setGradientFill (juce::ColourGradient (
        padCol.brighter (0.1f), inner.getX(), inner.getY(),
        padCol.darker (0.2f),   inner.getX(), inner.getBottom(),
        false));
    g.fillRoundedRectangle (inner, 2.0f);

    // Top highlight line (plastic sheen)
    g.setColour (padCol.brighter (0.25f).withAlpha (0.3f));
    g.drawLine (inner.getX() + 3, inner.getY() + 1.5f,
                inner.getRight() - 3, inner.getY() + 1.5f, 1.0f);

    // Border
    g.setColour (isSelected ? HWColours::orange : HWColours::padBorder);
    g.drawRoundedRectangle (inner, 2.0f, 1.0f);

    // Voice name label — orange text like the hardware silkscreen
    g.setColour (isPressed || isFlashing ? juce::Colours::white : HWColours::labelText);
    g.setFont (juce::Font (juce::FontOptions (10.0f).withStyle ("Bold")));
    g.drawText (voice.name.toUpperCase(), inner.reduced (2.0f), juce::Justification::centred);
}

void DrumPadComponent::mouseDown (const juce::MouseEvent&)
{
    isPressed = true;
    repaint();
    if (onPadEvent)
        onPadEvent (voice.midiNote, 100, true);
}

void DrumPadComponent::mouseUp (const juce::MouseEvent&)
{
    isPressed = false;
    repaint();
    if (onPadEvent)
        onPadEvent (voice.midiNote, 0, false);
}

void DrumPadComponent::flash()
{
    isFlashing = true;
    repaint();

    juce::Timer::callAfterDelay (80, [safeThis = juce::Component::SafePointer<DrumPadComponent> (this)]
    {
        if (safeThis != nullptr)
        {
            safeThis->isFlashing = false;
            safeThis->repaint();
        }
    });
}
