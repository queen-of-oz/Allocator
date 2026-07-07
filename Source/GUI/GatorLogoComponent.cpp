#include "GatorLogoComponent.h"
#include "BinaryData.h"

namespace
{
    // Crops away the empty transparent margin around the artwork, so the
    // component's whole allotted area is used by the shape itself rather
    // than the source image's square canvas (same technique LogoComponent
    // uses for the wordmark).
    juce::Image cropToOpaqueContent (const juce::Image& source, float alphaThreshold = 0.04f)
    {
        juce::Image::BitmapData data (source, juce::Image::BitmapData::readOnly);

        int minX = data.width, minY = data.height, maxX = -1, maxY = -1;

        for (int y = 0; y < data.height; ++y)
        {
            for (int x = 0; x < data.width; ++x)
            {
                if (data.getPixelColour (x, y).getFloatAlpha() > alphaThreshold)
                {
                    minX = juce::jmin (minX, x);
                    minY = juce::jmin (minY, y);
                    maxX = juce::jmax (maxX, x);
                    maxY = juce::jmax (maxY, y);
                }
            }
        }

        if (maxX < minX || maxY < minY)
            return source;

        return source.getClippedImage ({ minX, minY, maxX - minX + 1, maxY - minY + 1 });
    }
}

GatorLogoComponent::GatorLogoComponent()
{
    auto sourceImage = juce::ImageCache::getFromMemory (BinaryData::gator_logo_png, BinaryData::gator_logo_pngSize);
    if (sourceImage.isValid())
        gatorImage = cropToOpaqueContent (sourceImage.convertedToFormat (juce::Image::ARGB));
}

void GatorLogoComponent::paint (juce::Graphics& g)
{
    if (! gatorImage.isValid())
        return;

    const auto bounds = getLocalBounds().toFloat();

    const float aspect = (float) gatorImage.getWidth() / (float) gatorImage.getHeight();
    const float plateWidth = juce::jmin (bounds.getWidth(), bounds.getHeight() * aspect);
    const float plateHeight = juce::jmin (bounds.getHeight(), bounds.getWidth() / aspect);

    // Left-aligned (not centred) within the component's own bounds -- pushes
    // the artwork as far toward the corner as this component's box allows,
    // rather than floating centred with dead space on either side.
    auto plateBounds = juce::Rectangle<float> (bounds.getX(), 0.0f, plateWidth, plateHeight)
                            .withY (bounds.getCentreY() - plateHeight * 0.5f);

    auto scaledImage = gatorImage.rescaled ((int) plateBounds.getWidth(), (int) plateBounds.getHeight(),
                                            juce::Graphics::highResamplingQuality);

    // Same low opacity as the "Ozma" watermark, so the two corner marks
    // read as a matched pair rather than one standing out more than the
    // other.
    g.setOpacity (0.35f);
    g.drawImageAt (scaledImage, (int) plateBounds.getX(), (int) plateBounds.getY());
}

void GatorLogoComponent::mouseUp (const juce::MouseEvent& e)
{
    if (! e.mouseWasDraggedSinceMouseDown() && onClick)
        onClick();
}
