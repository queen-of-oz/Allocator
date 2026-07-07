#include "FlatSwitchComponent.h"
#include "VintagePedalLookAndFeel.h"

void FlatSwitchComponent::setOn (bool shouldBeOn)
{
    if (on != shouldBeOn)
    {
        on = shouldBeOn;
        repaint();
    }
}

void FlatSwitchComponent::mouseUp (const juce::MouseEvent& e)
{
    if (e.mouseWasDraggedSinceMouseDown())
        return;

    if (onClick)
        onClick();
}

void FlatSwitchComponent::setPaddleColour (juce::Colour newColour)
{
    if (paddleColour != newColour)
    {
        paddleColour = newColour;
        repaint();
    }
}

void FlatSwitchComponent::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();
    constexpr float cornerRadius = 3.0f;

    // Recessed slot cut into the chassis, matching the metal-bezel
    // convention used elsewhere (e.g. NoiseGateToggleComponent's track).
    juce::DropShadow (juce::Colours::black.withAlpha (0.4f), 3, { 0, 1 }).drawForRectangle (g, bounds.getSmallestIntegerContainer());
    g.setColour (VintagePedalLookAndFeel::chassis);
    g.fillRoundedRectangle (bounds, cornerRadius);
    g.setColour (juce::Colours::black.withAlpha (0.5f));
    g.drawRoundedRectangle (bounds.reduced (0.5f), cornerRadius, 1.2f);

    // Flat paddle, positioned near the top of the slot when engaged, near
    // the bottom when not -- a real vintage flip/slide switch's travel.
    const float paddleWidth = bounds.getWidth() - 6.0f;
    const float paddleHeight = bounds.getHeight() * 0.46f;
    const float paddleX = bounds.getX() + 3.0f;
    const float paddleY = on ? bounds.getY() + 3.0f : bounds.getBottom() - paddleHeight - 3.0f;
    const juce::Rectangle<float> paddleBounds (paddleX, paddleY, paddleWidth, paddleHeight);

    const juce::Colour paddleTop = on ? paddleColour.brighter (0.15f)
                                      : paddleColour.darker (0.1f);
    juce::ColourGradient paddleGradient (paddleTop,
                                         paddleBounds.getX(), paddleBounds.getY(),
                                         paddleColour.darker (on ? 0.05f : 0.35f),
                                         paddleBounds.getX(), paddleBounds.getBottom(), false);
    g.setGradientFill (paddleGradient);
    g.fillRoundedRectangle (paddleBounds, cornerRadius * 0.7f);

    g.setColour (juce::Colours::black.withAlpha (0.35f));
    g.drawRoundedRectangle (paddleBounds.reduced (0.5f), cornerRadius * 0.7f, 1.0f);

    // A thin bright highlight along the paddle's top edge when engaged,
    // reinforcing which position is active without relying on colour alone.
    if (on)
    {
        g.setColour (juce::Colours::white.withAlpha (0.5f));
        g.drawLine (paddleBounds.getX() + 2.0f, paddleBounds.getY() + 1.5f,
                    paddleBounds.getRight() - 2.0f, paddleBounds.getY() + 1.5f, 1.2f);
    }
}
