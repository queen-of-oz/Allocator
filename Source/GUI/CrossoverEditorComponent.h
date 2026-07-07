#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "../Parameters/Params.h"

// Draggable frequency-axis view of the active crossover points (log scale,
// 20Hz-20kHz). Polls numActiveBands at a low rate rather than wiring a
// parameter listener, since band count changes rarely and this keeps the
// component simple.
class CrossoverEditorComponent : public juce::Component,
                                  public juce::SettableTooltipClient,
                                  private juce::Timer
{
public:
    explicit CrossoverEditorComponent (juce::AudioProcessorValueTreeState& apvtsIn);
    ~CrossoverEditorComponent() override;

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;

private:
    void timerCallback() override;

    float xToFrequency (float x) const;
    float frequencyToX (float freq) const;
    int findMarkerNear (float x) const;

    juce::AudioProcessorValueTreeState& apvts;
    int numActiveBands = 3;
    int draggingCrossoverIndex = -1;
    std::array<float, Params::kMaxCrossovers> lastKnownFreqs;

    static constexpr float minFreq = 20.0f;
    static constexpr float maxFreq = 20000.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CrossoverEditorComponent)
};
