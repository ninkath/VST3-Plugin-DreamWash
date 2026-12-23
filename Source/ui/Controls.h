// DreamWash - knobs, toggles, footswitches and LEDs
#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "BinaryData.h"

namespace ui
{

//==============================================================================
/** The embedded typefaces (all SIL Open Font License, see Assets/Fonts). */
struct Fonts
{
    Fonts()
    {
        label    = load (BinaryData::BebasNeueRegular_ttf,     BinaryData::BebasNeueRegular_ttfSize);
        natt     = load (BinaryData::MichromaRegular_ttf,      BinaryData::MichromaRegular_ttfSize);
        ekko     = load (BinaryData::ArchivoBlackRegular_ttf,  BinaryData::ArchivoBlackRegular_ttfSize);
        nordlys  = load (BinaryData::DMSerifDisplayRegular_ttf, BinaryData::DMSerifDisplayRegular_ttfSize);
        tvilling = load (BinaryData::RighteousRegular_ttf,     BinaryData::RighteousRegular_ttfSize);
        hand     = load (BinaryData::ShadowsIntoLight_ttf,     BinaryData::ShadowsIntoLight_ttfSize);
    }

    static juce::Font make (const juce::Typeface::Ptr& tf, float height, float kerning = 0.0f)
    {
        return juce::Font (juce::FontOptions (tf).withHeight (height).withKerningFactor (kerning));
    }

    juce::Typeface::Ptr label, natt, ekko, nordlys, tvilling, hand;

private:
    static juce::Typeface::Ptr load (const char* data, int size)
    {
        return juce::Typeface::createSystemTypefaceFor (data, (size_t) size);
    }
};

inline void drawCentred (juce::Graphics& g, const juce::Font& font, juce::Colour colour,
                         const juce::String& text, float cx, float cy)
{
    g.setFont (font);
    g.setColour (colour);
    g.drawText (text, juce::Rectangle<float> (cx - 200.0f, cy - 30.0f, 400.0f, 60.0f),
                juce::Justification::centred, false);
}

//==============================================================================
struct KnobStyle
{
    juce::Colour skirt, top, pointer, ring;
};

class Knob : public juce::Slider
{
public:
    explicit Knob (KnobStyle s) : style (s)
    {
        setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        setTextBoxStyle (juce::Slider::NoTextBox, true, 0, 0);
        setMouseCursor (juce::MouseCursor::PointingHandCursor);
    }

    void paint (juce::Graphics& g) override
    {
        const auto b  = getLocalBounds().toFloat();
        const float d = juce::jmin (b.getWidth(), b.getHeight()) - 8.0f;
        const float r = d * 0.5f;
        const auto c  = b.getCentre().translated (0.0f, -1.0f);

        // shadow on the pedal face
        g.setColour (juce::Colours::black.withAlpha (0.16f));
        g.fillEllipse (c.x - r - 1.0f, c.y - r + 2.0f, d + 5.0f, d + 6.0f);
        g.setColour (juce::Colours::black.withAlpha (0.30f));
        g.fillEllipse (c.x - r + 1.5f, c.y - r + 3.0f, d, d + 1.0f);

        // skirt
        g.setGradientFill ({ style.skirt.brighter (0.35f), c.x - r * 0.7f, c.y - r,
                             style.skirt.darker (0.7f),    c.x + r * 0.6f, c.y + r, false });
        g.fillEllipse (c.x - r, c.y - r, d, d);
        g.setColour (style.ring);
        g.drawEllipse (c.x - r + 0.6f, c.y - r + 0.6f, d - 1.2f, d - 1.2f, 1.1f);

        // cap
        const float cr = r * 0.74f;
        g.setGradientFill ({ style.top.brighter (0.28f), c.x - cr * 0.6f, c.y - cr,
                             style.top.darker (0.45f),   c.x + cr * 0.5f, c.y + cr, false });
        g.fillEllipse (c.x - cr, c.y - cr, cr * 2.0f, cr * 2.0f);
        g.setColour (juce::Colours::white.withAlpha (0.10f));
        g.drawEllipse (c.x - cr, c.y - cr, cr * 2.0f, cr * 2.0f, 0.8f);

        // pointer
        const float prop  = (float) valueToProportionOfLength (getValue());
        const float angle = juce::jmap (prop, -2.356f, 2.356f);
        const juce::Point<float> dir (std::sin (angle), -std::cos (angle));

        g.setColour (style.pointer);
        g.drawLine ({ c + dir * (r * 0.22f), c + dir * (r * 0.92f) }, juce::jmax (2.0f, r * 0.15f));
    }

private:
    KnobStyle style;
};

//==============================================================================
/** Miniature toggle switch for a choice parameter with two or three positions. */
class ToggleSwitch : public juce::Component
{
public:
    explicit ToggleSwitch (juce::RangedAudioParameter& p)
        : positions (juce::jmax (2, p.getNumSteps())),
          attachment (p, [this] (float v) { value = juce::roundToInt (v); repaint(); })
    {
        attachment.sendInitialUpdate();
        setMouseCursor (juce::MouseCursor::PointingHandCursor);
    }

    void mouseDown (const juce::MouseEvent& e) override
    {
        const int step = e.mods.isPopupMenu() ? positions - 1 : 1;
        attachment.setValueAsCompleteGesture ((float) ((value + step) % positions));
    }

    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w) override
    {
        const int next = juce::jlimit (0, positions - 1, value + (w.deltaY > 0.0f ? 1 : -1));
        if (next != value)
            attachment.setValueAsCompleteGesture ((float) next);
    }

    void paint (juce::Graphics& g) override
    {
        const auto c = getLocalBounds().toFloat().getCentre();
        const float t = (float) value / (float) (positions - 1) - 0.5f;   // -0.5 .. 0.5
        const juce::Point<float> tip (c.x + t * 20.0f, c.y - 1.0f);

        // nut
        g.setColour (juce::Colours::black.withAlpha (0.35f));
        g.fillEllipse (c.x - 8.0f, c.y - 6.0f, 18.0f, 17.0f);
        g.setGradientFill ({ juce::Colour (0xfff2f2f2), c.x - 6.0f, c.y - 8.0f,
                             juce::Colour (0xff77787c), c.x + 6.0f, c.y + 8.0f, false });
        g.fillEllipse (c.x - 8.0f, c.y - 8.0f, 16.0f, 16.0f);
        g.setColour (juce::Colour (0xff2a2a2d));
        g.fillEllipse (c.x - 4.5f, c.y - 4.5f, 9.0f, 9.0f);

        // lever
        g.setColour (juce::Colours::black.withAlpha (0.35f));
        g.drawLine ({ c.translated (1.5f, 2.5f), tip.translated (2.0f, 3.5f) }, 5.0f);
        g.setColour (juce::Colour (0xffa9abb0));
        g.drawLine ({ c, tip }, 5.0f);
        g.setGradientFill ({ juce::Colours::white, tip.x - 3.0f, tip.y - 4.0f,
                             juce::Colour (0xff8d8f94), tip.x + 3.0f, tip.y + 4.0f, false });
        g.fillEllipse (tip.x - 4.5f, tip.y - 4.5f, 9.0f, 9.0f);
    }

private:
    int positions, value = 0;
    juce::ParameterAttachment attachment;
};

//==============================================================================
class FootSwitch : public juce::Component
{
public:
    explicit FootSwitch (juce::RangedAudioParameter& p)
        : attachment (p, [this] (float v) { on = v > 0.5f; })
    {
        attachment.sendInitialUpdate();
        setMouseCursor (juce::MouseCursor::PointingHandCursor);
    }

    void mouseDown (const juce::MouseEvent&) override
    {
        pressed = true;
        attachment.setValueAsCompleteGesture (on ? 0.0f : 1.0f);
        repaint();
    }

    void mouseUp (const juce::MouseEvent&) override
    {
        pressed = false;
        repaint();
    }

    void paint (juce::Graphics& g) override
    {
        const auto b  = getLocalBounds().toFloat();
        const float d = juce::jmin (b.getWidth(), b.getHeight()) - 8.0f;
        const float r = d * 0.5f;
        const auto c  = b.getCentre().translated (0.0f, -1.0f);

        g.setColour (juce::Colours::black.withAlpha (0.35f));
        g.fillEllipse (c.x - r + 2.0f, c.y - r + 4.0f, d, d);

        // hex nut
        juce::Path nut;
        nut.addPolygon (c, 6, r, juce::MathConstants<float>::pi / 6.0f);
        g.setGradientFill ({ juce::Colour (0xfff4f4f4), c.x - r, c.y - r,
                             juce::Colour (0xff6c6d72), c.x + r, c.y + r, false });
        g.fillPath (nut);
        g.setColour (juce::Colours::black.withAlpha (0.35f));
        g.strokePath (nut, juce::PathStrokeType (0.8f));

        // washer and plunger
        const float wr = r * 0.74f, pr = r * (pressed ? 0.54f : 0.58f);
        g.setColour (juce::Colour (0xff3c3d41));
        g.fillEllipse (c.x - wr, c.y - wr, wr * 2.0f, wr * 2.0f);
        g.setGradientFill ({ juce::Colours::white, c.x - pr * 0.5f, c.y - pr * 0.7f,
                             juce::Colour (pressed ? 0xff66676b : 0xff85878c), c.x + pr * 0.6f, c.y + pr, true });
        g.fillEllipse (c.x - pr, c.y - pr, pr * 2.0f, pr * 2.0f);
        g.setColour (juce::Colours::black.withAlpha (0.4f));
        g.drawEllipse (c.x - pr, c.y - pr, pr * 2.0f, pr * 2.0f, 0.8f);
    }

private:
    bool on = false, pressed = false;
    juce::ParameterAttachment attachment;
};

//==============================================================================
class Led : public juce::Component
{
public:
    Led (juce::RangedAudioParameter& p, juce::Colour c)
        : colour (c), attachment (p, [this] (float v) { on = v > 0.5f; repaint(); })
    {
        attachment.sendInitialUpdate();
        setInterceptsMouseClicks (false, false);
    }

    void paint (juce::Graphics& g) override
    {
        const auto c = getLocalBounds().toFloat().getCentre();
        const float glow = (float) getWidth() * 0.5f;

        if (on)
        {
            g.setGradientFill ({ colour.withAlpha (0.65f), c.x, c.y,
                                 colour.withAlpha (0.0f),  c.x + glow, c.y, true });
            g.fillEllipse (c.x - glow, c.y - glow, glow * 2.0f, glow * 2.0f);
        }

        g.setColour (juce::Colour (0xff17181a));
        g.fillEllipse (c.x - 5.5f, c.y - 5.5f, 11.0f, 11.0f);

        g.setColour (on ? colour.brighter (0.5f) : colour.darker (2.2f));
        g.fillEllipse (c.x - 4.0f, c.y - 4.0f, 8.0f, 8.0f);

        g.setColour (juce::Colours::white.withAlpha (on ? 0.85f : 0.25f));
        g.fillEllipse (c.x - 2.2f, c.y - 2.6f, 2.6f, 2.2f);
    }

private:
    juce::Colour colour;
    bool on = false;
    juce::ParameterAttachment attachment;
};

} // namespace ui
