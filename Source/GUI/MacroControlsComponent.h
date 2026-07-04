#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "../Parameters/Params.h"

// Global controls: band count, input/output gain, dry/wet macro, oversampling.
class MacroControlsComponent : public juce::Component
{
public:
    explicit MacroControlsComponent (juce::AudioProcessorValueTreeState& apvts);

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    struct LabeledControl
    {
        juce::Label label;
        juce::Slider slider { juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxBelow };
    };

    LabeledControl numBands;
    LabeledControl inputGain;
    LabeledControl outputGain;
    LabeledControl dryWet;

    juce::Label oversamplingLabel;
    juce::ComboBox oversamplingCombo;

    juce::AudioProcessorValueTreeState::SliderAttachment numBandsAttachment;
    juce::AudioProcessorValueTreeState::SliderAttachment inputGainAttachment;
    juce::AudioProcessorValueTreeState::SliderAttachment outputGainAttachment;
    juce::AudioProcessorValueTreeState::SliderAttachment dryWetAttachment;
    juce::AudioProcessorValueTreeState::ComboBoxAttachment oversamplingAttachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MacroControlsComponent)
};
