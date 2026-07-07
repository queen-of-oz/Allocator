#include "FenderKnobLookAndFeel.h"

namespace
{
    const juce::Colour fenderCream     { 0xfff0e6d2 };
    const juce::Colour fenderCreamDark { 0xffd9cbb0 };
    const juce::Colour fenderBlack     { 0xff1a1a1a };
    const juce::Colour fenderChrome    { 0xffb8b8be };
}

FenderKnobLookAndFeel::FenderKnobLookAndFeel()
{
    setColour (juce::Slider::textBoxTextColourId, fenderCream);
    setColour (juce::Slider::textBoxBackgroundColourId, fenderBlack);
    setColour (juce::Slider::textBoxOutlineColourId, fenderBlack);
}

void FenderKnobLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                               float sliderPosProportional, float rotaryStartAngle,
                                               float rotaryEndAngle, juce::Slider&)
{
    auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height).reduced (4.0f);
    const float radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const float centreX = bounds.getCentreX();
    const float centreY = bounds.getCentreY();
    const float angle = rotaryStartAngle + sliderPosProportional * (rotaryEndAngle - rotaryStartAngle);

    juce::Path knobOutline;
    knobOutline.addEllipse (centreX - radius, centreY - radius, radius * 2.0f, radius * 2.0f);
    juce::DropShadow (juce::Colours::black.withAlpha (0.5f), (int) (radius * 0.3f), { 0, (int) (radius * 0.15f) })
        .drawForPath (g, knobOutline);

    g.setColour (fenderCreamDark);
    g.fillEllipse (centreX - radius, centreY - radius, radius * 2.0f, radius * 2.0f);

    // Fluted/knurled cylindrical skirt: alternating light/dark radial ribs
    // around the whole rim, standing in for the ridged grip a real amp
    // knob's cylindrical body has -- reads as "fluted" at this scale far
    // better than a flat ring would.
    {
        juce::Graphics::ScopedSaveState clip (g);
        juce::Path skirtClipPath;
        skirtClipPath.addEllipse (centreX - radius, centreY - radius, radius * 2.0f, radius * 2.0f);
        g.reduceClipRegion (skirtClipPath);

        constexpr int numFlutes = 36;
        for (int i = 0; i < numFlutes; ++i)
        {
            const float fluteAngle = (float) i / (float) numFlutes * juce::MathConstants<float>::twoPi;
            const bool lit = (i % 2) == 0;
            g.setColour ((lit ? juce::Colours::white : juce::Colours::black).withAlpha (lit ? 0.22f : 0.16f));
            const auto p1 = juce::Point<float> (centreX, centreY).getPointOnCircumference (radius * 0.78f, fluteAngle);
            const auto p2 = juce::Point<float> (centreX, centreY).getPointOnCircumference (radius, fluteAngle);
            g.drawLine ({ p1, p2 }, radius * 0.09f);
        }
    }

    // Flat cream top face.
    const float faceRadius = radius * 0.76f;
    juce::ColourGradient faceGradient (fenderCream.brighter (0.15f), centreX, centreY - faceRadius,
                                       fenderCream.darker (0.08f), centreX, centreY + faceRadius, false);
    g.setGradientFill (faceGradient);
    g.fillEllipse (centreX - faceRadius, centreY - faceRadius, faceRadius * 2.0f, faceRadius * 2.0f);

    g.setColour (fenderCreamDark.withAlpha (0.6f));
    g.drawEllipse (centreX - faceRadius, centreY - faceRadius, faceRadius * 2.0f, faceRadius * 2.0f, 1.0f);

    // Small chrome centre cap, matching the tiny metal disc set into the
    // middle of the reference knobs.
    const float capRadius = radius * 0.14f;
    juce::ColourGradient capGradient (juce::Colours::white, centreX - capRadius * 0.4f, centreY - capRadius * 0.4f,
                                       fenderChrome.darker (0.4f), centreX + capRadius * 0.6f, centreY + capRadius * 0.6f, true);
    g.setGradientFill (capGradient);
    g.fillEllipse (centreX - capRadius, centreY - capRadius, capRadius * 2.0f, capRadius * 2.0f);

    // Black radial pointer line -- the knob's only indicator, matching the
    // reference (no printed dial numbers on the real amp knobs either).
    juce::Path pointer;
    const float pointerInner = faceRadius * 0.35f;
    const float pointerOuter = faceRadius * 0.92f;
    pointer.addRectangle (-radius * 0.045f, -pointerOuter, radius * 0.09f, pointerOuter - pointerInner);
    pointer.applyTransform (juce::AffineTransform::rotation (angle).translated (centreX, centreY));
    g.setColour (fenderBlack);
    g.fillPath (pointer);
}
