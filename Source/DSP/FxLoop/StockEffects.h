#pragma once

#include <juce_dsp/juce_dsp.h>

// Built-in fallback effects for a band's FX loop, available without needing
// to own/host any third-party plugin. Intentionally simple (fixed internal
// character) -- the loop's own Loop Mix parameter controls how much of this
// blends back with the pre-loop signal, so these don't need their own
// separate tunable parameters.
class StockEffects
{
public:
    void prepare (const juce::dsp::ProcessSpec& spec);
    void reset();

    // typeIndex matches Params::stockEffectChoices (0 = None).
    void setEffectType (int typeIndex);

    void process (juce::AudioBuffer<float>& buffer);

private:
    int currentType = 0;

    juce::dsp::Chorus<float> chorus;
    juce::dsp::Reverb reverb;

    juce::dsp::DelayLine<float> delayLine { 400000 };
    float delayInSamples = 0.0f;
    float delayFeedback = 0.35f;
};
