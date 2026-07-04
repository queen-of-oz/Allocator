#include "TubeScreamerModel.h"
#include "DiodeClipperStage.h"

struct TubeScreamerModel::ChannelState
{
    static constexpr float diodeIs = 2.52e-9f;
    static constexpr float diodeVt = 0.02585f;

    DiodeClipperStage stage;

    void prepare (double sampleRate)
    {
        stage.setDiodeParameters (diodeIs, diodeVt, 1.0f);
        stage.prepare (sampleRate);
    }

    void reset() { stage.reset(); }

    void setParameters (float clipResistance, float toneCap, float biasVoltage)
    {
        stage.setParameters (clipResistance, toneCap, biasVoltage);
    }

    float process (float x) { return stage.process (x); }
};

TubeScreamerModel::TubeScreamerModel (bool asymmetricBluesDriverStyle)
    : asymmetric (asymmetricBluesDriverStyle)
{
}

TubeScreamerModel::~TubeScreamerModel() = default;

void TubeScreamerModel::prepare (const juce::dsp::ProcessSpec& spec)
{
    for (auto& ch : channels)
    {
        ch = std::make_unique<ChannelState>();
        ch->prepare (spec.sampleRate);
    }
}

void TubeScreamerModel::reset()
{
    for (auto& ch : channels)
        if (ch != nullptr)
            ch->reset();
}

void TubeScreamerModel::setParameters (float driveNormalized, float toneNormalized)
{
    const float drive = juce::jlimit (0.0f, 1.0f, driveNormalized);
    const float tone = juce::jlimit (0.0f, 1.0f, toneNormalized);

    // Drive controls the clipping-stage resistor (mirrors the real TS9/Blues
    // Driver drive pot, which literally sits in series feeding the clipper):
    // lower resistance -> more current into the diodes -> harder clipping.
    const float clipResistance = juce::jmap (drive, 0.0f, 1.0f, 47000.0f, 220.0f);

    // Tone shifts the shunt capacitor's corner frequency.
    const float toneCap = juce::jmap (tone, 0.0f, 1.0f, 1.0e-9f, 47.0e-9f);

    const float dcBias = asymmetric ? juce::jmap (drive, 0.0f, 1.0f, 0.0f, 0.15f) : 0.0f;

    for (auto& ch : channels)
        if (ch != nullptr)
            ch->setParameters (clipResistance, toneCap, dcBias);
}

float TubeScreamerModel::processSample (int channel, float x)
{
    return channels[(size_t) channel]->process (x);
}
