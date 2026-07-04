#include "PluginHostSlot.h"

void PluginHostSlot::prepare (double sampleRate, int blockSize)
{
    lastSampleRate = sampleRate;
    lastBlockSize = blockSize;

    if (auto* child = activeChildPtr.load (std::memory_order_acquire))
        child->prepareToPlay (sampleRate, blockSize);
}

void PluginHostSlot::reset()
{
    if (auto* child = activeChildPtr.load (std::memory_order_acquire))
        child->reset();
}

void PluginHostSlot::process (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    if (auto* child = activeChildPtr.load (std::memory_order_acquire))
        child->processBlock (buffer, midi);
}

void PluginHostSlot::setStatus (const juce::String& message)
{
    if (onStatusChanged != nullptr)
        onStatusChanged (message);
}

void PluginHostSlot::publishNewChild (std::unique_ptr<juce::AudioPluginInstance> instance)
{
    instance->setPlayConfigDetails (instance->getTotalNumInputChannels(), instance->getTotalNumOutputChannels(),
                                     lastSampleRate, lastBlockSize);
    instance->prepareToPlay (lastSampleRate, lastBlockSize);

    auto* raw = instance.get();
    ownedChildren.push_back (std::move (instance));
    activeChildPtr.store (raw, std::memory_order_release);
}

void PluginHostSlot::loadPluginFile (juce::AudioPluginFormatManager& formatManager, const juce::File& file)
{
    setStatus ("Querying " + file.getFullPathName() + "...");

    juce::Thread::launch ([this, &formatManager, file]
    {
        juce::OwnedArray<juce::PluginDescription> results;
        const auto path = file.getFullPathName();

        for (auto* format : formatManager.getFormats())
        {
            if (format->fileMightContainThisPluginType (path))
                format->findAllTypesForFile (results, path);

            if (! results.isEmpty())
                break;
        }

        juce::PluginDescription found;
        const bool matched = ! results.isEmpty();
        if (matched)
            found = *results.getFirst();

        juce::MessageManager::callAsync ([this, &formatManager, matched, found]
        {
            if (! matched)
            {
                setStatus ("No plugin found in that file.");
                return;
            }

            setStatus ("Loading " + found.name + " (" + found.pluginFormatName + ")...");

            formatManager.createPluginInstanceAsync (found, lastSampleRate, lastBlockSize,
                [this] (std::unique_ptr<juce::AudioPluginInstance> instance, const juce::String& error)
                {
                    if (instance == nullptr)
                    {
                        setStatus ("Load failed: " + error);
                        return;
                    }

                    setStatus ("Loaded " + instance->getName());
                    publishNewChild (std::move (instance));
                });
        });
    });
}

void PluginHostSlot::unload()
{
    activeChildPtr.store (nullptr, std::memory_order_release);
    setStatus ("Unloaded");
}

juce::String PluginHostSlot::getChildName() const
{
    if (auto* child = activeChildPtr.load (std::memory_order_acquire))
        return child->getName();

    return {};
}

juce::AudioProcessorEditor* PluginHostSlot::createChildEditorIfPossible()
{
    auto* child = activeChildPtr.load (std::memory_order_acquire);
    if (child == nullptr || ! child->hasEditor())
        return nullptr;

    return child->createEditorIfNeeded();
}

juce::ValueTree PluginHostSlot::getStateInformation() const
{
    juce::ValueTree node ("HOSTED_PLUGIN");

    if (auto* child = activeChildPtr.load (std::memory_order_acquire))
    {
        juce::PluginDescription desc;
        child->fillInPluginDescription (desc);

        if (auto descXml = desc.createXml())
            node.setProperty ("description", descXml->toString(), nullptr);

        juce::MemoryBlock childState;
        child->getStateInformation (childState);
        node.setProperty ("state", childState.toBase64Encoding(), nullptr);
    }

    return node;
}

void PluginHostSlot::restoreFromState (juce::AudioPluginFormatManager& formatManager, const juce::ValueTree& state)
{
    auto descriptionXmlText = state.getProperty ("description").toString();
    if (descriptionXmlText.isEmpty())
        return;

    auto descriptionXml = juce::XmlDocument::parse (descriptionXmlText);
    if (descriptionXml == nullptr)
        return;

    juce::PluginDescription desc;
    if (! desc.loadFromXml (*descriptionXml))
        return;

    auto childStateBase64 = state.getProperty ("state").toString();
    auto childState = std::make_shared<juce::MemoryBlock>();
    childState->fromBase64Encoding (childStateBase64);

    setStatus ("Restoring " + desc.name + "...");

    formatManager.createPluginInstanceAsync (desc, lastSampleRate, lastBlockSize,
        [this, childState] (std::unique_ptr<juce::AudioPluginInstance> instance, const juce::String& error)
        {
            if (instance == nullptr)
            {
                setStatus ("Restore failed: " + error);
                return;
            }

            instance->setStateInformation (childState->getData(), (int) childState->getSize());
            setStatus ("Restored " + instance->getName());
            publishNewChild (std::move (instance));
        });
}
