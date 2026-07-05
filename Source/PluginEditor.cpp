#include "PluginEditor.h"

namespace
{
    constexpr int stripWidth = 160;
}

MultibandFuzzSplitterEditor::MultibandFuzzSplitterEditor (MultibandFuzzSplitterProcessor& p)
    : AudioProcessorEditor (&p), processorRef (p),
      presetBar (p), macroControls (p), crossoverEditor (p.apvts)
{
    setLookAndFeel (&lookAndFeel);

    addAndMakeVisible (logo);
    addAndMakeVisible (presetBar);
    addAndMakeVisible (macroControls);
    addAndMakeVisible (crossoverEditor);

    for (int b = 0; b < Params::kMaxBands; ++b)
    {
        bandStrips[(size_t) b] = std::make_unique<BandStripComponent> (processorRef, b);
        bandStripContainer.addAndMakeVisible (*bandStrips[(size_t) b]);
    }

    bandStripViewport.setViewedComponent (&bandStripContainer, false);
    bandStripViewport.setScrollBarsShown (false, true);
    addAndMakeVisible (bandStripViewport);

    watermarkLabel.setText ("Ozma", juce::dontSendNotification);
    watermarkLabel.setJustificationType (juce::Justification::centredRight);
    watermarkLabel.setFont (juce::Font (juce::FontOptions (13.0f, juce::Font::italic)));
    watermarkLabel.setColour (juce::Label::textColourId, VintagePedalLookAndFeel::cream.withAlpha (0.35f));
    watermarkLabel.setInterceptsMouseClicks (false, false);
    addAndMakeVisible (watermarkLabel);

    addAndMakeVisible (helpKey);

    setSize (900, 915);
    startTimerHz (10);
    timerCallback(); // establish initial band visibility before first paint
}

MultibandFuzzSplitterEditor::~MultibandFuzzSplitterEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void MultibandFuzzSplitterEditor::timerCallback()
{
    const int current = (int) std::round (processorRef.apvts.getRawParameterValue (Params::numActiveBandsID)->load());
    if (current != numActiveBands)
    {
        numActiveBands = current;
        layoutBandStrips();
    }
}

void MultibandFuzzSplitterEditor::layoutBandStrips()
{
    for (int b = 0; b < Params::kMaxBands; ++b)
        bandStrips[(size_t) b]->setVisible (b < numActiveBands);

    const int totalStripsWidth = numActiveBands * stripWidth;
    const int containerWidth = juce::jmax (bandStripViewport.getWidth(), totalStripsWidth);
    bandStripContainer.setSize (containerWidth, bandStripViewport.getMaximumVisibleHeight());

    // Centre the strips when there's more room than they need; once there
    // are enough bands to fill (or overflow into scrolling) the viewport,
    // this has no effect since totalStripsWidth >= containerWidth.
    auto area = bandStripContainer.getLocalBounds();
    if (totalStripsWidth < containerWidth)
        area.removeFromLeft ((containerWidth - totalStripsWidth) / 2);

    for (int b = 0; b < numActiveBands; ++b)
        bandStrips[(size_t) b]->setBounds (area.removeFromLeft (stripWidth).reduced (4));
}

void MultibandFuzzSplitterEditor::paint (juce::Graphics& g)
{
    VintagePedalLookAndFeel::paintBodyBackground (g, getLocalBounds().toFloat());
}

void MultibandFuzzSplitterEditor::resized()
{
    auto area = getLocalBounds().reduced (10);

    logo.setBounds (area.removeFromTop (160));
    area.removeFromTop (8);

    presetBar.setBounds (area.removeFromTop (32));
    area.removeFromTop (8);

    macroControls.setBounds (area.removeFromTop (165));
    area.removeFromTop (8);

    crossoverEditor.setBounds (area.removeFromTop (70));
    area.removeFromTop (8);

    bandStripViewport.setBounds (area);
    layoutBandStrips();

    // Floats over the bottom-right corner of the whole editor, on top of
    // whatever's beneath it (band strips or empty background).
    watermarkLabel.setBounds (getLocalBounds().removeFromBottom (20).removeFromRight (84).reduced (4, 2));

    // Floats over the bottom-left corner, mirroring the watermark's corner
    // placement on the right.
    helpKey.setBounds (getLocalBounds().removeFromBottom (28).removeFromLeft (28).reduced (2));
}
