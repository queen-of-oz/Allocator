#pragma once

#include <array>
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_dsp/juce_dsp.h>

// A basic clean electric-guitar tone, for practising through Allocator's own
// effects without a DAW (played via a real MIDI controller or the on-screen/
// computer-keyboard widget in the editor -- see PluginEditor's
// pianoKeyboard). Each voice is a Karplus-Strong plucked string: a
// noise-burst-filled delay line sized to sampleRate/frequency, read back
// through a simple two-tap averaging low-pass with a small decay factor each
// pass -- the classic, genuinely simple algorithm for a plucked string's
// characteristic bright-pluck-settling-into-a-duller-ring timbre. On top of
// that raw plucked-string voice, a shared "pickup + amp" coloration stage
// (a low-cut, a resonant peak, and a high-frequency rolloff -- see prepare())
// shapes it toward an actual electric-guitar-through-an-amp character rather
// than a bare acoustic-sounding pluck. Still not a sampled or fully
// physically-modelled guitar.
class CleanGuitarSynth
{
public:
    CleanGuitarSynth();

    void prepare (double sampleRate, int maximumBlockSize, int numChannels);
    void renderNextBlock (juce::AudioBuffer<float>& buffer, const juce::MidiBuffer& midiMessages,
                           int startSample, int numSamples);

private:
    static constexpr int kMaxChannels = 2;

    juce::Synthesiser synth;

    // Rendered here first (not directly into the caller's buffer, which may
    // already hold real input audio) so the pickup/amp colouration below
    // only ever touches the synth's own contribution.
    juce::AudioBuffer<float> scratchBuffer;

    // Tightens the low end -- real electric guitars have little sub-100Hz
    // content, unlike the raw Karplus-Strong pluck's fuller low end.
    std::array<juce::dsp::IIR::Filter<float>, kMaxChannels> lowCutFilters;

    // A resonant peak around a pickup's characteristic ~2.2kHz bump.
    std::array<juce::dsp::IIR::Filter<float>, kMaxChannels> pickupPeakFilters;

    // High-frequency rolloff standing in for a real pickup's inductance
    // (and the amp/speaker's own limited top end).
    std::array<juce::dsp::IIR::Filter<float>, kMaxChannels> pickupRolloffFilters;
};
