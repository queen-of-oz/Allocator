#include "ParameterLayout.h"
#include "Params.h"

namespace Params
{
    // Default crossover frequencies: slots 0-1 give a sensible low/mid/high
    // split out of the box (matching a 3-band fuzz/overdrive/boost setup);
    // slots 2-6 only come into play once the user raises the band count.
    static const float defaultCrossoverFreqs[kMaxCrossovers] = {
        300.0f, 2500.0f, 4000.0f, 6000.0f, 8000.0f, 10000.0f, 12000.0f
    };

    // Default per-band distortion type matches the classic fuzz (lows) /
    // tube-screamer (mids) / clean-boost (highs) starting point.
    static int defaultDistortionType (int bandIndex)
    {
        switch (bandIndex)
        {
            case 0: return 1; // Fuzz Face (Ge)
            case 1: return 3; // Tube Screamer
            case 2: return 5; // Clean Boost
            default: return 0; // None
        }
    }

    static std::unique_ptr<juce::AudioProcessorParameterGroup> makeGroup (
        const juce::String& groupID, const juce::String& groupName,
        std::vector<std::unique_ptr<juce::RangedAudioParameter>> params)
    {
        auto group = std::make_unique<juce::AudioProcessorParameterGroup> (groupID, groupName, "|");
        for (auto& p : params)
            group->addChild (std::move (p));
        return group;
    }

    juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
    {
        std::vector<std::unique_ptr<juce::AudioProcessorParameterGroup>> groups;

        // Interval of 1.0 makes every float parameter (and any knob attached
        // to it) snap to whole values as it's dragged, rather than landing
        // on arbitrary fractional values.
        auto floatRange = [] (float lo, float hi)
        {
            return juce::NormalisableRange<float> (lo, hi, 1.0f);
        };

        auto freqRange = juce::NormalisableRange<float> (20.0f, 20000.0f, 1.0f, 0.3f);

        // ---- Global group ----
        {
            std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

            params.push_back (std::make_unique<juce::AudioParameterInt> (
                juce::ParameterID { numActiveBandsID, 1 }, "Number of Bands", 1, kMaxBands, 3));

            params.push_back (std::make_unique<juce::AudioParameterFloat> (
                juce::ParameterID { inputGainID, 1 }, "Input Gain", floatRange (-24.0f, 24.0f), 0.0f,
                juce::AudioParameterFloatAttributes().withLabel ("dB")));

            params.push_back (std::make_unique<juce::AudioParameterFloat> (
                juce::ParameterID { outputGainID, 1 }, "Output Gain", floatRange (-24.0f, 24.0f), 0.0f,
                juce::AudioParameterFloatAttributes().withLabel ("dB")));

            params.push_back (std::make_unique<juce::AudioParameterFloat> (
                juce::ParameterID { dryWetGlobalID, 1 }, "Dry/Wet", floatRange (0.0f, 100.0f), 100.0f,
                juce::AudioParameterFloatAttributes().withLabel ("%")));

            params.push_back (std::make_unique<juce::AudioParameterChoice> (
                juce::ParameterID { oversamplingFactorID, 1 }, "Oversampling", oversamplingChoices, 0));

            params.push_back (std::make_unique<juce::AudioParameterBool> (
                juce::ParameterID { mainBypassID, 1 }, "Bypass", false));

            params.push_back (std::make_unique<juce::AudioParameterBool> (
                juce::ParameterID { outputLimiterEnabledID, 1 }, "Output Limiter", true));

            params.push_back (std::make_unique<juce::AudioParameterFloat> (
                juce::ParameterID { outputLimiterThresholdID, 1 }, "Limiter Ceiling",
                floatRange (-24.0f, 0.0f), -1.0f,
                juce::AudioParameterFloatAttributes().withLabel ("dB")));

            params.push_back (std::make_unique<juce::AudioParameterBool> (
                juce::ParameterID { noiseGateEnabledID, 1 }, "Noise Gate", false));

            params.push_back (std::make_unique<juce::AudioParameterFloat> (
                juce::ParameterID { practiceGuitarBassID, 1 }, "Practice Guitar Bass",
                floatRange (-12.0f, 12.0f), 0.0f,
                juce::AudioParameterFloatAttributes().withLabel ("dB")));

            params.push_back (std::make_unique<juce::AudioParameterFloat> (
                juce::ParameterID { practiceGuitarMidID, 1 }, "Practice Guitar Mid",
                floatRange (-12.0f, 12.0f), 0.0f,
                juce::AudioParameterFloatAttributes().withLabel ("dB")));

            params.push_back (std::make_unique<juce::AudioParameterFloat> (
                juce::ParameterID { practiceGuitarTrebleID, 1 }, "Practice Guitar Treble",
                floatRange (-12.0f, 12.0f), 0.0f,
                juce::AudioParameterFloatAttributes().withLabel ("dB")));

            params.push_back (std::make_unique<juce::AudioParameterChoice> (
                juce::ParameterID { practiceGuitarToneID, 1 }, "Practice Guitar Tone",
                practiceGuitarToneChoices, 0));

            groups.push_back (makeGroup ("GLOBAL", "Global", std::move (params)));
        }

        // ---- Per-crossover groups ----
        for (int c = 0; c < kMaxCrossovers; ++c)
        {
            std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

            params.push_back (std::make_unique<juce::AudioParameterFloat> (
                juce::ParameterID { crossoverID (c, "freq"), 1 },
                "Crossover " + juce::String (c + 1) + " Freq",
                freqRange, defaultCrossoverFreqs[c],
                juce::AudioParameterFloatAttributes().withLabel ("Hz")));

            groups.push_back (makeGroup ("XOVER_" + juce::String (c),
                                          "Crossover " + juce::String (c + 1), std::move (params)));
        }

        // ---- Per-band groups ----
        for (int b = 0; b < kMaxBands; ++b)
        {
            std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

            params.push_back (std::make_unique<juce::AudioParameterBool> (
                juce::ParameterID { bandID (b, "mute"), 1 }, "Band " + juce::String (b + 1) + " Mute", false));

            params.push_back (std::make_unique<juce::AudioParameterBool> (
                juce::ParameterID { bandID (b, "solo"), 1 }, "Band " + juce::String (b + 1) + " Solo", false));

            params.push_back (std::make_unique<juce::AudioParameterChoice> (
                juce::ParameterID { bandID (b, "distType"), 1 }, "Band " + juce::String (b + 1) + " Distortion",
                distortionTypeChoices, defaultDistortionType (b)));

            params.push_back (std::make_unique<juce::AudioParameterFloat> (
                juce::ParameterID { bandID (b, "drive"), 1 }, "Band " + juce::String (b + 1) + " Drive",
                floatRange (0.0f, 100.0f), 20.0f,
                juce::AudioParameterFloatAttributes().withLabel ("%")));

            params.push_back (std::make_unique<juce::AudioParameterFloat> (
                juce::ParameterID { bandID (b, "level"), 1 }, "Band " + juce::String (b + 1) + " Level",
                floatRange (-24.0f, 24.0f), 0.0f,
                juce::AudioParameterFloatAttributes().withLabel ("dB")));

            params.push_back (std::make_unique<juce::AudioParameterFloat> (
                juce::ParameterID { bandID (b, "dryWet"), 1 }, "Band " + juce::String (b + 1) + " Dry/Wet",
                floatRange (0.0f, 100.0f), 100.0f,
                juce::AudioParameterFloatAttributes().withLabel ("%")));

            params.push_back (std::make_unique<juce::AudioParameterChoice> (
                juce::ParameterID { bandID (b, "loopMode"), 1 }, "Band " + juce::String (b + 1) + " Loop Mode",
                loopModeChoices, 0));

            params.push_back (std::make_unique<juce::AudioParameterChoice> (
                juce::ParameterID { bandID (b, "stockEffect"), 1 }, "Band " + juce::String (b + 1) + " Stock Effect",
                stockEffectChoices, 0));

            params.push_back (std::make_unique<juce::AudioParameterFloat> (
                juce::ParameterID { bandID (b, "loopMix"), 1 }, "Band " + juce::String (b + 1) + " Loop Mix",
                floatRange (0.0f, 100.0f), 100.0f,
                juce::AudioParameterFloatAttributes().withLabel ("%")));

            groups.push_back (makeGroup ("BAND_" + juce::String (b),
                                          "Band " + juce::String (b + 1), std::move (params)));
        }

        return { groups.begin(), groups.end() };
    }
}
