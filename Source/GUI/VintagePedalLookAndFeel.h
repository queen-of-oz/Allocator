#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

// Teal-green/ivory/gold palette modeled on a classic Ibanez-style
// stompbox: sparkly teal-green enclosure, ivory knob caps with a chrome
// bevel, gold/brass accents (matching the footswitch plate), dark
// near-black chassis details.
class VintagePedalLookAndFeel : public juce::LookAndFeel_V4
{
public:
    VintagePedalLookAndFeel();

    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                           float sliderPosProportional, float rotaryStartAngle,
                           float rotaryEndAngle, juce::Slider&) override;

    // Fills bounds with a drop shadow, a deterministic sparkle/brushed
    // texture, a top-to-bottom sheen, a soft upper-left highlight, a
    // bevelled edge, and four corner screws -- an enclosure panel rather
    // than a flat fill.
    static void fillPanelWithGloss (juce::Graphics& g, juce::Rectangle<float> bounds, float cornerRadius);

    // cream: ivory (knob caps, text). walnut: the pedal's teal-green body/
    // panel colour. chassis: near-black, for borders/shadows/skirts. amber:
    // repurposed as the gold/brass accent (matching the footswitch plate).
    static const juce::Colour cream;
    static const juce::Colour walnut;
    static const juce::Colour chassis;
    static const juce::Colour amber;

private:
    static void drawWoodGrain (juce::Graphics& g, juce::Rectangle<float> bounds);
    static void drawScrew (juce::Graphics& g, juce::Point<float> centre, float radius);
};
