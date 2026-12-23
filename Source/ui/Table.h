// DreamWash - the wooden table: planks, cables, plant, title and preset blocks
#pragma once

#include "Controls.h"

namespace ui
{

//==============================================================================
/** Little wooden block with a handwritten word. Click it to recall a preset. */
class WoodBlock : public juce::Component
{
public:
    WoodBlock (const Fonts& f, juce::String t, std::function<void()> fn)
        : fonts (f), text (std::move (t)), onClick (std::move (fn))
    {
        setMouseCursor (juce::MouseCursor::PointingHandCursor);
        setRepaintsOnMouseActivity (true);
    }

    void mouseUp (const juce::MouseEvent& e) override
    {
        if (getLocalBounds().contains (e.getPosition()))
            onClick();
    }

    void paint (juce::Graphics& g) override
    {
        const bool down = isMouseButtonDown();
        auto r = getLocalBounds().toFloat().reduced (5.0f, 6.0f);
        if (down) r.translate (0.0f, 1.5f);

        g.setColour (juce::Colours::black.withAlpha (0.35f));
        g.fillRoundedRectangle (r.translated (3.0f, down ? 3.0f : 5.0f), 3.0f);

        // side, then top face
        g.setColour (juce::Colour (0xffa87b4b));
        g.fillRoundedRectangle (r.translated (0.0f, 3.0f), 3.0f);
        const juce::Colour base (isMouseOver() ? 0xfff0d3a4 : 0xffe3c18e);
        g.setGradientFill (juce::ColourGradient::vertical (base.brighter (0.1f), r.getY(), base.darker (0.12f), r.getBottom()));
        g.fillRoundedRectangle (r, 3.0f);

        juce::Random rnd (text.hashCode());
        for (int i = 0; i < 7; ++i)
        {
            const float y = r.getY() + 3.0f + rnd.nextFloat() * (r.getHeight() - 6.0f);
            g.setColour (juce::Colour (0xff8a5e33).withAlpha (0.10f + rnd.nextFloat() * 0.12f));
            g.drawLine (r.getX() + 2.0f, y, r.getRight() - 2.0f, y + rnd.nextFloat() * 3.0f - 1.5f, 0.9f);
        }

        g.setFont (Fonts::make (fonts.hand, 24.0f));
        g.setColour (juce::Colour (0xff2c1c10));
        g.drawText (text, r, juce::Justification::centred, false);
    }

private:
    const Fonts& fonts;
    juce::String text;
    std::function<void()> onClick;
};

//==============================================================================
class Table : public juce::Component
{
public:
    explicit Table (const Fonts& f) : fonts (f)
    {
        setInterceptsMouseClicks (false, false);
        setBufferedToImage (true);
        setOpaque (true);
    }

    /** Pedal rectangles from left to right. */
    void setPedals (juce::Array<juce::Rectangle<int>> r) { pedals = std::move (r); repaint(); }

    void paint (juce::Graphics& g) override
    {
        paintWood (g);
        paintPlant (g);

        for (auto& p : pedals)
            paintShadow (g, p.toFloat());

        paintCables (g);

        g.setFont (Fonts::make (fonts.hand, 46.0f));
        g.setColour (juce::Colours::black.withAlpha (0.45f));
        g.drawText ("dream wash", 41, 27, 300, 60, juce::Justification::centredLeft, false);
        g.setColour (juce::Colour (0xfff6e3c3));
        g.drawText ("dream wash", 39, 25, 300, 60, juce::Justification::centredLeft, false);

        // lamp light and vignette
        const float w = (float) getWidth(), h = (float) getHeight();
        juce::ColourGradient v (juce::Colours::transparentBlack, w * 0.42f, h * 0.42f,
                                juce::Colours::black.withAlpha (0.55f), w * 1.02f, h * 1.05f, true);
        v.addColour (0.5, juce::Colours::transparentBlack);
        g.setGradientFill (v);
        g.fillAll();
    }

private:
    void paintWood (juce::Graphics& g)
    {
        const float w = (float) getWidth(), h = (float) getHeight();
        const int planks = 4;
        const float ph = h / (float) planks;
        juce::Random rnd (1983);

        for (int k = 0; k < planks; ++k)
        {
            const float y0 = (float) k * ph;
            const auto base = juce::Colour (0xff8a5a35).withMultipliedBrightness (0.86f + 0.24f * rnd.nextFloat());

            juce::Graphics::ScopedSaveState save (g);
            g.reduceClipRegion (juce::Rectangle<float> (0.0f, y0, w, ph).toNearestInt());
            g.setGradientFill (juce::ColourGradient::vertical (base.brighter (0.06f), y0, base.darker (0.10f), y0 + ph));
            g.fillAll();

            // grain bends around one knot per plank
            const float kx = w * (0.1f + 0.8f * rnd.nextFloat()), ky = y0 + ph * (0.3f + 0.4f * rnd.nextFloat());
            const float ph1 = rnd.nextFloat() * 6.0f, ph2 = rnd.nextFloat() * 6.0f;

            for (float y = y0 - 10.0f; y < y0 + ph + 10.0f; y += 2.2f + rnd.nextFloat() * 4.5f)
            {
                juce::Path p;
                const float side = y < ky ? -1.0f : 1.0f;

                for (float x = -10.0f; x <= w + 10.0f; x += 12.0f)
                {
                    const float dx = (x - kx) / 70.0f, dy = (y - ky) / 26.0f;
                    const float yy = y + 3.0f * std::sin (x * 0.004f + ph1) + 1.4f * std::sin (x * 0.013f + ph2 + y * 0.02f)
                                   + side * 11.0f * std::exp (-dx * dx - std::abs (dy));
                    if (x < 0.0f) p.startNewSubPath (x, yy); else p.lineTo (x, yy);
                }

                const bool light = rnd.nextFloat() > 0.72f;
                g.setColour ((light ? juce::Colour (0xffd29a63) : juce::Colour (0xff3a2010))
                                 .withAlpha (0.06f + rnd.nextFloat() * (light ? 0.10f : 0.20f)));
                g.strokePath (p, juce::PathStrokeType (0.6f + rnd.nextFloat() * 1.5f));
            }

            g.setColour (juce::Colour (0xff2d180b).withAlpha (0.55f));
            g.fillEllipse (kx - 13.0f, ky - 5.0f, 26.0f, 10.0f);
            g.setColour (juce::Colours::black.withAlpha (0.55f));
            g.fillRect (0.0f, y0, w, 1.6f);
            g.setColour (juce::Colours::white.withAlpha (0.08f));
            g.fillRect (0.0f, y0 + 1.6f, w, 1.0f);
        }
    }

    void paintPlant (juce::Graphics& g)
    {
        const juce::Point<float> c (604.0f, -6.0f);
        struct Leaf { float angle, length, width; };

        static const Leaf leaves[] = { { 1.42f, 150, 32 }, { -1.42f, 160, 32 }, { 1.05f, 120, 34 }, { -1.02f, 128, 34 },
                                       { 0.62f, 98, 34 },  { -0.58f, 102, 34 }, { 0.12f, 92, 34 } };

        for (auto& l : leaves)
        {
            juce::Path p;                       // pointing straight down, then rotated
            p.startNewSubPath (-l.width * 0.32f, 0.0f);
            p.quadraticTo (-l.width * 0.75f, l.length * 0.45f, 0.0f, l.length);
            p.quadraticTo ( l.width * 0.75f, l.length * 0.45f, l.width * 0.32f, 0.0f);
            p.closeSubPath();

            const auto t = juce::AffineTransform::rotation (l.angle).translated (c.x, c.y);
            juce::Path shadow (p);
            shadow.applyTransform (t.translated (7.0f, 10.0f));
            g.setColour (juce::Colours::black.withAlpha (0.28f));
            g.fillPath (shadow);

            const auto tip = juce::Point<float> (0.0f, l.length).transformedBy (t);
            juce::ColourGradient grad (juce::Colour (0xff3f5a45), c.x, c.y, juce::Colour (0xffb4714a), tip.x, tip.y, false);
            grad.addColour (0.72, juce::Colour (0xff7d9c7c));
            p.applyTransform (t);
            g.setGradientFill (grad);
            g.fillPath (p);
            g.setColour (juce::Colour (0xffd3e0c2).withAlpha (0.45f));
            g.strokePath (p, juce::PathStrokeType (1.0f));

            juce::Path rib;
            rib.startNewSubPath (0.0f, 6.0f);
            rib.lineTo (0.0f, l.length * 0.85f);
            rib.applyTransform (t);
            g.setColour (juce::Colour (0xff22382a).withAlpha (0.4f));
            g.strokePath (rib, juce::PathStrokeType (1.4f));
        }
    }

    static void paintShadow (juce::Graphics& g, juce::Rectangle<float> r)
    {
        for (int i = 0; i < 12; ++i)
        {
            const float e = (float) i * 1.7f;
            g.setColour (juce::Colours::black.withAlpha (0.055f));
            g.fillRoundedRectangle (r.translated (7.0f, 11.0f).expanded (14.0f - e), 20.0f - (float) i * 0.6f);
        }
    }

    static void cable (juce::Graphics& g, const juce::Path& p)
    {
        const auto stroke = [] (float t) { return juce::PathStrokeType (t, juce::PathStrokeType::curved, juce::PathStrokeType::rounded); };
        juce::Path s (p);
        s.applyTransform (juce::AffineTransform::translation (5.0f, 8.0f));
        g.setColour (juce::Colours::black.withAlpha (0.3f));
        g.strokePath (s, stroke (9.0f));
        g.setColour (juce::Colour (0xff131315));
        g.strokePath (p, stroke (8.0f));
        g.setColour (juce::Colours::white.withAlpha (0.16f));
        g.strokePath (p, stroke (2.0f), juce::AffineTransform::translation (-1.0f, -1.5f));
    }

    /** dir = +1: plug sticks out to the right of a pedal, -1: to the left. */
    static void plug (juce::Graphics& g, float x, float y, float dir)
    {
        const auto r = juce::Rectangle<float> (dir > 0.0f ? x : x - 13.0f, y - 7.5f, 13.0f, 15.0f);
        juce::ColourGradient m (juce::Colour (0xfff3efe6), 0.0f, r.getY(), juce::Colour (0xff6d6a66), 0.0f, r.getBottom(), false);
        g.setGradientFill (m);
        g.fillRoundedRectangle (r, 2.0f);
        g.setColour (juce::Colour (0xffc99b45));
        g.fillRect (dir > 0.0f ? r.getRight() - 4.0f : r.getX() + 1.5f, r.getY() + 0.5f, 2.5f, 14.0f);
        g.setColour (juce::Colours::black.withAlpha (0.5f));
        g.drawRoundedRectangle (r, 2.0f, 0.8f);
    }

    void paintCables (juce::Graphics& g)
    {
        if (pedals.isEmpty())
            return;

        for (int i = 0; i + 1 < pedals.size(); ++i)
        {
            const float xa = (float) pedals[i].getRight(), xb = (float) pedals[i + 1].getX();
            const float ya = 292.0f, yb = 206.0f;
            juce::Path p;
            p.startNewSubPath (xa + 12.0f, ya);
            p.cubicTo (xa + 34.0f, ya, xb - 34.0f, yb, xb - 12.0f, yb);
            cable (g, p);
            plug (g, xa, ya, 1.0f);
            plug (g, xb, yb, -1.0f);
        }

        const float w = (float) getWidth();

        const float xr = (float) pedals.getLast().getRight();
        juce::Path in;
        in.startNewSubPath (xr + 12.0f, 230.0f);
        in.cubicTo (xr + 45.0f, 230.0f, w - 30.0f, 120.0f, w - 70.0f, -12.0f);
        cable (g, in);
        plug (g, xr, 230.0f, 1.0f);

        const float xl = (float) pedals.getFirst().getX();
        juce::Path out;
        out.startNewSubPath (xl - 12.0f, 250.0f);
        out.cubicTo (xl - 34.0f, 250.0f, 14.0f, 330.0f, -12.0f, 390.0f);
        cable (g, out);
        plug (g, xl, 250.0f, -1.0f);

        g.setFont (Fonts::make (fonts.hand, 21.0f));
        g.setColour (juce::Colour (0xfff6e3c3).withAlpha (0.85f));
        g.drawText ("guitar in", (int) xr - 95, 58, 90, 30, juce::Justification::centredRight, false);
        g.drawText ("out", (int) xl - 28, 470, 60, 30, juce::Justification::centredLeft, false);
    }

    const Fonts& fonts;
    juce::Array<juce::Rectangle<int>> pedals;
};

} // namespace ui
