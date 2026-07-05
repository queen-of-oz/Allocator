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
      oscilloscope (processor),
      bypassLed (processor.apvts),
      numBandsAttachment (processor.apvts, Params::numActiveBandsID, numBands.slider),
      inputGainAttachment (processor.apvts, Params::inputGainID, inputGain.slider),
      outputGainAttachment (processor.apvts, Params::outputGainID, outputGain.slider),
      dryWetAttachment (processor.apvts, Params::dryWetGlobalID, dryWet.slider),
      oversamplingAttachment (processor.apvts, Params::oversamplingFactorID, oversamplingCombo)
{
    numBands.slider.setSliderStyle (juce::Slider::IncDecButtons);
    numBands.slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 60, 20);
    setupLabeledControl (*this, numBands.label, numBands.slider, "Bands");

    setupLabeledControl (*this, inputGain.label, inputGain.slider, "Input");
    setupLabeledControl (*this, outputGain.label, outputGain.slider, "Output");
    addAndMakeVisible (outputMeter);
    setupLabeledControl (*this, dryWet.label, dryWet.slider, "Dry/Wet");

    oversamplingLabel.setText ("Oversampling", juce::dontSendNotification);
    oversamplingLabel.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (oversamplingLabel);

    oversamplingCombo.addItemList (Params::oversamplingChoices, 1);
    addAndMakeVisible (oversamplingCombo);
    addAndMakeVisible (oscilloscope);

    bypassLabel.setText ("Bypass", juce::dontSendNotification);
    bypassLabel.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (bypassLabel);
    addAndMakeVisible (bypassLed);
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

    layoutColumn (area.removeFromLeft (columnWidth), numBands.label, numBands.slider, 40);
    layoutColumn (area.removeFromLeft (columnWidth), inputGain.label, inputGain.slider, 80);

    auto outputColumn = area.removeFromLeft (columnWidth);
    outputGain.label.setBounds (outputColumn.removeFromTop (18));
    outputGain.slider.setBounds (outputColumn.removeFromTop (80));
    outputColumn.removeFromTop (4);
    outputMeter.setBounds (outputColumn.reduced (6, 0));

    layoutColumn (area.removeFromLeft (columnWidth), dryWet.label, dryWet.slider, 80);

    auto oversamplingColumn = area.removeFromLeft (columnWidth);
    oversamplingLabel.setBounds (oversamplingColumn.removeFromTop (18));
    oversamplingCombo.setBounds (oversamplingColumn.removeFromTop (24).reduced (4, 0));
    oversamplingColumn.removeFromTop (6);
    oscilloscope.setBounds (oversamplingColumn.reduced (2, 0));

    layoutColumn (area, bypassLabel, bypassLed, 36);
}
