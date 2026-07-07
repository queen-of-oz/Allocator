#pragma once

#include <array>
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_dsp/juce_dsp.h>
#include "Parameters/Params.h"
#include "Parameters/ParameterLayout.h"
#include "DSP/CrossoverTree.h"
#include "DSP/BandChain.h"
#include "DSP/LizardKingEffect.h"
#include "DSP/CleanGuitarSynth.h"
#include "DSP/SampledGuitarSynth.h"
#include "DSP/OrganSynth.h"
#include "DSP/AcousticGuitarSynth.h"
#include "DSP/FxLoop/PluginHostSlot.h"
#include "Presets/PresetManager.h"

class MultibandFuzzSplitterProcessor : public juce::AudioProcessor
{
public:
    MultibandFuzzSplitterProcessor();
    ~MultibandFuzzSplitterProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    // Accepts MIDI to drive the built-in practice guitar tone (see
    // DSP/SampledGuitarSynth.h on macOS -- Apple's own sampled GM synth set
    // to Electric Guitar (clean); DSP/CleanGuitarSynth.h elsewhere, a
    // portable synthesised fallback) -- still primarily an audio effect
    // (real audio input/output for guitar/etc.), just one that can also
    // make its own sound so you can practice through it without a DAW.
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // Wires our own Bypass parameter into the host's standard bypass
    // mechanism (DAW bypass buttons, automation) rather than only being
    // reachable from our own GUI's LED.
    juce::AudioProcessorParameter* getBypassParameter() const override { return bypassParameter; }

    juce::AudioProcessorValueTreeState apvts;

    // Used by the editor's per-band FX-loop controls (file browsing, editor
    // windows) -- see DSP/FxLoop/PluginHostSlot.h.
    juce::AudioPluginFormatManager& getFormatManager() { return formatManager; }
    PluginHostSlot& getBandPluginHostSlot (int bandIndex) { return bandChains[(size_t) bandIndex].getPluginHostSlot(); }

    PresetManager& getPresetManager() { return presetManager; }

    // User-editable per-band display names (e.g. "Fuzz", "Grind"). Not an
    // AudioProcessorParameter -- a label isn't an automatable value -- but
    // still persisted through getStateInformation/setStateInformation so it
    // survives DAW session save/reload and presets, same as hosted-plugin state.
    juce::String getBandName (int bandIndex) const { return bandNames[(size_t) bandIndex]; }
    void setBandName (int bandIndex, const juce::String& name) { bandNames[(size_t) bandIndex] = name; }
    static juce::String getDefaultBandName (int bandIndex) { return "Band " + juce::String (bandIndex + 1); }

    // Called from the GUI (message thread) to read a snapshot of a band's
    // most recent post-processing samples for the oscilloscope. Backed by
    // plain relaxed atomics rather than a mutex/FIFO -- this is a decorative
    // visual, not audio-critical, so an occasional single-sample tear
    // between the audio thread's write and this read is imperceptible and
    // never worth blocking the audio thread over.
    void copyScopeSnapshot (int bandIndex, std::array<float, Params::kScopeBufferSize>& out) const
    {
        const int writePos = scopeWritePos[(size_t) bandIndex].load (std::memory_order_relaxed);
        for (int i = 0; i < Params::kScopeBufferSize; ++i)
        {
            const int idx = (writePos + i) % Params::kScopeBufferSize;
            out[(size_t) i] = scopeBuffers[(size_t) bandIndex][(size_t) idx].load (std::memory_order_relaxed);
        }
    }

    // How long the GUI's clip indicator stays lit after an overshoot is
    // detected -- long enough for a human to actually notice a brief peak,
    // rather than flickering for a single video frame.
    static constexpr juce::uint32 kClipHoldMs = 1500;

    // Called from the GUI (message thread) to read the master output meter.
    // levels are post-limiter (what you actually hear); clipped reflects
    // whether the *pre*-limiter signal recently exceeded 0dBFS, i.e. whether
    // the safety limiter has actually had to catch something.
    void getOutputMeterLevels (float& peakL, float& peakR, float& rmsL, float& rmsR, bool& clipped) const
    {
        peakL = outputPeakL.load (std::memory_order_relaxed);
        peakR = outputPeakR.load (std::memory_order_relaxed);
        rmsL = outputRmsL.load (std::memory_order_relaxed);
        rmsR = outputRmsR.load (std::memory_order_relaxed);
        clipped = (juce::Time::getMillisecondCounter() - lastClipTimeMs.load (std::memory_order_relaxed)) < kClipHoldMs;
    }

    // Same idea as getOutputMeterLevels(), but for the raw input signal
    // (post input-gain, pre noise-gate/crossover) -- a second, purely
    // informational VU-style meter for gain-staging the input, distinct
    // from the output meter's post-limiter reading.
    void getInputMeterLevels (float& peakL, float& peakR, float& rmsL, float& rmsR, bool& clipped) const
    {
        peakL = inputPeakL.load (std::memory_order_relaxed);
        peakR = inputPeakR.load (std::memory_order_relaxed);
        rmsL = inputRmsL.load (std::memory_order_relaxed);
        rmsR = inputRmsR.load (std::memory_order_relaxed);
        clipped = (juce::Time::getMillisecondCounter() - lastInputClipTimeMs.load (std::memory_order_relaxed)) < kClipHoldMs;
    }

    // Hidden Easter-egg toggle, engaged by a secret click on the gator logo
    // (see GatorLogoComponent/PluginEditor) -- deliberately *not* an
    // AudioProcessorParameter, so it never shows up in the host's automation
    // lane list or "Show All Tips" reference, matching the "hidden" framing.
    // Not persisted through getStateInformation either, so it resets to off
    // each time the plugin loads -- it's meant to be rediscovered, not a
    // serious setting.
    bool isLizardKingModeEnabled() const { return lizardKingModeEnabled.load (std::memory_order_relaxed); }
    void setLizardKingModeEnabled (bool enabled) { lizardKingModeEnabled.store (enabled, std::memory_order_relaxed); }

    // Backs the editor's on-screen/computer-keyboard piano widget -- clicks
    // and computer-keyboard presses on that widget call noteOn/noteOff on
    // this state object; processBlock merges that into the real incoming
    // MIDI buffer each block (see PluginEditor's pianoKeyboard).
    juce::MidiKeyboardState& getKeyboardState() { return keyboardState; }

private:
    juce::AudioPluginFormatManager formatManager;
    PresetManager presetManager { *this };

    std::array<juce::String, Params::kMaxBands> bandNames = []
    {
        std::array<juce::String, Params::kMaxBands> names;
        for (int b = 0; b < Params::kMaxBands; ++b)
            names[(size_t) b] = getDefaultBandName (b);
        return names;
    }();

    CrossoverTree crossoverTree;
    std::array<BandChain, Params::kMaxBands> bandChains;
    std::array<juce::AudioBuffer<float>, Params::kMaxBands> bandBuffers;
    juce::AudioBuffer<float> dryBuffer;

    std::atomic<float>* numActiveBandsParam = nullptr;
    std::atomic<float>* inputGainParam = nullptr;
    std::atomic<float>* outputGainParam = nullptr;
    std::atomic<float>* dryWetGlobalParam = nullptr;
    std::atomic<float>* oversamplingFactorParam = nullptr;
    std::atomic<float>* bypassParam = nullptr;
    juce::AudioProcessorParameter* bypassParameter = nullptr;
    std::atomic<float>* outputLimiterEnabledParam = nullptr;
    std::atomic<float>* outputLimiterThresholdParam = nullptr;
    std::atomic<float>* noiseGateEnabledParam = nullptr;
    std::atomic<float>* practiceGuitarBassParam = nullptr;
    std::atomic<float>* practiceGuitarMidParam = nullptr;
    std::atomic<float>* practiceGuitarTrebleParam = nullptr;
    std::atomic<float>* practiceGuitarToneParam = nullptr;

    // Input noise gate: fixed -10dB threshold, on/off toggle only (see
    // Params::kNoiseGateThresholdDb). Applied to the raw input signal before
    // the dry copy and crossover split, so gated silence carries through the
    // whole signal path rather than each band needing its own detector.
    // envelope/gain hold exponential-smoothing state across process blocks.
    float noiseGateEnvelope = 0.0f;
    float noiseGateGain = 1.0f;

    std::array<std::atomic<float>*, Params::kMaxCrossovers> crossoverFreqParams {};
    std::array<std::atomic<float>*, Params::kMaxBands> bandMuteParams {};
    std::array<std::atomic<float>*, Params::kMaxBands> bandSoloParams {};
    std::array<std::atomic<float>*, Params::kMaxBands> bandDistTypeParams {};
    std::array<std::atomic<float>*, Params::kMaxBands> bandDriveParams {};
    std::array<std::atomic<float>*, Params::kMaxBands> bandLevelParams {};
    std::array<std::atomic<float>*, Params::kMaxBands> bandDryWetParams {};
    std::array<std::atomic<float>*, Params::kMaxBands> bandLoopModeParams {};
    std::array<std::atomic<float>*, Params::kMaxBands> bandStockEffectParams {};
    std::array<std::atomic<float>*, Params::kMaxBands> bandLoopMixParams {};

    // Per-band ring buffers feeding the GUI's oscilloscope -- see
    // copyScopeSnapshot() above. Written on the audio thread in processBlock.
    std::array<std::array<std::atomic<float>, Params::kScopeBufferSize>, Params::kMaxBands> scopeBuffers {};
    std::array<std::atomic<int>, Params::kMaxBands> scopeWritePos {};

    // Master output safety limiter (see processBlock: applied after output
    // gain, always followed by an unconditional hard [-1,1] clamp regardless
    // of whether the limiter itself is enabled) and its GUI meter feed.
    juce::dsp::Limiter<float> outputLimiter;
    std::atomic<float> outputPeakL { 0.0f }, outputPeakR { 0.0f };
    std::atomic<float> outputRmsL { 0.0f }, outputRmsR { 0.0f };
    std::atomic<juce::uint32> lastClipTimeMs { 0 };

    // Input VU meter feed -- see getInputMeterLevels() above.
    std::atomic<float> inputPeakL { 0.0f }, inputPeakR { 0.0f };
    std::atomic<float> inputRmsL { 0.0f }, inputRmsR { 0.0f };
    std::atomic<juce::uint32> lastInputClipTimeMs { 0 };

    // Hidden Easter-egg effect -- see isLizardKingModeEnabled() above.
    LizardKingEffect lizardKingEffect;
    std::atomic<bool> lizardKingModeEnabled { false };

    // Practice guitar tone -- see getKeyboardState() above. Apple's own
    // sampled GM synth on macOS (genuine sampled audio, no files needed);
    // the portable synthesised Karplus-Strong voice everywhere else, so
    // non-Mac builds (Windows/Linux) still have a working practice tone.
    // This is the "Electric Guitar" option of the practice-tone selector
    // (see practiceGuitarToneParam/Params::practiceGuitarToneChoices) --
    // Organ and Acoustic Guitar are separate synths below, dispatched to by
    // choice in processBlock, since (confirmed via direct testing) Apple's
    // AUMIDISynth doesn't actually respond to MIDI Program Change when
    // driven this way, so a single shared instance can't switch instruments.
#if JUCE_MAC
    SampledGuitarSynth practiceGuitarSynth;
#else
    CleanGuitarSynth practiceGuitarSynth;
#endif
    OrganSynth practiceOrganSynth;
    AcousticGuitarSynth practiceAcousticGuitarSynth;
    juce::MidiKeyboardState keyboardState;

    // Rendered into this scratch buffer first, not the real input buffer
    // directly -- that buffer may already hold real input audio, and the
    // Bass/Mid/Treble tone controls (see practiceGuitarBassParam/MidParam/
    // TrebleParam above) must only ever shape the practice tone's own signal.
    juce::AudioBuffer<float> practiceToneBuffer;
    std::array<juce::dsp::IIR::Filter<float>, 2> practiceGuitarBassFilter;
    std::array<juce::dsp::IIR::Filter<float>, 2> practiceGuitarMidFilter;
    std::array<juce::dsp::IIR::Filter<float>, 2> practiceGuitarTrebleFilter;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MultibandFuzzSplitterProcessor)
};
