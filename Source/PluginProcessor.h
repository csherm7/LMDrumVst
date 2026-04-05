#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_devices/juce_audio_devices.h>
#include "MidiMaps.h"
#include "StepSequencer.h"

//==============================================================================
class LMDrumControllerProcessor : public juce::AudioProcessor
{
public:
    LMDrumControllerProcessor();
    ~LMDrumControllerProcessor() override;

    //-- AudioProcessor overrides --------------------------------------------
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }

    bool   acceptsMidi()  const override { return true; }
    bool   producesMidi() const override { return true; }
    bool   isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int  getNumPrograms() override    { return 1; }
    int  getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation    (juce::MemoryBlock& destData) override;
    void setStateInformation    (const void* data, int sizeInBytes) override;

    //-- Public accessors for the editor ------------------------------------
    StepSequencer&       getSequencer()       { return sequencer; }
    const DrumMachineMap& getDrumMap() const  { return drumMap; }
    int  getMidiChannel() const               { return midiChannel; }
    void setMidiChannel (int ch)              { midiChannel = juce::jlimit (1, 16, ch); }

    // Switch between drum machines
    enum class Machine { LMDrum, RD9 };
    void setMachine (Machine m);
    Machine getMachine() const { return currentMachine; }

    // Send a one-shot note (from pad press)
    void triggerNote (int midiNote, int velocity);

    // Send a CC value
    void sendCC (int ccNumber, int value);

    //-- Direct MIDI output device (bypasses DAW routing) -------------------
    juce::StringArray getMidiOutputList() const;
    juce::String      getSelectedMidiOutput() const;
    void              setMidiOutput (const juce::String& deviceName);

private:
    StepSequencer   sequencer;
    DrumMachineMap  drumMap;
    Machine         currentMachine = Machine::LMDrum;
    int             midiChannel    = 10;
    double          currentSampleRate = 44100.0;

    // Pending one-shot MIDI messages from the UI thread
    juce::MidiBuffer pendingMessages;
    juce::CriticalSection messageLock;

    // Direct MIDI output — sends to hardware regardless of DAW routing
    std::unique_ptr<juce::MidiOutput> midiOutputDevice;
    juce::String selectedMidiOutputName;

    // Send a buffer of messages directly to the hardware device
    void sendToHardware (const juce::MidiBuffer& buffer);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LMDrumControllerProcessor)
};
