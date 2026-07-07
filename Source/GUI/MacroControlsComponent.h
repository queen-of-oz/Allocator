#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "../Parameters/Params.h"
#include "BypassLedComponent.h"
#include "InputMeterComponent.h"
#include "NoiseGateToggleComponent.h"
#include "OscilloscopeComponent.h"
#include "OutputMeterComponent.h"

class MultibandFuzzSplitterProcessor;

// Global controls: band count (with an output safety limiter meter and a
// second input VU meter stacked beneath it), input/output gain, dry/wet
// macro, oversampling (with a per-band oscilloscope beneath it), and the
// bypass LED (with a noise gate toggle beneath it).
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
    InputMeterComponent inputMeter;
    LabeledControl dryWet;

    juce::Label oversamplingLabel;
    juce::ComboBox oversamplingCombo;
    OscilloscopeComponent oscilloscope;

    juce::Label bypassLabel;
    BypassLedComponent bypassLed;
    juce::Label noiseGateLabel;
    NoiseGateToggleComponent noiseGateToggle;

    juce::AudioProcessorValueTreeState::SliderAttachment numBandsAttachment;
    juce::AudioProcessorValueTreeState::SliderAttachment inputGainAttachment;
    juce::AudioProcessorValueTreeState::SliderAttachment outputGainAttachment;
    juce::AudioProcessorValueTreeState::SliderAttachment dryWetAttachment;
    juce::AudioProcessorValueTreeState::ComboBoxAttachment oversamplingAttachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MacroControlsComponent)
};
