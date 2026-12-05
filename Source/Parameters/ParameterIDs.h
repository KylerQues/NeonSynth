#pragma once

// One place for every parameter ID, so you never mistype a string.
// These IDs are also what the AI feature will use later.
namespace ParamIDs
{
    inline constexpr const char* filterCutoff    = "filter_cutoff";
    inline constexpr const char* filterResonance = "filter_resonance";

    inline constexpr const char* attack  = "amp_attack";
    inline constexpr const char* decay   = "amp_decay";
    inline constexpr const char* sustain = "amp_sustain";
    inline constexpr const char* release = "amp_release";
    inline constexpr const char* gain    = "master_gain";
}
