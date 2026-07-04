#pragma once

#include <array>
#include <memory>
#include "DistortionModel.h"

// WDF model of the classic op-amp diode-clipper stage shared by the Tube
// Screamer (TS9) and Blues Driver: a drive-controlled series resistor into a
// shunt capacitor (tone corner), clipped by an antiparallel diode pair
// (chowdsp_wdf's closed-form Lambert-W DiodePairT). Blues Driver's asymmetric
// clipping character is approximated with a small DC bias into the
// (symmetric) diode pair -- chowdsp_wdf's DiodePairT only models symmetric
// pairs, and a genuinely asymmetric pair would need a custom nonlinear solve,
// which is out of scope here.
class TubeScreamerModel : public DistortionModel
{
public:
    explicit TubeScreamerModel (bool asymmetricBluesDriverStyle);
    ~TubeScreamerModel() override;

    void prepare (const juce::dsp::ProcessSpec& spec) override;
    void reset() override;
    void setParameters (float driveNormalized, float toneNormalized) override;
    float processSample (int channel, float x) override;

private:
    struct ChannelState;
    std::array<std::unique_ptr<ChannelState>, 2> channels;
    const bool asymmetric;
};
