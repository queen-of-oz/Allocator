#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>

// A clickable LED-style indicator, lit (red glow) when the plugin is
// engaged (not bypassed) and dark when bypassed -- matching a hardware
// pedal's footswitch LED. Clicking it toggles the Bypass parameter, which
// is also wired into the host's own bypass mechanism (see
// PluginProcessor::getBypassParameter), so the LED stays in sync with the
// DAW's own bypass button too.
class BypassLedComponent : public juce::Component,
                            public juce::SettableTooltipClient,
                            private juce::Timer
{
public:
    explicit BypassLedComponent (juce::AudioProcessorValueTreeState& apvtsIn);
    ~BypassLedComponent() override;

    void paint (juce::Graphics&) override;
    void mouseUp (const juce::MouseEvent&) override;

private:
    void timerCallback() override;

    juce::AudioProcessorValueTreeState& apvts;
    bool engaged = true;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BypassLedComponent)
};
