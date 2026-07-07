#include "OutputMeterComponent.h"
#include "VintagePedalLookAndFeel.h"
#include "../Parameters/Params.h"
#include "../PluginProcessor.h"

namespace
{
    float levelToFraction (float linearAmplitude)
    {
        const float db = juce::Decibels::gainToDecibels (linearAmplitude, -60.0f);
        return juce::jlimit (0.0f, 1.0f, (db + 40.0f) / 40.0f); // -40dB..0dB -> 0..1
    }
}

OutputMeterComponent::OutputMeterComponent (MultibandFuzzSplitterProcessor& processor)
    : processorRef (processor)
{
    limiterEnabled = processorRef.apvts.getRawParameterValue (Params::outputLimiterEnabledID)->load() > 0.5f;
    setTooltip ("Limiter");
    startTimerHz (20);
}

OutputMeterComponent::~OutputMeterComponent()
{
    stopTimer();
}

void OutputMeterComponent::timerCallback()
{
    float peakL = 0.0f, peakR = 0.0f, rmsL = 0.0f, rmsR = 0.0f;
    bool clippedNow = false;
    processorRef.getOutputMeterLevels (peakL, peakR, rmsL, rmsR, clippedNow);

    // Fast attack (jump straight to a new, higher level), slow release (decay
    // gradually) -- standard VU-style ballistics so the meter is readable
    // rather than flickering every frame.
    constexpr float decay = 0.75f;
    displayedPeakL = peakL > displayedPeakL ? peakL : displayedPeakL * decay;
    displayedPeakR = peakR > displayedPeakR ? peakR : displayedPeakR * decay;
    displayedRmsL  = rmsL  > displayedRmsL  ? rmsL  : displayedRmsL  * decay;
    displayedRmsR  = rmsR  > displayedRmsR  ? rmsR  : displayedRmsR  * decay;

    clipped = clippedNow;
    limiterEnabled = processorRef.apvts.getRawParameterValue (Params::outputLimiterEnabledID)->load() > 0.5f;

    repaint();
}

void OutputMeterComponent::mouseUp (const juce::MouseEvent& e)
{
    if (e.mouseWasDraggedSinceMouseDown())
        return;

    if (auto* param = processorRef.apvts.getParameter (Params::outputLimiterEnabledID))
    {
        const bool newValue = ! limiterEnabled;
        param->beginChangeGesture();
        param->setValueNotifyingHost (newValue ? 1.0f : 0.0f);
        param->endChangeGesture();
    }

    limiterEnabled = ! limiterEnabled;
    repaint();
}

void OutputMeterComponent::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();

    auto labelArea = bounds.removeFromTop (14.0f);
    g.setFont (juce::Font (juce::FontOptions (11.0f, juce::Font::bold)));
    g.setColour (clipped ? juce::Colours::red
                          : (limiterEnabled ? VintagePedalLookAndFeel::amber
                                            : VintagePedalLookAndFeel::chassis.brighter (0.4f)));
    g.drawText (juce::String ("Limiter") + (clipped ? " (clip)" : ""),
                labelArea.toNearestInt(), juce::Justification::centred);

    bounds.removeFromTop (3.0f);

    auto drawBar = [&] (juce::Rectangle<float> barBounds, float peak, float rms)
    {
        g.setColour (VintagePedalLookAndFeel::chassis.darker (0.3f));
        g.fillRoundedRectangle (barBounds, 2.0f);

        const float rmsFraction = levelToFraction (rms);
        const float peakFraction = levelToFraction (peak);

        if (rmsFraction > 0.01f)
        {
            juce::ColourGradient fillGradient (juce::Colours::limegreen, barBounds.getX(), 0.0f,
                                                juce::Colours::red, barBounds.getRight(), 0.0f, false);
            fillGradient.addColour (0.7, juce::Colours::yellow);

            g.setGradientFill (fillGradient);
            g.fillRoundedRectangle (barBounds.withWidth (barBounds.getWidth() * rmsFraction), 2.0f);
        }

        if (peakFraction > 0.02f)
        {
            const float x = barBounds.getX() + barBounds.getWidth() * peakFraction;
            g.setColour (juce::Colours::white.withAlpha (0.85f));
            g.drawVerticalLine ((int) x, barBounds.getY(), barBounds.getBottom());
        }
    };

    auto barL = bounds.removeFromTop (12.0f);
    bounds.removeFromTop (3.0f);
    auto barR = bounds.removeFromTop (12.0f);

    drawBar (barL, displayedPeakL, displayedRmsL);
    drawBar (barR, displayedPeakR, displayedRmsR);
}
