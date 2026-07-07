#pragma once

#include <array>
#include <memory>
#include "DistortionModel.h"

// Pro Co RAT: an LM308 op-amp gain stage into a symmetric silicon diode
// clipper in its feedback loop -- harder and more abruptly-clipping than
// the Tube Screamer's softer curve, with a much wider usable gain range
// (from a mild edge-of-breakup growl up to a dense, buzzsaw wall of
// fuzz-like saturation). The RAT's signature "Filter" control is a genuine
// standalone low-pass sweep, unlike the Fuzz Face/Tube Screamer models here
// which repurpose their shared clipping cap as a stand-in tone control --
// fully dark/scooped at one extreme, fully open/bright at the other,
// matching the real circuit's separate post-clip filter stage.
class RatModel : public DistortionModel
{
public:
    RatModel();
    ~RatModel() override;

    void prepare (const juce::dsp::ProcessSpec& spec) override;
    void reset() override;
    void setParameters (float driveNormalized, float toneNormalized) override;
    float processSample (int channel, float x) override;

private:
    struct ChannelState;
    std::array<std::unique_ptr<ChannelState>, 2> channels;
};
