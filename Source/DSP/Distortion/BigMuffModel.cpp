#include "BigMuffModel.h"
#include "DiodeClipperStage.h"

struct BigMuffModel::ChannelState
{
    // Symmetric silicon clipping -- harder and more sustained/compressed
    // than the Fuzz Face's germanium curve, matching the Big Muff's
    // famously thick, sustained clipping character.
    static constexpr float diodeIs = 4.5e-9f;
    static constexpr float diodeVt = 0.02585f;
    static constexpr float interStageGain = 6.0f;

    // Fixed clipping-stage capacitor -- on the real circuit this sets the
    // clipper's own corner frequency and isn't touched by the Tone knob
    // (Tone is a separate stage, modeled below).
    static constexpr float clipCap = 3.3e-9f;

    DiodeClipperStage stage1;
    DiodeClipperStage stage2;

    juce::dsp::IIR::Filter<float> toneLowPass;
    juce::dsp::IIR::Filter<float> toneHighPass;
    float toneBlend = 0.5f;

    void prepare (double sampleRate)
    {
        stage1.setDiodeParameters (diodeIs, diodeVt, 1.0f);
        stage2.setDiodeParameters (diodeIs, diodeVt, 1.0f);
        stage1.prepare (sampleRate);
        stage2.prepare (sampleRate);

        toneLowPass.coefficients = juce::dsp::IIR::Coefficients<float>::makeLowPass (sampleRate, 300.0f);
        toneHighPass.coefficients = juce::dsp::IIR::Coefficients<float>::makeHighPass (sampleRate, 1200.0f);
        toneLowPass.reset();
        toneHighPass.reset();
    }

    void reset()
    {
        stage1.reset();
        stage2.reset();
        toneLowPass.reset();
        toneHighPass.reset();
    }

    void setParameters (float clipResistance1, float clipResistance2, float toneBlendIn)
    {
        stage1.setParameters (clipResistance1, clipCap, 0.0f);
        stage2.setParameters (clipResistance2, clipCap, 0.0f);
        toneBlend = toneBlendIn;
    }

    float process (float x)
    {
        const float stage1Out = stage1.process (x);
        const float clipped = stage2.process (stage1Out * interStageGain);

        const float low = toneLowPass.processSample (clipped);
        const float high = toneHighPass.processSample (clipped);

        // Crossfading a low-pass and a high-pass path from the same signal
        // -- at the midpoint neither dominates, producing the scoop.
        return (1.0f - toneBlend) * low + toneBlend * high;
    }
};

BigMuffModel::BigMuffModel() = default;
BigMuffModel::~BigMuffModel() = default;

void BigMuffModel::prepare (const juce::dsp::ProcessSpec& spec)
{
    for (auto& ch : channels)
    {
        ch = std::make_unique<ChannelState>();
        ch->prepare (spec.sampleRate);
    }
}

void BigMuffModel::reset()
{
    for (auto& ch : channels)
        if (ch != nullptr)
            ch->reset();
}

void BigMuffModel::setParameters (float driveNormalized, float toneNormalized)
{
    const float drive = juce::jlimit (0.0f, 1.0f, driveNormalized);
    const float tone = juce::jlimit (0.0f, 1.0f, toneNormalized);

    const float clipResistance1 = juce::jmap (drive, 0.0f, 1.0f, 15000.0f, 300.0f);
    const float clipResistance2 = juce::jmap (drive, 0.0f, 1.0f, 15000.0f, 300.0f);

    for (auto& ch : channels)
        if (ch != nullptr)
            ch->setParameters (clipResistance1, clipResistance2, tone);
}

float BigMuffModel::processSample (int channel, float x)
{
    return channels[(size_t) channel]->process (x);
}
