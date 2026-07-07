#pragma once

#include <array>
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_dsp/juce_dsp.h>

// A distinct practice-tone option: the same Karplus-Strong plucked-string
// voice as CleanGuitarSynth (shared via KarplusStrongVoice), but coloured
// toward a warmer, mellower acoustic-guitar-body character instead of an
// electric-pickup-through-an-amp one -- a low-mid body-resonance bump
// (standing in for a soundboard's boominess) rather than a pickup peak, a
// lower/gentler high-frequency rolloff (no bright electric top end), and no
// low-cut (an acoustic body has fuller low end than a pickup does). Still
// not a sampled or physically-modelled guitar -- see CleanGuitarSynth's own
// header for that same caveat.
class AcousticGuitarSynth
{
public:
    AcousticGuitarSynth();

    void prepare (double sampleRate, int maximumBlockSize, int numChannels);
    void renderNextBlock (juce::AudioBuffer<float>& buffer, const juce::MidiBuffer& midiMessages,
                           int startSample, int numSamples);

private:
    static constexpr int kMaxChannels = 2;

    juce::Synthesiser synth;

    // Rendered here first (not directly into the caller's buffer, which may
    // already hold real input audio) so the body colouration below only
    // ever touches the synth's own contribution.
    juce::AudioBuffer<float> scratchBuffer;

    // A resonance bump around a steel-string acoustic's soundboard/body
    // cavity range, standing in for the "boominess" a hollow body adds that
    // a solid-body electric guitar's pickup doesn't pick up.
    std::array<juce::dsp::IIR::Filter<float>, kMaxChannels> bodyResonanceFilters;

    // Gentler, lower-cutoff high-frequency rolloff than the electric voice's
    // -- an acoustic's top end is warmer/less bright than a pickup's.
    std::array<juce::dsp::IIR::Filter<float>, kMaxChannels> topEndRolloffFilters;
};
