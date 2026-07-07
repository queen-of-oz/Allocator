#pragma once

#include <functional>
#include <juce_gui_basics/juce_gui_basics.h>

// Draws a second, user-supplied logo mark (embedded via BinaryData): a white
// line-art alligator silhouette on a transparent background. Unlike
// LogoComponent's wordmark, the source file already has a clean alpha
// channel (fully transparent background, fully opaque white linework), so no
// chroma-keying is needed -- just cropping to the opaque content and drawing
// at a fixed low opacity, matching the "Ozma" watermark's size/opacity
// treatment rather than the main logo's full-brightness one.
//
// Also a hidden Easter-egg trigger: clicking it fires onClick with no other
// visible affordance (no tooltip, no hover highlight, not mentioned in the
// toolbar's "Show All Tips" reference) -- deliberately undocumented, since
// the whole point is that it's meant to be discovered rather than labelled.
class GatorLogoComponent : public juce::Component
{
public:
    GatorLogoComponent();

    void paint (juce::Graphics&) override;
    void mouseUp (const juce::MouseEvent&) override;

    std::function<void()> onClick;

private:
    juce::Image gatorImage;
};
