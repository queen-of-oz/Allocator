#include "FuzzFaceModel.h"
#include "DiodeClipperStage.h"

struct FuzzFaceModel::ChannelState
{
    // Passive diode-clipper cells can only attenuate/clip, never amplify, so
    // a fixed makeup gain compensates for the (unmodeled) transistor gain
    // between stages. Overall loudness is expected to need the band's Level
    // trim to become usable -- this circuit is about clipping character, not
    // absolute level.
    static constexpr float interStageGain = 4.0f;

    DiodeClipperStage stage1;
    DiodeClipperStage stage2;

    void prepare (double sampleRate)
    {
        stage1.prepare (sampleRate);
        stage2.prepare (sampleRate);
    }

    void reset()
    {
        stage1.reset();
        stage2.reset();
    }

    void setDiodeParameters (float Is, float Vt)
    {
        stage1.setDiodeParameters (Is, Vt, 1.0f);
        stage2.setDiodeParameters (Is, Vt, 1.0f);
    }

    void setParameters (float clipResistance1, float clipResistance2, float sharedCap, float biasVoltage)
    {
        stage1.setParameters (clipResistance1, sharedCap, 0.0f);
        stage2.setParameters (clipResistance2, sharedCap, biasVoltage);
    }

    float process (float x)
    {
        const float stage1Out = stage1.process (x);
        return stage2.process (stage1Out * interStageGain);
    }
};

FuzzFaceModel::FuzzFaceModel (bool siliconTransistors)
    : isSilicon (siliconTransistors)
{
}

FuzzFaceModel::~FuzzFaceModel() = default;

void FuzzFaceModel::prepare (const juce::dsp::ProcessSpec& spec)
{
    // Germanium: higher reverse saturation current -> lower forward voltage
    // drop -> the characteristically softer, lower-headroom germanium fuzz
    // clip. Silicon: matches a standard signal diode (as used for the Tube
    // Screamer/Blues Driver model), giving a harder, later-onset clip.
    const float Is = isSilicon ? 2.52e-9f : 5.0e-6f;
    constexpr float Vt = 0.02585f;

    for (auto& ch : channels)
    {
        ch = std::make_unique<ChannelState>();
        ch->setDiodeParameters (Is, Vt);
        ch->prepare (spec.sampleRate);
    }
}

void FuzzFaceModel::reset()
{
    for (auto& ch : channels)
        if (ch != nullptr)
            ch->reset();
}

void FuzzFaceModel::setParameters (float driveNormalized, float toneNormalized)
{
    const float drive = juce::jlimit (0.0f, 1.0f, driveNormalized);

    // The real Fuzz Face has no tone control (just Volume and Fuzz); this
    // shared inter-stage capacitor gives the repurposed "tone" knob a useful,
    // if not historically accurate, low-end/brightness effect.
    const float tone = juce::jlimit (0.0f, 1.0f, toneNormalized);

    const float clipResistance1 = juce::jmap (drive, 0.0f, 1.0f, 22000.0f, 470.0f);
    const float clipResistance2 = juce::jmap (drive, 0.0f, 1.0f, 10000.0f, 220.0f);
    const float sharedCap = juce::jmap (tone, 0.0f, 1.0f, 4.7e-9f, 100.0e-9f);
    const float bias = juce::jmap (drive, 0.0f, 1.0f, 0.0f, 0.25f);

    for (auto& ch : channels)
        if (ch != nullptr)
            ch->setParameters (clipResistance1, clipResistance2, sharedCap, bias);
}

float FuzzFaceModel::processSample (int channel, float x)
{
    return channels[(size_t) channel]->process (x);
}
