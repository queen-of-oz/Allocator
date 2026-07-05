#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "../Parameters/Params.h"
#include "BypassLedComponent.h"
#include "OscilloscopeComponent.h"
#include "OutputMeterComponent.h"

class MultibandFuzzSplitterProcessor;

// Global controls: band count, input/output gain (with an output safety
// limiter + meter beneath it), dry/wet macro, oversampling (with a per-band
// oscilloscope beneath it), and the bypass LED.
class MacroControlsComponent : public juce::Component
{
public:
    explicit MacroControlsComponent (MultibandFuzzSplitterProcessor& processor);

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
    OutputMeterComponent outputMeter;
    LabeledControl dryWet;

    juce::Label oversamplingLabel;
    juce::ComboBox oversamplingCombo;
    OscilloscopeComponent oscilloscope;

    juce::Label bypassLabel;
    BypassLedComponent bypassLed;

    juce::AudioProcessorValueTreeState::SliderAttachment numBandsAttachment;
    juce::AudioProcessorValueTreeState::SliderAttachment inputGainAttachment;
    juce::AudioProcessorValueTreeState::SliderAttachment outputGainAttachment;
    juce::AudioProcessorValueTreeState::SliderAttachment dryWetAttachment;
    juce::AudioProcessorValueTreeState::ComboBoxAttachment oversamplingAttachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MacroControlsComponent)
};
