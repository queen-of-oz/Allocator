#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>

class MultibandFuzzSplitterProcessor;

// Sits beneath the Bands control: a clickable "Limiter" label (toggles the
// output safety limiter on/off, polling to stay in sync with host-driven
// changes -- same idiom as BypassLedComponent), two thin L/R peak+RMS bars,
// and a clip indicator that lights when the pre-limiter signal has recently
// exceeded 0dBFS.
class OutputMeterComponent : public juce::Component,
                              public juce::SettableTooltipClient,
                              private juce::Timer
{
public:
    explicit OutputMeterComponent (MultibandFuzzSplitterProcessor& processor);
    ~OutputMeterComponent() override;

    void paint (juce::Graphics&) override;
    void mouseUp (const juce::MouseEvent&) override;

private:
    void timerCallback() override;

    MultibandFuzzSplitterProcessor& processorRef;

    bool limiterEnabled = true;
    bool clipped = false;
    float displayedPeakL = 0.0f, displayedPeakR = 0.0f;
    float displayedRmsL = 0.0f, displayedRmsR = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (OutputMeterComponent)
};
