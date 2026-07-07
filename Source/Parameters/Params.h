#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

namespace Params
{
    constexpr int kMaxBands = 8;
    constexpr int kMaxCrossovers = kMaxBands - 1;

    // Number of samples the GUI's per-band oscilloscope displays at once.
    constexpr int kScopeBufferSize = 256;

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
        "Boss FZ-1", "Big Muff", "Pro Co RAT", "Boss DS-1", "Nobels ODR-1"
    };
    constexpr int kNumDistortionTypes = 11;

    static const juce::StringArray oversamplingChoices { "Off", "2x", "4x" };

    static const juce::StringArray loopModeChoices { "Bypass", "Stock Effect", "Hosted Plugin" };
    static const juce::StringArray stockEffectChoices {
        "None", "Chorus (CE-2)", "Delay (AD-9)", "Reverb (Spring)", "Phaser (Small Stone)",
        "Flanger (Electric Mistress)", "Octave (POG)", "Tremolo (Strymon Flint)"
    };

    // Practice-keyboard tone options, selected via the three flatswitches
    // next to the keyboard -- each is a separate synth dispatched to in
    // PluginProcessor::processBlock (see practiceGuitarSynth/practiceOrganSynth/
    // practiceAcousticGuitarSynth there), not one instrument switched at
    // runtime -- Apple's AUMIDISynth (behind "Electric Guitar" on macOS)
    // doesn't actually respond to MIDI Program Change when driven directly
    // like this, confirmed via testing.
    static const juce::StringArray practiceGuitarToneChoices { "Electric Guitar", "Organ", "Acoustic Guitar" };

    static const juce::String numActiveBandsID         = "numActiveBands";
    static const juce::String inputGainID              = "inputGainDb";
    static const juce::String outputGainID             = "outputGainDb";
    static const juce::String dryWetGlobalID           = "dryWetGlobal";
    static const juce::String oversamplingFactorID     = "oversamplingFactor";
    static const juce::String mainBypassID             = "mainBypass";
    static const juce::String outputLimiterEnabledID   = "outputLimiterEnabled";
    static const juce::String outputLimiterThresholdID = "outputLimiterThresholdDb";
    static const juce::String noiseGateEnabledID       = "noiseGateEnabled";
    static const juce::String practiceGuitarBassID     = "practiceGuitarBassDb";
    static const juce::String practiceGuitarMidID      = "practiceGuitarMidDb";
    static const juce::String practiceGuitarTrebleID   = "practiceGuitarTrebleDb";
    static const juce::String practiceGuitarToneID     = "practiceGuitarTone";

    // Fixed threshold (not user-adjustable) for the input noise gate -- a
    // simple on/off toggle, not a full gate control panel.
    constexpr float kNoiseGateThresholdDb = -10.0f;
}
