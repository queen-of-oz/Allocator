#pragma once

#include <array>
#include <memory>
#include "DistortionModel.h"

// Approximation of a two-transistor Fuzz Face using two cascaded WDF diode
// clipper stages (see DiodeClipperStage) with germanium- or silicon-typical
// diode constants and a drive-dependent DC bias between stages standing in
// for the "starve"/bias-shift character.
//
// IMPORTANT LIMITATION: this is not a literal transistor-level circuit model.
// chowdsp_wdf has no BJT/transistor element, and the real Fuzz Face's
// distinctive behavior (its famous sensitivity to the guitar's pickup
// impedance, "cleaning up" as you roll back the guitar volume, bias-starved
// gating) comes from a feedback-coupled multi-port transistor nonlinearity
// that isn't represented here. Building that from scratch would mean
// hand-deriving a BJT WDF adaptor -- a serious DSP research project in its
// own right, flagged in the architecture plan as the single riskiest piece
// of DSP work in this project. This model captures the gross two-stage
// clipping character; it does not capture the input-impedance interaction.
class FuzzFaceModel : public DistortionModel
{
public:
    explicit FuzzFaceModel (bool siliconTransistors);
    ~FuzzFaceModel() override;

    void prepare (const juce::dsp::ProcessSpec& spec) override;
    void reset() override;
    void setParameters (float driveNormalized, float toneNormalized) override;
    float processSample (int channel, float x) override;

private:
    struct ChannelState;
    std::array<std::unique_ptr<ChannelState>, 2> channels;
    const bool isSilicon;
};
