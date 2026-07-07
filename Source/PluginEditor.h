#pragma once

#include <array>
#include <memory>
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include "Parameters/Params.h"
#include "GUI/LogoComponent.h"
#include "GUI/GatorLogoComponent.h"
#include "GUI/ToolbarComponent.h"
#include "GUI/PresetBarComponent.h"
#include "GUI/MacroControlsComponent.h"
#include "GUI/CrossoverEditorComponent.h"
#include "GUI/BandStripComponent.h"
#include "GUI/VintagePedalLookAndFeel.h"
#include "GUI/FenderKnobLookAndFeel.h"
#include "GUI/FlatSwitchComponent.h"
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
    void visibilityChanged() override;

private:
    void timerCallback() override;
    void layoutBandStrips();

    MultibandFuzzSplitterProcessor& processorRef;

    VintagePedalLookAndFeel lookAndFeel;

    ToolbarComponent toolbar;
    LogoComponent logo;
    juce::Label subtitleLabel;
    PresetBarComponent presetBar;
    MacroControlsComponent macroControls;
    CrossoverEditorComponent crossoverEditor;

    juce::Viewport bandStripViewport;
    juce::Component bandStripContainer;
    std::array<std::unique_ptr<BandStripComponent>, Params::kMaxBands> bandStrips;

    // Practice keyboard widget: click on it, or play the computer keyboard
    // (JUCE maps the top two QWERTY rows to notes by default) while it has
    // focus, or plug in a real MIDI controller -- all three feed the same
    // CleanGuitarSynth via processorRef's MidiKeyboardState. See
    // PluginProcessor::processBlock for how the widget's clicks/keypresses
    // get merged into the real MIDI stream.
    juce::MidiKeyboardComponent pianoKeyboard;

    // Tone controls for the practice guitar tone only (see
    // PluginProcessor::processBlock -- applied to the synth's own isolated
    // scratch buffer, never to real input audio): Bass, Mid, and Treble,
    // grouped together on the left side of the keyboard, on the chassis
    // itself. Styled as classic Fender amp knobs (fluted cream cap, black
    // pointer line) via their own LookAndFeel instance rather than the
    // shared pedal-knob look every other control uses.
    FenderKnobLookAndFeel fenderKnobLookAndFeel;
    juce::Label practiceBassLabel;
    juce::Slider practiceBassSlider { juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxBelow };
    juce::AudioProcessorValueTreeState::SliderAttachment practiceBassAttachment;

    juce::Label practiceMidLabel;
    juce::Slider practiceMidSlider { juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxBelow };
    juce::AudioProcessorValueTreeState::SliderAttachment practiceMidAttachment;

    juce::Label practiceTrebleLabel;
    juce::Slider practiceTrebleSlider { juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxBelow };
    juce::AudioProcessorValueTreeState::SliderAttachment practiceTrebleAttachment;

    // Practice-tone instrument selector: three cream vintage flat switches on
    // the opposite side of the keyboard from the Bass/Mid/Treble knobs,
    // mutually exclusive (clicking one turns the others off) since they all
    // drive the single practiceGuitarToneID choice parameter -- see
    // Params::practiceGuitarToneChoices and SampledGuitarSynth::setProgram.
    // Kept in sync with the underlying parameter (in case of host automation
    // or preset/session recall) via the editor's existing 10Hz timer, the
    // same one that already polls numActiveBands.
    std::array<std::unique_ptr<FlatSwitchComponent>, 3> practiceToneSwitches;
    std::array<std::unique_ptr<juce::Label>, 3> practiceToneLabels;
    int practiceGuitarToneChoice = -1;

    // Bold red chassis surrounding pianoKeyboard (see
    // VintagePedalLookAndFeel::paintKeyboardSurround), inspired by the
    // Yamaha reface's enclosure -- computed once in resized(), painted in
    // paint() (which can't do its own layout math on pianoKeyboard's bounds).
    juce::Rectangle<int> keyboardSurroundBounds;

    juce::Label watermarkLabel;
    GatorLogoComponent gatorLogo;

    // Enables the per-control setTooltip() calls scattered throughout the
    // GUI to actually display as native hover tooltips near each control.
    juce::TooltipWindow tooltipWindow { this };

    int numActiveBands = -1;

    // Hidden Easter egg: a secret click on gatorLogo engages a deep-purple
    // enclosure fade (see VintagePedalLookAndFeel::paintBodyBackground) and
    // the processor's Lizard King bass-octave-fuzz effect. secretModeEnabled
    // is the toggle state; purpleModeAmount is the animated 0..1 fade
    // amount, stepped toward its target each timerCallback() tick (the same
    // 10Hz timer already polling band visibility) rather than jumping
    // instantly, so "fades" is literal.
    bool secretModeEnabled = false;
    float purpleModeAmount = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MultibandFuzzSplitterEditor)
};
