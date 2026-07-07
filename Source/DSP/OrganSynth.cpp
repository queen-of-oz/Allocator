#include "OrganSynth.h"
#include <array>

namespace
{
    constexpr int kNumVoices = 8;

    // Harmonic ratio (relative to the fundamental) and relative amplitude
    // for each drawbar partial -- a fixed, simple "registration" standing in
    // for a real Hammond's adjustable drawbars: sub-octave, fundamental,
    // octave, twelfth (3rd harmonic), and super-octave (4th harmonic).
    constexpr float kPartialRatios[]     { 0.5f, 1.0f, 2.0f, 3.0f, 4.0f };

    // Scaled so the summed peak (all partials in phase, full velocity)
    // stays comfortably below 1.0 rather than needing a separate limiter.
    constexpr float kPartialAmplitudes[] { 0.12f, 0.34f, 0.22f, 0.12f, 0.08f };
    constexpr int kNumPartials = 5;

    struct OrganSound : public juce::SynthesiserSound
    {
        bool appliesToNote (int) override { return true; }
        bool appliesToChannel (int) override { return true; }
    };

    struct OrganVoice : public juce::SynthesiserVoice
    {
        bool canPlaySound (juce::SynthesiserSound* sound) override
        {
            return dynamic_cast<OrganSound*> (sound) != nullptr;
        }

        void setCurrentPlaybackSampleRate (double newRate) override
        {
            juce::SynthesiserVoice::setCurrentPlaybackSampleRate (newRate);

            // Synthesiser::addVoice() calls this immediately with whatever
            // sample rate it currently has (0 before prepare() is ever
            // called) -- ADSR::setSampleRate() asserts on a non-positive
            // rate, so only apply real values.
            if (newRate > 0.0)
                env.setSampleRate (newRate);
        }

        void startNote (int midiNoteNumber, float velocity, juce::SynthesiserSound*, int) override
        {
            const double sr = getSampleRate() > 0.0 ? getSampleRate() : 44100.0;
            const double freqHz = juce::MidiMessage::getMidiNoteInHertz (midiNoteNumber);

            for (int p = 0; p < kNumPartials; ++p)
            {
                phaseIncrements[(size_t) p] = juce::MathConstants<double>::twoPi * freqHz * kPartialRatios[p] / sr;
                phases[(size_t) p] = 0.0;
            }

            currentVelocity = velocity;

            // Near-instant attack (organs speak immediately), full sustain
            // for as long as the key is held (no natural decay, unlike a
            // plucked string), short release rather than an abrupt cutoff.
            env.setParameters ({ 0.008f, 0.01f, 1.0f, 0.06f });
            env.reset();
            env.noteOn();
        }

        void stopNote (float, bool allowTailOff) override
        {
            if (allowTailOff)
            {
                env.noteOff();
            }
            else
            {
                clearCurrentNote();
            }
        }

        void pitchWheelMoved (int) override {}
        void controllerMoved (int, int) override {}

        void renderNextBlock (juce::AudioBuffer<float>& outputBuffer, int startSample, int numSamples) override
        {
            for (int i = 0; i < numSamples; ++i)
            {
                float sampleValue = 0.0f;
                for (int p = 0; p < kNumPartials; ++p)
                {
                    sampleValue += (float) std::sin (phases[(size_t) p]) * kPartialAmplitudes[p];
                    phases[(size_t) p] += phaseIncrements[(size_t) p];
                    if (phases[(size_t) p] >= juce::MathConstants<double>::twoPi)
                        phases[(size_t) p] -= juce::MathConstants<double>::twoPi;
                }

                sampleValue *= currentVelocity * env.getNextSample();

                for (int ch = 0; ch < outputBuffer.getNumChannels(); ++ch)
                    outputBuffer.addSample (ch, startSample + i, sampleValue);

                if (! env.isActive())
                {
                    clearCurrentNote();
                    break;
                }
            }
        }

        std::array<double, kNumPartials> phases {};
        std::array<double, kNumPartials> phaseIncrements {};
        float currentVelocity = 0.0f;
        juce::ADSR env;
    };
}

OrganSynth::OrganSynth()
{
    for (int i = 0; i < kNumVoices; ++i)
        synth.addVoice (new OrganVoice());

    synth.addSound (new OrganSound());
}

void OrganSynth::prepare (double sampleRate, int maximumBlockSize, int numChannels)
{
    synth.setCurrentPlaybackSampleRate (sampleRate);
    scratchBuffer.setSize (numChannels, maximumBlockSize);
}

void OrganSynth::renderNextBlock (juce::AudioBuffer<float>& buffer, const juce::MidiBuffer& midiMessages,
                                  int startSample, int numSamples)
{
    scratchBuffer.setSize (buffer.getNumChannels(), numSamples, false, false, true);
    scratchBuffer.clear();

    synth.renderNextBlock (scratchBuffer, midiMessages, 0, numSamples);

    for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
        buffer.addFrom (ch, startSample, scratchBuffer, ch, 0, numSamples);
}
