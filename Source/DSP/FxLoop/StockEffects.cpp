#include "StockEffects.h"

void StockEffects::prepare (const juce::dsp::ProcessSpec& spec)
{
    chorus.prepare (spec);
    chorus.setMix (1.0f);

    reverb.prepare (spec);
    juce::dsp::Reverb::Parameters reverbParams;
    reverbParams.roomSize = 0.5f;
    reverbParams.damping = 0.5f;
    reverbParams.wetLevel = 1.0f;
    reverbParams.dryLevel = 0.0f;
    reverbParams.width = 1.0f;
    reverb.setParameters (reverbParams);

    delayLine.prepare (spec);
    delayInSamples = (float) (spec.sampleRate * 0.35);
    delayLine.setDelay (delayInSamples);
}

void StockEffects::reset()
{
    chorus.reset();
    reverb.reset();
    delayLine.reset();
}

void StockEffects::setEffectType (int typeIndex)
{
    currentType = typeIndex;
}

void StockEffects::process (juce::AudioBuffer<float>& buffer)
{
    switch (currentType)
    {
        case 1:
        {
            juce::dsp::AudioBlock<float> block (buffer);
            juce::dsp::ProcessContextReplacing<float> context (block);
            chorus.process (context);
            break;
        }

        case 2:
        {
            const int numChannels = buffer.getNumChannels();
            const int numSamples = buffer.getNumSamples();

            for (int ch = 0; ch < numChannels; ++ch)
            {
                auto* data = buffer.getWritePointer (ch);

                for (int i = 0; i < numSamples; ++i)
                {
                    const float delayed = delayLine.popSample (ch, delayInSamples, true);
                    delayLine.pushSample (ch, data[i] + delayFeedback * delayed);
                    data[i] = delayed;
                }
            }
            break;
        }

        case 3:
        {
            juce::dsp::AudioBlock<float> block (buffer);
            juce::dsp::ProcessContextReplacing<float> context (block);
            reverb.process (context);
            break;
        }

        default:
            break;
    }
}
