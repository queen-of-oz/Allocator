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
    noiseGateEnabledParam = apvts.getRawParameterValue (Params::noiseGateEnabledID);
    practiceGuitarBassParam = apvts.getRawParameterValue (Params::practiceGuitarBassID);
    practiceGuitarMidParam = apvts.getRawParameterValue (Params::practiceGuitarMidID);
    practiceGuitarTrebleParam = apvts.getRawParameterValue (Params::practiceGuitarTrebleID);
    practiceGuitarToneParam = apvts.getRawParameterValue (Params::practiceGuitarToneID);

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

    noiseGateEnvelope = 0.0f;
    noiseGateGain = 1.0f;

    lizardKingEffect.prepare (spec);
    lizardKingEffect.reset();

    practiceGuitarSynth.prepare (sampleRate, samplesPerBlock, (int) spec.numChannels);
    practiceOrganSynth.prepare (sampleRate, samplesPerBlock, (int) spec.numChannels);
    practiceAcousticGuitarSynth.prepare (sampleRate, samplesPerBlock, (int) spec.numChannels);

    practiceToneBuffer.setSize ((int) spec.numChannels, samplesPerBlock);
    for (auto& f : practiceGuitarBassFilter)
    {
        f.coefficients = juce::dsp::IIR::Coefficients<float>::makeLowShelf (sampleRate, 300.0, 0.707f, 1.0f);
        f.reset();
    }
    for (auto& f : practiceGuitarMidFilter)
    {
        f.coefficients = juce::dsp::IIR::Coefficients<float>::makePeakFilter (sampleRate, 1000.0, 0.9f, 1.0f);
        f.reset();
    }
    for (auto& f : practiceGuitarTrebleFilter)
    {
        f.coefficients = juce::dsp::IIR::Coefficients<float>::makeHighShelf (sampleRate, 3000.0, 0.707f, 1.0f);
        f.reset();
    }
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

void MultibandFuzzSplitterProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;

    // True bypass: leave the buffer completely untouched, matching how a
    // hardware pedal's bypass footswitch behaves (not just wet=0%, which
    // would still apply input/output gain staging). This also silences the
    // practice guitar synth below, consistent with "bypass = pure passthrough".
    if (bypassParam->load() > 0.5f)
        return;

    const int numChannels = buffer.getNumChannels();
    const int numSamples = buffer.getNumSamples();

    // Practice guitar tone: merges the on-screen/computer-keyboard widget's
    // clicks/keypresses into the real incoming MIDI buffer (so it works the
    // same whether notes come from that widget or a real MIDI
    // controller/host), then renders into its own scratch buffer -- not the
    // real input buffer directly, so the Bass/Mid/Treble tone knobs below only
    // ever shape the practice tone's own signal, never any real input audio
    // already in `buffer` -- before mixing in, so it's indistinguishable
    // from a real instrument signal and gets processed through the whole
    // pedal chain. Lets you practice through Allocator's own effects
    // without a DAW (see DSP/SampledGuitarSynth.h / CleanGuitarSynth.h).
    keyboardState.processNextMidiBuffer (midiMessages, 0, numSamples, true);

    practiceToneBuffer.setSize (numChannels, numSamples, false, false, true);
    practiceToneBuffer.clear();

    // Dispatches to one of three separate synths based on the practice-tone
    // flatswitches (see Params::practiceGuitarToneChoices) -- not a shared
    // instance reprogrammed at runtime, since Apple's AUMIDISynth (behind
    // practiceGuitarSynth's "Electric Guitar" option on macOS) doesn't
    // actually respond to MIDI Program Change when driven this way
    // (confirmed via direct testing), so Organ/Acoustic Guitar are their own
    // independent synths instead.
    const int toneChoice = juce::jlimit (0, 2, (int) std::round (practiceGuitarToneParam->load()));
    switch (toneChoice)
    {
        case 1:  practiceOrganSynth.renderNextBlock (practiceToneBuffer, midiMessages, 0, numSamples); break;
        case 2:  practiceAcousticGuitarSynth.renderNextBlock (practiceToneBuffer, midiMessages, 0, numSamples); break;
        default: practiceGuitarSynth.renderNextBlock (practiceToneBuffer, midiMessages, 0, numSamples); break;
    }

    const float practiceBassDb = practiceGuitarBassParam->load();
    const float practiceMidDb = practiceGuitarMidParam->load();
    const float practiceTrebleDb = practiceGuitarTrebleParam->load();
    for (int ch = 0; ch < juce::jmin (numChannels, 2); ++ch)
    {
        practiceGuitarBassFilter[(size_t) ch].coefficients = juce::dsp::IIR::Coefficients<float>::makeLowShelf (
            getSampleRate(), 300.0, 0.707f, juce::Decibels::decibelsToGain (practiceBassDb));
        practiceGuitarMidFilter[(size_t) ch].coefficients = juce::dsp::IIR::Coefficients<float>::makePeakFilter (
            getSampleRate(), 1000.0, 0.9f, juce::Decibels::decibelsToGain (practiceMidDb));
        practiceGuitarTrebleFilter[(size_t) ch].coefficients = juce::dsp::IIR::Coefficients<float>::makeHighShelf (
            getSampleRate(), 3000.0, 0.707f, juce::Decibels::decibelsToGain (practiceTrebleDb));

        auto* data = practiceToneBuffer.getWritePointer (ch);
        for (int i = 0; i < numSamples; ++i)
        {
            data[i] = practiceGuitarBassFilter[(size_t) ch].processSample (data[i]);
            data[i] = practiceGuitarMidFilter[(size_t) ch].processSample (data[i]);
            data[i] = practiceGuitarTrebleFilter[(size_t) ch].processSample (data[i]);
        }
    }

    for (int ch = 0; ch < numChannels; ++ch)
        buffer.addFrom (ch, 0, practiceToneBuffer, ch, 0, numSamples);

    buffer.applyGain (juce::Decibels::decibelsToGain (inputGainParam->load()));

    // Input VU meter: measured here (post input-gain, pre noise-gate) so it
    // reads the true incoming signal level for gain-staging purposes, rather
    // than dropping to zero whenever the gate happens to be closed.
    {
        float preGatePeak = 0.0f;
        for (int ch = 0; ch < numChannels; ++ch)
            preGatePeak = juce::jmax (preGatePeak, buffer.getMagnitude (ch, 0, numSamples));

        if (preGatePeak > 1.0f)
            lastInputClipTimeMs.store (juce::Time::getMillisecondCounter(), std::memory_order_relaxed);

        inputPeakL.store (numChannels > 0 ? buffer.getMagnitude (0, 0, numSamples) : 0.0f, std::memory_order_relaxed);
        inputPeakR.store (numChannels > 1 ? buffer.getMagnitude (1, 0, numSamples) : inputPeakL.load (std::memory_order_relaxed),
                           std::memory_order_relaxed);
        inputRmsL.store (numChannels > 0 ? buffer.getRMSLevel (0, 0, numSamples) : 0.0f, std::memory_order_relaxed);
        inputRmsR.store (numChannels > 1 ? buffer.getRMSLevel (1, 0, numSamples) : inputRmsL.load (std::memory_order_relaxed),
                          std::memory_order_relaxed);
    }

    // Input noise gate: fixed -10dB threshold, applied to the raw input
    // before the dry copy and crossover split so gated silence carries
    // through the whole signal path (dry blend included), not just the wet
    // bands. An exponential envelope follower (fast 1ms attack, slower
    // 100ms release, so it tracks transients quickly but doesn't chatter on
    // decay) drives a separately-smoothed gate gain (2ms open / 150ms close)
    // so opening/closing the gate is a fade, not an audible click.
    if (noiseGateEnabledParam->load() > 0.5f && getSampleRate() > 0.0)
    {
        const float sr = (float) getSampleRate();
        const float thresholdLinear = juce::Decibels::decibelsToGain (Params::kNoiseGateThresholdDb);
        const float envAttackCoeff = std::exp (-1.0f / (0.001f * sr));
        const float envReleaseCoeff = std::exp (-1.0f / (0.100f * sr));
        const float gateOpenCoeff = std::exp (-1.0f / (0.002f * sr));
        const float gateCloseCoeff = std::exp (-1.0f / (0.150f * sr));

        for (int i = 0; i < numSamples; ++i)
        {
            float rectified = 0.0f;
            for (int ch = 0; ch < numChannels; ++ch)
                rectified = juce::jmax (rectified, std::abs (buffer.getSample (ch, i)));

            const float envCoeff = rectified > noiseGateEnvelope ? envAttackCoeff : envReleaseCoeff;
            noiseGateEnvelope = rectified + envCoeff * (noiseGateEnvelope - rectified);

            const float targetGain = noiseGateEnvelope >= thresholdLinear ? 1.0f : 0.0f;
            const float smoothCoeff = targetGain > noiseGateGain ? gateOpenCoeff : gateCloseCoeff;
            noiseGateGain = targetGain + smoothCoeff * (noiseGateGain - targetGain);

            for (int ch = 0; ch < numChannels; ++ch)
                buffer.setSample (ch, i, buffer.getSample (ch, i) * noiseGateGain);
        }
    }
    else
    {
        // Keep the gate fully open so there's no discontinuity if it's
        // re-enabled mid-stream.
        noiseGateGain = 1.0f;
    }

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

    // Hidden Easter-egg effect (see isLizardKingModeEnabled()) -- applied to
    // the whole post-processing signal, after the normal multiband chain,
    // before output gain/the safety stage still governs the final level.
    if (lizardKingModeEnabled.load (std::memory_order_relaxed))
        lizardKingEffect.process (buffer);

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
