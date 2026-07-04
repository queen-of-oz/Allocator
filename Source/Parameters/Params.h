#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

namespace Params
{
    constexpr int kMaxBands = 8;
    constexpr int kMaxCrossovers = kMaxBands - 1;

    inline juce::String bandID (int bandIndex, const char* suffix)
    {
        return "band" + juce::String (bandIndex) + "_" + suffix;
    }

    inline juce::String crossoverID (int crossoverIndex, const char* suffix)
    {
        return "xover" + juce::String (crossoverIndex) + "_" + suffix;
    }

    static const juce::StringArray distortionTypeChoices {
        "None", "Fuzz Face (Ge)", "Fuzz Face (Si)", "Tube Screamer", "Blues Driver", "Clean Boost",
        "Boss FZ-1", "Big Muff"
    };
    constexpr int kNumDistortionTypes = 8;

    static const juce::StringArray oversamplingChoices { "Off", "2x", "4x" };

    static const juce::StringArray loopModeChoices { "Bypass", "Stock Effect", "Hosted Plugin" };
    static const juce::StringArray stockEffectChoices { "None", "Chorus", "Delay", "Reverb" };

    static const juce::String numActiveBandsID     = "numActiveBands";
    static const juce::String inputGainID          = "inputGainDb";
    static const juce::String outputGainID         = "outputGainDb";
    static const juce::String dryWetGlobalID       = "dryWetGlobal";
    static const juce::String oversamplingFactorID = "oversamplingFactor";
}
