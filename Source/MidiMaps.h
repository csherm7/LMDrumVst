#pragma once
#include <juce_core/juce_core.h>
#include <map>
#include <vector>
#include <cstdint>

//==============================================================================
// Drum voice definition — a single instrument on the drum machine
//==============================================================================
struct DrumVoice
{
    juce::String name;
    int          midiNote;          // MIDI note number to trigger this voice
    uint32_t     padColourARGB;     // UI colour as 0xAARRGGBB (avoids juce_graphics dependency)
    int          ccTuning = -1;     // CC number for tuning (-1 = not available)
};

//==============================================================================
// A complete MIDI map for a drum machine
//==============================================================================
struct DrumMachineMap
{
    juce::String           machineName;
    int                    defaultChannel = 10;   // MIDI channel (1-16)
    int                    ccFilterCutoff = -1;   // Global filter cutoff CC
    std::vector<DrumVoice> voices;
};

//==============================================================================
// Behringer LM Drum (LinnDrum clone)
// Verified from the official User Manual (Firmware 1.1.5, January 2025)
//
// MIDI Notes:  page 19 — MIDI Map defaults
// Tuning CCs:  page 21 — CC 75-90 (one per voice)
// Filter CC:   page 20 — CC 74 (filter cutoff)
//
// Note: The LM Drum does NOT expose volume, decay, or tone via MIDI CC.
//       Only tuning and filter cutoff are controllable over MIDI.
//==============================================================================
inline DrumMachineMap createLMDrumMap()
{
    DrumMachineMap map;
    map.machineName    = "Behringer LM Drum";
    map.defaultChannel = 10;
    map.ccFilterCutoff = 74;

    //                          Name            Note  Colour                          ccTuning
    map.voices.push_back ({ "Bass Drum",        36, (0xFFE74C3C),        75  });
    map.voices.push_back ({ "Sidestick",        37, (0xFFE67E22),        77  });
    map.voices.push_back ({ "Snare",            40, (0xFFF39C12),        76  });
    map.voices.push_back ({ "Claps",            39, (0xFFEC7063),        90  });
    map.voices.push_back ({ "Closed Hi-Hat",    42, (0xFF2ECC71),        78  });
    map.voices.push_back ({ "Open Hi-Hat",      46, (0xFF27AE60),        79  });
    map.voices.push_back ({ "Crash Cymbal",     49, (0xFF9B59B6),        84  });
    map.voices.push_back ({ "Ride Cymbal",      51, (0xFF8E44AD),        83  });
    map.voices.push_back ({ "Hi Tom",           50, (0xFF3498DB),        80  });
    map.voices.push_back ({ "Mid Tom",          47, (0xFF2980B9),        81  });
    map.voices.push_back ({ "Lo Tom",           45, (0xFF1ABC9C),        82  });
    map.voices.push_back ({ "Cabasa",           69, (0xFF45B39D),        85  });
    map.voices.push_back ({ "Tambourine",       54, (0xFFF1C40F),        86  });
    map.voices.push_back ({ "Hi Conga",         63, (0xFFD35400),        87  });
    map.voices.push_back ({ "Lo Conga",         64, (0xFFCF6A1B),        88  });
    map.voices.push_back ({ "Cowbell",          56, (0xFFD4AC0D),        89  });

    return map;
}

//==============================================================================
// Behringer RD-9 (TR-909 clone)
// Note: RD-9 CC map is approximate — update from your RD-9 manual if needed.
//==============================================================================
inline DrumMachineMap createRD9Map()
{
    DrumMachineMap map;
    map.machineName    = "Behringer RD-9";
    map.defaultChannel = 10;
    map.ccFilterCutoff = -1;  // RD-9 doesn't have the same filter CC

    //                          Name            Note  Colour                          ccTuning
    map.voices.push_back ({ "Bass Drum",        36, (0xFFE74C3C),        20  });
    map.voices.push_back ({ "Snare",            38, (0xFFF39C12),        25  });
    map.voices.push_back ({ "Rim Shot",         37, (0xFFE67E22),        -1  });
    map.voices.push_back ({ "Clap",             39, (0xFFEC7063),        -1  });
    map.voices.push_back ({ "Closed HH",        42, (0xFF2ECC71),        -1  });
    map.voices.push_back ({ "Open HH",          46, (0xFF27AE60),        -1  });
    map.voices.push_back ({ "Hi Tom",           50, (0xFF3498DB),        46  });
    map.voices.push_back ({ "Mid Tom",          47, (0xFF2980B9),        49  });
    map.voices.push_back ({ "Low Tom",          45, (0xFF1ABC9C),        52  });
    map.voices.push_back ({ "Crash",            49, (0xFF9B59B6),        -1  });
    map.voices.push_back ({ "Ride",             51, (0xFF8E44AD),        -1  });

    return map;
}
