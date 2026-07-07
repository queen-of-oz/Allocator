#pragma once

#include <juce_audio_basics/juce_audio_basics.h>

// A third practice-tone option: a simple drawbar-organ voice (think Hammond),
// genuinely different synthesis from the two Karplus-Strong plucked-string
// voices (CleanGuitarSynth/AcousticGuitarSynth) -- additive rather than
// plucked, since an organ has no natural pluck/decay at all: each voice sums
// several sine partials at fixed harmonic ratios (sub-octave, fundamental,
// octave, twelfth, super-octave -- a simple fixed "registration", not
// user-adjustable drawbars), sustains at full level for as long as the key
// is held, and releases with a short fade rather than a pluck's natural
// decay. Not a physically-modelled tonewheel organ (no leakage/chorus/
// percussion-click character a real Hammond has) -- a basic approximation.
class OrganSynth
{
public:
    OrganSynth();

    void prepare (double sampleRate, int maximumBlockSize, int numChannels);
    void renderNextBlock (juce::AudioBuffer<float>& buffer, const juce::MidiBuffer& midiMessages,
                           int startSample, int numSamples);

private:
    juce::Synthesiser synth;

    // Rendered here first (not directly into the caller's buffer, which may
    // already hold real input audio), matching the same isolation pattern
    // every other practice synth in this codebase uses.
    juce::AudioBuffer<float> scratchBuffer;
};
