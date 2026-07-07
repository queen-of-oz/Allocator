#include "OscilloscopeComponent.h"
#include "../PluginProcessor.h"

namespace
{
    // One distinct, dark-screen-legible colour per possible band slot.
    const juce::Colour bandColours[Params::kMaxBands] = {
        juce::Colour (0xffbf9a2e), // amber
        juce::Colour (0xfff2ede1), // cream
        juce::Colour (0xff5ec8d8), // cyan
        juce::Colour (0xffe0607a), // rose
        juce::Colour (0xff8fd15c), // lime
        juce::Colour (0xffb98cf2), // violet
        juce::Colour (0xfff2a35c), // orange
        juce::Colour (0xff6a93f2), // blue
    };
}

OscilloscopeComponent::OscilloscopeComponent (MultibandFuzzSplitterProcessor& processor)
    : processorRef (processor)
{
    for (auto& snap : snapshots)
        snap.fill (0.0f);

    setTooltip ("Scope");
    startTimerHz (30);
}

OscilloscopeComponent::~OscilloscopeComponent()
{
    stopTimer();
}

void OscilloscopeComponent::timerCallback()
{
    const int numActiveBands = (int) std::round (processorRef.apvts.getRawParameterValue (Params::numActiveBandsID)->load());
    const int bandsToRead = juce::jlimit (0, Params::kMaxBands, numActiveBands);

    for (int b = 0; b < bandsToRead; ++b)
        processorRef.copyScopeSnapshot (b, snapshots[(size_t) b]);

    repaint();
}

void OscilloscopeComponent::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();

    // Dark scope-screen housing with a faint graticule.
    g.setColour (juce::Colour (0xff0d100a));
    g.fillRoundedRectangle (bounds, 4.0f);

    g.setColour (juce::Colours::white.withAlpha (0.08f));
    for (int i = 1; i < 4; ++i)
    {
        const float x = bounds.getX() + bounds.getWidth() * (float) i / 4.0f;
        g.drawVerticalLine ((int) x, bounds.getY(), bounds.getBottom());
    }
    for (int i = 1; i < 3; ++i)
    {
        const float y = bounds.getY() + bounds.getHeight() * (float) i / 3.0f;
        g.drawHorizontalLine ((int) y, bounds.getX(), bounds.getRight());
    }

    const int numActiveBands = (int) std::round (processorRef.apvts.getRawParameterValue (Params::numActiveBandsID)->load());
    const int bandsToDraw = juce::jlimit (0, Params::kMaxBands, numActiveBands);

    for (int b = 0; b < bandsToDraw; ++b)
    {
        const auto& samples = snapshots[(size_t) b];

        juce::Path path;
        for (int i = 0; i < Params::kScopeBufferSize; ++i)
        {
            const float x = bounds.getX() + bounds.getWidth() * (float) i / (float) (Params::kScopeBufferSize - 1);
            const float sample = juce::jlimit (-1.0f, 1.0f, samples[(size_t) i]);
            const float y = bounds.getCentreY() - sample * (bounds.getHeight() * 0.45f);

            if (i == 0)
                path.startNewSubPath (x, y);
            else
                path.lineTo (x, y);
        }

        g.setColour (bandColours[(size_t) b]);
        g.strokePath (path, juce::PathStrokeType (1.2f));
    }

    g.setColour (juce::Colours::white.withAlpha (0.15f));
    g.drawRoundedRectangle (bounds.reduced (0.5f), 4.0f, 1.0f);
}
