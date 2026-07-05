#include "PluginProcessor.h"
#include "PluginEditor.h"

MultibandFuzzSplitterProcessor::MultibandFuzzSplitterProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMETERS", Params::createParameterLayout())
{
    juce::addDefaultFormatsToManager (formatManager);

    numActiveBandsParam = apvts.getRawParameterValue (Params::numActiveBandsID);
    inputGainParam = apvts.getRawParameterValue (Params::inputGainID);
    outputGainParam = apvts.getRawParameterValue (Params::outputGainID);
    dryWetGlobalParam = apvts.getRawParameterValue (Params::dryWetGlobalID);
    oversamplingFactorParam = apvts.getRawParameterValue (Params::oversamplingFactorID);
    bypassParam = apvts.getRawParameterValue (Params::mainBypassID);
    bypassParameter = apvts.getParameter (Params::mainBypassID);
    outputLimiterEnabledParam = apvts.getRawParameterValue (Params::outputLimiterEnabledID);
    outputLimiterThresholdParam = apvts.getRawParameterValue (Params::outputLimiterThresholdID);

    for (int c = 0; c < Params::kMaxCrossovers; ++c)
        crossoverFreqParams[(size_t) c] = apvts.getRawParameterValue (Params::crossoverID (c, "freq"));

    for (int b = 0; b < Params::kMaxBands; ++b)
    {
        bandMuteParams[(size_t) b] = apvts.getRawParameterValue (Params::bandID (b, "mute"));
        bandSoloParams[(size_t) b] = apvts.getRawParameterValue (Params::bandID (b, "solo"));
        bandDistTypeParams[(size_t) b] = apvts.getRawParameterValue (Params::bandID (b, "distType"));
        bandDriveParams[(size_t) b] = apvts.getRawParameterValue (Params::bandID (b, "drive"));
        bandLevelParams[(size_t) b] = apvts.getRawParameterValue (Params::bandID (b, "level"));
        bandDryWetParams[(size_t) b] = apvts.getRawParameterValue (Params::bandID (b, "dryWet"));
        bandLoopModeParams[(size_t) b] = apvts.getRawParameterValue (Params::bandID (b, "loopMode"));
        bandStockEffectParams[(size_t) b] = apvts.getRawParameterValue (Params::bandID (b, "stockEffect"));
        bandLoopMixParams[(size_t) b] = apvts.getRawParameterValue (Params::bandID (b, "loopMix"));
    }

    // std::atomic's default constructor doesn't guarantee zero-init before
    // C++20 -- make the scope buffers' starting state explicit.
    for (auto& ringBuf : scopeBuffers)
        for (auto& sample : ringBuf)
            sample.store (0.0f, std::memory_order_relaxed);

    for (auto& pos : scopeWritePos)
        pos.store (0, std::memory_order_relaxed);
}

void MultibandFuzzSplitterProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    juce::dsp::ProcessSpec spec { sampleRate, (juce::uint32) samplesPerBlock,
                                  (juce::uint32) getTotalNumOutputChannels() };

    crossoverTree.prepare (spec);

    // Oversampling factor is latched for this prepare cycle -- see BandChain.h
    // for why it isn't hot-swappable mid-stream.
    const int oversamplingChoice = (int) std::round (oversamplingFactorParam->load());
    const int oversampleFactor = oversamplingChoice == 0 ? 1 : (oversamplingChoice == 1 ? 2 : 4);

    juce::dsp::ProcessSpec distortionSpec = spec;
    distortionSpec.sampleRate = sampleRate * (double) oversampleFactor;
    distortionSpec.maximumBlockSize = (juce::uint32) samplesPerBlock * (juce::uint32) oversampleFactor;

    for (auto& bandChain : bandChains)
    {
        bandChain.prepare (spec, distortionSpec, oversampleFactor);
        bandChain.reset();
    }

    setLatencySamples ((int) std::round (bandChains[0].getLatencySamples()));

    for (auto& buf : bandBuffers)
        buf.setSize ((int) spec.numChannels, samplesPerBlock);

    dryBuffer.setSize ((int) spec.numChannels, samplesPerBlock);

    outputLimiter.prepare (spec);
    outputLimiter.reset();
}

void MultibandFuzzSplitterProcessor::releaseResources()
{
}

bool MultibandFuzzSplitterProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

    if (layouts.getMainInputChannelSet() != layouts.getMainOutputChannelSet())
        return false;

    return true;
}

void MultibandFuzzSplitterProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    // True bypass: leave the buffer completely untouched, matching how a
    // hardware pedal's bypass footswitch behaves (not just wet=0%, which
    // would still apply input/output gain staging).
    if (bypassParam->load() > 0.5f)
        return;

    const int numChannels = buffer.getNumChannels();
    const int numSamples = buffer.getNumSamples();

    buffer.applyGain (juce::Decibels::decibelsToGain (inputGainParam->load()));

    dryBuffer.setSize (numChannels, numSamples, false, false, true);
    for (int ch = 0; ch < numChannels; ++ch)
        dryBuffer.copyFrom (ch, 0, buffer, ch, 0, numSamples);

    const int numActiveBands = juce::jlimit (1, Params::kMaxBands,
                                              (int) std::round (numActiveBandsParam->load()));

    for (int c = 0; c < numActiveBands - 1; ++c)
        crossoverTree.setCrossoverFrequency (c, crossoverFreqParams[(size_t) c]->load());

    for (int b = 0; b < numActiveBands; ++b)
        bandBuffers[(size_t) b].setSize (numChannels, numSamples, false, false, true);

    crossoverTree.process (buffer, bandBuffers, numActiveBands);

    bool anySolo = false;
    for (int b = 0; b < numActiveBands; ++b)
    {
        if (bandSoloParams[(size_t) b]->load() > 0.5f)
        {
            anySolo = true;
            break;
        }
    }

    buffer.clear();

    for (int b = 0; b < numActiveBands; ++b)
    {
        const bool muted = bandMuteParams[(size_t) b]->load() > 0.5f;
        const bool solo = bandSoloParams[(size_t) b]->load() > 0.5f;
        const bool audible = ! muted && (! anySolo || solo);

        if (! audible)
            continue;

        auto& bandBuffer = bandBuffers[(size_t) b];
        auto& chain = bandChains[(size_t) b];

        chain.setDistortionType ((int) std::round (bandDistTypeParams[(size_t) b]->load()));
        chain.setParameters (bandDriveParams[(size_t) b]->load() / 100.0f,
                              0.5f,
                              bandLevelParams[(size_t) b]->load(),
                              bandDryWetParams[(size_t) b]->load());
        chain.setLoopParameters ((int) std::round (bandLoopModeParams[(size_t) b]->load()),
                                 (int) std::round (bandStockEffectParams[(size_t) b]->load()),
                                 bandLoopMixParams[(size_t) b]->load());
        chain.process (bandBuffer);

        // Tap this band's post-processing signal for the GUI oscilloscope --
        // see copyScopeSnapshot() in PluginProcessor.h for why plain atomics
        // are enough here (a decorative visual, not audio-critical).
        {
            auto& ringBuf = scopeBuffers[(size_t) b];
            int writePos = scopeWritePos[(size_t) b].load (std::memory_order_relaxed);

            for (int i = 0; i < numSamples; ++i)
            {
                float monoSample = 0.0f;
                for (int ch = 0; ch < numChannels; ++ch)
                    monoSample += bandBuffer.getSample (ch, i);
                monoSample /= (float) numChannels;

                ringBuf[(size_t) writePos].store (monoSample, std::memory_order_relaxed);
                writePos = (writePos + 1) % Params::kScopeBufferSize;
            }

            scopeWritePos[(size_t) b].store (writePos, std::memory_order_relaxed);
        }

        for (int ch = 0; ch < numChannels; ++ch)
            buffer.addFrom (ch, 0, bandBuffer, ch, 0, numSamples);
    }

    const float globalMix = juce::jlimit (0.0f, 1.0f, dryWetGlobalParam->load() / 100.0f);
    for (int ch = 0; ch < numChannels; ++ch)
    {
        auto* wet = buffer.getWritePointer (ch);
        auto* dry = dryBuffer.getReadPointer (ch);

        for (int i = 0; i < numSamples; ++i)
            wet[i] = globalMix * wet[i] + (1.0f - globalMix) * dry[i];
    }

    buffer.applyGain (juce::Decibels::decibelsToGain (outputGainParam->load()));

    // Output safety stage: detect (and remember, for the GUI's clip light)
    // whether the signal exceeded 0dBFS *before* any limiting, since that's
    // the useful "you were pushing too hot" signal -- then optionally run
    // the safety limiter, then unconditionally hard-clamp to [-1,1]
    // regardless of whether the limiter itself is enabled, so the plugin can
    // never actually hand a DAW an inter-sample-clipping-prone signal.
    {
        float preLimiterPeak = 0.0f;
        for (int ch = 0; ch < numChannels; ++ch)
            preLimiterPeak = juce::jmax (preLimiterPeak, buffer.getMagnitude (ch, 0, numSamples));

        if (preLimiterPeak > 1.0f)
            lastClipTimeMs.store (juce::Time::getMillisecondCounter(), std::memory_order_relaxed);

        if (outputLimiterEnabledParam->load() > 0.5f)
        {
            outputLimiter.setThreshold (outputLimiterThresholdParam->load());
            outputLimiter.setRelease (100.0f);

            juce::dsp::AudioBlock<float> block (buffer);
            juce::dsp::ProcessContextReplacing<float> context (block);
            outputLimiter.process (context);
        }

        for (int ch = 0; ch < numChannels; ++ch)
            juce::FloatVectorOperations::clip (buffer.getWritePointer (ch), buffer.getReadPointer (ch),
                                                -1.0f, 1.0f, numSamples);

        outputPeakL.store (numChannels > 0 ? buffer.getMagnitude (0, 0, numSamples) : 0.0f, std::memory_order_relaxed);
        outputPeakR.store (numChannels > 1 ? buffer.getMagnitude (1, 0, numSamples) : outputPeakL.load (std::memory_order_relaxed),
                            std::memory_order_relaxed);
        outputRmsL.store (numChannels > 0 ? buffer.getRMSLevel (0, 0, numSamples) : 0.0f, std::memory_order_relaxed);
        outputRmsR.store (numChannels > 1 ? buffer.getRMSLevel (1, 0, numSamples) : outputRmsL.load (std::memory_order_relaxed),
                           std::memory_order_relaxed);
    }
}

juce::AudioProcessorEditor* MultibandFuzzSplitterProcessor::createEditor()
{
    return new MultibandFuzzSplitterEditor (*this);
}

void MultibandFuzzSplitterProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    juce::ValueTree root ("MULTIBAND_FUZZ_SPLITTER_STATE");
    root.appendChild (apvts.copyState(), nullptr);

    juce::ValueTree hostedPlugins ("HOSTED_PLUGINS");
    for (int b = 0; b < Params::kMaxBands; ++b)
    {
        auto& slot = bandChains[(size_t) b].getPluginHostSlot();
        if (slot.hasChild())
        {
            auto node = slot.getStateInformation();
            node.setProperty ("bandIndex", b, nullptr);
            hostedPlugins.appendChild (node, nullptr);
        }
    }
    root.appendChild (hostedPlugins, nullptr);

    juce::ValueTree bandNamesTree ("BAND_NAMES");
    for (int b = 0; b < Params::kMaxBands; ++b)
        bandNamesTree.setProperty ("band" + juce::String (b), bandNames[(size_t) b], nullptr);
    root.appendChild (bandNamesTree, nullptr);

    if (auto xml = root.createXml())
        copyXmlToBinary (*xml, destData);
}

void MultibandFuzzSplitterProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    auto xml = getXmlFromBinary (data, sizeInBytes);
    if (xml == nullptr)
        return;

    auto root = juce::ValueTree::fromXml (*xml);
    if (! root.hasType ("MULTIBAND_FUZZ_SPLITTER_STATE"))
        return;

    auto apvtsState = root.getChildWithName (apvts.state.getType());
    if (apvtsState.isValid())
        apvts.replaceState (apvtsState);

    // Child plugins are re-instantiated asynchronously -- a slow reload must
    // never hang the DAW's session-load call.
    auto hostedPlugins = root.getChildWithName ("HOSTED_PLUGINS");
    for (const auto& node : hostedPlugins)
    {
        const int bandIndex = node.getProperty ("bandIndex", -1);
        if (bandIndex >= 0 && bandIndex < Params::kMaxBands)
            bandChains[(size_t) bandIndex].getPluginHostSlot().restoreFromState (formatManager, node);
    }

    auto bandNamesTree = root.getChildWithName ("BAND_NAMES");
    for (int b = 0; b < Params::kMaxBands; ++b)
        bandNames[(size_t) b] = bandNamesTree.isValid()
                                     ? bandNamesTree.getProperty ("band" + juce::String (b), getDefaultBandName (b)).toString()
                                     : getDefaultBandName (b);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new MultibandFuzzSplitterProcessor();
}
