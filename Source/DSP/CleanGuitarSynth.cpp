#include "CleanGuitarSynth.h"
#include "KarplusStrongVoice.h"

namespace
{
    constexpr int kNumVoices = 8;
}

CleanGuitarSynth::CleanGuitarSynth()
{
    for (int i = 0; i < kNumVoices; ++i)
        synth.addVoice (new KarplusStrongVoice());

    synth.addSound (new KarplusStrongSound());
}

void CleanGuitarSynth::prepare (double sampleRate, int maximumBlockSize, int numChannels)
{
    synth.setCurrentPlaybackSampleRate (sampleRate);
    scratchBuffer.setSize (numChannels, maximumBlockSize);

    for (auto& f : lowCutFilters)
    {
        f.coefficients = juce::dsp::IIR::Coefficients<float>::makeHighPass (sampleRate, 90.0);
        f.reset();
    }

    for (auto& f : pickupPeakFilters)
    {
        f.coefficients = juce::dsp::IIR::Coefficients<float>::makePeakFilter (
            sampleRate, 2200.0, 1.2f, juce::Decibels::decibelsToGain (4.0f));
        f.reset();
    }

    for (auto& f : pickupRolloffFilters)
    {
        f.coefficients = juce::dsp::IIR::Coefficients<float>::makeLowPass (sampleRate, 5500.0);
        f.reset();
    }
}

void CleanGuitarSynth::renderNextBlock (juce::AudioBuffer<float>& buffer, const juce::MidiBuffer& midiMessages,
                                         int startSample, int numSamples)
{
    // Rendered into a scratch buffer first, not the caller's buffer directly
    // -- that buffer may already hold real input audio, and the pickup/amp
    // colouration below must only ever touch the synth's own contribution.
    scratchBuffer.setSize (buffer.getNumChannels(), numSamples, false, false, true);
    scratchBuffer.clear();

    synth.renderNextBlock (scratchBuffer, midiMessages, 0, numSamples);

    const int numChannels = juce::jmin (scratchBuffer.getNumChannels(), (int) lowCutFilters.size());
    for (int ch = 0; ch < numChannels; ++ch)
    {
        auto* data = scratchBuffer.getWritePointer (ch);
        for (int i = 0; i < numSamples; ++i)
        {
            float s = data[i];
            s = lowCutFilters[(size_t) ch].processSample (s);
            s = pickupPeakFilters[(size_t) ch].processSample (s);
            s = pickupRolloffFilters[(size_t) ch].processSample (s);
            data[i] = s;
        }
    }

    for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
        buffer.addFrom (ch, startSample, scratchBuffer, ch, 0, numSamples);
}
