#pragma once
#include <juce_core/juce_core.h>
#include <juce_audio_basics/juce_audio_basics.h>
#include "MidiMaps.h"
#include <vector>
#include <functional>

//==============================================================================
// Step sequencer engine — 16/32/64 steps, per-voice patterns with velocity
// Supports both internal clock and host (DAW) transport sync.
//==============================================================================
class StepSequencer
{
public:
    static constexpr int kMaxSteps   = 64;
    static constexpr int kMaxVoices  = 16;

    StepSequencer();

    //-- Pattern data --------------------------------------------------------
    struct Step
    {
        bool active   = false;
        int  velocity = 100;    // 1-127
    };

    struct Pattern
    {
        int numSteps = 16;
        Step steps[kMaxVoices][kMaxSteps];
    };

    Pattern& currentPattern()              { return patterns[currentPatternIndex]; }
    const Pattern& currentPattern() const  { return patterns[currentPatternIndex]; }

    void setPatternIndex (int idx)         { currentPatternIndex = juce::jlimit (0, 15, idx); }
    int  getPatternIndex() const           { return currentPatternIndex; }
    int  getNumPatterns() const            { return 16; }

    void setNumSteps (int n)               { currentPattern().numSteps = juce::jlimit (1, kMaxSteps, n); }
    int  getNumSteps() const               { return currentPattern().numSteps; }

    void toggleStep (int voice, int step);
    void setStep    (int voice, int step, bool on, int velocity = 100);
    bool getStep    (int voice, int step) const;
    int  getStepVelocity (int voice, int step) const;

    void clearPattern();
    void clearPattern (int patternIdx);
    void copyPattern (int src, int dst);

    //-- Transport -----------------------------------------------------------
    void setPlaying (bool shouldPlay);
    bool isPlaying() const                 { return playing; }

    void setBPM (double bpm)               { beatsPerMinute = juce::jlimit (20.0, 300.0, bpm); }
    double getBPM() const                  { return beatsPerMinute; }

    void setSwing (float pct)              { swingAmount = juce::jlimit (0.0f, 0.75f, pct); }
    float getSwing() const                 { return swingAmount; }

    int  getCurrentStep() const            { return currentStep; }

    //-- Host sync -----------------------------------------------------------
    enum class SyncMode { Internal, HostSync };

    void     setSyncMode (SyncMode mode)   { syncMode = mode; }
    SyncMode getSyncMode() const           { return syncMode; }
    bool     isHostSynced() const          { return syncMode == SyncMode::HostSync; }

    // Info about host state (set by the processor each processBlock)
    struct HostInfo
    {
        bool   isPlaying    = false;
        double bpm          = 120.0;
        double ppqPosition  = 0.0;   // quarter-note position in the host timeline
        bool   isValid      = false;  // true if the host provided transport info
    };

    //-- Audio callback — call from processBlock ----------------------------
    void process (juce::MidiBuffer& midiOut,
                  int numSamples,
                  double sampleRate,
                  const DrumMachineMap& map,
                  int midiChannel,
                  const HostInfo& host);

    // Overload for internal-clock-only callers (no host info)
    void process (juce::MidiBuffer& midiOut,
                  int numSamples,
                  double sampleRate,
                  const DrumMachineMap& map,
                  int midiChannel)
    {
        HostInfo empty;
        process (midiOut, numSamples, sampleRate, map, midiChannel, empty);
    }

    //-- Listeners -----------------------------------------------------------
    std::function<void(int /*step*/)> onStepChanged;

private:
    Pattern patterns[16];
    int     currentPatternIndex = 0;
    bool    playing             = false;
    double  beatsPerMinute      = 120.0;
    float   swingAmount         = 0.0f;
    int     currentStep         = -1;
    double  samplesUntilNext    = 0.0;
    SyncMode syncMode           = SyncMode::Internal;

    // Host sync state
    int    lastHostStep         = -1;

    double samplesPerStep (double sampleRate, double bpm) const;
    void   fireStep (juce::MidiBuffer& midiOut, int sample, int step,
                     const DrumMachineMap& map, int midiChannel, int numSamples);
};
