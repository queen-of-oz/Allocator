#pragma once

#include <functional>
#include <vector>
#include <juce_core/juce_core.h>

class MultibandFuzzSplitterProcessor;

// A small bundled starter-preset pack, so the preset browser isn't empty
// until a user saves their own. Each preset is a plain function that sets
// parameter values on the processor (reusing the same Params:: IDs the rest
// of the plugin uses) rather than a stored state blob -- this stays correct
// automatically if the parameter layout ever changes shape, unlike a frozen
// XML snapshot would.
namespace FactoryPresets
{
    struct Preset
    {
        juce::String name;
        std::function<void (MultibandFuzzSplitterProcessor&)> apply;
    };

    // Display names already carry the "Factory: " prefix PresetManager uses
    // to recognise them (and to keep them out of the way of user-saved
    // names, and un-overwritable/un-deletable).
    const std::vector<Preset>& getAll();

    bool isFactoryPresetName (const juce::String& name);
}
