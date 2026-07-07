#pragma once

#include <functional>
#include <juce_gui_basics/juce_gui_basics.h>
#include "VintagePedalLookAndFeel.h"

// A small vintage flat (paddle) switch -- distinct from
// NoiseGateToggleComponent's round rocker/slide switch -- for selecting
// between mutually-exclusive practice-guitar tone options. The paddle sits
// near the top of its recessed slot when on, near the bottom when off, like
// a real vintage slide/flip switch. Paddle colour defaults to cream but can
// be overridden per-instance (see setPaddleColour()) to give a group of
// these their own individual accent shades. Purely a dumb on/off view: the
// owner (PluginEditor) drives setOn() and reacts to onClick, so several of
// these can be wired together as a group of radio-button-style exclusive
// choices.
class FlatSwitchComponent : public juce::Component,
                            public juce::SettableTooltipClient
{
public:
    FlatSwitchComponent() = default;

    void paint (juce::Graphics&) override;
    void mouseUp (const juce::MouseEvent&) override;

    void setOn (bool shouldBeOn);
    bool isOn() const { return on; }

    // Overrides the paddle's default cream colour -- used to give each of
    // the three practice-tone switches its own accent shade.
    void setPaddleColour (juce::Colour newColour);

    std::function<void()> onClick;

private:
    bool on = false;
    juce::Colour paddleColour = VintagePedalLookAndFeel::cream;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (FlatSwitchComponent)
};
