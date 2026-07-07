#pragma once

#include <array>
#include <memory>
#include "DistortionModel.h"

// Approximation of the Boss DS-1: a single op-amp gain stage into a
// symmetric silicon diode clipper (see DiodeClipperStage), tuned harder
// than the Tube Screamer for the DS-1's signature aggressive, fizzy-topped
// character. The real DS-1's Tone control is a passive treble/bass blend
// network (not a simple filter sweep), modeled here the same way as
// BigMuffModel's Tone stage -- a crossfade between a low-pass and a
// high-pass path off the already-clipped signal -- but as a single clipping
// stage rather than Big Muff's cascaded two, since the real DS-1 circuit
// only has one clipping gain stage.
class BossDS1Model : public DistortionModel
{
public:
    BossDS1Model();
    ~BossDS1Model() override;

    void prepare (const juce::dsp::ProcessSpec& spec) override;
    void reset() override;
    void setParameters (float driveNormalized, float toneNormalized) override;
    float processSample (int channel, float x) override;

private:
    struct ChannelState;
    std::array<std::unique_ptr<ChannelState>, 2> channels;
};
