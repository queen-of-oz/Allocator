#include "CrossoverEditorComponent.h"
#include "VintagePedalLookAndFeel.h"

CrossoverEditorComponent::CrossoverEditorComponent (juce::AudioProcessorValueTreeState& apvtsIn)
    : apvts (apvtsIn)
{
    numActiveBands = (int) std::round (apvts.getRawParameterValue (Params::numActiveBandsID)->load());

    for (int c = 0; c < Params::kMaxCrossovers; ++c)
        lastKnownFreqs[(size_t) c] = apvts.getRawParameterValue (Params::crossoverID (c, "freq"))->load();

    setTooltip ("Crossover");
    startTimerHz (15);
}

CrossoverEditorComponent::~CrossoverEditorComponent()
{
    stopTimer();
}

void CrossoverEditorComponent::timerCallback()
{
    // Only repaint when something actually changed (band count, or a
    // crossover frequency moved via automation/the parameter list below) --
    // this component's panel texture is nontrivial to redraw, so polling at
    // 15Hz unconditionally would burn CPU for no visible benefit while idle.
    if (draggingCrossoverIndex >= 0)
        return;

    bool changed = false;

    const int current = (int) std::round (apvts.getRawParameterValue (Params::numActiveBandsID)->load());
    if (current != numActiveBands)
    {
        numActiveBands = current;
        changed = true;
    }

    for (int c = 0; c < Params::kMaxCrossovers; ++c)
    {
        const float freq = apvts.getRawParameterValue (Params::crossoverID (c, "freq"))->load();
        if (std::abs (freq - lastKnownFreqs[(size_t) c]) > 0.01f)
        {
            lastKnownFreqs[(size_t) c] = freq;
            changed = true;
        }
    }

    if (changed)
        repaint();
}

float CrossoverEditorComponent::frequencyToX (float freq) const
{
    auto face = VintagePedalLookAndFeel::getMeterFaceBounds (getLocalBounds().toFloat());
    const float t = std::log (freq / minFreq) / std::log (maxFreq / minFreq);
    return face.getX() + t * face.getWidth();
}

float CrossoverEditorComponent::xToFrequency (float x) const
{
    auto face = VintagePedalLookAndFeel::getMeterFaceBounds (getLocalBounds().toFloat());
    const float t = face.getWidth() > 0.0f ? juce::jlimit (0.0f, 1.0f, (x - face.getX()) / face.getWidth()) : 0.0f;
    return minFreq * std::pow (maxFreq / minFreq, t);
}

int CrossoverEditorComponent::findMarkerNear (float x) const
{
    constexpr float pickRadius = 10.0f;

    for (int c = 0; c < numActiveBands - 1; ++c)
    {
        auto* param = apvts.getRawParameterValue (Params::crossoverID (c, "freq"));
        const float markerX = frequencyToX (param->load());
        if (std::abs (markerX - x) <= pickRadius)
            return c;
    }
    return -1;
}

void CrossoverEditorComponent::mouseDown (const juce::MouseEvent& e)
{
    draggingCrossoverIndex = findMarkerNear ((float) e.x);

    if (draggingCrossoverIndex >= 0)
        if (auto* param = apvts.getParameter (Params::crossoverID (draggingCrossoverIndex, "freq")))
            param->beginChangeGesture();
}

void CrossoverEditorComponent::mouseDrag (const juce::MouseEvent& e)
{
    if (draggingCrossoverIndex < 0)
        return;

    float freq = xToFrequency ((float) e.x);

    constexpr float minRatio = 1.05f;

    if (draggingCrossoverIndex > 0)
    {
        const float neighborFreq = apvts.getRawParameterValue (Params::crossoverID (draggingCrossoverIndex - 1, "freq"))->load();
        freq = juce::jmax (freq, neighborFreq * minRatio);
    }

    if (draggingCrossoverIndex < numActiveBands - 2)
    {
        const float neighborFreq = apvts.getRawParameterValue (Params::crossoverID (draggingCrossoverIndex + 1, "freq"))->load();
        freq = juce::jmin (freq, neighborFreq / minRatio);
    }

    freq = juce::jlimit (minFreq, maxFreq, freq);

    if (auto* param = apvts.getParameter (Params::crossoverID (draggingCrossoverIndex, "freq")))
        param->setValueNotifyingHost (param->convertTo0to1 (freq));

    repaint();
}

void CrossoverEditorComponent::mouseUp (const juce::MouseEvent&)
{
    if (draggingCrossoverIndex >= 0)
    {
        if (auto* param = apvts.getParameter (Params::crossoverID (draggingCrossoverIndex, "freq")))
            param->endChangeGesture();

        draggingCrossoverIndex = -1;
    }
}

void CrossoverEditorComponent::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();

    VintagePedalLookAndFeel::fillMeterPanel (g, bounds, 8.0f);

    auto face = VintagePedalLookAndFeel::getMeterFaceBounds (bounds);

    g.setFont (11.0f);
    for (float freq : { 100.0f, 1000.0f, 10000.0f })
    {
        const float x = frequencyToX (freq);
        g.setColour (VintagePedalLookAndFeel::chassis.withAlpha (0.5f));
        g.drawVerticalLine ((int) x, face.getY(), face.getBottom());

        // Dark tick labels on the cream dial face, like a classic meter.
        g.setColour (VintagePedalLookAndFeel::chassis);
        const juce::String text = freq >= 1000.0f ? juce::String (freq / 1000.0f, 0) + "k" : juce::String ((int) freq);
        g.drawText (text + "Hz", (int) x + 2, (int) face.getY() + 2, 60, 14, juce::Justification::left);
    }

    for (int c = 0; c < numActiveBands - 1; ++c)
    {
        auto* param = apvts.getRawParameterValue (Params::crossoverID (c, "freq"));
        const float x = frequencyToX (param->load());

        g.setColour (VintagePedalLookAndFeel::amber);
        g.drawVerticalLine ((int) x, face.getY(), face.getBottom());
        g.fillEllipse (x - 5.0f, face.getCentreY() - 5.0f, 10.0f, 10.0f);
    }
}
