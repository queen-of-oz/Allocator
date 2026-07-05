#include "StockEffects.h"

void StockEffects::prepare (const juce::dsp::ProcessSpec& spec)
{
    sampleRate = spec.sampleRate;

    auto monoSpec = spec;
    monoSpec.numChannels = 1;

    // Chorus (CE-2): moderate rate/depth for a lush-but-subtle vibrato-chorus,
    // ~50/50 mix (the real pedal has no dedicated mix control -- the analog
    // summing circuit fixes the blend), then a warm low-pass standing in for
    // the BBD chip's limited bandwidth.
    chorus.prepare (spec);
    chorus.setRate (0.9f);
    chorus.setDepth (0.45f);
    chorus.setCentreDelay (7.5f);
    chorus.setFeedback (0.0f);
    chorus.setMix (0.5f);

    for (auto& f : chorusDarkeningFilter)
    {
        f.prepare (monoSpec);
        f.coefficients = juce::dsp::IIR::Coefficients<float>::makeLowPass (sampleRate, 7000.0);
    }

    // Delay (DM-2): short analog-style max delay time (the real DM-2 spec is
    // roughly 20-300ms) with a feedback-path low-pass so each repeat is
    // progressively darker, the way a real BBD chip's bandwidth compounds
    // per pass -- the key audible difference from a clean digital delay.
    delayLine.prepare (spec);
    delayInSamples = (float) (sampleRate * 0.28);
    delayLine.setDelay (delayInSamples);

    for (auto& f : delayFeedbackFilter)
    {
        f.prepare (monoSpec);
        f.coefficients = juce::dsp::IIR::Coefficients<float>::makeLowPass (sampleRate, 5500.0);
    }

    // Reverb (spring/FRV-1 style): juce::dsp::Reverb is a smooth Freeverb-style
    // algorithm, not a physical spring model, so it's retuned shorter/
    // brighter than a "hall" and followed by a coloration chain (bass cut,
    // a resonant mid "boing" bump, top-end rolloff) standing in for a spring
    // tank's limited transducer bandwidth and metallic ring.
    reverb.prepare (spec);
    juce::dsp::Reverb::Parameters reverbParams;
    reverbParams.roomSize = 0.35f;
    reverbParams.damping = 0.3f;
    reverbParams.wetLevel = 1.0f;
    reverbParams.dryLevel = 0.0f;
    reverbParams.width = 1.0f;
    reverb.setParameters (reverbParams);

    for (auto& f : reverbBassCutFilter)
    {
        f.prepare (monoSpec);
        f.coefficients = juce::dsp::IIR::Coefficients<float>::makeHighPass (sampleRate, 180.0);
    }
    for (auto& f : reverbBoingFilter)
    {
        f.prepare (monoSpec);
        f.coefficients = juce::dsp::IIR::Coefficients<float>::makePeakFilter (
            sampleRate, 2200.0, 1.2f, juce::Decibels::decibelsToGain (5.0f));
    }
    for (auto& f : reverbTopRolloffFilter)
    {
        f.prepare (monoSpec);
        f.coefficients = juce::dsp::IIR::Coefficients<float>::makeLowPass (sampleRate, 5500.0);
    }
}

void StockEffects::reset()
{
    chorus.reset();
    for (auto& f : chorusDarkeningFilter)
        f.reset();

    delayLine.reset();
    for (auto& f : delayFeedbackFilter)
        f.reset();

    reverb.reset();
    for (auto& f : reverbBassCutFilter)
        f.reset();
    for (auto& f : reverbBoingFilter)
        f.reset();
    for (auto& f : reverbTopRolloffFilter)
        f.reset();
}

void StockEffects::setEffectType (int typeIndex)
{
    currentType = typeIndex;
}

void StockEffects::process (juce::AudioBuffer<float>& buffer)
{
    const int numChannels = juce::jmin (buffer.getNumChannels(), kMaxChannels);

    switch (currentType)
    {
        case 1: // Chorus (CE-2)
        {
            juce::dsp::AudioBlock<float> block (buffer);
            juce::dsp::ProcessContextReplacing<float> context (block);
            chorus.process (context);

            for (int ch = 0; ch < numChannels; ++ch)
            {
                auto channelBlock = block.getSingleChannelBlock ((size_t) ch);
                juce::dsp::ProcessContextReplacing<float> filterContext (channelBlock);
                chorusDarkeningFilter[ch].process (filterContext);
            }
            break;
        }

        case 2: // Delay (DM-2)
        {
            const int numSamples = buffer.getNumSamples();

            for (int ch = 0; ch < numChannels; ++ch)
            {
                auto* data = buffer.getWritePointer (ch);

                for (int i = 0; i < numSamples; ++i)
                {
                    const float raw = delayLine.popSample (ch, delayInSamples, true);
                    const float darkened = delayFeedbackFilter[ch].processSample (raw);
                    delayLine.pushSample (ch, data[i] + delayFeedback * darkened);
                    data[i] = darkened;
                }
            }
            break;
        }

        case 3: // Reverb (Spring)
        {
            juce::dsp::AudioBlock<float> block (buffer);
            juce::dsp::ProcessContextReplacing<float> context (block);
            reverb.process (context);

            for (int ch = 0; ch < numChannels; ++ch)
            {
                auto channelBlock = block.getSingleChannelBlock ((size_t) ch);
                juce::dsp::ProcessContextReplacing<float> filterContext (channelBlock);
                reverbBassCutFilter[ch].process (filterContext);
                reverbBoingFilter[ch].process (filterContext);
                reverbTopRolloffFilter[ch].process (filterContext);
            }
            break;
        }

        default:
            break;
    }
}
