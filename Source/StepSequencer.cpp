#include "StepSequencer.h"
#include <cmath>

StepSequencer::StepSequencer()
{
    for (auto& p : patterns)
    {
        p.numSteps = 16;
        for (auto& voiceRow : p.steps)
            for (auto& s : voiceRow)
            {
                s.active   = false;
                s.velocity = 100;
            }
    }
}

void StepSequencer::toggleStep (int voice, int step)
{
    if (voice < 0 || voice >= kMaxVoices || step < 0 || step >= kMaxSteps) return;
    currentPattern().steps[voice][step].active = ! currentPattern().steps[voice][step].active;
}

void StepSequencer::setStep (int voice, int step, bool on, int velocity)
{
    if (voice < 0 || voice >= kMaxVoices || step < 0 || step >= kMaxSteps) return;
    currentPattern().steps[voice][step].active   = on;
    currentPattern().steps[voice][step].velocity = juce::jlimit (1, 127, velocity);
}

bool StepSequencer::getStep (int voice, int step) const
{
    if (voice < 0 || voice >= kMaxVoices || step < 0 || step >= kMaxSteps) return false;
    return currentPattern().steps[voice][step].active;
}

int StepSequencer::getStepVelocity (int voice, int step) const
{
    if (voice < 0 || voice >= kMaxVoices || step < 0 || step >= kMaxSteps) return 100;
    return currentPattern().steps[voice][step].velocity;
}

void StepSequencer::clearPattern()
{
    clearPattern (currentPatternIndex);
}

void StepSequencer::clearPattern (int patternIdx)
{
    if (patternIdx < 0 || patternIdx >= 16) return;
    auto& p = patterns[patternIdx];
    for (auto& voiceRow : p.steps)
        for (auto& s : voiceRow)
        {
            s.active   = false;
            s.velocity = 100;
        }
}

void StepSequencer::copyPattern (int src, int dst)
{
    if (src < 0 || src >= 16 || dst < 0 || dst >= 16) return;
    patterns[dst] = patterns[src];
}

void StepSequencer::setPlaying (bool shouldPlay)
{
    if (shouldPlay && ! playing)
    {
        currentStep      = -1;
        lastHostStep     = -1;
        samplesUntilNext = 0.0;
    }
    playing = shouldPlay;
}

double StepSequencer::samplesPerStep (double sampleRate, double bpm) const
{
    // Each step = one 16th note = beat / 4
    double secondsPerBeat = 60.0 / bpm;
    double secondsPerStep = secondsPerBeat / 4.0;
    return secondsPerStep * sampleRate;
}

//==============================================================================
// Fire all active voices for a given step
//==============================================================================
void StepSequencer::fireStep (juce::MidiBuffer& midiOut, int sample, int step,
                               const DrumMachineMap& map, int midiChannel, int numSamples)
{
    const auto& pat = currentPattern();
    int numVoices = juce::jmin ((int) map.voices.size(), kMaxVoices);

    for (int v = 0; v < numVoices; ++v)
    {
        const auto& s = pat.steps[v][step];
        if (s.active)
        {
            auto noteOn = juce::MidiMessage::noteOn (midiChannel,
                                                      map.voices[(size_t) v].midiNote,
                                                      (juce::uint8) s.velocity);
            midiOut.addEvent (noteOn, sample);

            int offSample = juce::jmin (sample + 10, numSamples - 1);
            auto noteOff = juce::MidiMessage::noteOff (midiChannel,
                                                        map.voices[(size_t) v].midiNote);
            midiOut.addEvent (noteOff, offSample);
        }
    }

    currentStep = step;

    if (onStepChanged)
        onStepChanged (step);
}

//==============================================================================
void StepSequencer::process (juce::MidiBuffer& midiOut,
                              int numSamples,
                              double sampleRate,
                              const DrumMachineMap& map,
                              int midiChannel,
                              const HostInfo& host)
{
    if (sampleRate <= 0.0) return;

    const auto& pat = currentPattern();
    const int steps = pat.numSteps;
    if (steps <= 0) return;

    //======================================================================
    // HOST SYNC MODE — derive step position from the host's PPQ timeline
    //======================================================================
    if (syncMode == SyncMode::HostSync && host.isValid)
    {
        // Follow host play state
        if (! host.isPlaying)
        {
            if (playing)
            {
                playing      = false;
                currentStep  = -1;
                lastHostStep = -1;
            }
            return;
        }

        playing = true;
        double activeBpm = host.bpm;

        // PPQ = quarter notes. One 16th note = 0.25 quarter notes.
        // So step index = floor(ppqPosition / 0.25) mod numSteps
        double ppq = host.ppqPosition;
        if (ppq < 0.0) ppq = 0.0;

        double stepsPerQuarter = 4.0;  // 4 sixteenth notes per quarter note
        double totalSixteenths = ppq * stepsPerQuarter;

        // Apply swing: shift odd-numbered 16th notes forward
        // We figure out which "raw" step we're on, then check if swing applies
        int rawStep = ((int) std::floor (totalSixteenths)) % steps;

        if (rawStep != lastHostStep)
        {
            lastHostStep = rawStep;

            // Calculate the fractional sample position within this buffer
            // where the step boundary occurs
            double stepStartPpq  = std::floor (totalSixteenths) / stepsPerQuarter;
            double ppqPerSample  = activeBpm / (60.0 * sampleRate);
            double sampleOffset  = (stepStartPpq - host.ppqPosition) / ppqPerSample;

            int fireSample = juce::jlimit (0, numSamples - 1, (int) std::round (sampleOffset));
            // If sampleOffset is negative, the step started before this buffer
            if (fireSample < 0) fireSample = 0;

            fireStep (midiOut, fireSample, rawStep, map, midiChannel, numSamples);
        }

        return;
    }

    //======================================================================
    // INTERNAL CLOCK MODE — free-running BPM
    //======================================================================
    if (! playing) return;

    double baseSPP = samplesPerStep (sampleRate, beatsPerMinute);

    for (int sample = 0; sample < numSamples; ++sample)
    {
        samplesUntilNext -= 1.0;

        if (samplesUntilNext <= 0.0)
        {
            int nextStep = (currentStep + 1) % steps;

            // Apply swing to odd-numbered steps
            double thisStepLength = baseSPP;
            if (nextStep % 2 == 1)
                thisStepLength = baseSPP * (1.0 + (double) swingAmount);
            else if (nextStep % 2 == 0 && nextStep > 0)
                thisStepLength = baseSPP * (1.0 - (double) swingAmount);

            samplesUntilNext += thisStepLength;

            fireStep (midiOut, sample, nextStep, map, midiChannel, numSamples);
        }
    }
}
