#include "PresetBarComponent.h"
#include "VintagePedalLookAndFeel.h"
#include "../PluginProcessor.h"

PresetBarComponent::PresetBarComponent (MultibandFuzzSplitterProcessor& processor)
    : processorRef (processor)
{
    presetNameInput.setTextToShowWhenEmpty ("Preset name...", juce::Colours::grey);
    presetNameInput.setTooltip ("Preset name");
    addAndMakeVisible (presetNameInput);

    presetCombo.onChange = [this]
    {
        const auto name = presetCombo.getText();
        if (name.isNotEmpty() && processorRef.getPresetManager().loadPreset (name))
            presetNameInput.setText (name, juce::dontSendNotification);
    };
    presetCombo.setTooltip ("Presets");
    addAndMakeVisible (presetCombo);

    saveButton.onClick = [this]
    {
        auto name = presetNameInput.getText().trim();
        if (name.isEmpty())
            return;

        processorRef.getPresetManager().savePreset (name);
        refreshPresetList();
        presetCombo.setText (name, juce::dontSendNotification);
    };
    saveButton.setTooltip ("Save");
    addAndMakeVisible (saveButton);

    deleteButton.onClick = [this]
    {
        auto name = presetCombo.getText();
        if (name.isEmpty())
            return;

        processorRef.getPresetManager().deletePreset (name);
        refreshPresetList();
        presetNameInput.clear();
    };
    deleteButton.setTooltip ("Delete");
    addAndMakeVisible (deleteButton);

    refreshPresetList();
}

void PresetBarComponent::paint (juce::Graphics& g)
{
    VintagePedalLookAndFeel::fillPanelWithGloss (g, getLocalBounds().toFloat(), 6.0f);
}

void PresetBarComponent::refreshPresetList()
{
    presetCombo.clear (juce::dontSendNotification);
    presetCombo.addItemList (processorRef.getPresetManager().getPresetNames(), 1);
}

void PresetBarComponent::resized()
{
    auto area = getLocalBounds();

    presetCombo.setBounds (area.removeFromLeft (area.getWidth() / 2));
    area.removeFromLeft (6);
    saveButton.setBounds (area.removeFromLeft (70));
    area.removeFromLeft (6);
    deleteButton.setBounds (area.removeFromLeft (70));
    area.removeFromLeft (6);
    presetNameInput.setBounds (area);
}
