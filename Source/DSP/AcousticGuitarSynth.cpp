#include "AcousticGuitarSynth.h"
#include "KarplusStrongVoice.h"

namespace
{
    constexpr int kNumVoices = 8;
}

AcousticGuitarSynth::AcousticGuitarSynth()
{
    for (int i = 0; i < kNumVoices; ++i)
        synth.addVoice (new KarplusStrongVoice());

    synth.addSound (new KarplusStrongSound());
}

void AcousticGuitarSynth::prepare (double sampleRate, int maximumBlockSize, int numChannels)
{
    synth.setCurrentPlaybackSampleRate (sampleRate);
    scratchBuffer.setSize (numChannels, maximumBlockSize);

    for (auto& f : bodyResonanceFilters)
    {
        f.coefficients = juce::dsp::IIR::Coefficients<float>::makePeakFilter (
            sampleRate, 220.0, 0.8f, juce::Decibels::decibelsToGain (5.0f));
        f.reset();
    }

    for (auto& f : topEndRolloffFilters)
    {
        f.coefficients = juce::dsp::IIR::Coefficients<float>::makeLowPass (sampleRate, 3800.0);
        f.reset();
    }
}

void AcousticGuitarSynth::renderNextBlock (juce::AudioBuffer<float>& buffer, const juce::MidiBuffer& midiMessages,
                                            int startSample, int numSamples)
{
    // Rendered into a scratch buffer first, not the caller's buffer directly
    // -- that buffer may already hold real input audio, and the body
    // colouration below must only ever touch the synth's own contribution.
    scratchBuffer.setSize (buffer.getNumChannels(), numSamples, false, false, true);
    scratchBuffer.clear();

    synth.renderNextBlock (scratchBuffer, midiMessages, 0, numSamples);

    const int numChannels = juce::jmin (scratchBuffer.getNumChannels(), (int) bodyResonanceFilters.size());
    for (int ch = 0; ch < numChannels; ++ch)
    {
        auto* data = scratchBuffer.getWritePointer (ch);
        for (int i = 0; i < numSamples; ++i)
        {
            float s = data[i];
            s = bodyResonanceFilters[(size_t) ch].processSample (s);
            s = topEndRolloffFilters[(size_t) ch].processSample (s);
            data[i] = s;
        }
    }

    for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
        buffer.addFrom (ch, startSample, scratchBuffer, ch, 0, numSamples);
}
