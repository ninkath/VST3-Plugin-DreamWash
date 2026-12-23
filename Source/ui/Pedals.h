// DreamWash - the four pedal faces
#pragma once

#include "Controls.h"

namespace ui
{

using APVTS = juce::AudioProcessorValueTreeState;

//==============================================================================
class Pedal : public juce::Component
{
public:
    Pedal (APVTS& s, const Fonts& f) : state (s), fonts (f)
    {
        face.owner = this;
        face.setInterceptsMouseClicks (false, false);
        face.setBufferedToImage (true);
        addAndMakeVisible (face);
    }

    void resized() override { face.setBounds (getLocalBounds()); }

    void setPopupParent (juce::Component* parent)
    {
        for (auto* k : knobs)
            k->setPopupDisplayEnabled (true, false, parent);
    }

protected:
    struct Label { juce::String text; float x, y; };

    Knob& addKnob (const char* id, int cx, int cy, int size, KnobStyle style, const juce::String& label)
    {
        auto* k = knobs.add (new Knob (style));
        k->setBounds (cx - size / 2 - 4, cy - size / 2 - 4, size + 8, size + 8);
        addAndMakeVisible (k);
        sliderAttachments.add (new APVTS::SliderAttachment (state, id, *k));

        if (label.isNotEmpty())
            knobLabels.add ({ label, (float) cx, (float) (cy + size / 2 + 9) });

        return *k;
    }

    void addToggle (const char* id, int cx, int cy)
    {
        auto* t = others.add (new ToggleSwitch (*state.getParameter (id)));
        t->setBounds (cx - 20, cy - 13, 40, 26);
        addAndMakeVisible (t);
    }

    void addFoot (const char* id, int cx, int cy, int size)
    {
        auto* f = others.add (new FootSwitch (*state.getParameter (id)));
        f->setBounds (cx - size / 2 - 4, cy - size / 2 - 4, size + 8, size + 8);
        addAndMakeVisible (f);
    }

    void addLed (const char* id, int cx, int cy, juce::Colour colour)
    {
        auto* l = others.add (new Led (*state.getParameter (id), colour));
        l->setBounds (cx - 15, cy - 15, 30, 30);
        addAndMakeVisible (l);
    }

    /** Enclosure with a bevel; calls art() clipped to the enclosure shape. */
    template <typename ArtFn>
    void drawBody (juce::Graphics& g, juce::Colour top, juce::Colour bottom, float corner, ArtFn&& art)
    {
        const auto r = getLocalBounds().toFloat().reduced (0.5f);
        juce::Path body;
        body.addRoundedRectangle (r, corner);

        g.setGradientFill (juce::ColourGradient::vertical (top, r.getY(), bottom, r.getBottom()));
        g.fillPath (body);

        {
            juce::Graphics::ScopedSaveState save (g);
            g.reduceClipRegion (body);
            art (r);

            // soft sheen from the lamp, top left
            g.setGradientFill ({ juce::Colours::white.withAlpha (0.13f), r.getX(), r.getY(),
                                 juce::Colours::white.withAlpha (0.0f),  r.getX() + r.getWidth() * 0.8f,
                                 r.getY() + r.getHeight() * 0.6f, true });
            g.fillRect (r);
        }

        // bevel
        g.setGradientFill (juce::ColourGradient::vertical (juce::Colours::white.withAlpha (0.45f), r.getY(),
                                                           juce::Colours::white.withAlpha (0.0f),  r.getY() + 60.0f));
        g.drawRoundedRectangle (r.reduced (1.2f), corner - 1.0f, 1.4f);
        g.setGradientFill (juce::ColourGradient::vertical (juce::Colours::black.withAlpha (0.0f), r.getBottom() - 70.0f,
                                                           juce::Colours::black.withAlpha (0.5f), r.getBottom()));
        g.drawRoundedRectangle (r.reduced (1.2f), corner - 1.0f, 1.8f);
        g.setColour (juce::Colours::black.withAlpha (0.55f));
        g.drawRoundedRectangle (r, corner, 1.0f);
    }

    void drawKnobLabels (juce::Graphics& g, juce::Colour colour, float size = 13.0f)
    {
        const auto font = Fonts::make (fonts.label, size, 0.08f);
        for (auto& l : knobLabels)
            drawCentred (g, font, colour, l.text, l.x, l.y);
    }

    void tinyText (juce::Graphics& g, juce::Colour colour, const juce::String& text, float cx, float cy, float size = 10.5f)
    {
        drawCentred (g, Fonts::make (fonts.label, size, 0.06f), colour, text, cx, cy);
    }

    virtual void paintFace (juce::Graphics&) = 0;

    APVTS& state;
    const Fonts& fonts;

private:
    struct Face : public juce::Component
    {
        void paint (juce::Graphics& g) override { owner->paintFace (g); }
        Pedal* owner = nullptr;
    };

    Face face;
    juce::OwnedArray<Knob> knobs;
    juce::OwnedArray<juce::Component> others;
    juce::OwnedArray<APVTS::SliderAttachment> sliderAttachments;
    juce::Array<Label> knobLabels;
};

//==============================================================================
/** NATT - reverb. Midnight blue, moon phases. */
class NattPedal : public Pedal
{
public:
    static constexpr int width = 300, height = 330;

    NattPedal (APVTS& s, const Fonts& f) : Pedal (s, f)
    {
        const KnobStyle k { juce::Colour (0xff1b1c20), juce::Colour (0xff2b2d33),
                            juce::Colour (0xfff4f6ff), juce::Colour (0xff8fa6d8) };

        addKnob ("nt_decay", 55, 54, 48, k, "DECAY");
        addKnob ("nt_mod",  150, 54, 48, k, "MODULATE");
        addKnob ("nt_mix",  245, 54, 48, k, "MIX");
        addKnob ("nt_lo",    55, 136, 44, k, "LOW");
        addKnob ("nt_pitch", 150, 140, 40, k, {});
        addKnob ("nt_hi",   245, 136, 44, k, "HIGH");

        addToggle ("nt_algo", 150, 291);
        addFoot ("nt_swell", 52, 284, 38);
        addFoot ("nt_on",   248, 284, 38);
        addLed ("nt_swell", 52, 247, juce::Colour (0xffffc24a));
        addLed ("nt_on",   248, 247, juce::Colour (0xffff4d3d));
    }

private:
    void paintFace (juce::Graphics& g) override
    {
        const juce::Colour ink (0xffeef2ff), dim (0xffa9bdf0), dark (0xff0e2152);

        drawBody (g, juce::Colour (0xff2a5cc0), juce::Colour (0xff163a8c), 10.0f, [&] (juce::Rectangle<float> r)
        {
            // stars
            juce::Random rnd (7);
            for (int i = 0; i < 90; ++i)
            {
                const float x = rnd.nextFloat() * r.getWidth(), y = rnd.nextFloat() * r.getHeight();
                const float s = 0.6f + rnd.nextFloat() * 1.3f;
                g.setColour (ink.withAlpha (0.12f + rnd.nextFloat() * 0.4f));
                g.fillEllipse (x, y, s, s);
            }

            // moon phases
            const float y = 196.0f, rad = 9.5f;
            for (int i = 0; i < 7; ++i)
            {
                const float cx = 150.0f + (float) (i - 3) * 31.0f;
                juce::Path disc;
                disc.addEllipse (cx - rad, y - rad, rad * 2.0f, rad * 2.0f);

                juce::Graphics::ScopedSaveState save (g);
                g.reduceClipRegion (disc);
                g.fillAll (dark);
                g.setColour (ink);

                const int phase = i <= 3 ? i : 6 - i;          // 0 crescent, 1 half, 2 gibbous, 3 full
                const float side = i <= 3 ? 1.0f : -1.0f;      // waxing on the right, waning on the left

                if (phase == 3)
                {
                    g.fillPath (disc);
                }
                else if (phase == 1)
                {
                    g.fillRect (side > 0.0f ? juce::Rectangle<float> (cx, y - rad, rad, rad * 2.0f)
                                            : juce::Rectangle<float> (cx - rad, y - rad, rad, rad * 2.0f));
                }
                else
                {
                    const float shift = (phase == 0 ? -0.55f : 0.55f) * rad * side;
                    juce::Path shape;
                    shape.setUsingNonZeroWinding (false);
                    shape.addEllipse (cx - rad, y - rad, rad * 2.0f, rad * 2.0f);

                    if (phase == 0)
                    {
                        shape.addEllipse (cx - rad + shift, y - rad, rad * 2.0f, rad * 2.0f);
                        g.fillPath (shape);          // thin lit crescent
                    }
                    else
                    {
                        g.fillPath (disc);
                        shape.addEllipse (cx - rad + shift, y - rad, rad * 2.0f, rad * 2.0f);
                        g.setColour (dark);
                        g.fillPath (shape);          // thin dark crescent
                    }
                }
            }

            for (int i = 0; i < 7; ++i)
            {
                const float cx = 150.0f + (float) (i - 3) * 31.0f;
                g.setColour (ink.withAlpha (0.55f));
                g.drawEllipse (cx - rad, y - rad, rad * 2.0f, rad * 2.0f, 0.8f);
            }
        });

        drawKnobLabels (g, ink);

        // pitch selector positions
        static const char* const names[5] = { "-OCT", "OFF", "DETUNE", "+5TH", "SHIMMER" };
        static const float px[5] = { 112.0f, 106.0f, 150.0f, 194.0f, 190.0f };
        static const float py[5] = { 163.0f, 128.0f, 108.0f, 128.0f, 163.0f };
        for (int i = 0; i < 5; ++i)
            tinyText (g, dim, names[i], px[i], py[i], 10.0f);
        tinyText (g, ink, "PITCH", 150.0f, 172.0f, 12.0f);

        drawCentred (g, Fonts::make (fonts.natt, 27.0f, 0.32f), ink, "NATT", 154.0f, 233.0f);
        tinyText (g, dim, "STEREO REVERB", 150.0f, 254.0f, 11.0f);

        tinyText (g, dim, "PLATE", 118.0f, 272.0f);
        tinyText (g, dim, "CATHEDRAL", 184.0f, 272.0f);

        tinyText (g, ink, "SWELL", 52.0f, 314.0f, 12.0f);
        tinyText (g, ink, "BYPASS", 248.0f, 314.0f, 12.0f);
    }
};

//==============================================================================
/** EKKO - tape echo. Cream enclosure, rings spreading from the footswitch. */
class EkkoPedal : public Pedal
{
public:
    static constexpr int width = 215, height = 370;

    EkkoPedal (APVTS& s, const Fonts& f) : Pedal (s, f)
    {
        const KnobStyle k { juce::Colour (0xff18181a), juce::Colour (0xff2a2a2d),
                            juce::Colour (0xfff5f1e6), juce::Colour (0xff5a5a5e) };

        addKnob ("ek_time",   46, 50, 42, k, "TIME");
        addKnob ("ek_fdbk",  107, 50, 42, k, "FEEDBACK");
        addKnob ("ek_blend", 168, 50, 42, k, "BLEND");
        addKnob ("ek_rate",   46, 124, 42, k, "RATE");
        addKnob ("ek_depth", 107, 124, 42, k, "DEPTH");
        addKnob ("ek_tone",  168, 124, 42, k, "TONE");

        addToggle ("ek_mode", 107, 196);
        addFoot ("ek_on", 107, 322, 40);
        addLed ("ek_on", 107, 283, juce::Colour (0xffff7a1a));
    }

private:
    void paintFace (juce::Graphics& g) override
    {
        const juce::Colour ink (0xff17171a), accent (0xffe8551f);

        drawBody (g, juce::Colour (0xfff6f2e9), juce::Colour (0xffd9d3c5), 9.0f, [&] (juce::Rectangle<float>)
        {
            // echo rings
            const juce::Point<float> c (107.0f, 322.0f);
            float radius = 36.0f, gap = 15.0f, alpha = 0.55f;

            for (int i = 0; i < 13; ++i)
            {
                g.setColour ((i == 2 ? accent : ink).withAlpha (i == 2 ? 0.9f : alpha));
                g.drawEllipse (c.x - radius, c.y - radius, radius * 2.0f, radius * 2.0f, i == 2 ? 2.0f : 1.2f);
                radius += gap;
                gap *= 1.16f;
                alpha *= 0.78f;
            }
        });

        drawKnobLabels (g, ink);

        tinyText (g, ink, "SINGLE", 62.0f, 196.0f);
        tinyText (g, ink, "DUAL", 107.0f, 176.0f);
        tinyText (g, ink, "PING", 148.0f, 196.0f);

        // the name, repeating like an echo
        const auto name = Fonts::make (fonts.ekko, 40.0f, 0.02f);
        drawCentred (g, name, ink.withAlpha (0.07f), "EKKO", 121.0f, 254.0f);
        drawCentred (g, name, ink.withAlpha (0.20f), "EKKO", 114.0f, 247.0f);
        drawCentred (g, name, ink, "EKKO", 107.0f, 240.0f);

        tinyText (g, accent, "TAPE ECHO", 107.0f, 263.0f, 12.0f);
    }
};

//==============================================================================
/** NORDLYS - dynamic delay and reverb. Oxblood night sky, aurora curtains, mountains. */
class NordlysPedal : public Pedal
{
public:
    static constexpr int width = 300, height = 400;

    NordlysPedal (APVTS& s, const Fonts& f) : Pedal (s, f)
    {
        const KnobStyle k { juce::Colour (0xff121212), juce::Colour (0xff232021),
                            juce::Colour (0xffecc266), juce::Colour (0xff9a7a35) };

        addKnob ("nl_dtime",   47, 66, 42, k, "TIME");
        addKnob ("nl_dreps",  108, 66, 42, k, "REPEATS");
        addKnob ("nl_rdecay", 192, 66, 42, k, "DECAY");
        addKnob ("nl_rdamp",  253, 66, 42, k, "DAMP");

        addKnob ("nl_dsens",   47, 140, 42, k, "SENS");
        addKnob ("nl_dmix",   108, 140, 42, k, "MIX");
        addKnob ("nl_rsens",  192, 140, 42, k, "SENS");
        addKnob ("nl_rmix",   253, 140, 42, k, "MIX");

        addToggle ("nl_dmode",   47, 219);
        addToggle ("nl_subdiv", 108, 219);
        addToggle ("nl_order",  192, 219);
        addToggle ("nl_rmode",  253, 219);

        addFoot ("nl_on", 150, 356, 40);
        addLed ("nl_on", 92, 356, juce::Colour (0xffff3b6b));
    }

private:
    void paintFace (juce::Graphics& g) override
    {
        const juce::Colour gold (0xffecc266), cream (0xfff3dfb0);

        drawBody (g, juce::Colour (0xff4a1118), juce::Colour (0xff1c0709), 10.0f, [&] (juce::Rectangle<float> r)
        {
            juce::Random rnd (21);

            // stars
            for (int i = 0; i < 70; ++i)
            {
                const float x = rnd.nextFloat() * r.getWidth(), y = rnd.nextFloat() * 240.0f;
                g.setColour (cream.withAlpha (0.1f + rnd.nextFloat() * 0.35f));
                g.fillEllipse (x, y, 1.2f, 1.2f);
            }

            // aurora curtains: thin vertical strokes hanging from a wavy line
            auto curtain = [&] (float baseY, float amp, float freq, float phase, float tall, juce::Colour c, float strength)
            {
                for (float x = -2.0f; x < r.getWidth() + 2.0f; x += 2.0f)
                {
                    const float y = baseY + amp * std::sin (x * freq + phase) + 0.4f * amp * std::sin (x * freq * 2.7f + phase * 1.9f);
                    const float h = tall * (0.55f + 0.45f * std::sin (x * 0.11f + phase * 3.0f) * std::sin (x * 0.037f + 1.0f));
                    const float a = strength * (0.55f + 0.45f * std::sin (x * 0.05f + phase));
                    g.setGradientFill (juce::ColourGradient::vertical (c.withAlpha (0.0f), y - h, c.withAlpha (a), y));
                    g.fillRect (x, y - h, 2.0f, h);
                    g.setColour (c.withAlpha (a * 0.9f));
                    g.fillRect (x, y, 2.0f, 1.6f);
                }
            };

            curtain (112.0f, 12.0f, 0.021f, 0.6f, 78.0f, juce::Colour (0xffff7a52), 0.34f);
            curtain (188.0f, 15.0f, 0.017f, 2.4f, 92.0f, gold, 0.36f);
            curtain (236.0f, 9.0f,  0.026f, 4.3f, 60.0f, cream, 0.22f);

            // far and near mountains
            auto ridge = [&] (float baseY, float jag, int seed, juce::Colour c)
            {
                juce::Random rr (seed);
                juce::Path p;
                p.startNewSubPath (0.0f, r.getBottom());
                p.lineTo (0.0f, baseY + 20.0f);
                float x = 0.0f;
                bool up = true;

                while (x < r.getWidth())
                {
                    x += 16.0f + rr.nextFloat() * 30.0f;
                    p.lineTo (x, baseY + (up ? -rr.nextFloat() * jag : rr.nextFloat() * jag * 0.6f + 8.0f));
                    up = ! up;
                }

                p.lineTo (r.getRight(), r.getBottom());
                p.closeSubPath();
                g.setColour (c);
                g.fillPath (p);
            };

            ridge (268.0f, 30.0f, 5, juce::Colour (0xff35090e));
            ridge (286.0f, 24.0f, 11, juce::Colour (0xff0b0606));
        });

        // section headers
        const auto head = Fonts::make (fonts.label, 15.0f, 0.22f);
        drawCentred (g, head, gold, "DELAY", 78.0f, 24.0f);
        drawCentred (g, head, gold, "REVERB", 224.0f, 24.0f);
        g.setColour (gold.withAlpha (0.45f));
        g.fillRect (22.0f, 34.0f, 112.0f, 1.0f);
        g.fillRect (166.0f, 34.0f, 112.0f, 1.0f);
        g.fillRect (150.0f, 44.0f, 1.0f, 122.0f);

        drawKnobLabels (g, cream);

        tinyText (g, cream, "MOD  S/H  OCT", 47.0f, 199.0f);
        tinyText (g, cream, "1/4  1/8.  1/8", 108.0f, 199.0f);
        tinyText (g, cream, "DLY>REV  REV>DLY", 192.0f, 199.0f, 9.5f);
        tinyText (g, cream, "MOD  LP  HP", 253.0f, 199.0f);

        tinyText (g, gold.withAlpha (0.8f), "MODE", 47.0f, 240.0f, 10.0f);
        tinyText (g, gold.withAlpha (0.8f), "DIVISION", 108.0f, 240.0f, 10.0f);
        tinyText (g, gold.withAlpha (0.8f), "ORDER", 192.0f, 240.0f, 10.0f);
        tinyText (g, gold.withAlpha (0.8f), "MODE", 253.0f, 240.0f, 10.0f);

        drawCentred (g, Fonts::make (fonts.nordlys, 34.0f, 0.14f), gold, "NORDLYS", 152.0f, 308.0f);

        tinyText (g, cream, "ENGAGE", 208.0f, 357.0f, 12.0f);
    }
};

//==============================================================================
/** TVILLING - parallel modulator. Lilac, twin circles, two woven waves. */
class TvillingPedal : public Pedal
{
public:
    static constexpr int width = 235, height = 380;

    TvillingPedal (APVTS& s, const Fonts& f) : Pedal (s, f)
    {
        const KnobStyle k { juce::Colour (0xffe9e2fb), juce::Colour (0xfff7f3ff),
                            juce::Colour (0xff3f1f7a), juce::Colour (0xff6d55a8) };

        addKnob ("tv_depth",  52, 50, 44, k, "DEPTH");
        addKnob ("tv_rate",  183, 50, 44, k, "RATE");
        addKnob ("tv_sec",   117, 104, 58, k, "SECONDARY");
        addKnob ("tv_regen",  52, 166, 44, k, "REGEN");
        addKnob ("tv_mix",   183, 166, 44, k, "MIX");

        addToggle ("tv_prim",    66, 236);
        addToggle ("tv_secmode", 170, 236);

        addFoot ("tv_on", 117, 340, 40);
        addLed ("tv_on", 62, 340, juce::Colour (0xff5cf2c0));
    }

private:
    void paintFace (juce::Graphics& g) override
    {
        const juce::Colour ink (0xff35186e), white (0xfffaf7ff);

        drawBody (g, juce::Colour (0xffc3aeea), juce::Colour (0xff9f86d2), 10.0f, [&] (juce::Rectangle<float> r)
        {
            // twins: two overlapping discs
            const float rad = 84.0f, y = 108.0f;
            juce::Path a, b;
            a.addEllipse (70.0f - rad, y - rad, rad * 2.0f, rad * 2.0f);
            b.addEllipse (165.0f - rad, y - rad, rad * 2.0f, rad * 2.0f);

            g.setColour (white.withAlpha (0.16f));
            g.fillPath (a);
            g.setColour (ink.withAlpha (0.13f));
            g.fillPath (b);

            {
                juce::Graphics::ScopedSaveState save (g);
                g.reduceClipRegion (a);
                g.setColour (ink.withAlpha (0.16f));
                g.fillPath (b);
            }

            g.setColour (white.withAlpha (0.6f));
            g.strokePath (a, juce::PathStrokeType (1.2f));
            g.setColour (ink.withAlpha (0.5f));
            g.strokePath (b, juce::PathStrokeType (1.2f));

            // two waves weaving in and out of each other
            auto wave = [&] (float phase, float freq, juce::Colour c, float thick)
            {
                juce::Path p;
                for (float x = -4.0f; x <= r.getWidth() + 4.0f; x += 3.0f)
                {
                    const float yy = 278.0f + 11.0f * std::sin (x * freq + phase);
                    if (x < 0.0f) p.startNewSubPath (x, yy); else p.lineTo (x, yy);
                }
                g.setColour (c);
                g.strokePath (p, juce::PathStrokeType (thick, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            };

            wave (0.0f, 0.052f, white.withAlpha (0.85f), 2.2f);
            wave (2.1f, 0.071f, ink.withAlpha (0.75f), 2.2f);
        });

        drawKnobLabels (g, ink);

        tinyText (g, ink, "TREM  CHORUS  PHASE", 66.0f, 216.0f, 9.5f);
        tinyText (g, ink, "TREM  CHORUS", 170.0f, 216.0f, 9.5f);
        tinyText (g, ink.withAlpha (0.75f), "PRIMARY", 66.0f, 256.0f, 10.0f);
        tinyText (g, ink.withAlpha (0.75f), "SECONDARY", 170.0f, 256.0f, 10.0f);

        const auto name = Fonts::make (fonts.tvilling, 30.0f, 0.06f);
        drawCentred (g, name, ink.withAlpha (0.55f), "TVILLING", 119.0f, 305.0f);
        drawCentred (g, name, white, "TVILLING", 117.5f, 303.0f);

        tinyText (g, ink, "PARALLEL", 176.0f, 334.0f, 11.0f);
        tinyText (g, ink, "MODULATOR", 176.0f, 346.0f, 11.0f);
    }
};

} // namespace ui
