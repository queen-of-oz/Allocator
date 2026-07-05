#pragma once

#include <juce_dsp/juce_dsp.h>

// Built-in fallback effects for a band's FX loop, available without needing
// to own/host any third-party plugin. Each is voiced after a specific real
// Boss pedal (Chorus -> CE-2, Delay -> DM-2, Reverb -> spring/FRV-1 style)
// rather than being a generic algorithm -- consistent with the distortion
// side, where circuits are named and tuned after specific real pedals. The
// loop's own Loop Mix parameter controls how much of this blends back with
// the pre-loop signal, so these don't need their own separate tunable
// parameters (rate/depth/time/decay are fixed per pedal character).
class StockEffects
{
public:
    void prepare (const juce::dsp::ProcessSpec& spec);
    void reset();

    // typeIndex matches Params::stockEffectChoices (0 = None).
    void setEffectType (int typeIndex);

    void process (juce::AudioBuffer<float>& buffer);

private:
    static constexpr int kMaxChannels = 2; // matches the plugin's stereo-only bus support

    int currentType = 0;
    double sampleRate = 44100.0;

    // Chorus (CE-2): a single BBD-based modulated delay line, mixed roughly
    // 50/50 with dry (the real pedal has no separate mix control -- the
    // wet/dry blend is fixed by the analog summing circuit), followed by a
    // one-pole low-pass emulating the BBD chip's limited bandwidth/warmth.
    juce::dsp::Chorus<float> chorus;
    juce::dsp::IIR::Filter<float> chorusDarkeningFilter[kMaxChannels];

    // Delay (DM-2): analog/BBD echo -- a fairly short max delay time and,
    // critically, a low-pass filter inside the feedback path so each
    // successive repeat is progressively darker (the real DM-2's repeats
    // audibly dull with each pass, unlike a clean digital delay).
    juce::dsp::DelayLine<float> delayLine { 400000 };
    float delayInSamples = 0.0f;
    float delayFeedback = 0.38f;
    juce::dsp::IIR::Filter<float> delayFeedbackFilter[kMaxChannels];

    // Reverb (spring/FRV-1 style): juce::dsp::Reverb is a smooth Freeverb-style
    // algorithm, not a physical spring model, so it's retuned (shorter/
    // brighter than a "hall") and followed by a coloration filter chain
    // (bass cut, a resonant mid "boing" bump, top-end rolloff) standing in
    // for a spring tank's limited transducer bandwidth and metallic ring.
    juce::dsp::Reverb reverb;
    juce::dsp::IIR::Filter<float> reverbBassCutFilter[kMaxChannels];
    juce::dsp::IIR::Filter<float> reverbBoingFilter[kMaxChannels];
    juce::dsp::IIR::Filter<float> reverbTopRolloffFilter[kMaxChannels];
};
