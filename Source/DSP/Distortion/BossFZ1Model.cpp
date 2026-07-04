#include "BossFZ1Model.h"
#include "DiodeClipperStage.h"

struct BossFZ1Model::ChannelState
{
    // Lower Is / harder onset than the Tube Screamer/Fuzz Face-Si diode
    // constants -- a more compressed, harder-edged "modern fuzz" voicing.
    static constexpr float diodeIs = 8.0e-10f;
    static constexpr float diodeVt = 0.02585f;

    // Passive-only clipper cells can't provide the real circuit's
    // transistor gain; this makeup gain keeps the cascade usably loud.
    static constexpr float interStageGain = 5.0f;

    DiodeClipperStage stage1;
    DiodeClipperStage stage2;

    void prepare (double sampleRate)
    {
        stage1.setDiodeParameters (diodeIs, diodeVt, 1.0f);
        stage2.setDiodeParameters (diodeIs, diodeVt, 1.0f);
        stage1.prepare (sampleRate);
        stage2.prepare (sampleRate);
    }

    void reset()
    {
        stage1.reset();
        stage2.reset();
    }

    void setParameters (float clipResistance1, float clipResistance2, float fatCap, float biasVoltage)
    {
        stage1.setParameters (clipResistance1, fatCap, 0.0f);
        stage2.setParameters (clipResistance2, fatCap, biasVoltage);
    }

    float process (float x)
    {
        const float stage1Out = stage1.process (x);
        return stage2.process (stage1Out * interStageGain);
    }
};

BossFZ1Model::BossFZ1Model() = default;
BossFZ1Model::~BossFZ1Model() = default;

void BossFZ1Model::prepare (const juce::dsp::ProcessSpec& spec)
{
    for (auto& ch : channels)
    {
        ch = std::make_unique<ChannelState>();
        ch->prepare (spec.sampleRate);
    }
}

void BossFZ1Model::reset()
{
    for (auto& ch : channels)
        if (ch != nullptr)
            ch->reset();
}

void BossFZ1Model::setParameters (float driveNormalized, float toneNormalized)
{
    const float drive = juce::jlimit (0.0f, 1.0f, driveNormalized);

    // "Fat" control: a bassier capacitor range than the Fuzz Face/Tube
    // Screamer models, standing in for Boss's low-end tightness/fatness
    // control on their Waza Craft fuzz pedals.
    const float fat = juce::jlimit (0.0f, 1.0f, toneNormalized);

    const float clipResistance1 = juce::jmap (drive, 0.0f, 1.0f, 18000.0f, 330.0f);
    const float clipResistance2 = juce::jmap (drive, 0.0f, 1.0f, 8000.0f, 180.0f);
    const float fatCap = juce::jmap (fat, 0.0f, 1.0f, 10.0e-9f, 220.0e-9f);
    const float bias = juce::jmap (drive, 0.0f, 1.0f, 0.0f, 0.2f);

    for (auto& ch : channels)
        if (ch != nullptr)
            ch->setParameters (clipResistance1, clipResistance2, fatCap, bias);
}

float BossFZ1Model::processSample (int channel, float x)
{
    return channels[(size_t) channel]->process (x);
}
