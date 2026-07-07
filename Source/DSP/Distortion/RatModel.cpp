#include "RatModel.h"
#include "DiodeClipperStage.h"

struct RatModel::ChannelState
{
    // Harder, more abruptly-symmetric silicon clipping than the Tube
    // Screamer's -- the RAT's op-amp feedback-loop diodes clip more
    // decisively, giving its signature aggressive, buzzsaw-like character.
    static constexpr float diodeIs = 6.0e-9f;
    static constexpr float diodeVt = 0.02585f;

    // Fixed clipping-stage capacitor -- the Filter control is a genuinely
    // separate stage (below), not a repurposed clip cap.
    static constexpr float clipCap = 4.7e-9f;

    DiodeClipperStage stage;
    juce::dsp::IIR::Filter<float> filterStage;
    double sampleRate = 44100.0;

    void prepare (double sampleRateIn)
    {
        sampleRate = sampleRateIn;
        stage.setDiodeParameters (diodeIs, diodeVt, 1.0f);
        stage.prepare (sampleRate);

        filterStage.coefficients = juce::dsp::IIR::Coefficients<float>::makeLowPass (sampleRate, 4000.0);
        filterStage.reset();
    }

    void reset()
    {
        stage.reset();
        filterStage.reset();
    }

    void setParameters (float clipResistance, float filterCutoffHz)
    {
        stage.setParameters (clipResistance, clipCap, 0.0f);
        filterStage.coefficients = juce::dsp::IIR::Coefficients<float>::makeLowPass (sampleRate, filterCutoffHz);
    }

    float process (float x)
    {
        const float clipped = stage.process (x);
        return filterStage.processSample (clipped);
    }
};

RatModel::RatModel() = default;
RatModel::~RatModel() = default;

void RatModel::prepare (const juce::dsp::ProcessSpec& spec)
{
    for (auto& ch : channels)
    {
        ch = std::make_unique<ChannelState>();
        ch->prepare (spec.sampleRate);
    }
}

void RatModel::reset()
{
    for (auto& ch : channels)
        if (ch != nullptr)
            ch->reset();
}

void RatModel::setParameters (float driveNormalized, float toneNormalized)
{
    const float drive = juce::jlimit (0.0f, 1.0f, driveNormalized);
    const float tone = juce::jlimit (0.0f, 1.0f, toneNormalized);

    // Drive controls the clipping-stage resistor -- mirrors the real RAT's
    // Distortion pot, which sits in the op-amp's gain-setting feedback path.
    // A much wider range than the Tube Screamer's, reflecting the RAT's
    // huge usable gain span from mild breakup to dense fuzz-like saturation.
    const float clipResistance = juce::jmap (drive, 0.0f, 1.0f, 68000.0f, 100.0f);

    // Filter: a genuine standalone low-pass sweep -- dark/scooped at one
    // extreme, open/bright at the other.
    const float filterCutoffHz = juce::jmap (tone, 0.0f, 1.0f, 700.0f, 9000.0f);

    for (auto& ch : channels)
        if (ch != nullptr)
            ch->setParameters (clipResistance, filterCutoffHz);
}

float RatModel::processSample (int channel, float x)
{
    return channels[(size_t) channel]->process (x);
}
