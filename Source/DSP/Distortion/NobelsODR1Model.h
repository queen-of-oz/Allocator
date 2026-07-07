#pragma once

#include <array>
#include <memory>
#include "DistortionModel.h"

// Approximation of the Nobels ODR-1: a "transparent" overdrive, famous as an
// affordable stand-in for Klon-style circuits. Unlike every other model
// here -- which run the whole signal through a single clipping path -- the
// ODR-1's defining trait is a parallel blend of a constant clean path with a
// separately-driven clipped path, so the fundamental/note definition never
// fully disappears even at high drive (this is what "transparent" means for
// this style of overdrive, versus a Tube Screamer/RAT's full-wet clip).
// Modeled here as the same WDF diode clipper cell (see DiodeClipperStage),
// fed by a drive-controlled pre-gain and summed with a fixed proportion of
// the unclipped input, followed by a treble-shelf Tone stage (the real
// ODR-1's Tone control boosts/cuts high end rather than sweeping a full
// low-pass, unlike the RAT's Filter).
class NobelsODR1Model : public DistortionModel
{
public:
    NobelsODR1Model();
    ~NobelsODR1Model() override;

    void prepare (const juce::dsp::ProcessSpec& spec) override;
    void reset() override;
    void setParameters (float driveNormalized, float toneNormalized) override;
    float processSample (int channel, float x) override;

private:
    struct ChannelState;
    std::array<std::unique_ptr<ChannelState>, 2> channels;
};
