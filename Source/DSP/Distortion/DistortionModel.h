#pragma once

#include <juce_dsp/juce_dsp.h>

// Common interface for all per-band distortion circuits. Phase 1 ships a
// single placeholder waveshaper behind this interface; later phases swap in
// circuit-accurate WDF models (Fuzz Face, Tube Screamer/Blues Driver, Clean
// Boost) without changing anything upstream of this interface.
class DistortionModel
{
public:
    virtual ~DistortionModel() = default;

    virtual void prepare (const juce::dsp::ProcessSpec& spec) = 0;
    virtual void reset() = 0;

    // driveNormalized and toneNormalized are both 0..1.
    virtual void setParameters (float driveNormalized, float toneNormalized) = 0;

    virtual float processSample (int channel, float x) = 0;
};
