# NeonSynth

VST3 synth built with JUCE + CMake.

## Build (Windows, Developer PowerShell)
    git submodule update --init --recursive
    cmake -B build -G "Visual Studio 17 2022"
    cmake --build build --config Release

The VST3 is copied to C:\Program Files\Common Files\VST3 after build
(run your terminal as Administrator the first time, or the copy step will fail).
