#pragma once

#include <array>
#include <memory>
#include "DistortionModel.h"

// Approximation of the Electro-Harmonix Big Muff Pi. Unlike Fuzz Face (a
// two-transistor circuit chowdsp_wdf has no BJT element to model directly),
// the Big Muff's actual topology -- two cascaded clipping gain stages, each
// an op-amp/transistor stage with a symmetric silicon diode pair across the
// feedback path -- maps closely onto two cascaded WDF diode clipper cells
// (see DiodeClipperStage), so this one is a closer structural match to the
// real circuit than the transistor-based fuzz models are.
//
// The Tone control is modeled as the real circuit's own passive tone stack:
// a crossfade between a low-pass and a high-pass path from the same
// (already clipped) signal. At the midpoint neither path dominates, which
// is what produces the Big Muff's famous scooped-mids character -- this is
// a deliberately separate stage from the clipping caps (unlike the
// Fuzz Face/Tube Screamer models here, which repurpose their shared cap as
// a stand-in tone control), matching the real circuit's actual two-stage
// structure (clip, then tone) more directly.
class BigMuffModel : public DistortionModel
{
public:
    BigMuffModel();
    ~BigMuffModel() override;

    void prepare (const juce::dsp::ProcessSpec& spec) override;
    void reset() override;
    void setParameters (float driveNormalized, float toneNormalized) override;
    float processSample (int channel, float x) override;

private:
    struct ChannelState;
    std::array<std::unique_ptr<ChannelState>, 2> channels;
};
