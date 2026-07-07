#include "StockEffects.h"
#include <cmath>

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

    // Delay (Ibanez AD-9): a touch longer max delay time than the Boss DM-2
    // it replaced (~300ms vs ~280ms), a darker feedback-path low-pass (4.8kHz
    // vs 5.5kHz) for warmer, more subdued repeats, and an added low-shelf
    // boost in that same feedback path for the AD-9's fuller, more "musical"
    // low-mid character -- both repeats get progressively darker (the BBD
    // signature) while also carrying more low-mid body than the brighter DM-2.
    delayLine.prepare (spec);
    delayInSamples = (float) (sampleRate * 0.30);
    delayLine.setDelay (delayInSamples);

    for (auto& f : delayFeedbackFilter)
    {
        f.prepare (monoSpec);
        f.coefficients = juce::dsp::IIR::Coefficients<float>::makeLowPass (sampleRate, 4800.0);
    }
    for (auto& f : delayWarmthFilter)
    {
        f.prepare (monoSpec);
        f.coefficients = juce::dsp::IIR::Coefficients<float>::makeLowShelf (
            sampleRate, 400.0, 0.707f, juce::Decibels::decibelsToGain (3.0f));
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

    // Phaser (Small Stone): voiced with the "Color" switch's deeper,
    // resonant character engaged -- moderate rate, full LFO depth, resonant
    // feedback for the pedal's signature vocal/underwater sweep, and a
    // ~50/50 mix (the real pedal has no dedicated mix control), followed by
    // a gentle low-pass standing in for the OTA circuit's analog warmth.
    phaser.prepare (spec);
    phaser.setRate (0.7f);
    phaser.setDepth (1.0f);
    phaser.setCentreFrequency (900.0f);
    phaser.setFeedback (0.65f);
    phaser.setMix (0.5f);

    for (auto& f : phaserDarkeningFilter)
    {
        f.prepare (monoSpec);
        f.coefficients = juce::dsp::IIR::Coefficients<float>::makeLowPass (sampleRate, 6500.0);
    }

    // Flanger (Electric Mistress): slow (0.2Hz), deep sweep -- the Mistress
    // is known for a much slower/deeper "jet plane" flange than a typical
    // Boss/MXR flanger -- centred around ~4.5ms with a +-3.5ms swing (so the
    // delay ranges roughly 1-8ms), and resonant feedback standing in for the
    // "Filter Matrix" switch's more intense setting.
    flangerDelayLine.prepare (spec);
    flangerLfoPhase = 0.0f;
    flangerLfoIncrement = (float) (2.0 * juce::MathConstants<double>::pi * 0.2 / sampleRate);
    flangerCentreDelaySamples = (float) (sampleRate * 0.0045);
    flangerDepthSamples = (float) (sampleRate * 0.0035);
    flangerFeedback = 0.55f;

    // Octave (POG): DC-block just above 0Hz to strip the rectifier's bias
    // without touching the octave-up content itself, then a smoothing
    // low-pass on each voice standing in for the POG's Filter control.
    for (auto& f : pogUpDcBlockFilter)
    {
        f.prepare (monoSpec);
        f.coefficients = juce::dsp::IIR::Coefficients<float>::makeHighPass (sampleRate, 25.0);
    }
    for (auto& f : pogUpSmoothFilter)
    {
        f.prepare (monoSpec);
        f.coefficients = juce::dsp::IIR::Coefficients<float>::makeLowPass (sampleRate, 3500.0);
    }
    for (auto& f : pogDownSmoothFilter)
    {
        f.prepare (monoSpec);
        f.coefficients = juce::dsp::IIR::Coefficients<float>::makeLowPass (sampleRate, 1200.0);
    }
    pogWasNegative.fill (false);
    pogSquareState.fill (1.0f);
    pogEnvelope.fill (0.0f);

    // Flint (Strymon): Harmonic tremolo -- split into low/high bands (an
    // 800Hz crossover) and modulate their gains 180 degrees out of phase, a
    // moderate 4.5Hz rate for a clearly audible swirl -- then a lush Hall
    // reverb (the other stock reverb already covers Spring).
    for (auto& f : flintLowBandFilter)
    {
        f.prepare (monoSpec);
        f.coefficients = juce::dsp::IIR::Coefficients<float>::makeLowPass (sampleRate, 800.0);
    }
    for (auto& f : flintHighBandFilter)
    {
        f.prepare (monoSpec);
        f.coefficients = juce::dsp::IIR::Coefficients<float>::makeHighPass (sampleRate, 800.0);
    }
    flintLfoPhase = 0.0f;
    flintLfoIncrement = (float) (2.0 * juce::MathConstants<double>::pi * 4.5 / sampleRate);

    flintReverb.prepare (spec);
    juce::dsp::Reverb::Parameters flintReverbParams;
    flintReverbParams.roomSize = 0.8f;
    flintReverbParams.damping = 0.4f;
    flintReverbParams.wetLevel = 1.0f;
    flintReverbParams.dryLevel = 0.0f;
    flintReverbParams.width = 1.0f;
    flintReverb.setParameters (flintReverbParams);
}

void StockEffects::reset()
{
    chorus.reset();
    for (auto& f : chorusDarkeningFilter)
        f.reset();

    delayLine.reset();
    for (auto& f : delayFeedbackFilter)
        f.reset();
    for (auto& f : delayWarmthFilter)
        f.reset();

    reverb.reset();
    for (auto& f : reverbBassCutFilter)
        f.reset();
    for (auto& f : reverbBoingFilter)
        f.reset();
    for (auto& f : reverbTopRolloffFilter)
        f.reset();

    phaser.reset();
    for (auto& f : phaserDarkeningFilter)
        f.reset();

    flangerDelayLine.reset();
    flangerLfoPhase = 0.0f;

    for (auto& f : pogUpDcBlockFilter)
        f.reset();
    for (auto& f : pogUpSmoothFilter)
        f.reset();
    for (auto& f : pogDownSmoothFilter)
        f.reset();
    pogWasNegative.fill (false);
    pogSquareState.fill (1.0f);
    pogEnvelope.fill (0.0f);

    for (auto& f : flintLowBandFilter)
        f.reset();
    for (auto& f : flintHighBandFilter)
        f.reset();
    flintLfoPhase = 0.0f;
    flintReverb.reset();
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

        case 2: // Delay (Ibanez AD-9)
        {
            const int numSamples = buffer.getNumSamples();

            for (int ch = 0; ch < numChannels; ++ch)
            {
                auto* data = buffer.getWritePointer (ch);

                for (int i = 0; i < numSamples; ++i)
                {
                    const float raw = delayLine.popSample (ch, delayInSamples, true);
                    const float darkened = delayFeedbackFilter[ch].processSample (raw);
                    const float warmed = delayWarmthFilter[ch].processSample (darkened);
                    delayLine.pushSample (ch, data[i] + delayFeedback * warmed);
                    data[i] = warmed;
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

        case 4: // Phaser (Small Stone)
        {
            juce::dsp::AudioBlock<float> block (buffer);
            juce::dsp::ProcessContextReplacing<float> context (block);
            phaser.process (context);

            for (int ch = 0; ch < numChannels; ++ch)
            {
                auto channelBlock = block.getSingleChannelBlock ((size_t) ch);
                juce::dsp::ProcessContextReplacing<float> filterContext (channelBlock);
                phaserDarkeningFilter[ch].process (filterContext);
            }
            break;
        }

        case 5: // Flanger (Electric Mistress)
        {
            const int numSamples = buffer.getNumSamples();

            for (int i = 0; i < numSamples; ++i)
            {
                const float lfoValue = std::sin (flangerLfoPhase);
                flangerLfoPhase += flangerLfoIncrement;
                if (flangerLfoPhase >= juce::MathConstants<float>::twoPi)
                    flangerLfoPhase -= juce::MathConstants<float>::twoPi;

                const float modulatedDelay = juce::jmax (1.0f, flangerCentreDelaySamples + lfoValue * flangerDepthSamples);

                for (int ch = 0; ch < numChannels; ++ch)
                {
                    auto* data = buffer.getWritePointer (ch);
                    const float dry = data[i];
                    const float delayed = flangerDelayLine.popSample (ch, modulatedDelay, true);
                    flangerDelayLine.pushSample (ch, dry + flangerFeedback * delayed);
                    data[i] = 0.5f * dry + 0.5f * delayed;
                }
            }
            break;
        }

        case 6: // Octave (POG)
        {
            const int numSamples = buffer.getNumSamples();

            for (int ch = 0; ch < numChannels; ++ch)
            {
                auto* data = buffer.getWritePointer (ch);

                for (int i = 0; i < numSamples; ++i)
                {
                    const float dry = data[i];

                    // Octave up: full-wave rectification doubles the
                    // fundamental (the classic octave-fuzz trick), then
                    // DC-block and smooth.
                    const float rectified = std::abs (dry);
                    const float upDcBlocked = pogUpDcBlockFilter[ch].processSample (rectified);
                    const float upVoice = pogUpSmoothFilter[ch].processSample (upDcBlocked);

                    // Octave down: a bipolar square wave toggled at half the
                    // input's zero-crossing rate, scaled by a simple
                    // envelope follower so it tracks dynamics rather than
                    // buzzing at a constant level.
                    const bool isNegative = dry < 0.0f;
                    if (pogWasNegative[(size_t) ch] && ! isNegative)
                        pogSquareState[(size_t) ch] = -pogSquareState[(size_t) ch];
                    pogWasNegative[(size_t) ch] = isNegative;

                    constexpr float envelopeDecay = 0.999f;
                    pogEnvelope[(size_t) ch] = juce::jmax (std::abs (dry),
                                                            pogEnvelope[(size_t) ch] * envelopeDecay);
                    const float downRaw = pogSquareState[(size_t) ch] * pogEnvelope[(size_t) ch];
                    const float downVoice = pogDownSmoothFilter[ch].processSample (downRaw);

                    data[i] = 0.5f * dry + 0.35f * upVoice + 0.35f * downVoice;
                }
            }
            break;
        }

        case 7: // Tremolo (Strymon Flint)
        {
            const int numSamples = buffer.getNumSamples();

            for (int i = 0; i < numSamples; ++i)
            {
                const float lfoValue = std::sin (flintLfoPhase);
                flintLfoPhase += flintLfoIncrement;
                if (flintLfoPhase >= juce::MathConstants<float>::twoPi)
                    flintLfoPhase -= juce::MathConstants<float>::twoPi;

                // Harmonic tremolo: low/high bands modulated 180 degrees out
                // of phase (one swells as the other dips), rather than
                // plain whole-signal amplitude tremolo.
                const float gainLow = 0.5f + 0.5f * lfoValue;
                const float gainHigh = 0.5f - 0.5f * lfoValue;

                for (int ch = 0; ch < numChannels; ++ch)
                {
                    auto* data = buffer.getWritePointer (ch);
                    const float low = flintLowBandFilter[ch].processSample (data[i]);
                    const float high = flintHighBandFilter[ch].processSample (data[i]);
                    data[i] = low * gainLow + high * gainHigh;
                }
            }

            juce::dsp::AudioBlock<float> block (buffer);
            juce::dsp::ProcessContextReplacing<float> context (block);
            flintReverb.process (context);

            break;
        }

        default:
            break;
    }
}
