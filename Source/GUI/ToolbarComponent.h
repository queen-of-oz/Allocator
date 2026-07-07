#pragma once

#include <memory>
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>

class MultibandFuzzSplitterProcessor;

// Slim top toolbar with two menu buttons:
//  - File: open/save the full plugin state as a .mfspreset file anywhere on
//    disk -- the same blob format PresetManager already uses for named
//    presets (getStateInformation/setStateInformation), just not confined
//    to the presets folder, so files are interchangeable with it.
//  - Help: "Show All Tips", an on-demand dialog listing every control's
//    purpose at once -- restores what the old always-visible
//    HelpKeyComponent used to show, but only when asked for, matching the
//    per-control hover-tooltip design everywhere else in the GUI.
class ToolbarComponent : public juce::Component
{
public:
    explicit ToolbarComponent (MultibandFuzzSplitterProcessor& processor);

    void resized() override;

private:
    void showFileMenu();
    void showHelpMenu();
    void openPresetFile();
    void savePresetFileAs();
    void showAllTips();

    MultibandFuzzSplitterProcessor& processorRef;

    juce::TextButton fileButton { "File" };
    juce::TextButton helpButton { "Help" };

    std::unique_ptr<juce::FileChooser> fileChooser;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ToolbarComponent)
};
