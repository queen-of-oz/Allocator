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
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new MultibandFuzzSplitterProcessor();
}
