#include "BandChain.h"
#include "Distortion/DistortionFactory.h"

void BandChain::prepare (const juce::dsp::ProcessSpec& baseSpec,
                          const juce::dsp::ProcessSpec& distortionSpec,
                          int oversampleFactor)
{
    for (int t = 0; t < Params::kNumDistortionTypes; ++t)
    {
        models[(size_t) t] = createDistortionModel (t);
        if (models[(size_t) t] != nullptr)
            models[(size_t) t]->prepare (distortionSpec);
    }

    currentDistType = -1;
    activeModel = nullptr;

    if (oversampleFactor > 1)
    {
        const auto stageFactor = (size_t) (oversampleFactor == 2 ? 1 : 2);
        oversampler = std::make_unique<juce::dsp::Oversampling<float>> (
            baseSpec.numChannels, stageFactor, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR);
        oversampler->initProcessing ((size_t) baseSpec.maximumBlockSize);
        latencySamples = (float) oversampler->getLatencyInSamples();
    }
    else
    {
        oversampler.reset();
        latencySamples = 0.0f;
    }

    dryCopy.setSize ((int) baseSpec.numChannels, (int) baseSpec.maximumBlockSize);
    preLoopCopy.setSize ((int) baseSpec.numChannels, (int) baseSpec.maximumBlockSize);

    stockEffects.prepare (baseSpec);
    pluginHostSlot.prepare (baseSpec.sampleRate, (int) baseSpec.maximumBlockSize);
}

void BandChain::reset()
{
    for (auto& model : models)
        if (model != nullptr)
            model->reset();

    if (oversampler != nullptr)
        oversampler->reset();

    stockEffects.reset();
    pluginHostSlot.reset();
}

void BandChain::setDistortionType (int distTypeIndex)
{
    if (distTypeIndex == currentDistType)
        return;

    currentDistType = distTypeIndex;
    activeModel = models[(size_t) distTypeIndex].get();
}

void BandChain::setParameters (float driveNormalized, float toneNormalized, float levelDb, float dryWetPercent)
{
    if (activeModel != nullptr)
        activeModel->setParameters (driveNormalized, toneNormalized);

    levelGain = juce::Decibels::decibelsToGain (levelDb);
    dryWetMix = juce::jlimit (0.0f, 1.0f, dryWetPercent / 100.0f);
}

void BandChain::setLoopParameters (int loopModeIndex, int stockEffectIndex, float loopMixPercent)
{
    loopMode = loopModeIndex;
    stockEffects.setEffectType (stockEffectIndex);
    loopMix = juce::jlimit (0.0f, 1.0f, loopMixPercent / 100.0f);
}

void BandChain::process (juce::AudioBuffer<float>& buffer)
{
    const int numChannels = buffer.getNumChannels();
    const int numSamples = buffer.getNumSamples();

    dryCopy.setSize (numChannels, numSamples, false, false, true);
    for (int ch = 0; ch < numChannels; ++ch)
        dryCopy.copyFrom (ch, 0, buffer, ch, 0, numSamples);

    if (oversampler != nullptr)
    {
        juce::dsp::AudioBlock<float> block (buffer);
        auto upBlock = oversampler->processSamplesUp (block);

        if (activeModel != nullptr)
        {
            for (size_t ch = 0; ch < upBlock.getNumChannels(); ++ch)
            {
                auto* data = upBlock.getChannelPointer (ch);
                for (size_t i = 0; i < upBlock.getNumSamples(); ++i)
                    data[i] = activeModel->processSample ((int) ch, data[i]);
            }
        }
        // else (None): left untouched, so a bypassed band still incurs the
        // same oversampling round-trip latency as an active one, keeping all
        // bands time-aligned when they're summed back together.

        oversampler->processSamplesDown (block);
    }
    else if (activeModel != nullptr)
    {
        for (int ch = 0; ch < numChannels; ++ch)
        {
            auto* data = buffer.getWritePointer (ch);
            for (int i = 0; i < numSamples; ++i)
                data[i] = activeModel->processSample (ch, data[i]);
        }
    }

    if (loopMode != 0) // not Bypass
    {
        preLoopCopy.setSize (numChannels, numSamples, false, false, true);
        for (int ch = 0; ch < numChannels; ++ch)
            preLoopCopy.copyFrom (ch, 0, buffer, ch, 0, numSamples);

        if (loopMode == 1)
            stockEffects.process (buffer);
        else if (loopMode == 2)
        {
            scratchMidi.clear();
            pluginHostSlot.process (buffer, scratchMidi);
        }

        for (int ch = 0; ch < numChannels; ++ch)
        {
            auto* loopWet = buffer.getWritePointer (ch);
            auto* preLoop = preLoopCopy.getReadPointer (ch);

            for (int i = 0; i < numSamples; ++i)
                loopWet[i] = loopMix * loopWet[i] + (1.0f - loopMix) * preLoop[i];
        }
    }

    for (int ch = 0; ch < numChannels; ++ch)
    {
        auto* wet = buffer.getWritePointer (ch);
        auto* dry = dryCopy.getReadPointer (ch);

        for (int i = 0; i < numSamples; ++i)
            wet[i] = levelGain * (dryWetMix * wet[i] + (1.0f - dryWetMix) * dry[i]);
    }
}
