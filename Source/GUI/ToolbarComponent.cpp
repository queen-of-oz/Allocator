#include "ToolbarComponent.h"
#include "../PluginProcessor.h"

namespace
{
    const juce::String allTipsText =
        "Bands: number of active bands (1-8)\n"
        "Input / Output: input/output gain (dB)\n"
        "Limiter: output safety limiter -- click to toggle; meter shows post-limiter L/R level\n"
        "VU: input level meter (pre-processing)\n"
        "Dry/Wet: blend between dry and fully processed signal\n"
        "Oversampling: Off/2x/4x anti-aliasing for the distortion stages\n"
        "Scope: live per-band waveform display\n"
        "Bypass: click to true-bypass the whole plugin\n"
        "Noise Gate (-10dB): click to toggle a fixed-threshold input noise gate\n"
        "Crossover: drag the markers on the frequency axis to set band-split frequencies\n"
        "Practice Keyboard: click keys, play the computer keyboard, or plug in a real MIDI "
        "controller to play a basic clean-guitar tone through the whole effects chain\n"
        "Bass / Mid / Treble: tone controls for the practice keyboard's own sound only\n"
        "Electric/Organ/Acoustic switches: choose the practice keyboard's instrument\n"
        "Band name: double-click a band's title to rename it\n"
        "Mute / Solo: per-band mute/solo\n"
        "Distortion: choose the band's distortion circuit\n"
        "Drive / Level / Dry-Wet: per-band drive, output level, and dry/wet mix\n"
        "Loop Mode: Bypass / Stock Effect / Hosted Plugin for the band's FX loop\n"
        "Effect: choose the stock FX-loop effect\n"
        "Loop Mix: blend for the FX loop\n"
        "Browse / Open Editor / Unload: load, edit, or remove a hosted plugin in the FX loop\n"
        "Presets: choose a factory or saved preset\n"
        "Preset name / Save / Delete: name, save, or delete a user preset";
}

ToolbarComponent::ToolbarComponent (MultibandFuzzSplitterProcessor& processor)
    : processorRef (processor)
{
    fileButton.setTooltip ("File");
    fileButton.onClick = [this] { showFileMenu(); };
    addAndMakeVisible (fileButton);

    helpButton.setTooltip ("Help");
    helpButton.onClick = [this] { showHelpMenu(); };
    addAndMakeVisible (helpButton);
}

void ToolbarComponent::resized()
{
    auto area = getLocalBounds();
    fileButton.setBounds (area.removeFromLeft (60));
    area.removeFromLeft (4);
    helpButton.setBounds (area.removeFromLeft (60));
}

void ToolbarComponent::showFileMenu()
{
    juce::PopupMenu menu;
    menu.addItem ("Open Preset File...", [this] { openPresetFile(); });
    menu.addItem ("Save Preset File As...", [this] { savePresetFileAs(); });
    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (fileButton));
}

void ToolbarComponent::showHelpMenu()
{
    juce::PopupMenu menu;
    menu.addItem ("Show All Tips", [this] { showAllTips(); });
    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (helpButton));
}

void ToolbarComponent::openPresetFile()
{
    fileChooser = std::make_unique<juce::FileChooser> ("Open Preset File", juce::File(), "*.mfspreset");

    fileChooser->launchAsync (
        juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
        [this] (const juce::FileChooser& chooser)
        {
            auto file = chooser.getResult();
            if (! file.existsAsFile())
                return;

            juce::MemoryBlock block;
            if (file.loadFileAsData (block))
                processorRef.setStateInformation (block.getData(), (int) block.getSize());
        });
}

void ToolbarComponent::savePresetFileAs()
{
    fileChooser = std::make_unique<juce::FileChooser> ("Save Preset File As", juce::File(), "*.mfspreset");

    fileChooser->launchAsync (
        juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles,
        [this] (const juce::FileChooser& chooser)
        {
            auto file = chooser.getResult();
            if (file == juce::File())
                return;

            if (! file.hasFileExtension (".mfspreset"))
                file = file.withFileExtension (".mfspreset");

            juce::MemoryBlock block;
            processorRef.getStateInformation (block);
            file.replaceWithData (block.getData(), block.getSize());
        });
}

void ToolbarComponent::showAllTips()
{
    juce::AlertWindow::showMessageBoxAsync (juce::AlertWindow::InfoIcon, "All Tips", allTipsText);
}
