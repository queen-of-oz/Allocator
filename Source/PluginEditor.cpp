#include "PluginEditor.h"

namespace
{
    constexpr int stripWidth = 160;

    // The shortest the band-strip container can be laid out without
    // clipping each strip's own content (title + mute/solo + distortion +
    // knobs + loop controls + mix + FX-loop buttons + status, see
    // BandStripComponent::resized() -- its fixed rows sum to ~458px, plus
    // the 8px top/bottom margin BandStripComponent::setBounds() reduces by
    // below). The band-strip viewport's vertical scrollbar (enabled below)
    // is the safety net once the window is shrunk smaller than this.
    constexpr int minBandStripContentHeight = 481;

    // Gap between the practice keyboard's keys and its red chassis surround
    // on every side (see VintagePedalLookAndFeel::paintKeyboardSurround).
    constexpr int keyboardBorderMargin = 10;
}

MultibandFuzzSplitterEditor::MultibandFuzzSplitterEditor (MultibandFuzzSplitterProcessor& p)
    : AudioProcessorEditor (&p), processorRef (p),
      toolbar (p), presetBar (p), macroControls (p), crossoverEditor (p.apvts),
      pianoKeyboard (p.getKeyboardState(), juce::MidiKeyboardComponent::horizontalKeyboard),
      practiceBassAttachment (p.apvts, Params::practiceGuitarBassID, practiceBassSlider),
      practiceMidAttachment (p.apvts, Params::practiceGuitarMidID, practiceMidSlider),
      practiceTrebleAttachment (p.apvts, Params::practiceGuitarTrebleID, practiceTrebleSlider)
{
    setLookAndFeel (&lookAndFeel);

    addAndMakeVisible (toolbar);
    addAndMakeVisible (logo);

    subtitleLabel.setText ("Multiband Effects Splitter", juce::dontSendNotification);
    subtitleLabel.setJustificationType (juce::Justification::centred);
    subtitleLabel.setFont (juce::Font (juce::FontOptions (19.5f)));
    subtitleLabel.setColour (juce::Label::textColourId, VintagePedalLookAndFeel::cream.withAlpha (0.7f));
    addAndMakeVisible (subtitleLabel);

    addAndMakeVisible (presetBar);
    addAndMakeVisible (macroControls);
    addAndMakeVisible (crossoverEditor);

    for (int b = 0; b < Params::kMaxBands; ++b)
    {
        bandStrips[(size_t) b] = std::make_unique<BandStripComponent> (processorRef, b);
        bandStripContainer.addAndMakeVisible (*bandStrips[(size_t) b]);
    }

    bandStripViewport.setViewedComponent (&bandStripContainer, false);
    bandStripViewport.setScrollBarsShown (true, true);
    addAndMakeVisible (bandStripViewport);

    // Practice keyboard widget: roughly 3 octaves visible (C2-C5),
    // scrollable beyond that. JUCE maps the top two QWERTY rows to notes by
    // default; it only responds to those keypresses while it actually has
    // keyboard focus (see visibilityChanged()).
    pianoKeyboard.setAvailableRange (36, 84);
    pianoKeyboard.setLowestVisibleKey (48);
    addAndMakeVisible (pianoKeyboard);

    // Tone controls for the practice guitar tone only: Bass, Mid, and
    // Treble, grouped together on the left side of the keyboard. Fender-
    // amp-style knob look applied per-component, not through the shared
    // LookAndFeel.
    practiceBassSlider.setLookAndFeel (&fenderKnobLookAndFeel);
    practiceBassLabel.setText ("Bass", juce::dontSendNotification);
    practiceBassLabel.setJustificationType (juce::Justification::centred);
    practiceBassSlider.setTooltip ("Bass");
    addAndMakeVisible (practiceBassLabel);
    addAndMakeVisible (practiceBassSlider);

    practiceMidSlider.setLookAndFeel (&fenderKnobLookAndFeel);
    practiceMidLabel.setText ("Mid", juce::dontSendNotification);
    practiceMidLabel.setJustificationType (juce::Justification::centred);
    practiceMidSlider.setTooltip ("Mid");
    addAndMakeVisible (practiceMidLabel);
    addAndMakeVisible (practiceMidSlider);

    practiceTrebleSlider.setLookAndFeel (&fenderKnobLookAndFeel);
    practiceTrebleLabel.setText ("Treble", juce::dontSendNotification);
    practiceTrebleLabel.setJustificationType (juce::Justification::centred);
    practiceTrebleSlider.setTooltip ("Treble");
    addAndMakeVisible (practiceTrebleLabel);
    addAndMakeVisible (practiceTrebleSlider);

    // Practice-tone instrument selector: three mutually-exclusive flat
    // switches on the other side of the keyboard, one per
    // Params::practiceGuitarToneChoices entry. Labels are short abbreviations
    // of the full choice names (which are what the tooltip and the actual
    // parameter/automation lane show) since the switch columns are narrow.
    constexpr std::array<const char*, 3> practiceToneShortLabels { "Electric", "Organ", "Acoustic" };
    const std::array<juce::Colour, 3> practiceToneSwitchColours {
        VintagePedalLookAndFeel::keyboardRed.interpolatedWith (juce::Colours::white, 0.55f), // paler red, derived from the keyboard border's own red
        juce::Colour (0xffe08e0b), // orange
        juce::Colour (0xffe0c72b)  // yellow
    };
    practiceGuitarToneChoice = (int) std::round (
        processorRef.apvts.getRawParameterValue (Params::practiceGuitarToneID)->load());
    for (int i = 0; i < 3; ++i)
    {
        practiceToneLabels[(size_t) i] = std::make_unique<juce::Label>();
        practiceToneLabels[(size_t) i]->setText (practiceToneShortLabels[(size_t) i], juce::dontSendNotification);
        practiceToneLabels[(size_t) i]->setJustificationType (juce::Justification::centred);
        practiceToneLabels[(size_t) i]->setFont (juce::Font (juce::FontOptions (10.5f)));
        addAndMakeVisible (*practiceToneLabels[(size_t) i]);

        practiceToneSwitches[(size_t) i] = std::make_unique<FlatSwitchComponent>();
        practiceToneSwitches[(size_t) i]->setTooltip (Params::practiceGuitarToneChoices[i]);
        practiceToneSwitches[(size_t) i]->setPaddleColour (practiceToneSwitchColours[(size_t) i]);
        practiceToneSwitches[(size_t) i]->setOn (i == practiceGuitarToneChoice);
        practiceToneSwitches[(size_t) i]->onClick = [this, i]
        {
            if (auto* param = processorRef.apvts.getParameter (Params::practiceGuitarToneID))
            {
                param->beginChangeGesture();
                param->setValueNotifyingHost (param->convertTo0to1 ((float) i));
                param->endChangeGesture();
            }

            practiceGuitarToneChoice = i;
            for (int j = 0; j < 3; ++j)
                practiceToneSwitches[(size_t) j]->setOn (j == i);
        };
        addAndMakeVisible (*practiceToneSwitches[(size_t) i]);
    }

    watermarkLabel.setText ("Ozma", juce::dontSendNotification);
    watermarkLabel.setJustificationType (juce::Justification::centredRight);
    watermarkLabel.setFont (juce::Font (juce::FontOptions (19.5f, juce::Font::italic)));
    watermarkLabel.setColour (juce::Label::textColourId, VintagePedalLookAndFeel::cream.withAlpha (0.35f));
    watermarkLabel.setInterceptsMouseClicks (false, false);
    addAndMakeVisible (watermarkLabel);

    // Hidden Easter egg -- see the secretModeEnabled/purpleModeAmount
    // comment in PluginEditor.h. No tooltip, no visible hint: it's meant to
    // be found by clicking around, not documented.
    gatorLogo.onClick = [this]
    {
        secretModeEnabled = ! secretModeEnabled;
        processorRef.setLizardKingModeEnabled (secretModeEnabled);
    };
    addAndMakeVisible (gatorLogo);

    setSize (900, 1070);

    // Resizable within limits that keep the macro-controls row's 6 columns
    // and the band strip's own fixed-height content usable; the band-strip
    // viewport's vertical scrollbar (enabled above) covers anything smaller
    // still needed to see the rest of a strip.
    setResizable (true, true);
    setResizeLimits (700, 730, 1800, 1680);

    startTimerHz (10);
    timerCallback(); // establish initial band visibility before first paint
}

MultibandFuzzSplitterEditor::~MultibandFuzzSplitterEditor()
{
    stopTimer();
    practiceBassSlider.setLookAndFeel (nullptr);
    practiceMidSlider.setLookAndFeel (nullptr);
    practiceTrebleSlider.setLookAndFeel (nullptr);
    setLookAndFeel (nullptr);
}

void MultibandFuzzSplitterEditor::visibilityChanged()
{
    // grabKeyboardFocus() asserts if the component isn't actually on
    // screen yet -- can't call this eagerly in the constructor, since the
    // editor isn't shown by the host/Standalone wrapper until afterward.
    // Grabbing it here (rather than on click) means computer-keyboard
    // input for the practice guitar synth works as soon as the editor opens.
    if (isShowing())
        pianoKeyboard.grabKeyboardFocus();
}

void MultibandFuzzSplitterEditor::timerCallback()
{
    const int current = (int) std::round (processorRef.apvts.getRawParameterValue (Params::numActiveBandsID)->load());
    if (current != numActiveBands)
    {
        numActiveBands = current;
        layoutBandStrips();
    }

    const int currentTone = (int) std::round (processorRef.apvts.getRawParameterValue (Params::practiceGuitarToneID)->load());
    if (currentTone != practiceGuitarToneChoice)
    {
        practiceGuitarToneChoice = currentTone;
        for (int i = 0; i < 3; ++i)
            practiceToneSwitches[(size_t) i]->setOn (i == practiceGuitarToneChoice);
    }

    // Step the enclosure's purple fade toward its target each tick, rather
    // than snapping instantly -- "fades" is literal for the hidden Lizard
    // King Easter egg.
    const float target = secretModeEnabled ? 1.0f : 0.0f;
    if (std::abs (purpleModeAmount - target) > 0.001f)
    {
        purpleModeAmount += (target - purpleModeAmount) * 0.15f;
        repaint();
    }
}

void MultibandFuzzSplitterEditor::layoutBandStrips()
{
    for (int b = 0; b < Params::kMaxBands; ++b)
        bandStrips[(size_t) b]->setVisible (b < numActiveBands);

    const int totalStripsWidth = numActiveBands * stripWidth;
    const int containerWidth = juce::jmax (bandStripViewport.getMaximumVisibleWidth(), totalStripsWidth);

    // Never lay the strips out shorter than their own safe minimum content
    // height -- if the viewport itself is shorter than that (window resized
    // small), the vertical scrollbar covers the difference instead of
    // squishing/overlapping each strip's controls.
    const int containerHeight = juce::jmax (bandStripViewport.getMaximumVisibleHeight(), minBandStripContentHeight);
    bandStripContainer.setSize (containerWidth, containerHeight);

    // Centre the strips when there's more room than they need; once there
    // are enough bands to fill (or overflow into scrolling) the viewport,
    // this has no effect since totalStripsWidth >= containerWidth.
    auto area = bandStripContainer.getLocalBounds();
    if (totalStripsWidth < containerWidth)
        area.removeFromLeft ((containerWidth - totalStripsWidth) / 2);

    for (int b = 0; b < numActiveBands; ++b)
        bandStrips[(size_t) b]->setBounds (area.removeFromLeft (stripWidth).reduced (4));
}

void MultibandFuzzSplitterEditor::paint (juce::Graphics& g)
{
    VintagePedalLookAndFeel::paintBodyBackground (g, getLocalBounds().toFloat(), purpleModeAmount);
    VintagePedalLookAndFeel::paintKeyboardSurround (g, keyboardSurroundBounds.toFloat());
}

void MultibandFuzzSplitterEditor::resized()
{
    auto area = getLocalBounds().reduced (10);

    toolbar.setBounds (area.removeFromTop (22));
    area.removeFromTop (6);

    // Shrunk from 160px now that the logo itself renders at 75% size within
    // this row (see LogoComponent::paint's sizeScale) -- the old row height
    // left a lot of dead centred padding above/below the smaller artwork,
    // widening the visual gap before the subtitle below it.
    logo.setBounds (area.removeFromTop (120));
    subtitleLabel.setBounds (area.removeFromTop (28));
    area.removeFromTop (8);

    presetBar.setBounds (area.removeFromTop (32));
    area.removeFromTop (8);

    macroControls.setBounds (area.removeFromTop (165));
    area.removeFromTop (8);

    crossoverEditor.setBounds (area.removeFromTop (70));
    area.removeFromTop (8);

    // Shrunk to exactly the keyboard's own natural width (rather than
    // stretching to the full row and leaving blank space past the last
    // key), then centred the same way the band strips centre themselves
    // within the viewport when there are fewer bands than fit. The red
    // chassis surround (painted in paint()) gets a fixed margin around the
    // keys on every side.
    constexpr int keyboardHeight = 64;
    auto keyboardRow = area.removeFromTop (keyboardHeight + keyboardBorderMargin * 2);

    // The red surround spans the entire row width; the keys sit centred
    // within it at their own natural width, leaving chassis space on either
    // side -- the Bass/Mid/Treble knobs are placed directly in that chassis
    // space, on the surround itself, rather than beside it.
    keyboardSurroundBounds = keyboardRow;
    const int keyboardWidth = juce::jmin ((int) pianoKeyboard.getTotalKeyboardWidth(),
                                           keyboardSurroundBounds.getWidth() - keyboardBorderMargin * 2);
    auto keysArea = keyboardSurroundBounds.reduced (keyboardBorderMargin);
    pianoKeyboard.setBounds (keysArea.withSizeKeepingCentre (keyboardWidth, keysArea.getHeight()));

    // All three tone knobs are grouped together on the left side, centred as
    // a group in the gap between the surround's own left edge and where the
    // keys actually start, so they sit squarely in the middle of the
    // available chassis space regardless of window width/keyboard natural
    // width.
    constexpr int knobColumnWidth = 56;
    constexpr int knobSpacing = 4;
    constexpr int labelTopInset = 12;

    const int totalKnobGroupWidth = knobColumnWidth * 3 + knobSpacing * 2;
    const int leftGapWidth = pianoKeyboard.getX() - keyboardSurroundBounds.getX();
    const int knobGroupStartX = keyboardSurroundBounds.getX() + (leftGapWidth - totalKnobGroupWidth) / 2;

    auto makeKnobArea = [&] (int index)
    {
        return keyboardSurroundBounds.withWidth (knobColumnWidth)
                                      .withX (knobGroupStartX + index * (knobColumnWidth + knobSpacing))
                                      .withTrimmedTop (labelTopInset);
    };

    auto bassKnobArea = makeKnobArea (0);
    practiceBassLabel.setBounds (bassKnobArea.removeFromTop (16));
    practiceBassSlider.setBounds (bassKnobArea.withSizeKeepingCentre (52, 52));

    auto midKnobArea = makeKnobArea (1);
    practiceMidLabel.setBounds (midKnobArea.removeFromTop (16));
    practiceMidSlider.setBounds (midKnobArea.withSizeKeepingCentre (52, 52));

    auto trebleKnobArea = makeKnobArea (2);
    practiceTrebleLabel.setBounds (trebleKnobArea.removeFromTop (16));
    practiceTrebleSlider.setBounds (trebleKnobArea.withSizeKeepingCentre (52, 52));

    // The three practice-tone flat switches are grouped the same way on the
    // opposite side, centred in the gap between where the keys end and the
    // surround's own right edge.
    constexpr int switchColumnWidth = 56;
    constexpr int switchSpacing = 4;
    constexpr int switchLabelTopInset = 12;

    const int totalSwitchGroupWidth = switchColumnWidth * 3 + switchSpacing * 2;
    const int rightGapWidth = keyboardSurroundBounds.getRight() - pianoKeyboard.getRight();
    const int switchGroupStartX = pianoKeyboard.getRight() + (rightGapWidth - totalSwitchGroupWidth) / 2;

    auto makeSwitchArea = [&] (int index)
    {
        return keyboardSurroundBounds.withWidth (switchColumnWidth)
                                      .withX (switchGroupStartX + index * (switchColumnWidth + switchSpacing))
                                      .withTrimmedTop (switchLabelTopInset);
    };

    for (int i = 0; i < 3; ++i)
    {
        auto switchArea = makeSwitchArea (i);
        practiceToneLabels[(size_t) i]->setBounds (switchArea.removeFromTop (16));
        practiceToneSwitches[(size_t) i]->setBounds (switchArea.withSizeKeepingCentre (24, 44));
    }

    area.removeFromTop (8);

    bandStripViewport.setBounds (area);
    layoutBandStrips();

    // Floats over the bottom-right corner of the whole editor, on top of
    // whatever's beneath it (band strips or empty background). Bigger box
    // (for the larger font) inset further from the actual corner than
    // before, giving it more breathing room from the edge.
    watermarkLabel.setBounds (getLocalBounds().removeFromBottom (34).removeFromRight (120).reduced (10, 6));

    // Mirrors the watermark's corner placement on the opposite (bottom-left)
    // side. Same vertical inset as the watermark (6px) so the two line up
    // exactly on the same row. Horizontal inset (8px) is just enough to
    // clear the body's bezel border (painted ~2-6px in from the edge, see
    // VintagePedalLookAndFeel::paintBodyBackground) -- GatorLogoComponent
    // left-aligns its artwork within this box, so the logo still sits as
    // far left as it can without drawing over the border trim.
    gatorLogo.setBounds (getLocalBounds().removeFromBottom (34).removeFromLeft (120).reduced (8, 6));
}
