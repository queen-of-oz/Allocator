#pragma once

#include <array>
#include <memory>
#include "DistortionModel.h"

// Approximation of the Boss FZ-1(W)-style fuzz: like FuzzFaceModel, this is
// two cascaded WDF diode clipper stages (see DiodeClipperStage), but tuned
// for a harder-clipping, more compressed "modern fuzz" voicing than the
// vintage two-transistor Fuzz Face, plus a "Fat" low-end emphasis on the
// tone control (Boss's own Waza Craft fuzz pedals typically add a low-end
// tightness/fatness control alongside the classic fuzz/volume knobs).
//
// Same limitation as FuzzFaceModel: this is not a literal transistor-level
// circuit model (chowdsp_wdf has no BJT element) -- it captures the gross
// two-stage clipping character, not the real circuit's transistor-level
// interactions.
class BossFZ1Model : public DistortionModel
{
public:
    BossFZ1Model();
    ~BossFZ1Model() override;

    void prepare (const juce::dsp::ProcessSpec& spec) override;
    void reset() override;
    void setParameters (float driveNormalized, float toneNormalized) override;
    float processSample (int channel, float x) override;

private:
    struct ChannelState;
    std::array<std::unique_ptr<ChannelState>, 2> channels;
};
