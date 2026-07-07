#include "BandStripComponent.h"
#include "VintagePedalLookAndFeel.h"
#include "../PluginProcessor.h"

namespace
{
    class ChildEditorWindow : public juce::DocumentWindow
    {
    public:
        ChildEditorWindow (const juce::String& name, std::function<void()> onCloseIn)
            : DocumentWindow (name, juce::Colours::darkgrey, juce::DocumentWindow::closeButton),
              onClose (std::move (onCloseIn))
        {
        }

        void closeButtonPressed() override
        {
            if (onClose != nullptr)
                onClose();
        }

    private:
        std::function<void()> onClose;
    };

    // Starting directory for the "Browse..." file chooser -- just a
    // reasonable default per platform; the user can navigate anywhere.
    juce::File getDefaultPluginBrowseFolder()
    {
       #if JUCE_WINDOWS
        return juce::File ("C:\\Program Files\\Common Files\\VST3");
       #elif JUCE_MAC
        return juce::File ("/Library/Audio/Plug-Ins");
       #else
        return juce::File::getSpecialLocation (juce::File::userHomeDirectory);
       #endif
    }
}

BandStripComponent::BandStripComponent (MultibandFuzzSplitterProcessor& processor, int bandIndexIn)
    : processorRef (processor), bandIndex (bandIndexIn),
      muteAttachment (processor.apvts, Params::bandID (bandIndex, "mute"), muteButton),
      soloAttachment (processor.apvts, Params::bandID (bandIndex, "solo"), soloButton),
      distTypeAttachment (processor.apvts, Params::bandID (bandIndex, "distType"), distTypeCombo),
      driveAttachment (processor.apvts, Params::bandID (bandIndex, "drive"), driveSlider),
      levelAttachment (processor.apvts, Params::bandID (bandIndex, "level"), levelSlider),
      dryWetAttachment (processor.apvts, Params::bandID (bandIndex, "dryWet"), dryWetSlider),
      loopModeAttachment (processor.apvts, Params::bandID (bandIndex, "loopMode"), loopModeCombo),
      stockEffectAttachment (processor.apvts, Params::bandID (bandIndex, "stockEffect"), stockEffectCombo),
      loopMixAttachment (processor.apvts, Params::bandID (bandIndex, "loopMix"), loopMixSlider)
{
    titleLabel.setText (processorRef.getBandName (bandIndex), juce::dontSendNotification);
    titleLabel.setJustificationType (juce::Justification::centred);
    titleLabel.setFont (juce::Font (juce::FontOptions (16.0f, juce::Font::bold)));
    titleLabel.setEditable (false, true, false);
    titleLabel.setTooltip ("Band name");
    titleLabel.onTextChange = [this]
    {
        auto newName = titleLabel.getText().trim();
        if (newName.isEmpty())
            newName = MultibandFuzzSplitterProcessor::getDefaultBandName (bandIndex);

        processorRef.setBandName (bandIndex, newName);
        titleLabel.setText (newName, juce::dontSendNotification);
    };
    addAndMakeVisible (titleLabel);

    muteButton.setTooltip ("Mute");
    addAndMakeVisible (muteButton);

    soloButton.setTooltip ("Solo");
    addAndMakeVisible (soloButton);

    auto setupDropdownNameLabel = [this] (juce::Label& label, const juce::String& text)
    {
        label.setText (text, juce::dontSendNotification);
        label.setJustificationType (juce::Justification::centredLeft);
        label.setFont (juce::Font (juce::FontOptions (11.0f)));
        label.setColour (juce::Label::textColourId, VintagePedalLookAndFeel::cream.withAlpha (0.45f));
        addAndMakeVisible (label);
    };

    setupDropdownNameLabel (distTypeLabel, "Distortion");
    distTypeCombo.addItemList (Params::distortionTypeChoices, 1);
    distTypeCombo.setTooltip ("Distortion");
    addAndMakeVisible (distTypeCombo);

    driveLabel.setText ("Drive", juce::dontSendNotification);
    driveLabel.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (driveLabel);
    driveSlider.setTooltip ("Drive");
    addAndMakeVisible (driveSlider);

    levelLabel.setText ("Level", juce::dontSendNotification);
    levelLabel.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (levelLabel);
    levelSlider.setTooltip ("Level");
    addAndMakeVisible (levelSlider);

    dryWetLabel.setText ("Dry/Wet", juce::dontSendNotification);
    dryWetLabel.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (dryWetLabel);
    dryWetSlider.setTooltip ("Dry/Wet");
    addAndMakeVisible (dryWetSlider);

    setupDropdownNameLabel (loopModeLabel, "Loop Mode");
    loopModeCombo.addItemList (Params::loopModeChoices, 1);
    loopModeCombo.setTooltip ("Loop Mode");
    addAndMakeVisible (loopModeCombo);

    setupDropdownNameLabel (stockEffectLabel, "Effect");
    stockEffectCombo.addItemList (Params::stockEffectChoices, 1);
    stockEffectCombo.setTooltip ("Effect");
    addAndMakeVisible (stockEffectCombo);

    loopMixLabel.setText ("Loop Mix", juce::dontSendNotification);
    loopMixLabel.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (loopMixLabel);
    loopMixSlider.setTooltip ("Loop Mix");
    addAndMakeVisible (loopMixSlider);

    browseButton.onClick = [this]
    {
        fileChooser = std::make_unique<juce::FileChooser> (
            "Select a VST3 or AU plugin to host in this band's FX loop",
            getDefaultPluginBrowseFolder());

        fileChooser->launchAsync (
            juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories,
            [this] (const juce::FileChooser& chooser)
            {
                auto file = chooser.getResult();
                if (file != juce::File())
                    processorRef.getBandPluginHostSlot (bandIndex).loadPluginFile (processorRef.getFormatManager(), file);
            });
    };
    browseButton.setTooltip ("Browse");
    addAndMakeVisible (browseButton);

    openEditorButton.onClick = [this]
    {
        auto& slot = processorRef.getBandPluginHostSlot (bandIndex);
        auto* childEditor = slot.createChildEditorIfPossible();
        if (childEditor == nullptr)
            return;

        auto window = std::make_unique<ChildEditorWindow> (slot.getChildName(), [this] { childWindow.reset(); });
        window->setContentNonOwned (childEditor, true);
        window->setResizable (true, false);
        window->setUsingNativeTitleBar (true);
        window->centreWithSize (childEditor->getWidth(), childEditor->getHeight());
        window->setVisible (true);

        childWindow = std::move (window);
    };
    openEditorButton.setTooltip ("Open Editor");
    addAndMakeVisible (openEditorButton);

    unloadButton.onClick = [this]
    {
        processorRef.getBandPluginHostSlot (bandIndex).unload();
    };
    unloadButton.setTooltip ("Unload");
    addAndMakeVisible (unloadButton);

    loopStatusLabel.setText ("(empty)", juce::dontSendNotification);
    loopStatusLabel.setJustificationType (juce::Justification::centred);
    loopStatusLabel.setFont (juce::Font (juce::FontOptions (11.0f)));
    addAndMakeVisible (loopStatusLabel);

    processorRef.getBandPluginHostSlot (bandIndex).onStatusChanged = [this] (juce::String message)
    {
        loopStatusLabel.setText (message, juce::dontSendNotification);
    };

    startTimerHz (5);
}

BandStripComponent::~BandStripComponent()
{
    stopTimer();
    processorRef.getBandPluginHostSlot (bandIndex).onStatusChanged = nullptr;
}

void BandStripComponent::timerCallback()
{
    // Keeps the title in sync with externally-driven name changes (preset
    // load, DAW session restore) without clobbering an in-progress edit.
    if (titleLabel.isBeingEdited())
        return;

    const auto processorName = processorRef.getBandName (bandIndex);
    if (titleLabel.getText() != processorName)
        titleLabel.setText (processorName, juce::dontSendNotification);
}

void BandStripComponent::paint (juce::Graphics& g)
{
    VintagePedalLookAndFeel::fillPanelWithGloss (g, getLocalBounds().toFloat().reduced (2.0f), 6.0f);
}

void BandStripComponent::resized()
{
    auto area = getLocalBounds().reduced (6);

    titleLabel.setBounds (area.removeFromTop (22));

    auto muteSoloRow = area.removeFromTop (24);
    muteButton.setBounds (muteSoloRow.removeFromLeft (muteSoloRow.getWidth() / 2));
    soloButton.setBounds (muteSoloRow);

    area.removeFromTop (4);
    distTypeLabel.setBounds (area.removeFromTop (14));
    distTypeCombo.setBounds (area.removeFromTop (24));
    area.removeFromTop (6);

    auto knobRow = area.removeFromTop (70);
    const int knobWidth = knobRow.getWidth() / 3;
    auto layoutKnob = [] (juce::Rectangle<int> column, juce::Label& label, juce::Slider& slider)
    {
        label.setBounds (column.removeFromBottom (16));
        slider.setBounds (column);
    };
    layoutKnob (knobRow.removeFromLeft (knobWidth), driveLabel, driveSlider);
    layoutKnob (knobRow.removeFromLeft (knobWidth), levelLabel, levelSlider);
    layoutKnob (knobRow, dryWetLabel, dryWetSlider);

    area.removeFromTop (8);
    loopModeLabel.setBounds (area.removeFromTop (14));
    loopModeCombo.setBounds (area.removeFromTop (24));
    area.removeFromTop (4);
    stockEffectLabel.setBounds (area.removeFromTop (14));
    stockEffectCombo.setBounds (area.removeFromTop (24));
    area.removeFromTop (6);

    auto mixRow = area.removeFromTop (70);
    auto mixLabelRow = mixRow.removeFromBottom (16);
    constexpr int mixControlWidth = 90;
    loopMixLabel.setBounds (mixLabelRow.withSizeKeepingCentre (juce::jmin (mixLabelRow.getWidth(), mixControlWidth),
                                                               mixLabelRow.getHeight()));
    loopMixSlider.setBounds (mixRow.withSizeKeepingCentre (juce::jmin (mixRow.getWidth(), mixControlWidth),
                                                           mixRow.getHeight()));

    area.removeFromTop (6);
    browseButton.setBounds (area.removeFromTop (24));
    area.removeFromTop (4);
    openEditorButton.setBounds (area.removeFromTop (24));
    area.removeFromTop (4);
    unloadButton.setBounds (area.removeFromTop (24));
    area.removeFromTop (4);
    loopStatusLabel.setBounds (area.removeFromTop (28));
}
