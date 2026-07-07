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

    // Fills bounds with a polished-chrome look: a multi-band light/dark
    // vertical gradient (simulating a curved reflective surface), fine
    // horizontal brushed-metal streaks, and a soft diagonal specular
    // highlight band. Used for panels that should read as a metal insert
    // rather than the body's own colour.
    static void fillChromePanel (juce::Graphics& g, juce::Rectangle<float> bounds, float cornerRadius);

    // Draws a vintage analog-meter enclosure: a black outer housing, an
    // inset chrome bezel ring, and an inset cream dial face. Returns the
    // face's bounds via getMeterFaceBounds() so callers can draw their own
    // content (tick marks, labels, indicators) confined to the visible
    // cream area rather than overlapping the housing/bezel.
    static void fillMeterPanel (juce::Graphics& g, juce::Rectangle<float> bounds, float cornerRadius);
    static juce::Rectangle<float> getMeterFaceBounds (juce::Rectangle<float> outerBounds);

    // Paints the overall enclosure background (behind/around every panel):
    // a soft radial "overhead light" sheen, a diagonal specular streak, and
    // a vignette darkening the corners -- gives the main body a curved,
    // three-dimensional read instead of a flat colour fill. purpleModeAmount
    // (0..1) crossfades the base body colour toward a deep purple -- the
    // hidden Lizard King Easter egg's visual half, driven by PluginEditor's
    // own fade animation rather than anything in this static-styling class.
    static void paintBodyBackground (juce::Graphics& g, juce::Rectangle<float> bounds, float purpleModeAmount = 0.0f);

    // Frames the practice keyboard in a bold red chassis, inspired by the
    // Yamaha reface's enclosure: a vinyl-textured red surround (drop shadow,
    // vertical gradient, fine grain/speckle texture, diagonal glare, dark
    // bevel outline) rather than the wood-grain/walnut treatment every other
    // panel uses -- deliberately a different material read, since the
    // keyboard itself is meant to stand out as a distinct "instrument"
    // element.
    static void paintKeyboardSurround (juce::Graphics& g, juce::Rectangle<float> bounds);

    // cream: ivory (knob caps, text). walnut: the pedal's teal-green body/
    // panel colour. chassis: near-black, for borders/shadows/skirts. amber:
    // repurposed as the gold/brass accent (matching the footswitch plate).
    // keyboardRed: the practice keyboard's own bold red surround colour.
    static const juce::Colour cream;
    static const juce::Colour walnut;
    static const juce::Colour chassis;
    static const juce::Colour amber;
    static const juce::Colour keyboardRed;

private:
    static void drawWoodGrain (juce::Graphics& g, juce::Rectangle<float> bounds);
    static void drawScrew (juce::Graphics& g, juce::Point<float> centre, float radius);

    // Fine horizontal brushed-metal streaks (randomised light/dark hairlines),
    // the same texture used for the chrome panels -- shared here so the main
    // body background can read as brushed aluminium too, matching a physical
    // anodized-aluminium pedal enclosure rather than a flat colour fill.
    static void drawBrushedMetalStreaks (juce::Graphics& g, juce::Rectangle<float> bounds, int seed);

    // A fine randomised speckle/grain (small dark and light flecks, not
    // lines) standing in for a vinyl/tolex covering's slightly bumpy, matte
    // surface -- used by paintKeyboardSurround.
    static void drawVinylTexture (juce::Graphics& g, juce::Rectangle<float> bounds);
};
