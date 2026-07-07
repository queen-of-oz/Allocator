#pragma once

#include <array>
#include <juce_gui_basics/juce_gui_basics.h>
#include "../Parameters/Params.h"

class MultibandFuzzSplitterProcessor;

// A small live oscilloscope showing each active band's post-processing
// signal as an overlaid waveform trace in its own colour, so each band's
// distortion/FX-loop character is visible at a glance rather than just
// audible. Polls MultibandFuzzSplitterProcessor::copyScopeSnapshot() at a
// modest rate -- this is a decorative visual, not a measurement tool.
class OscilloscopeComponent : public juce::Component,
                               public juce::SettableTooltipClient,
                               private juce::Timer
{
public:
    explicit OscilloscopeComponent (MultibandFuzzSplitterProcessor& processor);
    ~OscilloscopeComponent() override;

    void paint (juce::Graphics&) override;

private:
    void timerCallback() override;

    MultibandFuzzSplitterProcessor& processorRef;
    std::array<std::array<float, Params::kScopeBufferSize>, Params::kMaxBands> snapshots {};

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (OscilloscopeComponent)
};
