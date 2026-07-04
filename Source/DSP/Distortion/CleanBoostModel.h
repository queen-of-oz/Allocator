#pragma once

#include <array>
#include "DistortionModel.h"

// A clean boost is essentially just a gain stage (real op-amp non-inverting
// boost circuits stay linear across their whole useful range) plus DC
// blocking. No WDF circuit modeling is needed here -- unlike the other
// circuits, this one is intentionally near-transparent. The safety clip only
// engages once the signal is pushed past 0 dBFS, so ordinary boost settings
// stay genuinely clean.
class CleanBoostModel : public DistortionModel
{
public:
    void prepare (const juce::dsp::ProcessSpec& spec) override
    {
        for (auto& blocker : dcBlockers)
        {
            blocker.prepare (spec);
            blocker.coefficients = juce::dsp::IIR::Coefficients<float>::makeHighPass ((float) spec.sampleRate, 20.0f);
        }
    }

    void reset() override
    {
        for (auto& blocker : dcBlockers)
            blocker.reset();
    }

    void setParameters (float driveNormalized, float /*toneNormalized*/) override
    {
        const float boostDb = juce::jmap (juce::jlimit (0.0f, 1.0f, driveNormalized), 0.0f, 24.0f);
        gain = juce::Decibels::decibelsToGain (boostDb);
    }

    float processSample (int channel, float x) override
    {
        const float boosted = dcBlockers[(size_t) channel].processSample (x) * gain;

        constexpr float threshold = 1.0f;
        const float magnitude = std::abs (boosted);

        if (magnitude <= threshold)
            return boosted;

        const float sign = boosted < 0.0f ? -1.0f : 1.0f;
        return sign * (threshold + std::tanh (magnitude - threshold));
    }

private:
    float gain = 1.0f;
    std::array<juce::dsp::IIR::Filter<float>, 2> dcBlockers;
};
