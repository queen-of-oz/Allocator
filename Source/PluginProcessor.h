#pragma once

#include <array>
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include "Parameters/Params.h"
#include "Parameters/ParameterLayout.h"
#include "DSP/CrossoverTree.h"
#include "DSP/BandChain.h"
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
    bool acceptsMidi() const override { return false; }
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

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MultibandFuzzSplitterProcessor)
};
