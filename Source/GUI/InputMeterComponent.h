#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>

class MultibandFuzzSplitterProcessor;

// A second meter beneath the output "Limiter" meter: same L/R peak+RMS bar
// layout and ballistics, but reading the *input* signal's level (post
// input-gain, pre-processing) in a blue/cyan colour scheme instead of the
// output meter's green/yellow/red, so the two read as a related but
// visually distinct pair. Purely informational -- no parameter behind it,
// so unlike OutputMeterComponent this isn't clickable.
class InputMeterComponent : public juce::Component,
                            public juce::SettableTooltipClient,
                            private juce::Timer
{
public:
    explicit InputMeterComponent (MultibandFuzzSplitterProcessor& processor);
    ~InputMeterComponent() override;

    void paint (juce::Graphics&) override;

private:
    void timerCallback() override;

    MultibandFuzzSplitterProcessor& processorRef;

    bool clipped = false;
    float displayedPeakL = 0.0f, displayedPeakR = 0.0f;
    float displayedRmsL = 0.0f, displayedRmsR = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (InputMeterComponent)
};
