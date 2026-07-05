#pragma once

#include <array>
#include <memory>
#include <juce_audio_processors/juce_audio_processors.h>
#include "Parameters/Params.h"
#include "GUI/LogoComponent.h"
#include "GUI/PresetBarComponent.h"
#include "GUI/MacroControlsComponent.h"
#include "GUI/CrossoverEditorComponent.h"
#include "GUI/BandStripComponent.h"
#include "GUI/VintagePedalLookAndFeel.h"
#include "GUI/HelpKeyComponent.h"
#include "PluginProcessor.h"

// Real custom GUI: macro controls, a draggable frequency-axis crossover
// editor, and a scrollable row of per-band strips. All kMaxBands strips are
// constructed up front (each already bound to its own APVTS attachments);
// only the first numActiveBands are shown/laid out at a time, matching the
// fixed-max-slot-pool architecture used throughout the DSP side.
class MultibandFuzzSplitterEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit MultibandFuzzSplitterEditor (MultibandFuzzSplitterProcessor&);
    ~MultibandFuzzSplitterEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void layoutBandStrips();

    MultibandFuzzSplitterProcessor& processorRef;

    VintagePedalLookAndFeel lookAndFeel;

    LogoComponent logo;
    PresetBarComponent presetBar;
    MacroControlsComponent macroControls;
    CrossoverEditorComponent crossoverEditor;

    juce::Viewport bandStripViewport;
    juce::Component bandStripContainer;
    std::array<std::unique_ptr<BandStripComponent>, Params::kMaxBands> bandStrips;

    juce::Label watermarkLabel;
    HelpKeyComponent helpKey;
    juce::TooltipWindow tooltipWindow { this };

    int numActiveBands = -1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MultibandFuzzSplitterEditor)
};
