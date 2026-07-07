#include "MacroControlsComponent.h"
#include "VintagePedalLookAndFeel.h"
#include "../PluginProcessor.h"

namespace
{
    void setupLabeledControl (juce::Component& parent, juce::Label& label, juce::Slider& slider, const juce::String& text)
    {
        label.setText (text, juce::dontSendNotification);
        label.setJustificationType (juce::Justification::centred);
        parent.addAndMakeVisible (label);
        parent.addAndMakeVisible (slider);
    }
}

MacroControlsComponent::MacroControlsComponent (MultibandFuzzSplitterProcessor& processor)
    : outputMeter (processor),
      inputMeter (processor),
      oscilloscope (processor),
      bypassLed (processor.apvts),
      noiseGateToggle (processor.apvts),
      numBandsAttachment (processor.apvts, Params::numActiveBandsID, numBands.slider),
      inputGainAttachment (processor.apvts, Params::inputGainID, inputGain.slider),
      outputGainAttachment (processor.apvts, Params::outputGainID, outputGain.slider),
      dryWetAttachment (processor.apvts, Params::dryWetGlobalID, dryWet.slider),
      oversamplingAttachment (processor.apvts, Params::oversamplingFactorID, oversamplingCombo)
{
    numBands.slider.setSliderStyle (juce::Slider::IncDecButtons);
    numBands.slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 60, 20);
    numBands.slider.setTooltip ("Bands");
    setupLabeledControl (*this, numBands.label, numBands.slider, "Bands");

    inputGain.slider.setTooltip ("Input");
    setupLabeledControl (*this, inputGain.label, inputGain.slider, "Input");

    outputGain.slider.setTooltip ("Output");
    setupLabeledControl (*this, outputGain.label, outputGain.slider, "Output");
    addAndMakeVisible (outputMeter);
    addAndMakeVisible (inputMeter);

    dryWet.slider.setTooltip ("Dry/Wet");
    setupLabeledControl (*this, dryWet.label, dryWet.slider, "Dry/Wet");

    oversamplingLabel.setText ("Oversampling", juce::dontSendNotification);
    oversamplingLabel.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (oversamplingLabel);

    oversamplingCombo.addItemList (Params::oversamplingChoices, 1);
    oversamplingCombo.setTooltip ("Oversampling");
    addAndMakeVisible (oversamplingCombo);
    addAndMakeVisible (oscilloscope);

    bypassLabel.setText ("Bypass", juce::dontSendNotification);
    bypassLabel.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (bypassLabel);
    addAndMakeVisible (bypassLed);

    noiseGateLabel.setText ("Noise Gate", juce::dontSendNotification);
    noiseGateLabel.setJustificationType (juce::Justification::centred);
    noiseGateLabel.setFont (juce::Font (juce::FontOptions (11.0f)));
    noiseGateLabel.setColour (juce::Label::textColourId, VintagePedalLookAndFeel::cream.withAlpha (0.45f));
    addAndMakeVisible (noiseGateLabel);
    addAndMakeVisible (noiseGateToggle);
}

void MacroControlsComponent::paint (juce::Graphics& g)
{
    VintagePedalLookAndFeel::fillPanelWithGloss (g, getLocalBounds().toFloat(), 8.0f);
}

void MacroControlsComponent::resized()
{
    auto area = getLocalBounds().reduced (8, 4);
    const int columnWidth = area.getWidth() / 6;

    auto layoutColumn = [&] (juce::Rectangle<int> column, juce::Label& label, juce::Component& control, int controlHeight)
    {
        label.setBounds (column.removeFromTop (18));
        control.setBounds (column.withSizeKeepingCentre (column.getWidth(), controlHeight));
    };

    auto numBandsColumn = area.removeFromLeft (columnWidth);
    numBandsColumn.removeFromLeft (8); // nudges Bands/Limiter/VU slightly right within their column
    numBands.label.setBounds (numBandsColumn.removeFromTop (18));
    numBands.slider.setBounds (numBandsColumn.removeFromTop (40));
    numBandsColumn.removeFromTop (14);

    // outputMeter's own content is a fixed ~44px (label + 2 bars); giving it
    // only that much (rather than the whole rest of the column, as before)
    // leaves the remaining space for a second meter beneath it.
    outputMeter.setBounds (numBandsColumn.removeFromTop (44).reduced (6, 0));
    numBandsColumn.removeFromTop (4);
    inputMeter.setBounds (numBandsColumn.reduced (6, 0));

    layoutColumn (area.removeFromLeft (columnWidth), inputGain.label, inputGain.slider, 80);
    layoutColumn (area.removeFromLeft (columnWidth), outputGain.label, outputGain.slider, 80);
    layoutColumn (area.removeFromLeft (columnWidth), dryWet.label, dryWet.slider, 80);

    auto oversamplingColumn = area.removeFromLeft (columnWidth);
    oversamplingLabel.setBounds (oversamplingColumn.removeFromTop (18));
    oversamplingCombo.setBounds (oversamplingColumn.removeFromTop (24).reduced (4, 0));
    oversamplingColumn.removeFromTop (6);
    oscilloscope.setBounds (oversamplingColumn.reduced (2, 0));

    auto bypassColumn = area;
    bypassLabel.setBounds (bypassColumn.removeFromTop (18));

    // Bypass keeps the same vertically-centred position every other macro
    // column's control has (matching Input/Output/Dry-Wet) -- the gate
    // toggle below doesn't shift it, it just claims the column's own
    // remaining bottom space instead.
    bypassLed.setBounds (bypassColumn.withSizeKeepingCentre (36, 36));

    auto gateArea = bypassColumn.removeFromBottom (34);
    noiseGateLabel.setBounds (gateArea.removeFromTop (14));
    noiseGateToggle.setBounds (gateArea.withSizeKeepingCentre (40, 20));
}
