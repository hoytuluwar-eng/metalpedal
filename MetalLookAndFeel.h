#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "BinaryData.h"

namespace deepamp::ui
{
namespace col
{
    inline const juce::Colour black     { 0xff050505 };
    inline const juce::Colour panel     { 0xff0e0e0f };
    inline const juce::Colour darkRed   { 0xff4a0a0a };
    inline const juce::Colour red       { 0xffc41818 };
    inline const juce::Colour brightRed { 0xffff3a2d };
    inline const juce::Colour text      { 0xffe9e2de };
    inline const juce::Colour dim       { 0xff8c8481 };
}

class MetalLookAndFeel : public juce::LookAndFeel_V4
{
public:
    MetalLookAndFeel()
    {
        titleTypeface = juce::Typeface::createSystemTypefaceFor (BinaryData::Title_ttf,  BinaryData::Title_ttfSize);
        labelTypeface = juce::Typeface::createSystemTypefaceFor (BinaryData::Label_ttf,  BinaryData::Label_ttfSize);

        setColour (juce::Label::textColourId,              col::text);
        setColour (juce::Slider::textBoxTextColourId,      col::text);
        setColour (juce::Slider::textBoxOutlineColourId,   juce::Colours::transparentBlack);
        setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
        setColour (juce::Slider::textBoxHighlightColourId, col::red);

        setColour (juce::ComboBox::backgroundColourId,     juce::Colour (0xff1a0a0a));
        setColour (juce::ComboBox::outlineColourId,        juce::Colour (0xff8a1616));
        setColour (juce::ComboBox::textColourId,           col::text);
        setColour (juce::ComboBox::arrowColourId,          col::brightRed);
        setColour (juce::ComboBox::focusedOutlineColourId, col::brightRed);

        setColour (juce::PopupMenu::backgroundColourId,            juce::Colour (0xff120707));
        setColour (juce::PopupMenu::textColourId,                  col::text);
        setColour (juce::PopupMenu::highlightedBackgroundColourId, col::red);
        setColour (juce::PopupMenu::highlightedTextColourId,       juce::Colours::white);

        setColour (juce::TextButton::textColourOffId, juce::Colour (0xffcfc7c3));
        setColour (juce::TextButton::textColourOnId,  juce::Colours::white);

        setColour (juce::TooltipWindow::backgroundColourId, juce::Colour (0xff1a0707));
        setColour (juce::TooltipWindow::textColourId,       col::text);
        setColour (juce::TooltipWindow::outlineColourId,    col::red);
    }

    juce::Font titleFont (float h) const { return juce::Font (juce::FontOptions (titleTypeface).withHeight (h)); }
    juce::Font labelFont (float h) const { return juce::Font (juce::FontOptions (labelTypeface).withHeight (h)); }

    // Bebas Neue wirkt klein, daher ein Skalierungsfaktor
    juce::Font getLabelFont (juce::Label& l) override        { return labelFont (l.getFont().getHeight() * 1.18f); }
    juce::Font getComboBoxFont (juce::ComboBox&) override    { return labelFont (20.0f); }
    juce::Font getPopupMenuFont() override                   { return labelFont (20.0f); }
    juce::Font getTextButtonFont (juce::TextButton&, int h) override { return labelFont ((float) h * 0.62f); }

    void drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                           float a0, float a1, juce::Slider& s) override
    {
        auto b = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (4.0f);
        const float radius = juce::jmin (b.getWidth(), b.getHeight()) * 0.5f;
        const auto c = b.getCentre();
        const float angle = a0 + pos * (a1 - a0);
        const float arcR = radius - 3.0f;

        juce::Path track;
        track.addCentredArc (c.x, c.y, arcR, arcR, 0.0f, a0, a1, true);
        g.setColour (juce::Colour (0xff2a1010));
        g.strokePath (track, juce::PathStrokeType (4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        if (s.isEnabled() && pos > 0.001f)
        {
            juce::Path val;
            val.addCentredArc (c.x, c.y, arcR, arcR, 0.0f, a0, angle, true);
            g.setColour (col::red.withAlpha (0.30f));
            g.strokePath (val, juce::PathStrokeType (9.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            g.setColour (col::brightRed);
            g.strokePath (val, juce::PathStrokeType (4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }

        const float bodyR = radius * 0.70f;
        g.setColour (juce::Colours::black.withAlpha (0.55f));
        g.fillEllipse (c.x - bodyR - 1.0f, c.y - bodyR + 3.0f, (bodyR + 1.0f) * 2.0f, (bodyR + 1.0f) * 2.0f);

        juce::ColourGradient grad (juce::Colour (0xff5b5e63), c.x - bodyR * 0.5f, c.y - bodyR * 0.7f,
                                   juce::Colour (0xff060607), c.x + bodyR * 0.7f, c.y + bodyR * 1.0f, true);
        grad.addColour (0.55, juce::Colour (0xff1c1d1f));
        g.setGradientFill (grad);
        g.fillEllipse (c.x - bodyR, c.y - bodyR, bodyR * 2.0f, bodyR * 2.0f);

        g.setColour (juce::Colours::black);
        g.drawEllipse (c.x - bodyR, c.y - bodyR, bodyR * 2.0f, bodyR * 2.0f, 2.0f);
        g.setColour (col::darkRed);
        g.drawEllipse (c.x - bodyR * 0.82f, c.y - bodyR * 0.82f, bodyR * 1.64f, bodyR * 1.64f, 1.0f);

        juce::Path p;
        p.addRoundedRectangle (-2.2f, -bodyR + 3.0f, 4.4f, bodyR * 0.5f, 2.0f);
        g.setColour (col::brightRed);
        g.fillPath (p, juce::AffineTransform::rotation (angle).translated (c.x, c.y));
    }

    void drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool over, bool) override
    {
        auto r = b.getLocalBounds().toFloat().reduced (3.0f);
        const bool on = b.getToggleState();

        if (on)
        {
            g.setColour (col::red.withAlpha (0.28f));
            g.fillRoundedRectangle (r.expanded (2.5f), 7.0f);
        }

        g.setGradientFill (juce::ColourGradient (on ? juce::Colour (0xffa31515) : juce::Colour (0xff2c2c2e), r.getX(), r.getY(),
                                                 on ? juce::Colour (0xff500909) : juce::Colour (0xff101011), r.getX(), r.getBottom(), false));
        g.fillRoundedRectangle (r, 5.0f);
        g.setColour (on ? col::brightRed : (over ? juce::Colour (0xff8a1a1a) : juce::Colour (0xff4a4a4d)));
        g.drawRoundedRectangle (r, 5.0f, 1.6f);

        g.setColour (on ? juce::Colours::white : col::dim);
        g.setFont (labelFont (r.getHeight() * 0.62f));
        g.drawText (on ? "ON" : "OFF", r.toNearestInt(), juce::Justification::centred);
    }

    void drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&,
                               bool over, bool down) override
    {
        auto r = b.getLocalBounds().toFloat().reduced (1.5f);
        const bool on = b.getToggleState();
        auto top = on ? juce::Colour (0xffb01515) : juce::Colour (0xff2c2c2e);
        auto bot = on ? juce::Colour (0xff560909) : juce::Colour (0xff111112);
        if (down) std::swap (top, bot);

        g.setGradientFill (juce::ColourGradient (top, r.getX(), r.getY(), bot, r.getX(), r.getBottom(), false));
        g.fillRoundedRectangle (r, 4.0f);
        g.setColour (on ? col::brightRed : (over ? juce::Colour (0xff9a1c1c) : juce::Colour (0xff4a4a4d)));
        g.drawRoundedRectangle (r, 4.0f, 1.5f);
    }

    juce::Typeface::Ptr titleTypeface, labelTypeface;
};
} // namespace deepamp::ui
