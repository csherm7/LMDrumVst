#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"
#include "DrumPadComponent.h"
#include "CCKnobComponent.h"

//==============================================================================
class LMDrumControllerEditor : public juce::AudioProcessorEditor,
                                private juce::Timer
{
public:
    explicit LMDrumControllerEditor (LMDrumControllerProcessor&);
    ~LMDrumControllerEditor() override = default;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void rebuildUI();
    void rebuildTuneKnobs();
    void updateSequencerGrid();
    void selectVoice (int index);

    LMDrumControllerProcessor& proc;

    //-- Hardware colour palette ---------------------------------------------
    struct HW
    {
        static constexpr juce::uint32 panelDark     = 0xFF1A1A1A;
        static constexpr juce::uint32 panelMid      = 0xFF222222;
        static constexpr juce::uint32 panelLight    = 0xFF2E2E2E;
        static constexpr juce::uint32 woodDark      = 0xFF5C3A1E;
        static constexpr juce::uint32 woodLight     = 0xFF7A4F2B;
        static constexpr juce::uint32 orange        = 0xFFE8751A;
        static constexpr juce::uint32 orangeDim     = 0xFF8B4513;
        static constexpr juce::uint32 orangeBright  = 0xFFFF9933;
        static constexpr juce::uint32 red           = 0xFFCC2222;
        static constexpr juce::uint32 green         = 0xFF22AA44;
        static constexpr juce::uint32 seqStepOff    = 0xFF333333;
        static constexpr juce::uint32 seqStepOn     = 0xFFE8751A;
        static constexpr juce::uint32 seqPlayhead   = 0xFFFFCC00;
        static constexpr juce::uint32 silkscreen    = 0xFFCC6611;
        static constexpr juce::uint32 silkscreenDim = 0xFF775533;
        static constexpr juce::uint32 faderTrack    = 0xFF333333;
        static constexpr juce::uint32 faderThumb    = 0xFF888888;
    };

    //-- Top bar controls ----------------------------------------------------
    juce::ComboBox  machineSelector;
    juce::ComboBox  channelSelector;
    juce::ComboBox  midiOutputSelector;
    juce::Label     machineLabel, channelLabel, midiOutLabel;

    //-- Transport -----------------------------------------------------------
    juce::TextButton playButton   { "PLAY" };
    juce::TextButton stopButton   { "STOP" };
    juce::TextButton syncButton   { "SYNC: INT" };
    juce::Slider     bpmSlider;
    juce::Label      bpmLabel;
    juce::Slider     swingSlider;
    juce::Label      swingLabel;
    juce::ComboBox   stepsSelector;
    juce::Label      stepsLabel;

    //-- Pattern selector ----------------------------------------------------
    juce::OwnedArray<juce::TextButton> patternButtons;

    //-- Drum pads (2 rows of 8, matching hardware layout) -------------------
    juce::OwnedArray<DrumPadComponent> drumPads;

    //-- Tune knobs (one per voice, displayed like the hardware TUNE section)
    juce::OwnedArray<CCKnobComponent> tuneKnobs;

    //-- Global filter cutoff knob -------------------------------------------
    std::unique_ptr<CCKnobComponent> knobFilterCutoff;

    //-- Voice select buttons (row below tune knobs, like hardware) ----------
    juce::OwnedArray<juce::TextButton> voiceSelectButtons;
    int selectedVoice = 0;

    //-- Mixer faders (vertical sliders — visual only, labels match hardware)
    // Note: The LM Drum doesn't expose mixer via MIDI, but we show them
    // as velocity controls for the sequencer
    juce::OwnedArray<juce::Slider> mixerFaders;
    juce::OwnedArray<juce::Label>  mixerLabels;

    //-- Step sequencer grid -------------------------------------------------
    juce::OwnedArray<juce::TextButton> seqButtons;
    juce::OwnedArray<juce::Label>      voiceLabels;

    int  lastDisplayedStep = -1;
    int  displayNumSteps   = 16;
    int  displayNumVoices  = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LMDrumControllerEditor)
};
