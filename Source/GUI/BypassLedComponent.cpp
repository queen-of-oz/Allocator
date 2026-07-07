#include "BypassLedComponent.h"
#include "VintagePedalLookAndFeel.h"
#include "../Parameters/Params.h"

BypassLedComponent::BypassLedComponent (juce::AudioProcessorValueTreeState& apvtsIn)
    : apvts (apvtsIn)
{
    engaged = apvts.getRawParameterValue (Params::mainBypassID)->load() <= 0.5f;
    setTooltip ("Bypass");
    startTimerHz (15);
}

BypassLedComponent::~BypassLedComponent()
{
    stopTimer();
}

void BypassLedComponent::timerCallback()
{
    const bool nowEngaged = apvts.getRawParameterValue (Params::mainBypassID)->load() <= 0.5f;
    if (nowEngaged != engaged)
    {
        engaged = nowEngaged;
        repaint();
    }
}

void BypassLedComponent::mouseUp (const juce::MouseEvent& e)
{
    if (e.mouseWasDraggedSinceMouseDown())
        return;

    if (auto* param = apvts.getParameter (Params::mainBypassID))
    {
        const bool shouldBypass = engaged;
        param->beginChangeGesture();
        param->setValueNotifyingHost (shouldBypass ? 1.0f : 0.0f);
        param->endChangeGesture();
    }

    engaged = ! engaged;
    repaint();
}

void BypassLedComponent::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();
    const float radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const auto centre = bounds.getCentre();

    // Metal bezel the LED lens sits in.
    g.setColour (VintagePedalLookAndFeel::chassis);
    g.fillEllipse (centre.x - radius, centre.y - radius, radius * 2.0f, radius * 2.0f);

    const float lensRadius = radius * 0.68f;

    if (engaged)
    {
        // Soft outer glow/bloom.
        juce::ColourGradient glow (juce::Colours::red.withAlpha (0.5f), centre,
                                   juce::Colours::red.withAlpha (0.0f), centre.translated (radius * 1.7f, 0.0f), true);
        g.setGradientFill (glow);
        g.fillEllipse (centre.x - radius * 1.7f, centre.y - radius * 1.7f, radius * 3.4f, radius * 3.4f);

        juce::ColourGradient lens (juce::Colour (0xffff6a55), centre.translated (-lensRadius * 0.3f, -lensRadius * 0.3f),
                                   juce::Colour (0xff8c1104), centre.translated (lensRadius * 0.5f, lensRadius * 0.5f), true);
        g.setGradientFill (lens);
        g.fillEllipse (centre.x - lensRadius, centre.y - lensRadius, lensRadius * 2.0f, lensRadius * 2.0f);

        g.setColour (juce::Colours::white.withAlpha (0.5f));
        const float highlightRadius = lensRadius * 0.35f;
        g.fillEllipse (centre.x - lensRadius * 0.4f - highlightRadius * 0.5f,
                       centre.y - lensRadius * 0.55f - highlightRadius * 0.5f,
                       highlightRadius, highlightRadius);
    }
    else
    {
        juce::ColourGradient lens (juce::Colour (0xff5a2b26), centre.translated (-lensRadius * 0.3f, -lensRadius * 0.3f),
                                   juce::Colour (0xff2a1210), centre.translated (lensRadius * 0.5f, lensRadius * 0.5f), true);
        g.setGradientFill (lens);
        g.fillEllipse (centre.x - lensRadius, centre.y - lensRadius, lensRadius * 2.0f, lensRadius * 2.0f);
    }

    g.setColour (VintagePedalLookAndFeel::chassis.brighter (0.25f));
    g.drawEllipse (centre.x - lensRadius, centre.y - lensRadius, lensRadius * 2.0f, lensRadius * 2.0f, 1.2f);
}
