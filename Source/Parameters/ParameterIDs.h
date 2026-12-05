#pragma once

// One place for every parameter ID, so you never mistype a string.
// These IDs are also what the AI feature will use later.
namespace ParamIDs
{
    inline constexpr const char* osc1Wave   = "osc1_wave";
    inline constexpr const char* osc1Octave = "osc1_octave";
    inline constexpr const char* osc1Fine   = "osc1_fine";
    inline constexpr const char* osc1Level  = "osc1_level";

    inline constexpr const char* osc2Wave   = "osc2_wave";
    inline constexpr const char* osc2Octave = "osc2_octave";
    inline constexpr const char* osc2Fine   = "osc2_fine";
    inline constexpr const char* osc2Level  = "osc2_level";

    inline constexpr const char* unisonVoices = "unison_voices";
    inline constexpr const char* unisonDetune = "unison_detune";
    inline constexpr const char* unisonSpread = "unison_spread";

    inline constexpr const char* filterCutoff    = "filter_cutoff";
    inline constexpr const char* filterResonance = "filter_resonance";

    inline constexpr const char* fenvAttack  = "fenv_attack";
    inline constexpr const char* fenvDecay   = "fenv_decay";
    inline constexpr const char* fenvSustain = "fenv_sustain";
    inline constexpr const char* fenvRelease = "fenv_release";
    inline constexpr const char* fenvAmount  = "fenv_amount";

    inline constexpr const char* lfoWave  = "lfo_wave";
    inline constexpr const char* lfoRate  = "lfo_rate";
    inline constexpr const char* lfoDepth = "lfo_depth";

    inline constexpr const char* attack  = "amp_attack";
    inline constexpr const char* decay   = "amp_decay";
    inline constexpr const char* sustain = "amp_sustain";
    inline constexpr const char* release = "amp_release";
    inline constexpr const char* gain    = "master_gain";
}
