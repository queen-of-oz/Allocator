#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

// Draws the user-supplied "Allocator" wordmark (embedded via BinaryData),
// scaled to fit and centred. The source image is white text on a black
// square; the black background is converted to transparent (using each
// pixel's own brightness as its alpha) so the wordmark reads as if
// silkscreened directly onto the enclosure, with a soft drop shadow
// (derived from the image's own alpha shape) for a little lift.
class LogoComponent : public juce::Component
{
public:
    LogoComponent();

    void paint (juce::Graphics&) override;

private:
    juce::Image logoImage;
};
