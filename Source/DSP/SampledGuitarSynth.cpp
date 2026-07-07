#include "SampledGuitarSynth.h"

#if JUCE_MAC

#include <AudioToolbox/AudioToolbox.h>

struct SampledGuitarSynth::Impl
{
    AudioUnit unit = nullptr;
    AudioBufferList* bufferList = nullptr;
    int numChannels = 2;
    juce::int64 renderedSampleCount = 0;

    ~Impl()
    {
        if (unit != nullptr)
        {
            AudioUnitUninitialize (unit);
            AudioComponentInstanceDispose (unit);
        }

        if (bufferList != nullptr)
            std::free (bufferList);
    }
};

SampledGuitarSynth::SampledGuitarSynth()
    : impl (std::make_unique<Impl>())
{
    AudioComponentDescription desc {};
    desc.componentType = kAudioUnitType_MusicDevice;
    desc.componentSubType = kAudioUnitSubType_MIDISynth;
    desc.componentManufacturer = kAudioUnitManufacturer_Apple;

    if (auto* comp = AudioComponentFindNext (nullptr, &desc))
        AudioComponentInstanceNew (comp, &impl->unit);
}

SampledGuitarSynth::~SampledGuitarSynth() = default;

void SampledGuitarSynth::prepare (double sampleRate, int maximumBlockSize, int numChannels)
{
    if (impl->unit == nullptr)
        return;

    impl->numChannels = numChannels;

    AudioStreamBasicDescription streamFormat {};
    streamFormat.mSampleRate = sampleRate;
    streamFormat.mFormatID = kAudioFormatLinearPCM;
    streamFormat.mFormatFlags = kAudioFormatFlagIsFloat | kAudioFormatFlagIsNonInterleaved | kAudioFormatFlagIsPacked;
    streamFormat.mBitsPerChannel = 32;
    streamFormat.mChannelsPerFrame = (UInt32) numChannels;
    streamFormat.mFramesPerPacket = 1;
    streamFormat.mBytesPerFrame = sizeof (float);
    streamFormat.mBytesPerPacket = sizeof (float);

    AudioUnitSetProperty (impl->unit, kAudioUnitProperty_StreamFormat, kAudioUnitScope_Output, 0,
                           &streamFormat, sizeof (streamFormat));

    AudioUnitInitialize (impl->unit);

    // GM program 28 "Electric Guitar (clean)" (0-indexed 27) on MIDI channel
    // 1. This AudioUnit doesn't respond to Program Change once it's already
    // running (confirmed via direct testing: identical output across every
    // program tried, first-use or not, with or without an explicit Bank
    // Select first) -- so it always plays this one fixed patch; Organ and
    // Acoustic Guitar are separate synths (see PluginProcessor::processBlock)
    // rather than other patches on this same instance.
    MusicDeviceMIDIEvent (impl->unit, 0xC0, 27, 0, 0);

    if (impl->bufferList != nullptr)
        std::free (impl->bufferList);

    const size_t bufferListSize = sizeof (AudioBufferList) + sizeof (AudioBuffer) * (size_t) juce::jmax (0, numChannels - 1);
    impl->bufferList = (AudioBufferList*) std::malloc (bufferListSize);
    impl->bufferList->mNumberBuffers = (UInt32) numChannels;
    for (int ch = 0; ch < numChannels; ++ch)
    {
        impl->bufferList->mBuffers[(size_t) ch].mNumberChannels = 1;
        impl->bufferList->mBuffers[(size_t) ch].mDataByteSize = (UInt32) (maximumBlockSize * (int) sizeof (float));
        impl->bufferList->mBuffers[(size_t) ch].mData = nullptr; // set per-block below
    }

    impl->renderedSampleCount = 0;
}

void SampledGuitarSynth::renderNextBlock (juce::AudioBuffer<float>& buffer, const juce::MidiBuffer& midiMessages,
                                           int startSample, int numSamples)
{
    if (impl->unit == nullptr || impl->bufferList == nullptr)
        return;

    for (const auto metadata : midiMessages)
    {
        const auto message = metadata.getMessage();
        const auto* rawData = message.getRawData();
        if (message.getRawDataSize() >= 2)
        {
            const UInt8 status = rawData[0];
            const UInt8 data1 = rawData[1];
            const UInt8 data2 = message.getRawDataSize() >= 3 ? rawData[2] : 0;
            MusicDeviceMIDIEvent (impl->unit, status, data1, data2, (UInt32) metadata.samplePosition);
        }
    }

    juce::AudioBuffer<float> scratch (impl->numChannels, numSamples);
    for (int ch = 0; ch < impl->numChannels; ++ch)
    {
        impl->bufferList->mBuffers[(size_t) ch].mData = scratch.getWritePointer (ch);
        impl->bufferList->mBuffers[(size_t) ch].mDataByteSize = (UInt32) (numSamples * (int) sizeof (float));
    }

    AudioUnitRenderActionFlags flags = 0;
    AudioTimeStamp timeStamp {};
    timeStamp.mSampleTime = (Float64) impl->renderedSampleCount;
    timeStamp.mFlags = kAudioTimeStampSampleTimeValid;

    const OSStatus status = AudioUnitRender (impl->unit, &flags, &timeStamp, 0, (UInt32) numSamples, impl->bufferList);
    impl->renderedSampleCount += numSamples;

    if (status != noErr)
        return;

    for (int ch = 0; ch < juce::jmin (buffer.getNumChannels(), impl->numChannels); ++ch)
        buffer.addFrom (ch, startSample, scratch, ch, 0, numSamples);
}

#endif
