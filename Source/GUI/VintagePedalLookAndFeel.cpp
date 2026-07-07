#include "VintagePedalLookAndFeel.h"
#include <random>

const juce::Colour VintagePedalLookAndFeel::cream       { 0xfff2ede1 };
const juce::Colour VintagePedalLookAndFeel::walnut      { 0xff49582f };
const juce::Colour VintagePedalLookAndFeel::chassis     { 0xff171d0f };
const juce::Colour VintagePedalLookAndFeel::amber       { 0xffbf9a2e };
const juce::Colour VintagePedalLookAndFeel::keyboardRed { 0xffb0201f };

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

void VintagePedalLookAndFeel::drawBrushedMetalStreaks (juce::Graphics& g, juce::Rectangle<float> bounds, int seed)
{
    std::minstd_rand rng ((unsigned) seed);
    std::uniform_real_distribution<float> yJitter (0.0f, bounds.getHeight());
    std::uniform_real_distribution<float> alphaJitter (0.03f, 0.1f);

    constexpr int numStreaks = 60;
    for (int i = 0; i < numStreaks; ++i)
    {
        const float lineY = bounds.getY() + yJitter (rng);
        const bool darker = (i % 2) == 0;
        g.setColour ((darker ? juce::Colours::black : juce::Colours::white).withAlpha (alphaJitter (rng)));
        g.drawLine (bounds.getX(), lineY, bounds.getRight(), lineY, 1.0f);
    }
}

void VintagePedalLookAndFeel::drawVinylTexture (juce::Graphics& g, juce::Rectangle<float> bounds)
{
    std::minstd_rand rng (17);
    std::uniform_real_distribution<float> xJitter (0.0f, bounds.getWidth());
    std::uniform_real_distribution<float> yJitter (0.0f, bounds.getHeight());
    std::uniform_real_distribution<float> alphaJitter (0.05f, 0.16f);
    std::uniform_real_distribution<float> sizeJitter (0.5f, 1.4f);

    // Dense small flecks (not lines) -- a matte, slightly bumpy covering
    // rather than a directional grain/brush pattern.
    const int numFlecks = (int) (bounds.getWidth() * bounds.getHeight() * 0.012f);
    for (int i = 0; i < numFlecks; ++i)
    {
        const float x = bounds.getX() + xJitter (rng);
        const float y = bounds.getY() + yJitter (rng);
        const float size = sizeJitter (rng);
        const bool darker = (i % 2) == 0;
        g.setColour ((darker ? juce::Colours::black : juce::Colours::white).withAlpha (alphaJitter (rng)));
        g.fillEllipse (x, y, size, size);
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

    juce::DropShadow (juce::Colours::black.withAlpha (0.5f), 9, { 0, 4 }).drawForPath (g, panelShape);

    {
        juce::Graphics::ScopedSaveState saveState (g);
        g.reduceClipRegion (panelShape);

        g.setColour (walnut);
        g.fillRect (bounds);

        drawWoodGrain (g, bounds);

        juce::ColourGradient sheen (walnut.brighter (0.28f), bounds.getTopLeft(),
                                    walnut.darker (0.25f), bounds.getBottomLeft(), false);
        sheen.addColour (0.4, walnut.withAlpha (0.0f));
        g.setGradientFill (sheen);
        g.fillRect (bounds);

        // A stronger diagonal highlight suggesting light hitting the
        // upper-left of the enclosure.
        juce::ColourGradient glare (juce::Colours::white.withAlpha (0.18f), bounds.getTopLeft(),
                                    juce::Colours::white.withAlpha (0.0f),
                                    bounds.getTopLeft().translated (bounds.getWidth() * 0.6f, bounds.getHeight() * 0.9f),
                                    true);
        g.setGradientFill (glare);
        g.fillRect (bounds);
    }

    g.setColour (chassis);
    g.drawRoundedRectangle (bounds.reduced (0.5f), cornerRadius, 1.6f);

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

void VintagePedalLookAndFeel::fillChromePanel (juce::Graphics& g, juce::Rectangle<float> bounds, float cornerRadius)
{
    juce::Path panelShape;
    panelShape.addRoundedRectangle (bounds, cornerRadius);

    juce::DropShadow (juce::Colours::black.withAlpha (0.4f), 6, { 0, 3 }).drawForPath (g, panelShape);

    {
        juce::Graphics::ScopedSaveState saveState (g);
        g.reduceClipRegion (panelShape);

        // Multi-band vertical gradient simulating a curved, polished-metal
        // surface catching a light source from above.
        juce::ColourGradient chrome (juce::Colour (0xfff5f5f8), bounds.getX(), bounds.getY(),
                                     juce::Colour (0xff55555c), bounds.getX(), bounds.getBottom(), false);
        chrome.addColour (0.16, juce::Colour (0xffffffff));
        chrome.addColour (0.34, juce::Colour (0xff9a9aa2));
        chrome.addColour (0.5, juce::Colour (0xffd2d2d8));
        chrome.addColour (0.72, juce::Colour (0xff6c6c74));
        chrome.addColour (0.86, juce::Colour (0xffbcbcc2));
        g.setGradientFill (chrome);
        g.fillRect (bounds);

        // Fine horizontal brushed-metal streaks.
        drawBrushedMetalStreaks (g, bounds, 13);

        // A soft diagonal specular highlight band, the hallmark of a
        // chrome/polished-metal reflection.
        juce::Path highlightBand;
        highlightBand.addRectangle (-bounds.getWidth() * 0.5f, -bounds.getHeight() * 2.0f,
                                    bounds.getWidth() * 0.22f, bounds.getHeight() * 4.0f);
        highlightBand.applyTransform (juce::AffineTransform::rotation (-0.5f)
                                          .translated (bounds.getCentreX() - bounds.getWidth() * 0.18f, bounds.getCentreY()));

        juce::ColourGradient highlightGradient (juce::Colours::white.withAlpha (0.0f),
                                                bounds.getX() + bounds.getWidth() * 0.15f, bounds.getY(),
                                                juce::Colours::white.withAlpha (0.0f),
                                                bounds.getX() + bounds.getWidth() * 0.55f, bounds.getY(), false);
        highlightGradient.addColour (0.5, juce::Colours::white.withAlpha (0.4f));
        g.setGradientFill (highlightGradient);
        g.fillPath (highlightBand);
    }

    g.setColour (chassis);
    g.drawRoundedRectangle (bounds.reduced (0.5f), cornerRadius, 1.2f);
}

juce::Rectangle<float> VintagePedalLookAndFeel::getMeterFaceBounds (juce::Rectangle<float> outerBounds)
{
    const float bezelInset = juce::jmin (outerBounds.getWidth(), outerBounds.getHeight()) * 0.14f;
    auto bezelBounds = outerBounds.reduced (bezelInset);
    const float faceInset = juce::jmin (bezelBounds.getWidth(), bezelBounds.getHeight()) * 0.1f;
    return bezelBounds.reduced (faceInset);
}

void VintagePedalLookAndFeel::fillMeterPanel (juce::Graphics& g, juce::Rectangle<float> bounds, float cornerRadius)
{
    juce::Path outerShape;
    outerShape.addRoundedRectangle (bounds, cornerRadius);
    juce::DropShadow (juce::Colours::black.withAlpha (0.45f), 8, { 0, 4 }).drawForPath (g, outerShape);

    // Black outer housing, like a classic analog meter's plastic case.
    {
        juce::Graphics::ScopedSaveState saveState (g);
        g.reduceClipRegion (outerShape);

        g.setColour (juce::Colour (0xff141414));
        g.fillRect (bounds);

        juce::ColourGradient sheen (juce::Colours::white.withAlpha (0.1f), bounds.getTopLeft(),
                                    juce::Colours::white.withAlpha (0.0f), bounds.getBottomLeft(), false);
        g.setGradientFill (sheen);
        g.fillRect (bounds);
    }

    g.setColour (juce::Colours::black);
    g.drawRoundedRectangle (bounds.reduced (0.5f), cornerRadius, 1.2f);

    const float bezelInset = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.14f;
    auto bezelBounds = bounds.reduced (bezelInset);
    const float bezelRadius = cornerRadius * 0.7f;

    // Chrome bezel ring between the black housing and the dial face.
    {
        juce::Path bezelShape;
        bezelShape.addRoundedRectangle (bezelBounds, bezelRadius);
        juce::Graphics::ScopedSaveState saveState (g);
        g.reduceClipRegion (bezelShape);

        juce::ColourGradient chrome (juce::Colour (0xffeaeaee), bezelBounds.getX(), bezelBounds.getY(),
                                     juce::Colour (0xff6a6a70), bezelBounds.getX(), bezelBounds.getBottom(), false);
        chrome.addColour (0.3, juce::Colour (0xffffffff));
        chrome.addColour (0.65, juce::Colour (0xff8c8c92));
        g.setGradientFill (chrome);
        g.fillRect (bezelBounds);
    }

    auto faceBounds = getMeterFaceBounds (bounds);
    const float faceRadius = bezelRadius * 0.6f;

    // Cream dial face with a faint vertical vignette.
    juce::ColourGradient faceGradient (cream.brighter (0.05f), faceBounds.getCentreX(), faceBounds.getY(),
                                       cream.darker (0.12f), faceBounds.getCentreX(), faceBounds.getBottom(), false);
    g.setGradientFill (faceGradient);
    g.fillRoundedRectangle (faceBounds, faceRadius);

    g.setColour (chassis.withAlpha (0.6f));
    g.drawRoundedRectangle (faceBounds, faceRadius, 1.0f);
}

void VintagePedalLookAndFeel::paintBodyBackground (juce::Graphics& g, juce::Rectangle<float> bounds, float purpleModeAmount)
{
    // Deep purple the enclosure fades toward when the hidden Lizard King
    // mode is engaged -- crossfaded in rather than swapped instantly, since
    // PluginEditor animates purpleModeAmount smoothly over the click.
    const auto secretBodyColour = juce::Colour (0xff2a0a3a);
    const auto bodyColour = walnut.darker (0.45f).interpolatedWith (secretBodyColour, juce::jlimit (0.0f, 1.0f, purpleModeAmount));

    g.setColour (bodyColour);
    g.fillRect (bounds);

    // Brushed-metal grain across the whole body, echoing an anodised-
    // aluminium enclosure (e.g. the Fender Mirror Image Delay's brushed
    // blue aluminium) rather than a flat painted colour.
    drawBrushedMetalStreaks (g, bounds, 29);

    // Soft radial "overhead light" sheen, as if the curved enclosure is
    // catching light from above -- brighter in the upper-centre, fading
    // back to the base body colour toward the edges. Boosted contrast vs.
    // the original for a more pronounced curved-metal read.
    juce::ColourGradient sheen (bodyColour.brighter (0.75f),
                                bounds.getCentreX(), bounds.getY() + bounds.getHeight() * 0.1f,
                                bodyColour.withAlpha (0.0f),
                                bounds.getCentreX(), bounds.getY() + bounds.getHeight() * 0.1f, true);
    sheen.point2 = sheen.point1.translated (bounds.getWidth() * 0.55f, 0.0f);
    g.setGradientFill (sheen);
    g.fillRect (bounds);

    // A diagonal specular streak, echoing the same shine used on the
    // panels/knobs, so the whole enclosure reads as one continuous curved
    // surface rather than a flat backdrop behind flat panels. Brighter than
    // the original for a stronger 3D highlight.
    juce::Path highlightBand;
    highlightBand.addRectangle (-bounds.getWidth() * 0.5f, -bounds.getHeight() * 2.0f,
                                bounds.getWidth() * 0.3f, bounds.getHeight() * 4.0f);
    highlightBand.applyTransform (juce::AffineTransform::rotation (-0.4f)
                                      .translated (bounds.getX() + bounds.getWidth() * 0.2f, bounds.getCentreY()));

    juce::ColourGradient highlightGradient (juce::Colours::white.withAlpha (0.0f),
                                            bounds.getX(), bounds.getY(),
                                            juce::Colours::white.withAlpha (0.0f),
                                            bounds.getX() + bounds.getWidth() * 0.4f, bounds.getY(), false);
    highlightGradient.addColour (0.5, juce::Colours::white.withAlpha (0.14f));
    g.setGradientFill (highlightGradient);
    g.fillPath (highlightBand);

    // Vignette: darken the corners for depth -- deepened vs. the original
    // for a stronger sense of a curved, lit-from-above enclosure.
    juce::ColourGradient vignette (juce::Colours::transparentBlack, bounds.getCentreX(), bounds.getCentreY(),
                                   juce::Colours::black.withAlpha (0.55f), bounds.getX(), bounds.getY(), true);
    g.setGradientFill (vignette);
    g.fillRect (bounds);

    // Bezel border around the whole enclosure with a subtle inner shadow
    // just beneath it -- reads as a raised trim lip catching the light,
    // reinforcing the enclosure's depth rather than a flat backdrop behind
    // the panels. Given the same brushed-metal treatment as the body itself
    // (a metallic top-to-bottom gradient plus a clipped strip of the same
    // brushed streaks) rather than a flat painted line, so the trim reads
    // as the same material as the body it's framing.
    constexpr float borderCornerRadius = 10.0f;
    constexpr float borderThickness = 2.0f;
    const auto borderBounds = bounds.reduced (3.0f);

    g.setColour (juce::Colours::black.withAlpha (0.45f));
    g.drawRoundedRectangle (borderBounds.reduced (2.0f), borderCornerRadius, 2.0f);

    juce::Path borderPath;
    borderPath.addRoundedRectangle (borderBounds, borderCornerRadius);
    juce::Path borderStrokeShape;
    juce::PathStrokeType (borderThickness).createStrokedPath (borderStrokeShape, borderPath);

    {
        juce::Graphics::ScopedSaveState saveState (g);
        g.reduceClipRegion (borderStrokeShape);

        juce::ColourGradient borderMetal (juce::Colours::white,
                                           borderBounds.getX(), borderBounds.getY(),
                                           juce::Colour (0xffb0b0b0),
                                           borderBounds.getX(), borderBounds.getBottom(), false);
        borderMetal.addColour (0.5, juce::Colours::white.withAlpha (0.9f));
        g.setGradientFill (borderMetal);
        g.fillRect (borderBounds.expanded (4.0f));

        drawBrushedMetalStreaks (g, borderBounds, 41);
    }
}

void VintagePedalLookAndFeel::paintKeyboardSurround (juce::Graphics& g, juce::Rectangle<float> bounds)
{
    constexpr float cornerRadius = 8.0f;

    juce::Path surroundShape;
    surroundShape.addRoundedRectangle (bounds, cornerRadius);
    juce::DropShadow (juce::Colours::black.withAlpha (0.5f), 8, { 0, 3 }).drawForPath (g, surroundShape);

    {
        juce::Graphics::ScopedSaveState saveState (g);
        g.reduceClipRegion (surroundShape);

        // A top-to-bottom gradient base, rather than a flat fill or the
        // wood-grain texture every other panel uses.
        juce::ColourGradient bodyGradient (keyboardRed.brighter (0.15f), bounds.getX(), bounds.getY(),
                                            keyboardRed.darker (0.3f), bounds.getX(), bounds.getBottom(), false);
        g.setGradientFill (bodyGradient);
        g.fillRect (bounds);

        // Fine speckled grain on top of the gradient -- a vinyl/tolex
        // covering's slightly bumpy, matte surface rather than the reface's
        // original smooth moulded-plastic read.
        drawVinylTexture (g, bounds);

        // Diagonal glare suggesting light hitting the upper-left, same
        // convention fillPanelWithGloss uses elsewhere.
        juce::ColourGradient glare (juce::Colours::white.withAlpha (0.22f), bounds.getTopLeft(),
                                    juce::Colours::white.withAlpha (0.0f),
                                    bounds.getTopLeft().translated (bounds.getWidth() * 0.6f, bounds.getHeight() * 0.9f),
                                    true);
        g.setGradientFill (glare);
        g.fillRect (bounds);
    }

    g.setColour (chassis);
    g.drawRoundedRectangle (bounds.reduced (0.5f), cornerRadius, 1.6f);
}
