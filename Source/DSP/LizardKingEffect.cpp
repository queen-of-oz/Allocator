#include "LizardKingEffect.h"

void LizardKingEffect::prepare (const juce::dsp::ProcessSpec& spec)
{
    sampleRate = spec.sampleRate;

    for (auto& ch : channels)
    {
        // Harder and more abrupt than any of the per-band fuzz models --
        // this hidden mode is meant to feel over-the-top, not subtle.
        ch.fuzzStage.setDiodeParameters (9.0e-9f, 0.02585f, 1.0f);
        ch.fuzzStage.setParameters (300.0f, 3.3e-9f, 0.0f);
        ch.fuzzStage.prepare (sampleRate);

        // Smooths the sub-octave's raw square-wave voice (same corner as
        // the POG stock effect's own octave-down smoothing filter).
        ch.subOctaveSmooth.coefficients = juce::dsp::IIR::Coefficients<float>::makeLowPass (sampleRate, 1200.0);

        // The "bass-boosted" half of the brief -- a genuine low-shelf gain
        // stage, not just a side effect of the fuzz.
        ch.bassBoost.coefficients = juce::dsp::IIR::Coefficients<float>::makeLowShelf (
            sampleRate, 150.0, 0.707f, juce::Decibels::decibelsToGain (9.0f));

        ch.subOctaveSmooth.reset();
        ch.bassBoost.reset();

        ch.wasNegative = false;
        ch.squareState = 1.0f;
        ch.envelope = 0.0f;
    }
}

void LizardKingEffect::reset()
{
    for (auto& ch : channels)
    {
        ch.fuzzStage.reset();
        ch.subOctaveSmooth.reset();
        ch.bassBoost.reset();

        ch.wasNegative = false;
        ch.squareState = 1.0f;
        ch.envelope = 0.0f;
    }
}

void LizardKingEffect::process (juce::AudioBuffer<float>& buffer)
{
    const int numChannels = juce::jmin (buffer.getNumChannels(), (int) channels.size());
    const int numSamples = buffer.getNumSamples();

    for (int ch = 0; ch < numChannels; ++ch)
    {
        auto& state = channels[(size_t) ch];
        auto* data = buffer.getWritePointer (ch);

        for (int i = 0; i < numSamples; ++i)
        {
            const float dry = data[i];

            // Sub-octave via a zero-crossing frequency divider: a bipolar
            // square wave that flips sign on each rising zero-crossing of
            // the dry input, so it toggles at half the input's rate --
            // the same technique the POG stock effect uses for its own
            // octave-down voice -- scaled by a simple envelope follower so
            // it tracks dynamics instead of buzzing at a constant level.
            const bool isNegative = dry < 0.0f;
            if (state.wasNegative && ! isNegative)
                state.squareState = -state.squareState;
            state.wasNegative = isNegative;

            constexpr float envelopeDecay = 0.999f;
            state.envelope = juce::jmax (std::abs (dry), state.envelope * envelopeDecay);
            const float subOctaveRaw = state.squareState * state.envelope;
            const float subOctave = state.subOctaveSmooth.processSample (subOctaveRaw);

            // Blend dry + sub-octave *before* fuzzing, then boost the low
            // end, then clip the whole blend together -- the classic
            // octave-fuzz topology, not a separate clean/octave layer.
            float blended = 0.6f * dry + 0.6f * subOctave;
            blended = state.bassBoost.processSample (blended);

            data[i] = state.fuzzStage.process (blended);
        }
    }
}
