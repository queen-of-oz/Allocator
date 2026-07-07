#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "../Parameters/Params.h"

class MultibandFuzzSplitterProcessor;

// One band's full control strip: mute/solo, distortion type + drive/level/
// dry-wet, and the FX loop (mode, stock effect, loop mix, plus the
// browse/open-editor/unload actions for a hosted third-party plugin).
class BandStripComponent : public juce::Component,
                           private juce::Timer
{
public:
    BandStripComponent (MultibandFuzzSplitterProcessor& processor, int bandIndex);
    ~BandStripComponent() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;

    MultibandFuzzSplitterProcessor& processorRef;
    int bandIndex;

    juce::Label titleLabel;
    juce::ToggleButton muteButton { "Mute" };
    juce::ToggleButton soloButton { "Solo" };

    juce::Label distTypeLabel;
    juce::ComboBox distTypeCombo;

    juce::Label driveLabel;
    juce::Slider driveSlider { juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxBelow };
    juce::Label levelLabel;
    juce::Slider levelSlider { juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxBelow };
    juce::Label dryWetLabel;
    juce::Slider dryWetSlider { juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxBelow };

    juce::Label loopModeLabel;
    juce::ComboBox loopModeCombo;
    juce::Label stockEffectLabel;
    juce::ComboBox stockEffectCombo;
    juce::Label loopMixLabel;
    juce::Slider loopMixSlider { juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxBelow };

    juce::TextButton browseButton { "Browse..." };
    juce::TextButton openEditorButton { "Open Editor" };
    juce::TextButton unloadButton { "Unload" };
    juce::Label loopStatusLabel;

    std::unique_ptr<juce::FileChooser> fileChooser;
    std::unique_ptr<juce::DocumentWindow> childWindow;

    juce::AudioProcessorValueTreeState::ButtonAttachment muteAttachment;
    juce::AudioProcessorValueTreeState::ButtonAttachment soloAttachment;
    juce::AudioProcessorValueTreeState::ComboBoxAttachment distTypeAttachment;
    juce::AudioProcessorValueTreeState::SliderAttachment driveAttachment;
    juce::AudioProcessorValueTreeState::SliderAttachment levelAttachment;
    juce::AudioProcessorValueTreeState::SliderAttachment dryWetAttachment;
    juce::AudioProcessorValueTreeState::ComboBoxAttachment loopModeAttachment;
    juce::AudioProcessorValueTreeState::ComboBoxAttachment stockEffectAttachment;
    juce::AudioProcessorValueTreeState::SliderAttachment loopMixAttachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BandStripComponent)
};
