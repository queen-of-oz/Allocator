#include "HelpKeyComponent.h"
#include "VintagePedalLookAndFeel.h"

HelpKeyComponent::HelpKeyComponent()
{
    setTooltip (buildHelpText());
}

juce::String HelpKeyComponent::buildHelpText()
{
    return
        "Preset list: includes bundled \"Factory:\" starter presets alongside your own saved presets; factory ones can't be overwritten or deleted.\n"
        "Bands: number of active frequency bands (1-8).\n"
        "Input / Output: gain trim before the split / after recombination.\n"
        "Limiter meter (under Output): click \"Limiter\" to toggle the output safety limiter; the bars show live L/R peak+RMS and light red on clipping.\n"
        "Dry/Wet (macro): blends the unprocessed input back in with the fully processed signal.\n"
        "Oversampling: internal upsampling (Off/2x/4x) around each band's distortion to reduce aliasing.\n"
        "Bypass: true hardware-style bypass -- click the LED to disable all processing.\n"
        "Scope: shows each active band's live post-processing waveform in its own colour.\n"
        "Crossover axis: drag the markers to set the frequency split points between bands.\n"
        "Band title: double-click to rename that band.\n"
        "Mute / Solo: standard per-band mix controls.\n"
        "Distortion: circuit-accurate model for that band (Fuzz Face, Tube Screamer, Blues Driver, Clean Boost, Boss FZ-1, Big Muff).\n"
        "Drive / Level / Dry-Wet (per band): gain into the distortion, output level, and clean/distorted blend.\n"
        "Loop Mode: Bypass, a built-in Stock Effect, or a Hosted third-party plugin for that band's FX loop.\n"
        "Stock Effect: built-in Chorus (CE-2), Delay (DM-2), or Reverb (spring) when Loop Mode is Stock Effect.\n"
        "Loop Mix: blends the FX loop's output back into that band's signal.\n"
        "Browse / Open Editor / Unload: load, edit, or remove a third-party plugin in that band's FX loop.";
}

void HelpKeyComponent::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat().reduced (1.0f);

    juce::DropShadow shadow (juce::Colours::black.withAlpha (0.5f), 4, { 1, 1 });
    juce::Path circle;
    circle.addEllipse (bounds);
    shadow.drawForPath (g, circle);

    juce::ColourGradient fillGradient (VintagePedalLookAndFeel::cream.brighter (0.1f),
                                        bounds.getX(), bounds.getY(),
                                        VintagePedalLookAndFeel::cream.darker (0.2f),
                                        bounds.getRight(), bounds.getBottom(), false);
    g.setGradientFill (fillGradient);
    g.fillEllipse (bounds);

    g.setColour (VintagePedalLookAndFeel::amber);
    g.drawEllipse (bounds.reduced (1.0f), 1.5f);

    g.setColour (VintagePedalLookAndFeel::chassis);
    g.setFont (juce::Font (juce::FontOptions (bounds.getHeight() * 0.6f, juce::Font::bold)));
    g.drawText ("?", getLocalBounds(), juce::Justification::centred);
}
