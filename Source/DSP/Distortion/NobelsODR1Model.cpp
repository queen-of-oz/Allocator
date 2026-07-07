#include "NobelsODR1Model.h"
#include "DiodeClipperStage.h"

struct NobelsODR1Model::ChannelState
{
    // Soft, low-onset clipping -- this circuit's transparency comes from the
    // clean/clipped blend architecture (below), not from a harsh curve, so
    // the clipping itself stays gentle even at full drive.
    static constexpr float diodeIs = 1.2e-9f;
    static constexpr float diodeVt = 0.02585f;
    static constexpr float clipCap = 10.0e-9f;

    // Fixed blend ratio -- the real circuit has no separate "blend" knob;
    // what actually shifts the character from clean-ish to driven is the
    // clipped path's own pre-gain (see setParameters), while the clean path
    // stays at constant amplitude the whole time.
    static constexpr float cleanMixLevel = 0.4f;
    static constexpr float clippedMixLevel = 0.8f;

    DiodeClipperStage stage;
    juce::dsp::IIR::Filter<float> toneShelf;
    double sampleRate = 44100.0;
    float preGain = 1.0f;

    void prepare (double sampleRateIn)
    {
        sampleRate = sampleRateIn;
        stage.setDiodeParameters (diodeIs, diodeVt, 1.0f);
        stage.prepare (sampleRate);
        stage.setParameters (10000.0f, clipCap, 0.0f);

        toneShelf.coefficients = juce::dsp::IIR::Coefficients<float>::makeHighShelf (sampleRate, 2000.0, 0.707f, 1.0f);
        toneShelf.reset();
    }

    void reset()
    {
        stage.reset();
        toneShelf.reset();
    }

    void setParameters (float preGainIn, float shelfGainDb)
    {
        preGain = preGainIn;
        toneShelf.coefficients = juce::dsp::IIR::Coefficients<float>::makeHighShelf (
            sampleRate, 2000.0, 0.707f, juce::Decibels::decibelsToGain (shelfGainDb));
    }

    float process (float x)
    {
        const float clipped = stage.process (x * preGain);

        // A constant clean path plus a separately-driven clipped path --
        // the note's fundamental never fully disappears, which is the
        // "transparent" character this circuit is known for.
        const float blended = cleanMixLevel * x + clippedMixLevel * clipped;

        return toneShelf.processSample (blended);
    }
};

NobelsODR1Model::NobelsODR1Model() = default;
NobelsODR1Model::~NobelsODR1Model() = default;

void NobelsODR1Model::prepare (const juce::dsp::ProcessSpec& spec)
{
    for (auto& ch : channels)
    {
        ch = std::make_unique<ChannelState>();
        ch->prepare (spec.sampleRate);
    }
}

void NobelsODR1Model::reset()
{
    for (auto& ch : channels)
        if (ch != nullptr)
            ch->reset();
}

void NobelsODR1Model::setParameters (float driveNormalized, float toneNormalized)
{
    const float drive = juce::jlimit (0.0f, 1.0f, driveNormalized);
    const float tone = juce::jlimit (0.0f, 1.0f, toneNormalized);

    // Drive controls the clipped path's own pre-gain (mirrors the real
    // circuit's Drive pot, feeding the clipping stage harder) -- the clean
    // path is untouched, so raising drive shifts the blend toward more
    // clipped content rather than clipping the whole signal harder.
    const float preGain = juce::jmap (drive, 0.0f, 1.0f, 1.0f, 6.0f);

    // Tone is a treble shelf (boost/cut), not a full low-pass sweep --
    // matches the real ODR-1's simpler brightness control.
    const float shelfGainDb = juce::jmap (tone, 0.0f, 1.0f, -6.0f, 6.0f);

    for (auto& ch : channels)
        if (ch != nullptr)
            ch->setParameters (preGain, shelfGainDb);
}

float NobelsODR1Model::processSample (int channel, float x)
{
    return channels[(size_t) channel]->process (x);
}
