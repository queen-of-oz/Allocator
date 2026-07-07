#include "InputMeterComponent.h"
#include "VintagePedalLookAndFeel.h"
#include "../PluginProcessor.h"

namespace
{
    float levelToFraction (float linearAmplitude)
    {
        const float db = juce::Decibels::gainToDecibels (linearAmplitude, -60.0f);
        return juce::jlimit (0.0f, 1.0f, (db + 40.0f) / 40.0f); // -40dB..0dB -> 0..1
    }
}

InputMeterComponent::InputMeterComponent (MultibandFuzzSplitterProcessor& processor)
    : processorRef (processor)
{
    setTooltip ("VU");
    startTimerHz (20);
}

InputMeterComponent::~InputMeterComponent()
{
    stopTimer();
}

void InputMeterComponent::timerCallback()
{
    float peakL = 0.0f, peakR = 0.0f, rmsL = 0.0f, rmsR = 0.0f;
    bool clippedNow = false;
    processorRef.getInputMeterLevels (peakL, peakR, rmsL, rmsR, clippedNow);

    // Same fast-attack/slow-release ballistics as OutputMeterComponent.
    constexpr float decay = 0.75f;
    displayedPeakL = peakL > displayedPeakL ? peakL : displayedPeakL * decay;
    displayedPeakR = peakR > displayedPeakR ? peakR : displayedPeakR * decay;
    displayedRmsL  = rmsL  > displayedRmsL  ? rmsL  : displayedRmsL  * decay;
    displayedRmsR  = rmsR  > displayedRmsR  ? rmsR  : displayedRmsR  * decay;

    clipped = clippedNow;
    repaint();
}

void InputMeterComponent::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();

    auto labelArea = bounds.removeFromTop (12.0f);
    g.setFont (juce::Font (juce::FontOptions (10.0f, juce::Font::bold)));
    g.setColour (clipped ? juce::Colours::red : juce::Colours::deepskyblue);
    g.drawText (juce::String ("VU") + (clipped ? " (clip)" : ""),
                labelArea.toNearestInt(), juce::Justification::centred);

    bounds.removeFromTop (2.0f);

    auto drawBar = [&] (juce::Rectangle<float> barBounds, float peak, float rms)
    {
        g.setColour (VintagePedalLookAndFeel::chassis.darker (0.3f));
        g.fillRoundedRectangle (barBounds, 2.0f);

        const float rmsFraction = levelToFraction (rms);
        const float peakFraction = levelToFraction (peak);

        if (rmsFraction > 0.01f)
        {
            // Cool blue/cyan scheme -- reads as a distinct pair alongside
            // the output meter's warm green/yellow/red gradient.
            juce::ColourGradient fillGradient (juce::Colours::blue, barBounds.getX(), 0.0f,
                                                juce::Colours::white, barBounds.getRight(), 0.0f, false);
            fillGradient.addColour (0.6, juce::Colours::cyan);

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

    auto barL = bounds.removeFromTop (9.0f);
    bounds.removeFromTop (2.0f);
    auto barR = bounds.removeFromTop (9.0f);

    drawBar (barL, displayedPeakL, displayedRmsL);
    drawBar (barR, displayedPeakR, displayedRmsR);
}
