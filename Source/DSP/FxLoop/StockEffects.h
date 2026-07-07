#pragma once

#include <array>
#include <juce_dsp/juce_dsp.h>

// Built-in fallback effects for a band's FX loop, available without needing
// to own/host any third-party plugin. Each is voiced after a specific real
// pedal (Chorus -> Boss CE-2, Delay -> Ibanez AD-9, Reverb -> spring/FRV-1
// style, Phaser -> EHX Small Stone, Flanger -> EHX Electric Mistress, Octave
// -> EHX POG, Flint -> Strymon Flint) rather than being a generic algorithm --
// consistent with the distortion side, where circuits are named and tuned
// after specific real pedals. The loop's own Loop Mix parameter controls how
// much of this blends back with the pre-loop signal, so these don't need
// their own separate tunable parameters (rate/depth/time/decay are fixed per
// pedal character).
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

    // Delay (Ibanez AD-9): analog/BBD echo, voiced warmer and a touch longer
    // than the Boss DM-2 it replaced -- a low-pass filter inside the
    // feedback path so each successive repeat is progressively darker (the
    // key trait of any BBD delay vs. a clean digital one), plus a low-shelf
    // boost in that same feedback path for the AD-9's fuller, warmer low-mid
    // character relative to the brighter-repeating DM-2.
    juce::dsp::DelayLine<float> delayLine { 400000 };
    float delayInSamples = 0.0f;
    float delayFeedback = 0.38f;
    juce::dsp::IIR::Filter<float> delayFeedbackFilter[kMaxChannels];
    juce::dsp::IIR::Filter<float> delayWarmthFilter[kMaxChannels];

    // Reverb (spring/FRV-1 style): juce::dsp::Reverb is a smooth Freeverb-style
    // algorithm, not a physical spring model, so it's retuned (shorter/
    // brighter than a "hall") and followed by a coloration filter chain
    // (bass cut, a resonant mid "boing" bump, top-end rolloff) standing in
    // for a spring tank's limited transducer bandwidth and metallic ring.
    juce::dsp::Reverb reverb;
    juce::dsp::IIR::Filter<float> reverbBassCutFilter[kMaxChannels];
    juce::dsp::IIR::Filter<float> reverbBoingFilter[kMaxChannels];
    juce::dsp::IIR::Filter<float> reverbTopRolloffFilter[kMaxChannels];

    // Phaser (EHX Small Stone): voiced with the "Color" switch's deeper,
    // resonant character engaged (higher feedback) rather than the plainer
    // off setting, since that's the pedal's signature vocal/underwater
    // sweep. juce::dsp::Phaser is a fixed 6-stage (3-notch) design, deeper
    // than the real Small Stone's 4-stage/2-notch circuit -- a documented
    // limitation, same as the spring reverb not being a physical model.
    juce::dsp::Phaser<float> phaser;
    juce::dsp::IIR::Filter<float> phaserDarkeningFilter[kMaxChannels];

    // Flanger (EHX Electric Mistress): a modulated short delay line with
    // resonant feedback, hand-rolled since JUCE has no built-in flanger --
    // it's really just Chorus's building blocks (delay line + LFO +
    // feedback) at flanger-range delay times. Tuned for the Mistress's
    // slower, deeper "jet plane" sweep and the "Filter Matrix" switch's more
    // resonant setting, rather than a subtler stock flange.
    juce::dsp::DelayLine<float> flangerDelayLine { 4096 };
    float flangerLfoPhase = 0.0f;
    float flangerLfoIncrement = 0.0f;
    float flangerCentreDelaySamples = 0.0f;
    float flangerDepthSamples = 0.0f;
    float flangerFeedback = 0.55f;

    // Octave (EHX POG): NOT real polyphonic pitch tracking -- that's a much
    // bigger undertaking than any other stock effect here, and even the real
    // POG's "polyphonic" tracking is famously imperfect on chords. Instead,
    // a genuine two-voice octave texture built from the classic analog
    // tricks: octave-up via full-wave rectification (doubles the
    // fundamental, the same trick behind old octave-fuzz circuits), and
    // octave-down via a zero-crossing frequency divider (a bipolar square
    // wave toggled at half the input's zero-crossing rate). Each voice gets
    // its own smoothing low-pass (standing in for the POG's Filter control),
    // the down voice is scaled by a simple envelope follower of the input so
    // it tracks dynamics instead of buzzing at a constant level, and all
    // three (dry + up + down) are mixed at fixed levels (standing in for the
    // POG's three sliders).
    juce::dsp::IIR::Filter<float> pogUpDcBlockFilter[kMaxChannels];
    juce::dsp::IIR::Filter<float> pogUpSmoothFilter[kMaxChannels];
    juce::dsp::IIR::Filter<float> pogDownSmoothFilter[kMaxChannels];
    std::array<bool, kMaxChannels> pogWasNegative {};
    std::array<float, kMaxChannels> pogSquareState {};
    std::array<float, kMaxChannels> pogEnvelope {};

    // Flint (Strymon Trem + Verb): the real Flint is a combined tremolo +
    // reverb unit, so this models both halves together rather than picking
    // just one. Trem uses the Harmonic mode -- Flint's signature, more
    // colourful/phasey mode -- built the classic Fender-brownface way: split
    // into low/high bands and modulate their gains 180 degrees out of phase
    // (one band swells as the other dips), rather than plain whole-signal
    // amplitude tremolo. Reverb uses a lush Hall voicing (the plugin's other
    // stock reverb already covers Spring, so Hall differentiates this one).
    juce::dsp::IIR::Filter<float> flintLowBandFilter[kMaxChannels];
    juce::dsp::IIR::Filter<float> flintHighBandFilter[kMaxChannels];
    float flintLfoPhase = 0.0f;
    float flintLfoIncrement = 0.0f;
    juce::dsp::Reverb flintReverb;
};
