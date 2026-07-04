#include "CrossoverTree.h"

void CrossoverTree::prepare (const juce::dsp::ProcessSpec& spec)
{
    for (auto& node : nodes)
    {
        node.prepare (spec);
        node.reset();
    }

    remainder.setSize ((int) spec.numChannels, (int) spec.maximumBlockSize);
}

void CrossoverTree::reset()
{
    for (auto& node : nodes)
        node.reset();
}

void CrossoverTree::setCrossoverFrequency (int crossoverIndex, float frequencyHz)
{
    jassert (juce::isPositiveAndNotGreaterThan (crossoverIndex, Params::kMaxCrossovers - 1));
    nodes[(size_t) crossoverIndex].setCutoffFrequency (frequencyHz);
}

void CrossoverTree::process (const juce::AudioBuffer<float>& input,
                              std::array<juce::AudioBuffer<float>, Params::kMaxBands>& bandBuffers,
                              int numActiveBands)
{
    const int numSamples = input.getNumSamples();
    const int numChannels = input.getNumChannels();
    const int numActiveCrossovers = juce::jmax (0, numActiveBands - 1);

    remainder.setSize (numChannels, numSamples, false, false, true);

    for (int ch = 0; ch < numChannels; ++ch)
        remainder.copyFrom (ch, 0, input, ch, 0, numSamples);

    for (int c = 0; c < numActiveCrossovers; ++c)
    {
        auto& node = nodes[(size_t) c];
        auto& lowBuffer = bandBuffers[(size_t) c];

        for (int ch = 0; ch < numChannels; ++ch)
        {
            auto* remainderData = remainder.getWritePointer (ch);
            auto* lowData = lowBuffer.getWritePointer (ch);

            for (int i = 0; i < numSamples; ++i)
            {
                float low, high;
                node.processSample (ch, remainderData[i], low, high);
                lowData[i] = low;
                remainderData[i] = high;
            }
        }
    }

    auto& topBandBuffer = bandBuffers[(size_t) (numActiveBands - 1)];
    for (int ch = 0; ch < numChannels; ++ch)
        topBandBuffer.copyFrom (ch, 0, remainder, ch, 0, numSamples);
}
