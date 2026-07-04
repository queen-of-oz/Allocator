#pragma once

#include <array>
#include <memory>
#include <juce_dsp/juce_dsp.h>
#include "../Parameters/Params.h"
#include "Distortion/DistortionModel.h"
#include "FxLoop/PluginHostSlot.h"
#include "FxLoop/StockEffects.h"

// Owns one band's distortion stage, FX loop (built-in stock effect or a
// hosted third-party plugin), and per-band dry/wet mix. The loop sits between
// the distortion stage and the outer dry/wet mix, with its own inner
// Loop Mix blend against the pre-loop (post-distortion) signal.
//
// All distortion-type variants are constructed once in prepare() rather than
// lazily when the type parameter changes, since the real WDF circuit models
// are non-trivial to build and switching types can happen from the audio
// thread (via a live parameter change) -- setDistortionType only ever swaps
// a non-owning pointer at that point.
//
// Oversampling factor is fixed for the current prepare() cycle (like sample
// rate itself) rather than hot-swappable mid-stream: changing it safely would
// need re-deriving every WDF model's sample-rate-dependent coefficients and
// reporting new latency to the host, which isn't safe to do reactively from
// the audio thread. In practice this means changing the Oversampling
// parameter while playing takes effect on the next transport stop/start
// (i.e. the next time the host calls prepareToPlay), not instantly.
class BandChain
{
public:
    // distortionSpec.sampleRate should already reflect the oversampled rate
    // (baseSpec.sampleRate * oversampleFactor) when oversampleFactor > 1.
    void prepare (const juce::dsp::ProcessSpec& baseSpec,
                  const juce::dsp::ProcessSpec& distortionSpec,
                  int oversampleFactor);
    void reset();

    // distTypeIndex matches Params::distortionTypeChoices.
    void setDistortionType (int distTypeIndex);
    void setParameters (float driveNormalized, float toneNormalized, float levelDb, float dryWetPercent);

    // loopModeIndex matches Params::loopModeChoices, stockEffectIndex matches
    // Params::stockEffectChoices.
    void setLoopParameters (int loopModeIndex, int stockEffectIndex, float loopMixPercent);

    void process (juce::AudioBuffer<float>& buffer);

    float getLatencySamples() const { return latencySamples; }

    PluginHostSlot& getPluginHostSlot() { return pluginHostSlot; }

private:
    std::array<std::unique_ptr<DistortionModel>, Params::kNumDistortionTypes> models;
    DistortionModel* activeModel = nullptr;
    int currentDistType = -1;

    std::unique_ptr<juce::dsp::Oversampling<float>> oversampler;
    float latencySamples = 0.0f;

    int loopMode = 0;
    StockEffects stockEffects;
    PluginHostSlot pluginHostSlot;
    float loopMix = 1.0f;
    juce::AudioBuffer<float> preLoopCopy;
    juce::MidiBuffer scratchMidi;

    float levelGain = 1.0f;
    float dryWetMix = 1.0f;

    juce::AudioBuffer<float> dryCopy;
};
