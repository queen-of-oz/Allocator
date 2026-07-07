#include "NoiseGateToggleComponent.h"
#include "VintagePedalLookAndFeel.h"
#include "../Parameters/Params.h"

NoiseGateToggleComponent::NoiseGateToggleComponent (juce::AudioProcessorValueTreeState& apvtsIn)
    : apvts (apvtsIn)
{
    enabled = apvts.getRawParameterValue (Params::noiseGateEnabledID)->load() > 0.5f;
    setTooltip ("Noise Gate (-10dB)");
    startTimerHz (15);
}

NoiseGateToggleComponent::~NoiseGateToggleComponent()
{
    stopTimer();
}

void NoiseGateToggleComponent::timerCallback()
{
    const bool nowEnabled = apvts.getRawParameterValue (Params::noiseGateEnabledID)->load() > 0.5f;
    if (nowEnabled != enabled)
    {
        enabled = nowEnabled;
        repaint();
    }
}

void NoiseGateToggleComponent::mouseUp (const juce::MouseEvent& e)
{
    if (e.mouseWasDraggedSinceMouseDown())
        return;

    if (auto* param = apvts.getParameter (Params::noiseGateEnabledID))
    {
        const bool shouldEnable = ! enabled;
        param->beginChangeGesture();
        param->setValueNotifyingHost (shouldEnable ? 1.0f : 0.0f);
        param->endChangeGesture();
    }

    enabled = ! enabled;
    repaint();
}

void NoiseGateToggleComponent::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();
    const float trackHeight = bounds.getHeight();
    const float cornerRadius = trackHeight * 0.5f;

    // Recessed track, matching the metal-bezel look used elsewhere (e.g.
    // BypassLedComponent's LED housing).
    g.setColour (VintagePedalLookAndFeel::chassis);
    g.fillRoundedRectangle (bounds, cornerRadius);
    g.setColour (juce::Colours::black.withAlpha (0.4f));
    g.drawRoundedRectangle (bounds.reduced (0.5f), cornerRadius, 1.2f);

    const float thumbDiameter = trackHeight - 4.0f;
    const float thumbX = enabled ? bounds.getRight() - thumbDiameter - 2.0f : bounds.getX() + 2.0f;
    const float thumbY = bounds.getY() + 2.0f;

    if (enabled)
    {
        juce::ColourGradient thumbGradient (VintagePedalLookAndFeel::amber.brighter (0.3f), thumbX, thumbY,
                                             VintagePedalLookAndFeel::amber.darker (0.3f), thumbX, thumbY + thumbDiameter,
                                             false);
        g.setGradientFill (thumbGradient);
    }
    else
    {
        juce::ColourGradient thumbGradient (juce::Colours::grey.darker (0.1f), thumbX, thumbY,
                                             juce::Colours::grey.darker (0.6f), thumbX, thumbY + thumbDiameter, false);
        g.setGradientFill (thumbGradient);
    }

    g.fillEllipse (thumbX, thumbY, thumbDiameter, thumbDiameter);
    g.setColour (juce::Colours::black.withAlpha (0.3f));
    g.drawEllipse (thumbX, thumbY, thumbDiameter, thumbDiameter, 1.0f);
}
