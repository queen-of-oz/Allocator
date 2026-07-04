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

    juce::AudioProcessorValueTreeState apvts;

    // Used by the editor's per-band FX-loop controls (file browsing, editor
    // windows) -- see DSP/FxLoop/PluginHostSlot.h.
    juce::AudioPluginFormatManager& getFormatManager() { return formatManager; }
    PluginHostSlot& getBandPluginHostSlot (int bandIndex) { return bandChains[(size_t) bandIndex].getPluginHostSlot(); }

    PresetManager& getPresetManager() { return presetManager; }

private:
    juce::AudioPluginFormatManager formatManager;
    PresetManager presetManager { *this };

    CrossoverTree crossoverTree;
    std::array<BandChain, Params::kMaxBands> bandChains;
    std::array<juce::AudioBuffer<float>, Params::kMaxBands> bandBuffers;
    juce::AudioBuffer<float> dryBuffer;

    std::atomic<float>* numActiveBandsParam = nullptr;
    std::atomic<float>* inputGainParam = nullptr;
    std::atomic<float>* outputGainParam = nullptr;
    std::atomic<float>* dryWetGlobalParam = nullptr;
    std::atomic<float>* oversamplingFactorParam = nullptr;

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

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MultibandFuzzSplitterProcessor)
};
