#include "VintagePedalLookAndFeel.h"
#include <random>

const juce::Colour VintagePedalLookAndFeel::cream   { 0xfff2ede1 };
const juce::Colour VintagePedalLookAndFeel::walnut  { 0xff49582f };
const juce::Colour VintagePedalLookAndFeel::chassis { 0xff171d0f };
const juce::Colour VintagePedalLookAndFeel::amber   { 0xffbf9a2e };

VintagePedalLookAndFeel::VintagePedalLookAndFeel()
{
    setColour (juce::ResizableWindow::backgroundColourId, walnut.darker (0.45f));

    setColour (juce::Label::textColourId, cream);

    setColour (juce::TextButton::buttonColourId, walnut);
    setColour (juce::TextButton::buttonOnColourId, amber);
    setColour (juce::TextButton::textColourOffId, cream);
    setColour (juce::TextButton::textColourOnId, chassis);

    setColour (juce::ToggleButton::textColourId, cream);
    setColour (juce::ToggleButton::tickColourId, amber);
    setColour (juce::ToggleButton::tickDisabledColourId, walnut);

    setColour (juce::ComboBox::backgroundColourId, walnut);
    setColour (juce::ComboBox::textColourId, cream);
    setColour (juce::ComboBox::outlineColourId, chassis);
    setColour (juce::ComboBox::arrowColourId, amber);

    setColour (juce::Slider::textBoxTextColourId, cream);
    setColour (juce::Slider::textBoxBackgroundColourId, walnut);
    setColour (juce::Slider::textBoxOutlineColourId, chassis);
    setColour (juce::Slider::thumbColourId, amber);
    setColour (juce::Slider::trackColourId, chassis);

    setColour (juce::TextEditor::backgroundColourId, walnut);
    setColour (juce::TextEditor::textColourId, cream);
    setColour (juce::TextEditor::outlineColourId, chassis);

    setColour (juce::PopupMenu::backgroundColourId, walnut);
    setColour (juce::PopupMenu::textColourId, cream);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, amber);
    setColour (juce::PopupMenu::highlightedTextColourId, chassis);

    setColour (juce::ScrollBar::thumbColourId, amber);

    setColour (juce::DocumentWindow::backgroundColourId, walnut.darker (0.45f));
}

void VintagePedalLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                                 float sliderPosProportional, float rotaryStartAngle,
                                                 float rotaryEndAngle, juce::Slider&)
{
    auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height).reduced (4.0f);
    const float radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const float centreX = bounds.getCentreX();
    const float centreY = bounds.getCentreY();
    const float angle = rotaryStartAngle + sliderPosProportional * (rotaryEndAngle - rotaryStartAngle);

    // Drop shadow under the whole knob assembly.
    juce::Path knobOutline;
    knobOutline.addEllipse (centreX - radius, centreY - radius, radius * 2.0f, radius * 2.0f);
    juce::DropShadow (juce::Colours::black.withAlpha (0.55f), (int) (radius * 0.35f), { 0, (int) (radius * 0.18f) })
        .drawForPath (g, knobOutline);

    g.setColour (chassis);
    g.fillEllipse (centreX - radius, centreY - radius, radius * 2.0f, radius * 2.0f);

    // Metallic bevel ring between the chassis base and the knob cap, with
    // fine radial brush strokes for a machined-metal skirt.
    const float skirtRadius = radius * 0.94f;
    juce::ColourGradient skirtGradient (juce::Colours::white.withAlpha (0.35f), centreX - skirtRadius, centreY - skirtRadius,
                                        juce::Colours::black.withAlpha (0.5f), centreX + skirtRadius, centreY + skirtRadius, true);
    g.setGradientFill (skirtGradient);
    g.fillEllipse (centreX - skirtRadius, centreY - skirtRadius, skirtRadius * 2.0f, skirtRadius * 2.0f);

    {
        juce::Graphics::ScopedSaveState skirtClip (g);
        juce::Path skirtPath;
        skirtPath.addEllipse (centreX - skirtRadius, centreY - skirtRadius, skirtRadius * 2.0f, skirtRadius * 2.0f);
        g.reduceClipRegion (skirtPath);

        std::minstd_rand rng (1);
        std::uniform_real_distribution<float> brightnessJitter (0.0f, 0.12f);
        constexpr int numTicks = 32;
        for (int i = 0; i < numTicks; ++i)
        {
            const float tickAngle = (float) i / (float) numTicks * juce::MathConstants<float>::twoPi;
            g.setColour (juce::Colours::white.withAlpha (brightnessJitter (rng)));
            juce::Line<float> tick (juce::Point<float> (centreX, centreY).getPointOnCircumference (skirtRadius * 0.7f, tickAngle),
                                     juce::Point<float> (centreX, centreY).getPointOnCircumference (skirtRadius, tickAngle));
            g.drawLine (tick, 1.0f);
        }
    }

    // Tick marks around the travel arc, like a numbered knob skirt.
    constexpr int numDial = 11;
    for (int i = 0; i < numDial; ++i)
    {
        const float t = (float) i / (float) (numDial - 1);
        const float dialAngle = rotaryStartAngle + t * (rotaryEndAngle - rotaryStartAngle);
        const auto p1 = juce::Point<float> (centreX, centreY).getPointOnCircumference (radius * 0.98f, dialAngle);
        const auto p2 = juce::Point<float> (centreX, centreY).getPointOnCircumference (radius * 1.08f, dialAngle);
        g.setColour (cream.withAlpha (0.8f));
        g.drawLine ({ p1, p2 }, 1.3f);
    }

    // Domed knob cap: a radial gradient offset toward the upper-left "light
    // source" gives the flat ivory circle a glossy, rounded look, matching
    // a cream/white plastic knob cap.
    const float knobRadius = radius * 0.72f;
    const juce::Point<float> lightSource (centreX - knobRadius * 0.4f, centreY - knobRadius * 0.4f);

    juce::ColourGradient bodyGradient (cream.brighter (0.2f), lightSource,
                                       cream.darker (0.25f), { centreX + knobRadius * 0.6f, centreY + knobRadius * 0.6f },
                                       true);
    bodyGradient.addColour (0.55, cream);
    g.setGradientFill (bodyGradient);
    g.fillEllipse (centreX - knobRadius, centreY - knobRadius, knobRadius * 2.0f, knobRadius * 2.0f);

    // A small soft specular highlight -- the glare/reflection.
    const float glareRadius = knobRadius * 0.32f;
    const juce::Point<float> glareCentre (centreX - knobRadius * 0.38f, centreY - knobRadius * 0.42f);
    juce::ColourGradient glareGradient (juce::Colours::white.withAlpha (0.6f), glareCentre,
                                        juce::Colours::white.withAlpha (0.0f),
                                        glareCentre.translated (glareRadius, glareRadius), true);
    g.setGradientFill (glareGradient);
    g.fillEllipse (glareCentre.x - glareRadius, glareCentre.y - glareRadius, glareRadius * 2.0f, glareRadius * 2.0f);

    // A second, thinner streak of glare along the top edge of the cap.
    juce::Path rimGlare;
    rimGlare.addPieSegment (centreX - knobRadius, centreY - knobRadius, knobRadius * 2.0f, knobRadius * 2.0f,
                            juce::MathConstants<float>::pi * 1.15f, juce::MathConstants<float>::pi * 1.85f, 0.85f);
    g.setColour (juce::Colours::white.withAlpha (0.12f));
    g.fillPath (rimGlare);

    juce::Path pointer;
    const float pointerLength = knobRadius * 0.7f;
    const float pointerThickness = 3.0f;
    pointer.addRoundedRectangle (-pointerThickness * 0.5f, -knobRadius * 0.92f, pointerThickness, pointerLength, pointerThickness * 0.5f);
    pointer.applyTransform (juce::AffineTransform::rotation (angle).translated (centreX, centreY));

    g.setColour (chassis);
    g.fillPath (pointer);

    const auto dotCentre = juce::Point<float> (centreX, centreY).getPointOnCircumference (knobRadius * 0.62f, angle);
    g.setColour (cream);
    g.fillEllipse (dotCentre.x - 2.0f, dotCentre.y - 2.0f, 4.0f, 4.0f);
}

void VintagePedalLookAndFeel::drawWoodGrain (juce::Graphics& g, juce::Rectangle<float> bounds)
{
    std::minstd_rand rng (7);
    std::uniform_real_distribution<float> yJitter (0.0f, bounds.getHeight());
    std::uniform_real_distribution<float> alphaJitter (0.03f, 0.09f);
    std::uniform_real_distribution<float> bowJitter (-6.0f, 6.0f);

    constexpr int numGrainLines = 46;
    for (int i = 0; i < numGrainLines; ++i)
    {
        const float lineY = bounds.getY() + yJitter (rng);
        const bool darker = (i % 2) == 0;
        g.setColour ((darker ? juce::Colours::black : juce::Colours::white).withAlpha (alphaJitter (rng)));

        juce::Path grainLine;
        grainLine.startNewSubPath (bounds.getX(), lineY);
        grainLine.quadraticTo (bounds.getCentreX(), lineY + bowJitter (rng),
                                bounds.getRight(), lineY + bowJitter (rng) * 0.5f);
        g.strokePath (grainLine, juce::PathStrokeType (1.0f));
    }
}

void VintagePedalLookAndFeel::drawScrew (juce::Graphics& g, juce::Point<float> centre, float radius)
{
    juce::ColourGradient screwGradient (juce::Colour (0xffcac2b4), centre.x - radius, centre.y - radius,
                                        juce::Colour (0xff4a4238), centre.x + radius, centre.y + radius, true);
    g.setGradientFill (screwGradient);
    g.fillEllipse (centre.x - radius, centre.y - radius, radius * 2.0f, radius * 2.0f);

    g.setColour (juce::Colour (0xff2a251e));
    g.drawLine (centre.x - radius * 0.6f, centre.y - radius * 0.2f, centre.x + radius * 0.6f, centre.y + radius * 0.2f, 1.0f);
}

void VintagePedalLookAndFeel::fillPanelWithGloss (juce::Graphics& g, juce::Rectangle<float> bounds, float cornerRadius)
{
    juce::Path panelShape;
    panelShape.addRoundedRectangle (bounds, cornerRadius);

    juce::DropShadow (juce::Colours::black.withAlpha (0.35f), 6, { 0, 3 }).drawForPath (g, panelShape);

    {
        juce::Graphics::ScopedSaveState saveState (g);
        g.reduceClipRegion (panelShape);

        g.setColour (walnut);
        g.fillRect (bounds);

        drawWoodGrain (g, bounds);

        juce::ColourGradient sheen (walnut.brighter (0.18f), bounds.getTopLeft(),
                                    walnut.darker (0.15f), bounds.getBottomLeft(), false);
        sheen.addColour (0.4, walnut.withAlpha (0.0f));
        g.setGradientFill (sheen);
        g.fillRect (bounds);

        // A faint diagonal highlight suggesting light hitting the
        // upper-left of the enclosure.
        juce::ColourGradient glare (juce::Colours::white.withAlpha (0.10f), bounds.getTopLeft(),
                                    juce::Colours::white.withAlpha (0.0f),
                                    bounds.getTopLeft().translated (bounds.getWidth() * 0.6f, bounds.getHeight() * 0.9f),
                                    true);
        g.setGradientFill (glare);
        g.fillRect (bounds);
    }

    g.setColour (chassis);
    g.drawRoundedRectangle (bounds.reduced (0.5f), cornerRadius, 1.2f);

    if (bounds.getWidth() > 60.0f && bounds.getHeight() > 40.0f)
    {
        const float inset = juce::jmin (10.0f, bounds.getWidth() * 0.08f, bounds.getHeight() * 0.12f);
        const float screwRadius = 3.0f;

        drawScrew (g, bounds.getTopLeft().translated (inset, inset), screwRadius);
        drawScrew (g, bounds.getTopRight().translated (-inset, inset), screwRadius);
        drawScrew (g, bounds.getBottomLeft().translated (inset, -inset), screwRadius);
        drawScrew (g, bounds.getBottomRight().translated (-inset, -inset), screwRadius);
    }
}
