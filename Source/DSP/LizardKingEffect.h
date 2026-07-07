#pragma once

#include <array>
#include <juce_dsp/juce_dsp.h>
#include "Distortion/DiodeClipperStage.h"

// Hidden Easter-egg effect, engaged by a secret click on the gator logo
// (see GatorLogoComponent/PluginEditor) rather than any visible parameter --
// an EHX Lizard King-style bass-boosted sub-octave fuzz. A sub-octave voice
// (a bipolar square wave toggled at half the input's zero-crossing rate,
// scaled by an envelope follower -- the same technique the POG stock effect
// uses for its own octave-down voice) is blended with the dry signal
// *before* fuzzing, matching the classic octave-fuzz topology where the
// octave content gets clipped along with the fundamental rather than kept
// as a separate clean layer, then a low-shelf boost fattens the low end,
// and a hard germanium-style clipper (the shared WDF DiodeClipperStage,
// tuned harsher than any of the per-band fuzz models) provides the fuzz.
// Applied globally to the whole post-processing signal, not per band.
class LizardKingEffect
{
public:
    void prepare (const juce::dsp::ProcessSpec& spec);
    void reset();
    void process (juce::AudioBuffer<float>& buffer);

private:
    struct ChannelState
    {
        DiodeClipperStage fuzzStage;
        juce::dsp::IIR::Filter<float> subOctaveSmooth;
        juce::dsp::IIR::Filter<float> bassBoost;

        // Zero-crossing frequency divider state for the sub-octave voice.
        bool wasNegative = false;
        float squareState = 1.0f;
        float envelope = 0.0f;
    };

    std::array<ChannelState, 2> channels;
    double sampleRate = 44100.0;
};
