#pragma once

#include <array>
#include <juce_dsp/juce_dsp.h>
#include "../Parameters/Params.h"

// Cascaded Linkwitz-Riley (LR4, 24 dB/oct) crossover ladder. Each node splits
// "everything below freq" from "everything above" and feeds the high output
// forward to the next node, so summing all band outputs reconstructs a flat
// response. All Params::kMaxCrossovers nodes are always prepared/allocated;
// only the first (numActiveBands - 1) are actually used per block, so
// changing the active band count never touches unprepared filter state.
class CrossoverTree
{
public:
    void prepare (const juce::dsp::ProcessSpec& spec);
    void reset();

    void setCrossoverFrequency (int crossoverIndex, float frequencyHz);

    // input and each of bandBuffers[0..numActiveBands-1] must already be
    // sized to (channels, input.getNumSamples()) with no allocation needed.
    void process (const juce::AudioBuffer<float>& input,
                   std::array<juce::AudioBuffer<float>, Params::kMaxBands>& bandBuffers,
                   int numActiveBands);

private:
    std::array<juce::dsp::LinkwitzRileyFilter<float>, Params::kMaxCrossovers> nodes;
    juce::AudioBuffer<float> remainder;
};
