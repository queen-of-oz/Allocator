#include "LogoComponent.h"
#include "BinaryData.h"
#include <cmath>

namespace
{
    // Converts a white-on-black image to white-on-transparent by using each
    // pixel's own brightness as its alpha -- black becomes fully
    // transparent, white stays fully opaque, and the halftone/stripe
    // texture's partial brightness comes through as partial transparency.
    // A gamma curve (< 1) boosts mid-tones so the striped texture reads as
    // bolder/brighter (more solidly opaque) rather than looking washed out
    // where it blends with the background.
    juce::Image chromaKeyBlackToTransparent (const juce::Image& source)
    {
        auto result = source.convertedToFormat (juce::Image::ARGB);
        juce::Image::BitmapData data (result, juce::Image::BitmapData::readWrite);

        constexpr float brightnessGamma = 0.55f;
        constexpr float brightnessMultiplier = 2.0f;

        for (int y = 0; y < data.height; ++y)
        {
            for (int x = 0; x < data.width; ++x)
            {
                const auto pixel = data.getPixelColour (x, y);
                const float brightness = pixel.getPerceivedBrightness() * pixel.getFloatAlpha();
                const float boosted = juce::jmin (1.0f, std::pow (brightness, brightnessGamma) * brightnessMultiplier);
                data.setPixelColour (x, y, juce::Colours::white.withAlpha (boosted));
            }
        }

        return result;
    }

    // Crops away the empty transparent margin around the wordmark, so the
    // component's whole allotted area is used by the text itself rather
    // than the source image's square canvas.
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

LogoComponent::LogoComponent()
{
    auto sourceImage = juce::ImageCache::getFromMemory (BinaryData::logo_png, BinaryData::logo_pngSize);
    if (sourceImage.isValid())
        logoImage = cropToOpaqueContent (chromaKeyBlackToTransparent (sourceImage));
}

void LogoComponent::paint (juce::Graphics& g)
{
    if (! logoImage.isValid())
        return;

    const auto bounds = getLocalBounds().toFloat();

    // Shrinks the rendered logo to 75% of the size it would otherwise fit
    // to within its allotted bounds (rather than shrinking that whole
    // allotted area) -- the logo's aspect ratio is wide enough that it's
    // normally width-constrained, using less than its full allotted height
    // already, so resizing the row itself wouldn't reliably shrink the
    // logo by the intended amount.
    constexpr float sizeScale = 0.75f;

    const float aspect = (float) logoImage.getWidth() / (float) logoImage.getHeight();
    auto plateBounds = bounds.withSizeKeepingCentre (
        juce::jmin (bounds.getWidth(), bounds.getHeight() * aspect) * sizeScale,
        juce::jmin (bounds.getHeight(), bounds.getWidth() / aspect) * sizeScale);

    auto scaledLogo = logoImage.rescaled ((int) plateBounds.getWidth(), (int) plateBounds.getHeight(),
                                          juce::Graphics::highResamplingQuality);

    // DropShadow::drawForImage draws at (0,0) in the current context, so
    // translate the origin to the plate's position first.
    juce::Graphics::ScopedSaveState save (g);
    g.addTransform (juce::AffineTransform::translation (plateBounds.getX(), plateBounds.getY()));

    juce::DropShadow (juce::Colours::black.withAlpha (0.6f), 6, { 0, 2 }).drawForImage (g, scaledLogo);
    g.drawImageAt (scaledLogo, 0, 0);
}
