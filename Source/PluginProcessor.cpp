#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
LMDrumControllerProcessor::LMDrumControllerProcessor()
    : AudioProcessor (BusesProperties()
                        .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true))
{
    drumMap = createLMDrumMap();

    // Auto-detect LM Drum on startup
    auto devices = juce::MidiOutput::getAvailableDevices();
    for (auto& dev : devices)
    {
        if (dev.name.containsIgnoreCase ("LM Drum")
         || dev.name.containsIgnoreCase ("LinnDrum")
         || dev.name.containsIgnoreCase ("RD-9"))
        {
            setMidiOutput (dev.name);
            break;
        }
    }
}

LMDrumControllerProcessor::~LMDrumControllerProcessor()
{
    if (midiOutputDevice)
        midiOutputDevice.reset();
}

void LMDrumControllerProcessor::prepareToPlay (double sampleRate, int /*samplesPerBlock*/)
{
    currentSampleRate = sampleRate;
}

void LMDrumControllerProcessor::processBlock (juce::AudioBuffer<float>& buffer,
                                               juce::MidiBuffer& midiMessages)
{
    buffer.clear();   // No audio
    midiMessages.clear();

    // Inject any one-shot messages queued from the UI
    {
        const juce::ScopedLock sl (messageLock);
        midiMessages.addEvents (pendingMessages, 0, buffer.getNumSamples(), 0);
        pendingMessages.clear();
    }

    // Read host transport info (Ableton, Logic, etc.)
    StepSequencer::HostInfo hostInfo;

    if (auto* playHead = getPlayHead())
    {
        auto posInfo = playHead->getPosition();
        if (posInfo.hasValue())
        {
            hostInfo.isValid = true;

            hostInfo.isPlaying = posInfo->getIsPlaying();

            if (auto bpm = posInfo->getBpm())
                hostInfo.bpm = *bpm;

            if (auto ppq = posInfo->getPpqPosition())
                hostInfo.ppqPosition = *ppq;
        }
    }

    // Let the sequencer add its events
    sequencer.process (midiMessages,
                       buffer.getNumSamples(),
                       currentSampleRate,
                       drumMap,
                       midiChannel,
                       hostInfo);

    // Send all MIDI events directly to the hardware device
    sendToHardware (midiMessages);
}

//==============================================================================
void LMDrumControllerProcessor::sendToHardware (const juce::MidiBuffer& buffer)
{
    if (midiOutputDevice == nullptr)
        return;

    for (const auto metadata : buffer)
        midiOutputDevice->sendMessageNow (metadata.getMessage());
}

//==============================================================================
juce::StringArray LMDrumControllerProcessor::getMidiOutputList() const
{
    juce::StringArray names;
    auto devices = juce::MidiOutput::getAvailableDevices();
    for (auto& dev : devices)
        names.add (dev.name);
    return names;
}

juce::String LMDrumControllerProcessor::getSelectedMidiOutput() const
{
    return selectedMidiOutputName;
}

void LMDrumControllerProcessor::setMidiOutput (const juce::String& deviceName)
{
    // Close existing device
    if (midiOutputDevice)
        midiOutputDevice.reset();

    selectedMidiOutputName = deviceName;

    if (deviceName.isEmpty())
        return;

    // Find and open the device
    auto devices = juce::MidiOutput::getAvailableDevices();
    for (auto& dev : devices)
    {
        if (dev.name == deviceName)
        {
            midiOutputDevice = juce::MidiOutput::openDevice (dev.identifier);
            break;
        }
    }
}

//==============================================================================
void LMDrumControllerProcessor::setMachine (Machine m)
{
    currentMachine = m;
    switch (m)
    {
        case Machine::LMDrum: drumMap = createLMDrumMap(); break;
        case Machine::RD9:    drumMap = createRD9Map();    break;
    }
}

void LMDrumControllerProcessor::triggerNote (int midiNote, int velocity)
{
    const juce::ScopedLock sl (messageLock);
    pendingMessages.addEvent (
        juce::MidiMessage::noteOn (midiChannel, midiNote, (juce::uint8) velocity), 0);
    pendingMessages.addEvent (
        juce::MidiMessage::noteOff (midiChannel, midiNote), 10);
}

void LMDrumControllerProcessor::sendCC (int ccNumber, int value)
{
    const juce::ScopedLock sl (messageLock);
    pendingMessages.addEvent (
        juce::MidiMessage::controllerEvent (midiChannel, ccNumber, value), 0);
}

//==============================================================================
void LMDrumControllerProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    juce::ValueTree state ("LMDrumState");
    state.setProperty ("machine",     (int) currentMachine, nullptr);
    state.setProperty ("midiChannel", midiChannel, nullptr);
    state.setProperty ("bpm",         sequencer.getBPM(), nullptr);
    state.setProperty ("swing",       (double) sequencer.getSwing(), nullptr);
    state.setProperty ("patternIdx",  sequencer.getPatternIndex(), nullptr);
    state.setProperty ("numSteps",    sequencer.getNumSteps(), nullptr);
    state.setProperty ("midiOutput",  selectedMidiOutputName, nullptr);

    // Save pattern data
    const auto& pat = sequencer.currentPattern();
    juce::String patternData;
    for (int v = 0; v < StepSequencer::kMaxVoices; ++v)
        for (int s = 0; s < StepSequencer::kMaxSteps; ++s)
        {
            patternData += juce::String (pat.steps[v][s].active ? 1 : 0) + ","
                         + juce::String (pat.steps[v][s].velocity) + ";";
        }
    state.setProperty ("patternData", patternData, nullptr);

    juce::MemoryOutputStream stream (destData, true);
    state.writeToStream (stream);
}

void LMDrumControllerProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    auto state = juce::ValueTree::readFromData (data, (size_t) sizeInBytes);
    if (! state.isValid()) return;

    setMachine ((Machine)(int) state.getProperty ("machine", (int) Machine::LMDrum));
    setMidiChannel ((int) state.getProperty ("midiChannel", 10));
    sequencer.setBPM ((double) state.getProperty ("bpm", 120.0));
    sequencer.setSwing ((float)(double) state.getProperty ("swing", 0.0));
    sequencer.setPatternIndex ((int) state.getProperty ("patternIdx", 0));
    sequencer.setNumSteps ((int) state.getProperty ("numSteps", 16));

    juce::String savedOutput = state.getProperty ("midiOutput", "").toString();
    if (savedOutput.isNotEmpty())
        setMidiOutput (savedOutput);

    // Restore pattern data
    juce::String patternData = state.getProperty ("patternData", "").toString();
    if (patternData.isNotEmpty())
    {
        auto& pat = sequencer.currentPattern();
        juce::StringArray tokens;
        tokens.addTokens (patternData, ";", "");

        int idx = 0;
        for (int v = 0; v < StepSequencer::kMaxVoices && idx < tokens.size(); ++v)
            for (int s = 0; s < StepSequencer::kMaxSteps && idx < tokens.size(); ++s, ++idx)
            {
                auto pair = juce::StringArray::fromTokens (tokens[idx], ",", "");
                if (pair.size() >= 2)
                {
                    pat.steps[v][s].active   = pair[0].getIntValue() != 0;
                    pat.steps[v][s].velocity = juce::jlimit (1, 127, pair[1].getIntValue());
                }
            }
    }
}

//==============================================================================
juce::AudioProcessorEditor* LMDrumControllerProcessor::createEditor()
{
    return new LMDrumControllerEditor (*this);
}

//==============================================================================
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new LMDrumControllerProcessor();
}
