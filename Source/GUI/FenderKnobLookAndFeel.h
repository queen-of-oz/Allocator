#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

// A distinct knob style for the practice-tone Bass/Treble controls only,
// modeled on a classic Fender amp knob: a cream/ivory cylindrical cap with a
// fluted/knurled skirt (vertical ribs around the perimeter), a flat top face,
// and a single black radial pointer line -- deliberately different from
// VintagePedalLookAndFeel's domed gloss knob used everywhere else, since the
// user asked specifically for these two controls to read as guitar-amp knobs.
class FenderKnobLookAndFeel : public juce::LookAndFeel_V4
{
public:
    FenderKnobLookAndFeel();

    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                           float sliderPosProportional, float rotaryStartAngle,
                           float rotaryEndAngle, juce::Slider&) override;
};
