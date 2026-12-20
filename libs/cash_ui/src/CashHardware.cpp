#include "cash/ui/CashHardware.h"

#include <cmath>
#include <map>

namespace cash
{
namespace
{
juce::uint32 hashPalette (const HardwarePalette& p, int w, int h)
{
    juce::uint32 hash = p.metal.getARGB();
    hash = hash * 16777619u ^ p.metalDark.getARGB();
    hash = hash * 16777619u ^ p.metalLight.getARGB();
    hash = hash * 16777619u ^ static_cast<juce::uint32> (w);
    hash = hash * 16777619u ^ static_cast<juce::uint32> (h);
    return hash;
}

HardwarePalette makePalette (juce::uint32 metal, juce::uint32 dark, juce::uint32 light,
                             juce::uint32 ink, juce::uint32 muted, juce::uint32 accent,
                             juce::uint32 glow, bool lightPlate)
{
    HardwarePalette p;
    p.metal = juce::Colour (metal);
    p.metalDark = juce::Colour (dark);
    p.metalLight = juce::Colour (light);
    p.ink = juce::Colour (ink);
    p.inkMuted = juce::Colour (muted);
    p.accent = juce::Colour (accent);
    p.vuGlow = juce::Colour (glow);
    p.lightPlate = lightPlate;
    return p;
}
}

HardwarePalette rackPalette()
{
    return makePalette (0xff3A414C, 0xff1C2128, 0xff6D7684, 0xffF2F4F7, 0xffC5CDD6, 0xff3DDC84, 0xffF0B429, false);
}

HardwarePalette paletteForModule (const juce::String& moduleId)
{
    if (moduleId == "CashComp")
        return makePalette (0xffC5CCD4, 0xff8E99A6, 0xffEEF2F5, 0xff1A1E24, 0xff3E4650, 0xffB45309, 0xffF6C453, true);
    if (moduleId == "CashEQ")
        return makePalette (0xff1C2A44, 0xff101826, 0xff3D5274, 0xffF4F1E8, 0xffC9D0DC, 0xffE8C872, 0xff7DD3FC, false);
    if (moduleId == "CashSat")
        return makePalette (0xff6E1E24, 0xff3A1014, 0xffA33A42, 0xffF8E8D8, 0xffE2C2B0, 0xffF59E0B, 0xffFBBF24, false);
    if (moduleId == "CashBus")
        return makePalette (0xff3E5368, 0xff243140, 0xff6E879C, 0xffF3F6F8, 0xffD0D8E0, 0xff38BDF8, 0xffF6C453, false);
    if (moduleId == "CashMaster")
        return makePalette (0xffD9C7A3, 0xffA8926C, 0xffF3E6C8, 0xff2A2118, 0xff5C4E3A, 0xff9A3412, 0xffF6C453, true);
    if (moduleId == "CashDelay")
        return makePalette (0xff3A3D32, 0xff22241C, 0xff5C614E, 0xffF3E6C4, 0xffD2C7A4, 0xffF59E0B, 0xff86EFAC, false);
    if (moduleId == "CashVerb")
        return makePalette (0xff243044, 0xff141C2A, 0xff3E5270, 0xffE8EEF6, 0xffB7C3D4, 0xffF59E0B, 0xff93C5FD, false);
    if (moduleId == "CashLevel")
        return makePalette (0xff4A515A, 0xff2A3036, 0xff7A838E, 0xffF4F6F8, 0xffD0D5DB, 0xff34D399, 0xffF6C453, false);
    if (moduleId == "CashDeEss" || moduleId == "CashGate")
        return makePalette (0xff2A2D31, 0xff16181B, 0xff4A4F56, 0xffF3F4F6, 0xffC4C8CE, 0xffF59E0B, 0xffF6C453, false);
    if (moduleId == "CashTune")
        return makePalette (0xff3F4650, 0xff23282F, 0xff6B7380, 0xffF8FAFC, 0xffD1D5DB, 0xff34D399, 0xff67E8F9, false);
    if (moduleId == "CashFlange" || moduleId == "CashDouble")
        return makePalette (0xff2F4A4E, 0xff1A2C2F, 0xff4F7378, 0xffF0FDFA, 0xffCDE7E4, 0xff5EEAD4, 0xff67E8F9, false);
    if (moduleId == "CashLimit")
        return makePalette (0xff5C636C, 0xff343A42, 0xff8B939C, 0xffF8FAFC, 0xffD6DBE1, 0xffEF4444, 0xffF6C453, false);
    return rackPalette();
}

juce::Image CashHardware::brushedMetal (const HardwarePalette& palette, int width, int height)
{
    width = juce::jmax (8, width);
    height = juce::jmax (8, height);
    static std::map<juce::uint32, juce::Image> cache;
    const auto key = hashPalette (palette, width, height);
    if (auto it = cache.find (key); it != cache.end())
        return it->second;

    juce::Image image (juce::Image::RGB, width, height, false);
    juce::Image::BitmapData pixels (image, juce::Image::BitmapData::writeOnly);
    juce::Random rng (0x51C0FFEEu ^ key);

    const auto base = palette.metal;
    for (int y = 0; y < height; ++y)
    {
        const float yn = static_cast<float> (y) / static_cast<float> (height - 1);
        const float vignette = 1.0f - 0.22f * std::pow (std::abs (yn - 0.46f) * 1.7f, 1.4f);
        const float row = (rng.nextFloat() - 0.5f) * 14.0f;
        const float streak = 6.0f * std::sin (static_cast<float> (y) * 0.85f)
                           + 3.0f * std::sin (static_cast<float> (y) * 2.4f);
        for (int x = 0; x < width; ++x)
        {
            const float xn = static_cast<float> (x) / static_cast<float> (width - 1);
            const float edge = 1.0f - 0.20f * std::pow (std::abs (xn - 0.5f) * 2.0f, 1.6f);
            const float grain = row + streak + (rng.nextFloat() - 0.5f) * 9.0f
                              + 4.0f * std::sin (static_cast<float> (x) * 0.11f + static_cast<float> (y) * 0.02f);
            auto c = base.withMultipliedBrightness (juce::jlimit (0.52f, 1.28f, vignette * edge));
            c = c.withBrightness (juce::jlimit (0.0f, 1.0f, c.getBrightness() + grain / 255.0f));
            if (palette.lightPlate)
                c = c.interpolatedWith (palette.metalLight, 0.08f);
            pixels.setPixelColour (x, y, c);
        }
    }

    cache.emplace (key, image);
    return image;
}

void CashHardware::paintScrew (juce::Graphics& g, juce::Point<float> centre, float radius, bool hex)
{
    g.setColour (juce::Colours::black.withAlpha (0.35f));
    g.fillEllipse (centre.x - radius + 1.0f, centre.y - radius + 1.4f, radius * 2.0f, radius * 2.0f);

    juce::ColourGradient metal (juce::Colour (0xffF4F6F8), centre.x - radius * 0.4f, centre.y - radius * 0.5f,
                                juce::Colour (0xff6B7280), centre.x + radius, centre.y + radius, true);
    g.setGradientFill (metal);
    g.fillEllipse (centre.x - radius, centre.y - radius, radius * 2.0f, radius * 2.0f);
    g.setColour (juce::Colour (0xff2A2E33));
    g.drawEllipse (centre.x - radius, centre.y - radius, radius * 2.0f, radius * 2.0f, 1.0f);

    g.setColour (juce::Colour (0xff1F2328));
    if (hex)
    {
        juce::Path hexPath;
        for (int i = 0; i < 6; ++i)
        {
            const float a = juce::MathConstants<float>::pi / 6.0f + static_cast<float> (i) * juce::MathConstants<float>::pi / 3.0f;
            const float px = centre.x + std::cos (a) * radius * 0.42f;
            const float py = centre.y + std::sin (a) * radius * 0.42f;
            if (i == 0) hexPath.startNewSubPath (px, py); else hexPath.lineTo (px, py);
        }
        hexPath.closeSubPath();
        g.strokePath (hexPath, juce::PathStrokeType (1.2f));
    }
    else
    {
        g.drawLine (centre.x - radius * 0.55f, centre.y, centre.x + radius * 0.55f, centre.y, 1.3f);
        g.drawLine (centre.x, centre.y - radius * 0.55f, centre.x, centre.y + radius * 0.55f, 1.3f);
    }
}

void CashHardware::paintRackEar (juce::Graphics& g, juce::Rectangle<float> ear, bool left)
{
    juce::ColourGradient steel (juce::Colour (0xffD5DBE2), ear.getX(), ear.getY(),
                                juce::Colour (0xff6B7280), ear.getRight(), ear.getBottom(), false);
    g.setGradientFill (steel);
    g.fillRect (ear);
    g.setColour (juce::Colours::black.withAlpha (0.35f));
    g.drawRect (ear, 1.0f);

    const float cx = ear.getCentreX();
    for (float y : { ear.getY() + 18.0f, ear.getBottom() - 18.0f })
    {
        auto slot = juce::Rectangle<float> (cx - 5.0f, y - 11.0f, 10.0f, 22.0f);
        g.setColour (juce::Colour (0xff111418));
        g.fillRoundedRectangle (slot, 5.0f);
        g.setColour (juce::Colour (0xff9CA3AF));
        g.drawRoundedRectangle (slot.reduced (0.6f), 4.4f, 1.0f);
        paintScrew (g, { cx, y }, 4.2f, false);
    }

    juce::ignoreUnused (left);
}

void CashHardware::paintFaceplate (juce::Graphics& g, juce::Rectangle<int> bounds,
                                   const HardwarePalette& palette,
                                   const juce::String& model,
                                   const juce::String& badge,
                                   bool withEars)
{
    auto r = bounds.toFloat();
    g.setColour (juce::Colour (0xff0A0C0F));
    g.fillRect (r);

    if (withEars)
    {
        auto leftEar = r.removeFromLeft (28.0f);
        auto rightEar = r.removeFromRight (28.0f);
        paintRackEar (g, leftEar, true);
        paintRackEar (g, rightEar, false);
    }

    g.drawImage (brushedMetal (palette, juce::jmax (8, static_cast<int> (r.getWidth())),
                               juce::jmax (8, static_cast<int> (r.getHeight()))),
                 r, juce::RectanglePlacement::stretchToFit);

    juce::ColourGradient topBevel (palette.metalLight.withAlpha (0.42f), r.getX(), r.getY(),
                                   juce::Colours::transparentBlack, r.getX(), r.getY() + 18.0f, false);
    g.setGradientFill (topBevel);
    g.fillRect (r.getX(), r.getY(), r.getWidth(), 18.0f);
    juce::ColourGradient bottomShade (juce::Colours::transparentBlack, r.getX(), r.getBottom() - 16.0f,
                                      juce::Colours::black.withAlpha (0.38f), r.getX(), r.getBottom(), false);
    g.setGradientFill (bottomShade);
    g.fillRect (r.getX(), r.getBottom() - 16.0f, r.getWidth(), 16.0f);

    g.setColour (palette.metalLight.withAlpha (0.7f));
    g.drawLine (r.getX(), r.getY() + 1.0f, r.getRight(), r.getY() + 1.0f, 1.6f);
    g.setColour (juce::Colours::black.withAlpha (0.5f));
    g.drawLine (r.getX(), r.getBottom() - 1.5f, r.getRight(), r.getBottom() - 1.5f, 2.2f);
    g.setColour (palette.metalDark.withAlpha (0.85f));
    g.drawRect (r, 1.3f);
    g.setColour (palette.inkMuted.withAlpha (0.22f));
    g.drawRect (r.reduced (7.0f), 1.0f);

    paintScrew (g, { r.getX() + 14.0f, r.getY() + 14.0f }, 5.6f, false);
    paintScrew (g, { r.getRight() - 14.0f, r.getY() + 14.0f }, 5.6f, true);
    paintScrew (g, { r.getX() + 14.0f, r.getBottom() - 14.0f }, 5.6f, true);
    paintScrew (g, { r.getRight() - 14.0f, r.getBottom() - 14.0f }, 5.6f, false);

    if (model.isNotEmpty())
    {
        g.setColour (palette.ink);
        g.setFont (juce::Font (juce::FontOptions (18.0f, juce::Font::bold)));
        g.drawText (model, juce::Rectangle<float> (r.getX() + 28.0f, r.getY() + 8.0f, 320.0f, 24.0f),
                    juce::Justification::centredLeft);
    }
    if (badge.isNotEmpty())
        paintBadge (g, { r.getRight() - 268.0f, r.getY() + 8.0f, 232.0f, 22.0f }, badge, palette);

    g.setColour (palette.inkMuted.withAlpha (0.55f));
    g.drawLine (r.getX() + 18.0f, r.getY() + 36.0f, r.getRight() - 18.0f, r.getY() + 36.0f, 1.0f);
}

void CashHardware::paintKnob (juce::Graphics& g, juce::Rectangle<float> bounds,
                              float sliderPos, float startAngle, float endAngle,
                              KnobStyle style, KnobCap cap, juce::Colour pointer)
{
    const auto centre = bounds.getCentre();
    const float radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const float angle = startAngle + sliderPos * (endAngle - startAngle);

    g.setColour (juce::Colours::black.withAlpha (0.42f));
    g.fillEllipse (centre.x - radius + 2.4f, centre.y - radius + 4.2f, radius * 2.0f, radius * 2.0f);
    g.setColour (juce::Colours::black.withAlpha (0.22f));
    g.fillEllipse (centre.x - radius + 1.0f, centre.y - radius + 2.0f, radius * 2.0f, radius * 2.0f);

    auto capColour = juce::Colour (0xff3A4048);
    switch (cap)
    {
        case KnobCap::Silver: capColour = juce::Colour (0xffD5DBE2); break;
        case KnobCap::Black: capColour = juce::Colour (0xff1C1F24); break;
        case KnobCap::Red: capColour = juce::Colour (0xffB42318); break;
        case KnobCap::Blue: capColour = juce::Colour (0xff1D4E89); break;
        case KnobCap::Gold: capColour = juce::Colour (0xffC6A15B); break;
        case KnobCap::Cream: capColour = juce::Colour (0xffE7D7B1); break;
        case KnobCap::Gunmetal: break;
    }

    if (style == KnobStyle::ChickenHead)
    {
        g.setColour (juce::Colour (0xff1A1C20));
        g.fillEllipse (centre.x - radius * 0.42f, centre.y - radius * 0.42f, radius * 0.84f, radius * 0.84f);
        juce::Path head;
        head.startNewSubPath (0.0f, -radius + 2.0f);
        head.lineTo (radius * 0.28f, -radius * 0.15f);
        head.lineTo (radius * 0.22f, radius * 0.18f);
        head.lineTo (-radius * 0.22f, radius * 0.18f);
        head.lineTo (-radius * 0.28f, -radius * 0.15f);
        head.closeSubPath();
        g.setColour (juce::Colour (0xff2A2E34));
        g.fillPath (head, juce::AffineTransform::rotation (angle).translated (centre.x, centre.y));
        g.setColour (juce::Colour (0xffE5E7EB));
        g.strokePath (head, juce::PathStrokeType (1.1f), juce::AffineTransform::rotation (angle).translated (centre.x, centre.y));
        g.setColour (pointer);
        g.fillEllipse (centre.x - 3.0f, centre.y - 3.0f, 6.0f, 6.0f);
        return;
    }

    const bool knurled = style == KnobStyle::Knurled;
    juce::ColourGradient body (knurled ? juce::Colour (0xffF8FAFC) : juce::Colour (0xff4B515A),
                               centre.x - radius * 0.45f, centre.y - radius * 0.6f,
                               knurled ? juce::Colour (0xff6B7280) : juce::Colour (0xff0E1013),
                               centre.x + radius * 0.65f, centre.y + radius * 0.75f, true);
    g.setGradientFill (body);
    g.fillEllipse (centre.x - radius, centre.y - radius, radius * 2.0f, radius * 2.0f);

    g.setColour (juce::Colours::black.withAlpha (0.35f));
    g.drawEllipse (centre.x - radius, centre.y - radius, radius * 2.0f, radius * 2.0f, 1.2f);
    g.setColour (juce::Colours::white.withAlpha (0.18f));
    g.drawEllipse (centre.x - radius + 1.4f, centre.y - radius + 1.2f, radius * 2.0f - 2.8f, radius * 2.0f - 2.8f, 1.0f);

    const int flutes = knurled ? 48 : 22;
    for (int i = 0; i < flutes; ++i)
    {
        const float a = static_cast<float> (i) * juce::MathConstants<float>::twoPi / static_cast<float> (flutes);
        const float inner = radius * (knurled ? 0.80f : 0.70f);
        g.setColour ((i % 2 == 0 ? juce::Colours::white : juce::Colours::black).withAlpha (knurled ? 0.22f : 0.34f));
        g.drawLine (centre.x + std::cos (a) * inner, centre.y + std::sin (a) * inner,
                    centre.x + std::cos (a) * (radius - 1.4f), centre.y + std::sin (a) * (radius - 1.4f),
                    knurled ? 1.05f : 1.8f);
    }

    const float ringR = radius * (knurled ? 0.70f : 0.66f);
    juce::ColourGradient ring (juce::Colour (0xffF3F4F6), centre.x - ringR * 0.3f, centre.y - ringR * 0.4f,
                               juce::Colour (0xff6B7280), centre.x + ringR * 0.5f, centre.y + ringR * 0.6f, true);
    g.setGradientFill (ring);
    g.fillEllipse (centre.x - ringR, centre.y - ringR, ringR * 2.0f, ringR * 2.0f);

    const float capR = radius * (knurled ? 0.58f : 0.54f);
    juce::ColourGradient capGrad (capColour.brighter (0.42f), centre.x - capR * 0.35f, centre.y - capR * 0.45f,
                                  capColour.darker (0.42f), centre.x + capR * 0.55f, centre.y + capR * 0.65f, true);
    g.setGradientFill (capGrad);
    g.fillEllipse (centre.x - capR, centre.y - capR, capR * 2.0f, capR * 2.0f);
    g.setColour (juce::Colours::white.withAlpha (0.32f));
    g.drawEllipse (centre.x - capR, centre.y - capR, capR * 2.0f, capR * 2.0f, 1.1f);

    juce::Path mark;
    mark.addRoundedRectangle (-1.5f, -capR + 3.0f, 3.0f, capR * 0.62f, 1.1f);
    g.setColour (juce::Colours::black.withAlpha (0.35f));
    g.fillPath (mark, juce::AffineTransform::rotation (angle).translated (centre.x + 0.8f, centre.y + 0.8f));
    g.setColour (pointer);
    g.fillPath (mark, juce::AffineTransform::rotation (angle).translated (centre.x, centre.y));

    g.setColour (juce::Colours::white.withAlpha (0.28f));
    g.fillEllipse (centre.x - capR * 0.48f, centre.y - capR * 0.66f, capR * 0.58f, capR * 0.30f);
}

void CashHardware::paintKnobScale (juce::Graphics& g, juce::Rectangle<float> bounds,
                                   float startAngle, float endAngle,
                                   const juce::StringArray& marks, juce::Colour ink)
{
    if (marks.isEmpty())
        return;
    const auto centre = bounds.getCentre();
    const float radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f + 7.0f;
    g.setFont (juce::Font (juce::FontOptions (9.0f, juce::Font::bold)));
    for (int i = 0; i < marks.size(); ++i)
    {
        const float t = marks.size() == 1 ? 0.0f : static_cast<float> (i) / static_cast<float> (marks.size() - 1);
        const float a = startAngle + t * (endAngle - startAngle);
        const float x = centre.x + std::sin (a) * radius;
        const float y = centre.y - std::cos (a) * radius;
        g.setColour (ink.withAlpha (0.85f));
        g.drawLine (centre.x + std::sin (a) * (radius - 5.0f), centre.y - std::cos (a) * (radius - 5.0f), x, y, 1.0f);
        g.drawText (marks[i], juce::Rectangle<float> (x - 12.0f, y - 7.0f, 24.0f, 12.0f), juce::Justification::centred);
    }
}

void CashHardware::paintFader (juce::Graphics& g, juce::Rectangle<float> bounds,
                               float sliderPos, bool vertical, const HardwarePalette& palette)
{
    if (vertical)
    {
        auto slot = juce::Rectangle<float> (bounds.getCentreX() - 7.0f, bounds.getY() + 4.0f, 14.0f, bounds.getHeight() - 8.0f);
        g.setColour (juce::Colours::black.withAlpha (0.55f));
        g.fillRoundedRectangle (slot.translated (0.0f, 1.0f), 4.0f);
        g.setColour (juce::Colour (0xff0E1114));
        g.fillRoundedRectangle (slot, 4.0f);
        g.setColour (palette.metalLight.withAlpha (0.35f));
        g.drawRoundedRectangle (slot, 4.0f, 1.0f);
        g.setColour (juce::Colours::white.withAlpha (0.08f));
        g.drawLine (slot.getX() + 2.0f, slot.getY() + 4.0f, slot.getX() + 2.0f, slot.getBottom() - 4.0f, 1.0f);

        auto cap = juce::Rectangle<float> (bounds.getX() + 1.0f, sliderPos - 16.0f, bounds.getWidth() - 2.0f, 32.0f);
        g.setColour (juce::Colours::black.withAlpha (0.45f));
        g.fillRoundedRectangle (cap.translated (0.0f, 2.5f), 4.0f);
        juce::ColourGradient metal (juce::Colour (0xffF8FAFC), cap.getX(), cap.getY(),
                                    juce::Colour (0xff6B7280), cap.getX(), cap.getBottom(), false);
        g.setGradientFill (metal);
        g.fillRoundedRectangle (cap, 4.0f);
        g.setColour (juce::Colour (0xff2A2E33));
        g.drawRoundedRectangle (cap, 4.0f, 1.1f);
        g.setColour (juce::Colours::white.withAlpha (0.35f));
        g.drawLine (cap.getX() + 4.0f, cap.getY() + 2.0f, cap.getRight() - 4.0f, cap.getY() + 2.0f, 1.0f);
        for (int i = 0; i < 5; ++i)
        {
            const float y = cap.getY() + 6.0f + i * 4.0f;
            g.setColour (juce::Colours::black.withAlpha (0.28f));
            g.drawLine (cap.getX() + 8.0f, y, cap.getRight() - 8.0f, y, 1.0f);
        }
        g.setColour (palette.accent);
        g.fillRect (cap.getX() + 5.0f, cap.getCentreY() - 1.2f, cap.getWidth() - 10.0f, 2.4f);
        return;
    }

    auto track = bounds.withSizeKeepingCentre (bounds.getWidth(), 6.0f);
    g.setColour (juce::Colour (0xff111418));
    g.fillRoundedRectangle (track, 3.0f);
    g.setColour (palette.metalLight);
    g.fillRoundedRectangle (sliderPos - 7.0f, bounds.getCentreY() - 10.0f, 14.0f, 20.0f, 2.0f);
}

void CashHardware::paintVu (juce::Graphics& g, juce::Rectangle<float> bounds,
                            float amount01, const juce::String& caption,
                            juce::Colour glow, bool gainReduction)
{
    g.setColour (juce::Colours::black.withAlpha (0.45f));
    g.fillRoundedRectangle (bounds.translated (0.0f, 2.0f), 6.0f);

    juce::ColourGradient bezel (juce::Colour (0xffD7DDE3), bounds.getX(), bounds.getY(),
                                juce::Colour (0xff4B5563), bounds.getRight(), bounds.getBottom(), false);
    g.setGradientFill (bezel);
    g.fillRoundedRectangle (bounds, 6.0f);

    auto face = bounds.reduced (8.0f, 7.0f);
    const auto cream = juce::Colour (0xffF6E7B8).interpolatedWith (glow, 0.28f);
    juce::ColourGradient lamp (cream.brighter (0.18f), face.getCentreX(), face.getY() + 4.0f,
                               cream.darker (0.18f), face.getCentreX(), face.getBottom(), false);
    g.setGradientFill (lamp);
    g.fillRoundedRectangle (face, 3.0f);
    juce::ColourGradient bloom (glow.withAlpha (0.28f), face.getCentreX(), face.getCentreY(),
                                juce::Colours::transparentBlack, face.getX(), face.getBottom(), true);
    g.setGradientFill (bloom);
    g.fillRoundedRectangle (face, 3.0f);

    const auto pivot = juce::Point<float> (face.getCentreX(), face.getBottom() - 10.0f);
    const float radius = face.getWidth() * 0.42f;
    const float start = juce::degreesToRadians (-52.0f);
    const float end = juce::degreesToRadians (52.0f);

    g.setColour (juce::Colour (0xff2A2118));
    g.setFont (juce::Font (juce::FontOptions (9.0f, juce::Font::bold)));
    const char* marks[] = { "-20", "-10", "-7", "-5", "-3", "0", "+1", "+3" };
    for (int i = 0; i < 8; ++i)
    {
        const float t = static_cast<float> (i) / 7.0f;
        const float a = start + t * (end - start);
        const float x1 = pivot.x + std::sin (a) * (radius - 8.0f);
        const float y1 = pivot.y - std::cos (a) * (radius - 8.0f);
        const float x2 = pivot.x + std::sin (a) * radius;
        const float y2 = pivot.y - std::cos (a) * radius;
        g.setColour (i >= 5 ? juce::Colour (0xffB91C1C) : juce::Colour (0xff2A2118));
        g.drawLine (x1, y1, x2, y2, i >= 5 ? 1.6f : 1.1f);
        g.drawText (marks[i], juce::Rectangle<float> (x2 - 12.0f, y2 - 12.0f, 24.0f, 11.0f), juce::Justification::centred);
    }

    juce::Path arc;
    arc.addCentredArc (pivot.x, pivot.y, radius, radius, 0.0f, start, end, true);
    g.setColour (juce::Colour (0xff2A2118).withAlpha (0.7f));
    g.strokePath (arc, juce::PathStrokeType (1.2f));

    const float needleT = juce::jlimit (0.0f, 1.0f, amount01);
    const float needleA = start + needleT * (end - start);
    const float nx = pivot.x + std::sin (needleA) * (radius - 4.0f);
    const float ny = pivot.y - std::cos (needleA) * (radius - 4.0f);
    g.setColour (juce::Colours::black.withAlpha (0.25f));
    g.drawLine (pivot.x + 1.2f, pivot.y + 1.2f, nx + 1.2f, ny + 1.2f, 1.6f);
    g.setColour (juce::Colour (0xff1A120C));
    g.drawLine (pivot.x, pivot.y, nx, ny, 1.5f);
    g.setColour (juce::Colour (0xff3F3A34));
    g.fillEllipse (pivot.x - 5.0f, pivot.y - 5.0f, 10.0f, 10.0f);

    juce::Path sheen;
    sheen.addTriangle (face.getX() + 6.0f, face.getY() + 4.0f,
                       face.getX() + face.getWidth() * 0.42f, face.getY() + 4.0f,
                       face.getX() + 6.0f, face.getY() + face.getHeight() * 0.55f);
    g.setColour (juce::Colours::white.withAlpha (0.16f));
    g.fillPath (sheen);

    g.setColour (juce::Colour (0xff3F2A14));
    g.setFont (juce::Font (juce::FontOptions (10.0f, juce::Font::bold)));
    g.drawText (caption, face.removeFromBottom (14.0f), juce::Justification::centred);
    juce::ignoreUnused (gainReduction);
}

void CashHardware::paintLedLadder (juce::Graphics& g, juce::Rectangle<float> bounds, float amount01, bool vertical)
{
    g.setColour (juce::Colour (0xff0B0D10));
    g.fillRoundedRectangle (bounds, 3.0f);
    g.setColour (juce::Colour (0xff6B7280));
    g.drawRoundedRectangle (bounds.reduced (0.5f), 3.0f, 1.0f);

    const int segments = 18;
    const int lit = static_cast<int> (std::round (juce::jlimit (0.0f, 1.0f, amount01) * segments));
    for (int i = 0; i < segments; ++i)
    {
        juce::Rectangle<float> seg;
        if (vertical)
        {
            const float h = (bounds.getHeight() - 6.0f) / static_cast<float> (segments);
            seg = { bounds.getX() + 3.0f, bounds.getBottom() - 3.0f - (i + 1) * h + 1.0f, bounds.getWidth() - 6.0f, h - 2.0f };
        }
        else
        {
            const float w = (bounds.getWidth() - 6.0f) / static_cast<float> (segments);
            seg = { bounds.getX() + 3.0f + i * w, bounds.getY() + 3.0f, w - 2.0f, bounds.getHeight() - 6.0f };
        }
        juce::Colour c (0xff1F2933);
        if (i < lit)
            c = i > segments - 3 ? juce::Colour (0xffEF4444) : (i > segments - 6 ? juce::Colour (0xffF59E0B) : juce::Colour (0xff22C55E));
        g.setColour (c);
        g.fillRoundedRectangle (seg, 1.2f);
        if (i < lit)
        {
            g.setColour (c.brighter (0.5f).withAlpha (0.45f));
            g.fillRoundedRectangle (seg.reduced (1.0f, 0.5f), 1.0f);
        }
    }
}

void CashHardware::paintGlass (juce::Graphics& g, juce::Rectangle<float> bounds, juce::Colour glow)
{
    g.setColour (juce::Colours::black.withAlpha (0.5f));
    g.fillRoundedRectangle (bounds.translated (0.0f, 2.0f), 5.0f);
    g.setColour (juce::Colour (0xff9CA3AF));
    g.fillRoundedRectangle (bounds, 5.0f);
    auto screen = bounds.reduced (5.0f);
    juce::ColourGradient phosphor (juce::Colour (0xff07140C), screen.getX(), screen.getY(),
                                   juce::Colour (0xff020604), screen.getRight(), screen.getBottom(), false);
    g.setGradientFill (phosphor);
    g.fillRoundedRectangle (screen, 3.0f);
    g.setColour (glow.withAlpha (0.12f));
    g.fillRoundedRectangle (screen, 3.0f);
    g.setColour (juce::Colours::white.withAlpha (0.10f));
    g.fillRect (screen.getX() + 4.0f, screen.getY() + 3.0f, screen.getWidth() * 0.35f, 8.0f);
}

void CashHardware::paintJewel (juce::Graphics& g, juce::Point<float> centre, float radius, juce::Colour colour, bool lit)
{
    g.setColour (juce::Colour (0xffD1D5DB));
    g.fillEllipse (centre.x - radius - 2.0f, centre.y - radius - 2.0f, (radius + 2.0f) * 2.0f, (radius + 2.0f) * 2.0f);
    auto c = lit ? colour : colour.darker (0.7f);
    juce::ColourGradient gem (c.brighter (0.6f), centre.x - radius * 0.3f, centre.y - radius * 0.4f,
                              c.darker (0.4f), centre.x + radius, centre.y + radius, true);
    g.setGradientFill (gem);
    g.fillEllipse (centre.x - radius, centre.y - radius, radius * 2.0f, radius * 2.0f);
    if (lit)
    {
        g.setColour (colour.withAlpha (0.28f));
        g.fillEllipse (centre.x - radius * 1.8f, centre.y - radius * 1.8f, radius * 3.6f, radius * 3.6f);
    }
    g.setColour (juce::Colours::white.withAlpha (0.55f));
    g.fillEllipse (centre.x - radius * 0.35f, centre.y - radius * 0.5f, radius * 0.4f, radius * 0.28f);
}

void CashHardware::paintToggle (juce::Graphics& g, juce::Rectangle<float> bounds, bool on, const juce::String& label, juce::Colour ink)
{
    auto base = bounds.withSizeKeepingCentre (18.0f, 28.0f).translated (0.0f, -6.0f);
    g.setColour (juce::Colour (0xff9CA3AF));
    g.fillEllipse (base.getCentreX() - 8.0f, base.getBottom() - 8.0f, 16.0f, 10.0f);
    const float tipY = on ? base.getY() : base.getBottom() - 4.0f;
    g.setColour (juce::Colours::black.withAlpha (0.3f));
    g.drawLine (base.getCentreX() + 1.0f, base.getCentreY() + 1.0f, base.getCentreX() + 1.0f, tipY + 1.0f, 4.0f);
    g.setColour (juce::Colour (0xffE5E7EB));
    g.drawLine (base.getCentreX(), base.getCentreY(), base.getCentreX(), tipY, 3.4f);
    g.setColour (juce::Colour (0xffF9FAFB));
    g.fillEllipse (base.getCentreX() - 4.0f, tipY - 4.0f, 8.0f, 8.0f);
    g.setColour (ink);
    g.setFont (juce::Font (juce::FontOptions (10.0f, juce::Font::bold)));
    g.drawText (label, bounds.withTop (bounds.getBottom() - 14.0f), juce::Justification::centred);
}

void CashHardware::paintBadge (juce::Graphics& g, juce::Rectangle<float> bounds, const juce::String& text, const HardwarePalette& palette)
{
    g.setColour (palette.metalDark.withAlpha (0.85f));
    g.fillRoundedRectangle (bounds, 2.0f);
    g.setColour (palette.metalLight.withAlpha (0.7f));
    g.drawRoundedRectangle (bounds.reduced (0.5f), 2.0f, 1.0f);
    g.setColour (palette.ink);
    g.setFont (juce::Font (juce::FontOptions (10.0f, juce::Font::bold)));
    g.drawText (text, bounds, juce::Justification::centred);
}

void CashHardware::paintTube (juce::Graphics& g, juce::Rectangle<float> bounds, float glow01)
{
    paintGlass (g, bounds, juce::Colour (0xffF59E0B));
    auto glass = bounds.reduced (12.0f, 10.0f);
    const float glow = juce::jlimit (0.15f, 1.0f, glow01);

    g.setColour (juce::Colour (0xffF59E0B).withAlpha (0.16f + glow * 0.42f));
    g.fillEllipse (glass.getCentreX() - glass.getWidth() * 0.22f, glass.getY() + 4.0f,
                   glass.getWidth() * 0.44f, glass.getHeight() - 18.0f);

    auto envelope = juce::Rectangle<float> (glass.getCentreX() - 28.0f, glass.getY() + 6.0f, 56.0f, glass.getHeight() - 28.0f);
    juce::ColourGradient bulb (juce::Colour (0x88FFF7ED), envelope.getX(), envelope.getY(),
                               juce::Colour (0x44FDBA74), envelope.getRight(), envelope.getBottom(), false);
    g.setGradientFill (bulb);
    g.fillRoundedRectangle (envelope, 26.0f);
    g.setColour (juce::Colour (0xffFDBA74).withAlpha (0.45f + glow * 0.45f));
    g.drawRoundedRectangle (envelope, 26.0f, 1.6f);

    g.setColour (juce::Colour (0xffFDE68A).withAlpha (0.35f + glow * 0.55f));
    g.fillRoundedRectangle (envelope.withSizeKeepingCentre (3.0f, envelope.getHeight() * 0.48f).translated (0.0f, -6.0f), 1.5f);
    g.setColour (juce::Colour (0xffFB923C).withAlpha (0.85f));
    g.fillEllipse (envelope.getCentreX() - 7.0f, envelope.getBottom() - 22.0f, 14.0f, 10.0f);

    auto base = juce::Rectangle<float> (envelope.getX() + 8.0f, envelope.getBottom() - 4.0f, envelope.getWidth() - 16.0f, 16.0f);
    juce::ColourGradient bakelite (juce::Colour (0xff3F3A34), base.getX(), base.getY(),
                                   juce::Colour (0xff1C1917), base.getX(), base.getBottom(), false);
    g.setGradientFill (bakelite);
    g.fillRoundedRectangle (base, 2.0f);
    g.setColour (juce::Colour (0xffD6D3D1));
    for (int i = 0; i < 4; ++i)
        g.fillRect (base.getX() + 6.0f + i * 8.0f, base.getBottom() - 1.0f, 3.0f, 5.0f);

    g.setColour (juce::Colour (0xffE5E7EB).withAlpha (0.7f));
    for (int i = 0; i < 6; ++i)
    {
        const float x = bounds.getX() + 14.0f + i * (bounds.getWidth() - 28.0f) / 5.0f;
        g.drawLine (x, bounds.getY() + 10.0f, x, bounds.getBottom() - 10.0f, 1.4f);
    }
    g.drawLine (bounds.getX() + 12.0f, bounds.getY() + 12.0f, bounds.getRight() - 12.0f, bounds.getY() + 12.0f, 1.4f);
    g.drawLine (bounds.getX() + 12.0f, bounds.getBottom() - 12.0f, bounds.getRight() - 12.0f, bounds.getBottom() - 12.0f, 1.4f);
}

void CashHardware::paintSection (juce::Graphics& g, juce::Rectangle<float> bounds, const juce::String& title, const HardwarePalette& palette)
{
    g.setColour (palette.inkMuted.withAlpha (0.7f));
    g.drawRoundedRectangle (bounds, 3.0f, 1.0f);
    g.setColour (palette.ink);
    g.setFont (juce::Font (juce::FontOptions (10.0f, juce::Font::bold)));
    g.drawText (title, bounds.removeFromTop (14.0f).reduced (6.0f, 0.0f), juce::Justification::centredLeft);
}

CashChickenHead::CashChickenHead (juce::StringArray labelsIn, juce::Colour inkIn)
    : labels (std::move (labelsIn)), ink (inkIn)
{
}

void CashChickenHead::setIndex (int newIndex, juce::NotificationType notification)
{
    index = juce::jlimit (0, juce::jmax (0, labels.size() - 1), newIndex);
    repaint();
    if (notification != juce::dontSendNotification && onChange)
        onChange (index);
}

void CashChickenHead::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();
    auto knob = bounds.removeFromTop (bounds.getHeight() - 16.0f).reduced (6.0f, 2.0f);
    const float pos = labels.size() <= 1 ? 0.0f : static_cast<float> (index) / static_cast<float> (labels.size() - 1);
    const float start = juce::degreesToRadians (-130.0f);
    const float end = juce::degreesToRadians (130.0f);
    const auto centre = knob.getCentre();
    const float radius = juce::jmin (knob.getWidth(), knob.getHeight()) * 0.42f;
    g.setColour (ink.withAlpha (0.8f));
    for (int i = 0; i < labels.size(); ++i)
    {
        const float t = labels.size() == 1 ? 0.0f : static_cast<float> (i) / static_cast<float> (labels.size() - 1);
        const float a = start + t * (end - start);
        g.drawLine (centre.x + std::sin (a) * (radius + 2.0f), centre.y - std::cos (a) * (radius + 2.0f),
                    centre.x + std::sin (a) * (radius + 8.0f), centre.y - std::cos (a) * (radius + 8.0f), 1.2f);
    }
    CashHardware::paintKnob (g, knob.reduced (8.0f), pos, start, end, KnobStyle::ChickenHead, KnobCap::Black, juce::Colour (0xffF8FAFC));
    g.setColour (ink);
    g.setFont (juce::Font (juce::FontOptions (11.0f, juce::Font::bold)));
    g.drawText (labels[index], bounds, juce::Justification::centred);
}

void CashChickenHead::mouseDown (const juce::MouseEvent& e)
{
    if (labels.isEmpty())
        return;
    const int next = e.x < getWidth() / 2 ? index - 1 : index + 1;
    setIndex ((next + labels.size()) % labels.size(), juce::sendNotification);
}

} // namespace cash
