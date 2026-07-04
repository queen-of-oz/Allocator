#include "MacroControlsComponent.h"
#include "VintagePedalLookAndFeel.h"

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

MacroControlsComponent::MacroControlsComponent (juce::AudioProcessorValueTreeState& apvts)
    : numBandsAttachment (apvts, Params::numActiveBandsID, numBands.slider),
      inputGainAttachment (apvts, Params::inputGainID, inputGain.slider),
      outputGainAttachment (apvts, Params::outputGainID, outputGain.slider),
      dryWetAttachment (apvts, Params::dryWetGlobalID, dryWet.slider),
      oversamplingAttachment (apvts, Params::oversamplingFactorID, oversamplingCombo)
{
    numBands.slider.setSliderStyle (juce::Slider::IncDecButtons);
    numBands.slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 60, 20);
    setupLabeledControl (*this, numBands.label, numBands.slider, "Bands");

    setupLabeledControl (*this, inputGain.label, inputGain.slider, "Input");
    setupLabeledControl (*this, outputGain.label, outputGain.slider, "Output");
    setupLabeledControl (*this, dryWet.label, dryWet.slider, "Dry/Wet");

    oversamplingLabel.setText ("Oversampling", juce::dontSendNotification);
    oversamplingLabel.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (oversamplingLabel);

    oversamplingCombo.addItemList (Params::oversamplingChoices, 1);
    addAndMakeVisible (oversamplingCombo);
}

void MacroControlsComponent::paint (juce::Graphics& g)
{
    VintagePedalLookAndFeel::fillPanelWithGloss (g, getLocalBounds().toFloat(), 8.0f);
}

void MacroControlsComponent::resized()
{
    auto area = getLocalBounds().reduced (8, 4);
    const int columnWidth = area.getWidth() / 5;

    auto layoutColumn = [&] (juce::Rectangle<int> column, juce::Label& label, juce::Component& control, int controlHeight)
    {
        label.setBounds (column.removeFromTop (18));
        control.setBounds (column.withSizeKeepingCentre (column.getWidth(), controlHeight));
    };

    layoutColumn (area.removeFromLeft (columnWidth), numBands.label, numBands.slider, 40);
    layoutColumn (area.removeFromLeft (columnWidth), inputGain.label, inputGain.slider, 80);
    layoutColumn (area.removeFromLeft (columnWidth), outputGain.label, outputGain.slider, 80);
    layoutColumn (area.removeFromLeft (columnWidth), dryWet.label, dryWet.slider, 80);
    layoutColumn (area, oversamplingLabel, oversamplingCombo, 24);
}
