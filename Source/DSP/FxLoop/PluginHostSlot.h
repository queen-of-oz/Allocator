#pragma once

#include <atomic>
#include <functional>
#include <memory>
#include <vector>
#include <juce_audio_processors/juce_audio_processors.h>

// One band's "hosted plugin" FX-loop slot. Adapted from the standalone
// risk-reduction spike (~/Desktop/PluginHostSpike) after it validated this
// exact pattern: direct single-file query (NOT whole-directory scanning,
// which the spike found can crash the host in-process), async instantiate,
// atomic pointer handoff to the audio thread, floating editor window, and
// state serialize/restore.
//
// The AudioPluginFormatManager is shared and owned by the main processor
// (one instance covers every band) and passed in by reference to the calls
// that need it, rather than duplicated per slot.
class PluginHostSlot
{
public:
    void prepare (double sampleRate, int blockSize);
    void reset();
    void process (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi);

    // Queries one specific plugin bundle directly and async-loads it.
    void loadPluginFile (juce::AudioPluginFormatManager& formatManager, const juce::File& file);
    void unload();

    bool hasChild() const { return activeChildPtr.load (std::memory_order_acquire) != nullptr; }
    juce::String getChildName() const;
    juce::AudioProcessorEditor* createChildEditorIfPossible();

    // Nested under the band's own state so DAW session recall restores the
    // hosted plugin too.
    juce::ValueTree getStateInformation() const;
    void restoreFromState (juce::AudioPluginFormatManager& formatManager, const juce::ValueTree& state);

    std::function<void (juce::String)> onStatusChanged;

private:
    void setStatus (const juce::String& message);
    void publishNewChild (std::unique_ptr<juce::AudioPluginInstance> instance);

    // Audio thread reads only this atomic pointer; old instances are kept
    // alive in ownedChildren rather than deleted immediately, since proving
    // the audio thread has stopped touching the previous pointer would need
    // a more elaborate handshake -- acceptable given loads happen rarely
    // (user-triggered), not on a hot path.
    std::atomic<juce::AudioPluginInstance*> activeChildPtr { nullptr };
    std::vector<std::unique_ptr<juce::AudioPluginInstance>> ownedChildren;

    double lastSampleRate = 44100.0;
    int lastBlockSize = 512;
};
