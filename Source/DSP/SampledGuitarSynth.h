#pragma once

#include <memory>
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_core/juce_core.h>

#if JUCE_MAC

// Hosts Apple's own built-in General MIDI synthesizer -- the "AUMIDISynth"
// AudioUnit (kAudioUnitSubType_MIDISynth), the same sample-based GM engine
// GarageBand/Logic use for their own default instrument playback, ships
// free on every Mac -- set to its GM "Electric Guitar (clean)" patch
// (program 28). Genuine sampled audio, not synthesised, and no external
// sample files are needed. macOS-only (talks to AudioToolbox directly),
// unlike CleanGuitarSynth which is a portable, self-contained
// Karplus-Strong synth usable on every platform/format.
class SampledGuitarSynth
{
public:
    SampledGuitarSynth();
    ~SampledGuitarSynth();

    void prepare (double sampleRate, int maximumBlockSize, int numChannels);
    void renderNextBlock (juce::AudioBuffer<float>& buffer, const juce::MidiBuffer& midiMessages,
                           int startSample, int numSamples);

private:
    struct Impl;
    std::unique_ptr<Impl> impl;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SampledGuitarSynth)
};

#endif
