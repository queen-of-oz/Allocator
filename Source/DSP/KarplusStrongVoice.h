#pragma once

#include <vector>
#include <juce_audio_basics/juce_audio_basics.h>

// The plucked-string voice shared by CleanGuitarSynth (electric) and
// AcousticGuitarSynth: a noise-burst-filled delay line sized to
// sampleRate/frequency, read back through a simple two-tap averaging
// low-pass with a small decay factor each pass -- the classic Karplus-Strong
// algorithm, giving the characteristic bright-pluck-settling-into-a-duller-
// ring timbre with no additive/FM math needed. Both synths apply their own,
// different coloration filters afterward (see each synth's prepare()) to
// give the same underlying pluck a genuinely different instrument voicing --
// this class only produces the raw plucked-string signal.
struct KarplusStrongSound : public juce::SynthesiserSound
{
    bool appliesToNote (int) override { return true; }
    bool appliesToChannel (int) override { return true; }
};

struct KarplusStrongVoice : public juce::SynthesiserVoice
{
    bool canPlaySound (juce::SynthesiserSound* sound) override
    {
        return dynamic_cast<KarplusStrongSound*> (sound) != nullptr;
    }

    void setCurrentPlaybackSampleRate (double newRate) override
    {
        juce::SynthesiserVoice::setCurrentPlaybackSampleRate (newRate);

        // Synthesiser::addVoice() calls this immediately with whatever
        // sample rate it currently has (0 before prepare() is ever called)
        // -- ADSR::setSampleRate() asserts on a non-positive rate, so only
        // apply real values.
        if (newRate > 0.0)
            releaseEnv.setSampleRate (newRate);
    }

    void startNote (int midiNoteNumber, float velocity, juce::SynthesiserSound*, int) override
    {
        const double sr = getSampleRate() > 0.0 ? getSampleRate() : 44100.0;
        const double freqHz = juce::MidiMessage::getMidiNoteInHertz (midiNoteNumber);

        delayLength = juce::jmax (2, (int) std::round (sr / freqHz));
        delayLine.assign ((size_t) delayLength, 0.0f);

        // Excite the "string" with a burst of noise -- the standard
        // Karplus-Strong pluck excitation.
        for (auto& s : delayLine)
            s = (random.nextFloat() * 2.0f - 1.0f) * velocity;

        readPos = 0;

        // Sustain stays at 1.0 -- the Karplus-Strong feedback decay (see
        // renderNextBlock) is what actually shapes the string's natural
        // volume decay over time. This envelope only handles a short,
        // click-free fade if the note is released before the string has
        // fully died away on its own.
        releaseEnv.setParameters ({ 0.001f, 0.01f, 1.0f, 0.2f });
        releaseEnv.reset();
        releaseEnv.noteOn();
    }

    void stopNote (float, bool allowTailOff) override
    {
        if (allowTailOff)
        {
            releaseEnv.noteOff();
        }
        else
        {
            clearCurrentNote();
            delayLength = 0;
        }
    }

    void pitchWheelMoved (int) override {}
    void controllerMoved (int, int) override {}

    void renderNextBlock (juce::AudioBuffer<float>& outputBuffer, int startSample, int numSamples) override
    {
        if (delayLength <= 0)
            return;

        // Feedback decay per pass -- close to but below 1.0, controls how
        // long the string rings before dying away.
        constexpr float decay = 0.996f;

        for (int i = 0; i < numSamples; ++i)
        {
            const int nextPos = (readPos + 1) % delayLength;
            const float outSample = delayLine[(size_t) readPos];

            // Two-tap average -- a simple one-pole low-pass -- damps high
            // frequencies faster than low ones each pass, giving the
            // classic "bright pluck settling into a duller ring" character
            // real plucked strings have.
            const float filtered = decay * 0.5f * (delayLine[(size_t) readPos] + delayLine[(size_t) nextPos]);
            delayLine[(size_t) readPos] = filtered;
            readPos = nextPos;

            const float envAmp = releaseEnv.getNextSample();
            const float sampleValue = outSample * envAmp;

            for (int ch = 0; ch < outputBuffer.getNumChannels(); ++ch)
                outputBuffer.addSample (ch, startSample + i, sampleValue);

            if (! releaseEnv.isActive())
            {
                clearCurrentNote();
                delayLength = 0;
                break;
            }
        }
    }

    std::vector<float> delayLine;
    int delayLength = 0;
    int readPos = 0;
    juce::ADSR releaseEnv;
    juce::Random random;
};
