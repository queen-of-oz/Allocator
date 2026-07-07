#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>

// A small rocker-style slide switch (distinct from the round Bypass LED) for
// the fixed -10dB noise gate. Clicking slides the thumb between off (dull
// grey) and on (amber, matching the LookAndFeel's accent colour) positions,
// and toggles the noiseGateEnabled parameter.
class NoiseGateToggleComponent : public juce::Component,
                                   public juce::SettableTooltipClient,
                                   private juce::Timer
{
public:
    explicit NoiseGateToggleComponent (juce::AudioProcessorValueTreeState& apvtsIn);
    ~NoiseGateToggleComponent() override;

    void paint (juce::Graphics&) override;
    void mouseUp (const juce::MouseEvent&) override;

private:
    void timerCallback() override;

    juce::AudioProcessorValueTreeState& apvts;
    bool enabled = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (NoiseGateToggleComponent)
};
