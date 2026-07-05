#include "FactoryPresets.h"
#include "../PluginProcessor.h"

namespace
{
    constexpr const char* kFactoryPrefix = "Factory: ";

    void setParam (MultibandFuzzSplitterProcessor& processor, const juce::String& paramID, float rawValue)
    {
        if (auto* param = processor.apvts.getParameter (paramID))
            param->setValueNotifyingHost (param->convertTo0to1 (rawValue));
    }

    void setBand (MultibandFuzzSplitterProcessor& processor, int bandIndex, const juce::String& name,
                  int distType, float drive, float level, float dryWet,
                  int loopMode = 0, int stockEffect = 0, float loopMix = 100.0f)
    {
        processor.setBandName (bandIndex, name);
        setParam (processor, Params::bandID (bandIndex, "mute"), 0.0f);
        setParam (processor, Params::bandID (bandIndex, "solo"), 0.0f);
        setParam (processor, Params::bandID (bandIndex, "distType"), (float) distType);
        setParam (processor, Params::bandID (bandIndex, "drive"), drive);
        setParam (processor, Params::bandID (bandIndex, "level"), level);
        setParam (processor, Params::bandID (bandIndex, "dryWet"), dryWet);
        setParam (processor, Params::bandID (bandIndex, "loopMode"), (float) loopMode);
        setParam (processor, Params::bandID (bandIndex, "stockEffect"), (float) stockEffect);
        setParam (processor, Params::bandID (bandIndex, "loopMix"), loopMix);
    }

    void setGlobals (MultibandFuzzSplitterProcessor& processor, int numBands, float inputGainDb, float outputGainDb,
                      float dryWetGlobal, int oversamplingChoice)
    {
        setParam (processor, Params::numActiveBandsID, (float) numBands);
        setParam (processor, Params::inputGainID, inputGainDb);
        setParam (processor, Params::outputGainID, outputGainDb);
        setParam (processor, Params::dryWetGlobalID, dryWetGlobal);
        setParam (processor, Params::oversamplingFactorID, (float) oversamplingChoice);
        setParam (processor, Params::mainBypassID, 0.0f);
        setParam (processor, Params::outputLimiterEnabledID, 1.0f);
    }

    void setCrossovers (MultibandFuzzSplitterProcessor& processor, std::initializer_list<float> freqs)
    {
        int c = 0;
        for (float f : freqs)
            setParam (processor, Params::crossoverID (c++, "freq"), f);
    }

    // ---- Classic 3-Band: the plugin's own engineered defaults (fuzz lows /
    // tube-screamer mids / clean-boost highs) -- a sane, balanced starting
    // point and the best "what does this thing even do" first preset.
    void applyClassicThreeBand (MultibandFuzzSplitterProcessor& processor)
    {
        setGlobals (processor, 3, 0.0f, 0.0f, 100.0f, 0);
        setCrossovers (processor, { 300.0f, 2500.0f });
        setBand (processor, 0, "Fuzz Lows", 1, 20.0f, 0.0f, 100.0f);
        setBand (processor, 1, "Screamer Mids", 3, 20.0f, 0.0f, 100.0f);
        setBand (processor, 2, "Clean Highs", 5, 20.0f, 0.0f, 100.0f);
    }

    // ---- Fuzz Wall: two bands, both cranked, silicon fuzz on the lows and
    // Big Muff on the highs -- the "everything is fuzz" extreme. A little
    // input headroom and 2x oversampling since this pushes drive hard.
    void applyFuzzWall (MultibandFuzzSplitterProcessor& processor)
    {
        setGlobals (processor, 2, -3.0f, 0.0f, 100.0f, 1);
        setCrossovers (processor, { 500.0f });
        setBand (processor, 0, "Fuzz Face", 2, 85.0f, 3.0f, 100.0f);
        setBand (processor, 1, "Big Muff", 7, 85.0f, 3.0f, 100.0f);
    }

    // ---- Boss Bench: showcases the Boss-modeled additions together --
    // Boss FZ-1 fuzz, Blues Driver, and Clean Boost, each paired with one of
    // the Boss-styled stock FX-loop effects (DM-2 delay / CE-2 chorus /
    // spring reverb).
    void applyBossBench (MultibandFuzzSplitterProcessor& processor)
    {
        setGlobals (processor, 3, 0.0f, 0.0f, 100.0f, 1);
        setCrossovers (processor, { 300.0f, 2500.0f });
        setBand (processor, 0, "FZ-1 Lows", 6, 50.0f, 0.0f, 100.0f, 1, 2, 30.0f);
        setBand (processor, 1, "Blues Mids", 4, 35.0f, 0.0f, 100.0f, 1, 1, 40.0f);
        setBand (processor, 2, "Clean+Verb", 5, 10.0f, 0.0f, 100.0f, 1, 3, 35.0f);
    }

    // ---- Ambient Swell: five bands, low drive, FX loops doing most of the
    // work (chorus/delay/reverb across the spectrum) with some clean signal
    // blended back in globally for an airy, spacious texture.
    void applyAmbientSwell (MultibandFuzzSplitterProcessor& processor)
    {
        setGlobals (processor, 5, 0.0f, 0.0f, 80.0f, 0);
        setCrossovers (processor, { 200.0f, 800.0f, 2500.0f, 6000.0f });
        setBand (processor, 0, "Low Swell", 5, 10.0f, 0.0f, 60.0f, 1, 3, 50.0f);
        setBand (processor, 1, "Mid Delay", 3, 15.0f, 0.0f, 50.0f, 1, 2, 40.0f);
        setBand (processor, 2, "Chorus", 0, 0.0f, 0.0f, 100.0f, 1, 1, 60.0f);
        setBand (processor, 3, "Air Reverb", 5, 5.0f, 0.0f, 70.0f, 1, 3, 45.0f);
        setBand (processor, 4, "Shimmer", 0, 0.0f, 0.0f, 100.0f, 1, 1, 50.0f);
    }
}

namespace FactoryPresets
{
    const std::vector<Preset>& getAll()
    {
        static const std::vector<Preset> presets = {
            { juce::String (kFactoryPrefix) + "Classic 3-Band", applyClassicThreeBand },
            { juce::String (kFactoryPrefix) + "Fuzz Wall",      applyFuzzWall },
            { juce::String (kFactoryPrefix) + "Boss Bench",     applyBossBench },
            { juce::String (kFactoryPrefix) + "Ambient Swell",  applyAmbientSwell },
        };
        return presets;
    }

    bool isFactoryPresetName (const juce::String& name)
    {
        return name.startsWith (kFactoryPrefix);
    }
}
