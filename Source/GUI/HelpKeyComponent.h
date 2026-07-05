#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

// A small "?" badge in the corner of the editor. Hovering it shows a single
// reference tooltip explaining every major control in the plugin -- a
// persistent key rather than per-control tooltips scattered everywhere.
class HelpKeyComponent : public juce::Component,
                          public juce::SettableTooltipClient
{
public:
    HelpKeyComponent();

    void paint (juce::Graphics&) override;

private:
    static juce::String buildHelpText();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (HelpKeyComponent)
};
