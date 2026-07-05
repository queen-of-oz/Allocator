#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

class MultibandFuzzSplitterProcessor;

// Save/load/delete named presets by reusing the processor's own
// getStateInformation/setStateInformation (the same serialization already
// exercised by DAW session save/recall, including nested hosted-plugin
// state) -- presets are just that same blob written to a named file, so
// there's no separate, less-tested preset format to maintain.
//
// Factory presets (see FactoryPresets.h) are layered on top: they're listed
// alongside user presets but aren't file-backed -- loading one just runs its
// parameter-setting function directly, and save/delete both refuse to touch
// a factory preset's name.
class PresetManager
{
public:
    explicit PresetManager (MultibandFuzzSplitterProcessor& processor);

    juce::StringArray getPresetNames() const;

    void savePreset (const juce::String& name);
    bool loadPreset (const juce::String& name);
    void deletePreset (const juce::String& name);

private:
    juce::File getPresetsFolder() const;
    juce::File getPresetFile (const juce::String& name) const;

    MultibandFuzzSplitterProcessor& processorRef;

    static constexpr const char* presetFileExtension = ".mfspreset";
};
