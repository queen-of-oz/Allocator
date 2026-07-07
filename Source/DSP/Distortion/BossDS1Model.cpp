#include "BossDS1Model.h"
#include "DiodeClipperStage.h"

struct BossDS1Model::ChannelState
{
    // Harder and more abruptly-clipping than the Tube Screamer's curve --
    // the DS-1's higher-gain single stage produces its signature aggressive,
    // fizzy-topped distortion rather than a smooth overdrive breakup.
    static constexpr float diodeIs = 8.0e-9f;
    static constexpr float diodeVt = 0.02585f;

    // Fixed clipping-stage capacitor -- Tone is a genuinely separate stage
    // (below), same reasoning as BigMuffModel/RatModel.
    static constexpr float clipCap = 2.2e-9f;

    DiodeClipperStage stage;
    juce::dsp::IIR::Filter<float> toneLowPass;
    juce::dsp::IIR::Filter<float> toneHighPass;
    float toneBlend = 0.5f;

    void prepare (double sampleRate)
    {
        stage.setDiodeParameters (diodeIs, diodeVt, 1.0f);
        stage.prepare (sampleRate);

        toneLowPass.coefficients = juce::dsp::IIR::Coefficients<float>::makeLowPass (sampleRate, 900.0);
        toneHighPass.coefficients = juce::dsp::IIR::Coefficients<float>::makeHighPass (sampleRate, 1800.0);
        toneLowPass.reset();
        toneHighPass.reset();
    }

    void reset()
    {
        stage.reset();
        toneLowPass.reset();
        toneHighPass.reset();
    }

    void setParameters (float clipResistance, float toneBlendIn)
    {
        stage.setParameters (clipResistance, clipCap, 0.0f);
        toneBlend = toneBlendIn;
    }

    float process (float x)
    {
        const float clipped = stage.process (x);
        const float low = toneLowPass.processSample (clipped);
        const float high = toneHighPass.processSample (clipped);

        // Crossfading a low-pass and a high-pass path from the same clipped
        // signal -- same technique as BigMuffModel's scoop, but a punchier
        // midrange balance (higher corners) matching the DS-1's brighter,
        // less deeply-scooped voicing than the Big Muff.
        return (1.0f - toneBlend) * low + toneBlend * high;
    }
};

BossDS1Model::BossDS1Model() = default;
BossDS1Model::~BossDS1Model() = default;

void BossDS1Model::prepare (const juce::dsp::ProcessSpec& spec)
{
    for (auto& ch : channels)
    {
        ch = std::make_unique<ChannelState>();
        ch->prepare (spec.sampleRate);
    }
}

void BossDS1Model::reset()
{
    for (auto& ch : channels)
        if (ch != nullptr)
            ch->reset();
}

void BossDS1Model::setParameters (float driveNormalized, float toneNormalized)
{
    const float drive = juce::jlimit (0.0f, 1.0f, driveNormalized);
    const float tone = juce::jlimit (0.0f, 1.0f, toneNormalized);

    const float clipResistance = juce::jmap (drive, 0.0f, 1.0f, 33000.0f, 220.0f);

    for (auto& ch : channels)
        if (ch != nullptr)
            ch->setParameters (clipResistance, tone);
}

float BossDS1Model::processSample (int channel, float x)
{
    return channels[(size_t) channel]->process (x);
}
