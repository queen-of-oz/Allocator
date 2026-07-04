#include "PresetManager.h"
#include "../PluginProcessor.h"

PresetManager::PresetManager (MultibandFuzzSplitterProcessor& processor)
    : processorRef (processor)
{
}

juce::File PresetManager::getPresetsFolder() const
{
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
        .getChildFile ("HomeStudio")
        .getChildFile ("Multiband Fuzz Splitter")
        .getChildFile ("Presets");
}

juce::File PresetManager::getPresetFile (const juce::String& name) const
{
    return getPresetsFolder().getChildFile (juce::File::createLegalFileName (name) + presetFileExtension);
}

juce::StringArray PresetManager::getPresetNames() const
{
    juce::StringArray names;

    for (const auto& file : getPresetsFolder().findChildFiles (juce::File::findFiles, false,
                                                                juce::String ("*") + presetFileExtension))
        names.add (file.getFileNameWithoutExtension());

    names.sort (true);
    return names;
}

void PresetManager::savePreset (const juce::String& name)
{
    auto folder = getPresetsFolder();
    folder.createDirectory();

    juce::MemoryBlock block;
    processorRef.getStateInformation (block);

    getPresetFile (name).replaceWithData (block.getData(), block.getSize());
}

bool PresetManager::loadPreset (const juce::String& name)
{
    auto file = getPresetFile (name);
    if (! file.existsAsFile())
        return false;

    juce::MemoryBlock block;
    if (! file.loadFileAsData (block))
        return false;

    processorRef.setStateInformation (block.getData(), (int) block.getSize());
    return true;
}

void PresetManager::deletePreset (const juce::String& name)
{
    getPresetFile (name).deleteFile();
}
