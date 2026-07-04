#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

class MultibandFuzzSplitterProcessor;

// Preset list + name field + Save/Delete, reusing PresetManager (which in
// turn reuses the processor's own state save/restore).
class PresetBarComponent : public juce::Component
{
public:
    explicit PresetBarComponent (MultibandFuzzSplitterProcessor& processor);

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void refreshPresetList();

    MultibandFuzzSplitterProcessor& processorRef;

    juce::ComboBox presetCombo;
    juce::TextEditor presetNameInput;
    juce::TextButton saveButton { "Save" };
    juce::TextButton deleteButton { "Delete" };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PresetBarComponent)
};
