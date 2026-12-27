#pragma once
#include "Skin.h"
#include "LayoutVX.h"
#include "KnobAngles.h"
#include "../PluginProcessor.h"

// -----------------------------------------------------------------------------
//  Nocturne VX-3 interface widgets, in design units (709 x 322); the editor scales the whole content.
//  Everything repaints only when what it shows changes.
// -----------------------------------------------------------------------------
namespace vxui
{
inline const juce::Colour ink    { 0xffeeeee8 };
inline const juce::Colour dim    { 0xff8e9298 };
inline const juce::Colour steel  { 0xff3d6f9e };      // the blue accent lines of the panel
inline const juce::Colour amber  { 0xffffb347 };
inline const juce::Colour ledRed { 0xffff3326 };
inline const juce::Colour ledGrn { 0xff7dff3a };

struct Param
{
    RockMachineProcessor& proc;
    int id;
    juce::RangedAudioParameter& p() const { return *proc.apvts.getParameter (P::idStr (id)); }
    float get() const { return proc.param (id); }
    void set (float plain) const { proc.setParam (id, plain); }
};

// =============================================================================
class ValuePopup : public juce::Component
{
public:
    ValuePopup() { setInterceptsMouseClicks (false, false); setAlwaysOnTop (true); setVisible (false); }
    void show (const juce::String& title, const juce::String& value, juce::Point<float> anchorTop)
    {
        t1 = title; t2 = value;
        const int w = juce::jmax (70, (int) juce::GlyphArrangement::getStringWidth (skin::font (12.5f, true), title + "   " + value) + 18);
        setBounds ((int) anchorTop.x - w / 2, (int) anchorTop.y - 22, w, 18);
        setVisible (true); repaint();
    }
    void hide() { setVisible (false); }
    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat().reduced (0.5f);
        g.setColour (juce::Colour (0xf0101112)); g.fillRoundedRectangle (r, 3.0f);
        g.setColour (steel.brighter (0.3f).withAlpha (0.8f)); g.drawRoundedRectangle (r, 3.0f, 0.8f);
        auto rr = r.reduced (6.0f, 0.0f);
        g.setFont (skin::font (12.0f, false)); g.setColour (dim); g.drawText (t1, rr, juce::Justification::centredLeft);
        g.setFont (skin::font (12.5f, true)); g.setColour (ink); g.drawText (t2, rr, juce::Justification::centredRight);
    }
private:
    juce::String t1, t2;
};

/** black knurled rack knob with a white pointer (as on the front panel) */
inline void drawKnob (juce::Graphics& g, float cx, float cy, float r, float prop, bool ticks, float alpha = 1.0f, bool hot = false)
{
    const float pi = juce::MathConstants<float>::pi;
    const float a0 = -0.75f * pi, a1 = 0.75f * pi, ang = a0 + (a1 - a0) * prop;
    if (ticks)
    {
        g.setColour (ink.withAlpha (0.55f * alpha));
        for (int i = 0; i <= 10; ++i)
        {
            const float a = a0 + (a1 - a0) * (float) i / 10.0f;
            const float r0 = r + 2.6f, r1 = r + ((i % 5 == 0) ? 6.0f : 4.4f);
            g.drawLine (cx + std::sin (a) * r0, cy - std::cos (a) * r0, cx + std::sin (a) * r1, cy - std::cos (a) * r1, (i % 5 == 0) ? 1.0f : 0.7f);
        }
    }
    // shadow on the panel
    g.setColour (juce::Colours::black.withAlpha (0.55f * alpha));
    g.fillEllipse (cx - r + 1.2f, cy - r + 2.0f, r * 2.0f, r * 2.0f);
    // knurled skirt
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff3a3a3d).withAlpha (alpha), cx - r * 0.6f, cy - r, juce::Colour (0xff070707).withAlpha (alpha), cx + r * 0.5f, cy + r, false));
    g.fillEllipse (cx - r, cy - r, r * 2.0f, r * 2.0f);
    g.setColour (juce::Colours::black.withAlpha (0.55f * alpha));
    const int nk = r > 10.0f ? 36 : 22;
    for (int i = 0; i < nk; ++i)
    {
        const float a = ang + 2.0f * pi * (float) i / (float) nk;
        g.drawLine (cx + std::sin (a) * r * 0.80f, cy - std::cos (a) * r * 0.80f, cx + std::sin (a) * r * 0.985f, cy - std::cos (a) * r * 0.985f, 0.6f);
    }
    // cap
    const float rc = r * 0.74f;
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff4a4a4e).withAlpha (alpha), cx - rc * 0.7f, cy - rc, juce::Colour (0xff141415).withAlpha (alpha), cx + rc * 0.6f, cy + rc, false));
    g.fillEllipse (cx - rc, cy - rc, rc * 2.0f, rc * 2.0f);
    g.setColour (juce::Colours::white.withAlpha (0.10f * alpha));
    g.drawEllipse (cx - rc, cy - rc, rc * 2.0f, rc * 2.0f, 0.5f);
    // pointer
    g.setColour (juce::Colours::white.withAlpha (0.95f * alpha));
    g.drawLine (cx + std::sin (ang) * r * 0.18f, cy - std::cos (ang) * r * 0.18f, cx + std::sin (ang) * r * 0.93f, cy - std::cos (ang) * r * 0.93f, r > 10.0f ? 1.9f : 1.3f);
    if (hot)
    {
        g.setColour (steel.brighter (0.6f).withAlpha (0.5f));
        g.drawEllipse (cx - r - 1.0f, cy - r - 1.0f, r * 2.0f + 2.0f, r * 2.0f + 2.0f, 0.9f);
    }
}

// =============================================================================
class Knob : public juce::Slider
{
public:
    Knob (float x, float y, float r, const juce::String& t, ValuePopup& vp, bool withTicks = true, bool withLabels = true)
        : title (t), cx (x), cy (y), rad (r), popup (vp), ticks (withTicks), labels (withLabels)
    {
        setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        setMouseDragSensitivity (220);
        const float w = labels ? std::max (rad * 2.0f + 16.0f, 48.0f) : rad * 2.0f + 16.0f;
        const float top = labels ? cy - rad - 17.0f : cy - rad - 8.0f, bot = labels ? cy + rad + 15.0f : cy + rad + 8.0f;
        setBounds (juce::Rectangle<float> (cx - w * 0.5f, top, w, bot - top).toNearestInt());
        setMouseCursor (juce::MouseCursor::UpDownResizeCursor);
        setPopupMenuEnabled (false);
    }
    std::function<void()> onTouch;
    void setTitle (const juce::String& t) { if (t != title) { title = t; repaint(); } }
    void paint (juce::Graphics& g) override
    {
        const float lx = cx - (float) getX(), ly = cy - (float) getY();
        const float a = isEnabled() ? 1.0f : 0.38f;
        if (labels)
        {
            g.setFont (skin::font (9.6f, true)); g.setColour (ink.withAlpha (0.93f * a));
            g.drawFittedText (title, juce::Rectangle<float> (-2.0f, ly - rad - 16.5f, (float) getWidth() + 4.0f, 9.0f).toNearestInt(), juce::Justification::centred, 1, 0.62f);
            g.setFont (skin::font (8.8f, false)); g.setColour (dim.withAlpha (a));
            g.drawFittedText (getTextFromValue (getValue()), juce::Rectangle<float> (0.0f, ly + rad + 5.5f, (float) getWidth(), 8.0f).toNearestInt(), juce::Justification::centred, 1, 0.7f);
        }
        drawKnob (g, lx, ly, rad, (float) valueToProportionOfLength (getValue()), ticks, a, hot);
    }
    bool hitTest (int x, int y) override { return juce::Point<float> ((float) x, (float) y).getDistanceFrom ({ cx - (float) getX(), cy - (float) getY() }) <= rad + 4.0f; }
    void mouseEnter (const juce::MouseEvent&) override { hot = true; show(); repaint(); }
    void mouseExit (const juce::MouseEvent&) override { hot = false; if (! isMouseButtonDown()) popup.hide(); repaint(); }
    void mouseUp (const juce::MouseEvent& e) override { juce::Slider::mouseUp (e); if (! isMouseOver()) popup.hide(); }
    void valueChanged() override { if (hot || isMouseButtonDown()) { show(); if (onTouch) onTouch(); } }
    juce::String title;
private:
    void show() { popup.show (title, getTextFromValue (getValue()), { cx, cy - rad - (labels ? 16.0f : 4.0f) }); }
    float cx, cy, rad;
    ValuePopup& popup;
    bool ticks, labels, hot = false;
};

// =============================================================================
/** invisible hit zone over a key printed on the photo: hover glow + press shading */
class Key : public juce::Component, public juce::SettableTooltipClient
{
public:
    Key (juce::Rectangle<float> r, float corner = 1.8f) : rad (corner) { setBounds (r.expanded (2.0f).toNearestInt()); inner = r.translated (-(float) getX(), -(float) getY()); setMouseCursor (juce::MouseCursor::PointingHandCursor); }
    std::function<void()> onClick;
    std::function<void()> onRightClick;
    void paint (juce::Graphics& g) override
    {
        if (down) { g.setColour (juce::Colours::black.withAlpha (0.34f)); g.fillRoundedRectangle (inner, rad); }
        else if (hot) { g.setColour (juce::Colours::white.withAlpha (0.10f)); g.fillRoundedRectangle (inner, rad); }
    }
    void mouseEnter (const juce::MouseEvent&) override { hot = true; repaint(); }
    void mouseExit (const juce::MouseEvent&) override { hot = false; repaint(); }
    void mouseDown (const juce::MouseEvent& e) override
    {
        if (e.mods.isPopupMenu()) { if (onRightClick) onRightClick(); return; }
        down = true; repaint();
    }
    void mouseUp (const juce::MouseEvent& e) override { const bool was = down; down = false; repaint(); if (was && contains (e.getPosition()) && onClick) onClick(); }
private:
    juce::Rectangle<float> inner;
    float rad;
    bool hot = false, down = false;
};


// =============================================================================
/** a knob of the photo: the printed knob itself is turned (its picture is rotated), the value is printed below */
class PhotoKnob : public juce::Slider
{
public:
    PhotoKnob (const juce::Image& background, float x, float y, float r, float printedAngleDeg, const juce::String& t, ValuePopup& vp, bool showValue = true)
        : title (t), bg (background), cx (x), cy (y), rad (r), baked (printedAngleDeg), popup (vp), value (showValue)
    {
        setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        setMouseDragSensitivity (240);
        setBounds (juce::Rectangle<float> (cx - 24.0f, cy - rad - 3.0f, 48.0f, rad * 2.0f + 20.0f).toNearestInt());
        setMouseCursor (juce::MouseCursor::UpDownResizeCursor);
        setPopupMenuEnabled (false);
    }
    void paint (juce::Graphics& g) override
    {
        const float lx = cx - (float) getX(), ly = cy - (float) getY();
        // the knob itself (body, knurl, lighting) is in the photo and stays still - only the pointer line turns
        const float ang = juce::degreesToRadians (-135.0f + 270.0f * (float) valueToProportionOfLength (getValue()));
        const float sx = std::sin (ang), sy = -std::cos (ang);
        const juce::Line<float> ln (lx + sx * rad * 0.16f, ly + sy * rad * 0.16f, lx + sx * rad * 0.9f, ly + sy * rad * 0.9f);
        g.setColour (juce::Colours::black.withAlpha (0.55f));
        g.drawLine (ln.withShortenedStart (0.0f).getStart().x + 0.5f, ln.getStart().y + 0.7f, ln.getEnd().x + 0.5f, ln.getEnd().y + 0.7f, 2.6f);
        g.setColour (juce::Colour (0xffe9e5d8));
        g.drawLine (ln, 1.5f);
        g.setColour (juce::Colours::white.withAlpha (0.9f));
        g.fillEllipse (ln.getEnd().x - 0.8f, ln.getEnd().y - 0.8f, 1.6f, 1.6f);
        if (hot)
        {
            g.setColour (juce::Colour (0xff6fd6e8).withAlpha (0.45f));
            g.drawEllipse (lx - rad - 1.5f, ly - rad - 1.5f, rad * 2.0f + 3.0f, rad * 2.0f + 3.0f, 0.9f);
        }
        if (value)
        {
            g.setFont (skin::font (8.8f, true)); g.setColour (dim.brighter (0.25f));
            g.drawFittedText (getTextFromValue (getValue()), juce::Rectangle<float> (0.0f, ly + rad + 5.0f, (float) getWidth(), 9.0f).toNearestInt(), juce::Justification::centred, 1, 0.7f);
        }
    }
    bool hitTest (int x, int y) override { return juce::Point<float> ((float) x, (float) y).getDistanceFrom ({ cx - (float) getX(), cy - (float) getY() }) <= rad + 5.0f; }
    void mouseEnter (const juce::MouseEvent&) override { hot = true; show(); repaint(); }
    void mouseExit (const juce::MouseEvent&) override { hot = false; if (! isMouseButtonDown()) popup.hide(); repaint(); }
    void mouseUp (const juce::MouseEvent& e) override { juce::Slider::mouseUp (e); if (! isMouseOver()) popup.hide(); }
    void valueChanged() override { if (hot || isMouseButtonDown()) show(); }
    juce::String title;
private:
    void show() { popup.show (title, getTextFromValue (getValue()), { cx, cy - rad - 6.0f }); }
    juce::Image bg;
    float cx, cy, rad, baked;   // baked = angle of the pointer printed in the photo (now removed by make_skin.py)
    ValuePopup& popup;
    bool value, hot = false;
};

// =============================================================================
/** vertical EQ fader (dB) */
class Fader : public juce::Slider
{
public:
    Fader (float x, const juce::String& t, ValuePopup& vp) : title (t), cx (x), popup (vp)
    {
        setSliderStyle (juce::Slider::LinearVertical);
        setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        setBounds (juce::Rectangle<float> (cx - 9.0f, lay::faderY0 - 6.0f, 18.0f, lay::faderY1 - lay::faderY0 + 12.0f).toNearestInt());
        setMouseCursor (juce::MouseCursor::UpDownResizeCursor);
        setPopupMenuEnabled (false);
        setVelocityBasedMode (false);
    }
    void paint (juce::Graphics& g) override
    {
        const float lx = cx - (float) getX(), y0 = lay::faderY0 - (float) getY(), y1 = lay::faderY1 - (float) getY();
        // slot + scale
        g.setColour (juce::Colour (0xff050505)); g.fillRoundedRectangle (lx - 1.6f, y0, 3.2f, y1 - y0, 1.5f);
        g.setColour (juce::Colours::white.withAlpha (0.08f)); g.drawRoundedRectangle (lx - 1.6f, y0, 3.2f, y1 - y0, 1.5f, 0.5f);
        g.setColour (dim.withAlpha (0.7f));
        for (int k = 0; k <= 4; ++k)
        {
            const float y = y0 + (y1 - y0) * (float) k / 4.0f;
            const float w = k == 2 ? 4.5f : 3.0f;
            g.drawLine (lx - 7.5f, y, lx - 7.5f + w, y, k == 2 ? 0.9f : 0.6f);
            g.drawLine (lx + 7.5f - w, y, lx + 7.5f, y, k == 2 ? 0.9f : 0.6f);
        }
        // cap
        const float p = (float) valueToProportionOfLength (getValue());
        const float cy = y1 - (y1 - y0) * p;
        auto cap = juce::Rectangle<float> (lx - 6.5f, cy - 4.5f, 13.0f, 9.0f);
        g.setColour (juce::Colours::black.withAlpha (0.6f)); g.fillRoundedRectangle (cap.translated (0.6f, 1.4f), 1.5f);
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff4a4a4c), cap.getX(), cap.getY(), juce::Colour (0xff121213), cap.getX(), cap.getBottom(), false));
        g.fillRoundedRectangle (cap, 1.5f);
        g.setColour (juce::Colours::white.withAlpha (0.15f)); g.drawHorizontalLine ((int) cap.getY() + 1, cap.getX() + 1.0f, cap.getRight() - 1.0f);
        g.setColour (juce::Colours::white.withAlpha (0.92f)); g.fillRect (cap.getX() + 1.5f, cy - 0.5f, cap.getWidth() - 3.0f, 1.0f);
        if (hot) { g.setColour (juce::Colour (0xff6fd6e8).withAlpha (0.45f)); g.drawRoundedRectangle (cap.expanded (1.0f), 2.0f, 0.8f); }
    }
    void mouseEnter (const juce::MouseEvent&) override { hot = true; show(); repaint(); }
    void mouseExit (const juce::MouseEvent&) override { hot = false; if (! isMouseButtonDown()) popup.hide(); repaint(); }
    void mouseUp (const juce::MouseEvent& e) override { juce::Slider::mouseUp (e); if (! isMouseOver()) popup.hide(); }
    void valueChanged() override { if (hot || isMouseButtonDown()) { show(); if (onTouch) onTouch(); } }
    std::function<void()> onTouch;
    juce::String title;
private:
    void show() { popup.show (title, getTextFromValue (getValue()), { cx, lay::faderY0 - 8.0f }); }
    float cx;
    ValuePopup& popup;
    bool hot = false;
};

/** small bat-handle toggle (COMP / LIMIT), drawn with its two legends */
class Toggle : public juce::Component, public juce::SettableTooltipClient
{
public:
    Toggle (float x, float y, const juce::String& up, const juce::String& down, bool legends = true) : cx (x), cy (y), tUp (up), tDown (down), showLegends (legends)
    {
        setBounds (juce::Rectangle<float> (cx - 20.0f, cy - 18.0f, 40.0f, 36.0f).toNearestInt());
        setMouseCursor (juce::MouseCursor::PointingHandCursor);
    }
    std::function<bool()> get;
    std::function<void (bool)> set;
    void refresh() { const int v = get && get() ? 1 : 0; if (v != shown) { shown = v; repaint(); } }
    void paint (juce::Graphics& g) override
    {
        const bool down = get && get();
        const float lx = cx - (float) getX(), ly = cy - (float) getY();
        g.setFont (skin::font (7.6f, true));
        if (showLegends) {
        g.setColour (ink.withAlpha (down ? 0.5f : 0.95f)); g.drawText (tUp, juce::Rectangle<float> (0.0f, ly - 17.0f, (float) getWidth(), 7.0f), juce::Justification::centred, false);
        g.setColour (ink.withAlpha (down ? 0.95f : 0.5f)); g.drawText (tDown, juce::Rectangle<float> (0.0f, ly + 10.5f, (float) getWidth(), 7.0f), juce::Justification::centred, false); }
        // nut
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xffd0d0d0), lx - 3.0f, ly - 3.0f, juce::Colour (0xff4a4a4a), lx + 3.0f, ly + 4.0f, false));
        g.fillEllipse (lx - 4.5f, ly - 4.5f, 9.0f, 9.0f);
        g.setColour (juce::Colour (0xff1a1a1a)); g.fillEllipse (lx - 2.0f, ly - 2.0f, 4.0f, 4.0f);
        // lever
        const float ey = ly + (down ? 8.5f : -8.5f);
        g.setColour (juce::Colours::black.withAlpha (0.5f)); g.drawLine (lx + 1.0f, ly + 1.0f, lx + 1.0f, ey + 1.5f, 3.0f);
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xfff2f2f2), lx - 1.5f, ly, juce::Colour (0xff6a6a6a), lx + 1.5f, ly, false));
        g.drawLine (lx, ly, lx, ey, 2.6f);
        g.fillEllipse (lx - 2.4f, ey - 2.4f, 4.8f, 4.8f);
        if (hot) { g.setColour (juce::Colour (0xff6fd6e8).withAlpha (0.18f)); g.fillEllipse (lx - 10.0f, ly - 10.0f, 20.0f, 20.0f); }
    }
    void mouseEnter (const juce::MouseEvent&) override { hot = true; repaint(); }
    void mouseExit (const juce::MouseEvent&) override { hot = false; repaint(); }
    void mouseUp (const juce::MouseEvent& e) override { if (contains (e.getPosition()) && get && set) { set (! get()); repaint(); } }
private:
    float cx, cy;
    juce::String tUp, tDown;
    bool showLegends = true;
    int shown = -1;
    bool hot = false;
};

/** 3-position slide switch with legends on the right (VINTAGE / CLEAN / TAPE) */
class ModeSwitch : public juce::Component, public juce::SettableTooltipClient
{
public:
    ModeSwitch()
    {
        setBounds (juce::Rectangle<float> (lay::modeX - 8.0f, lay::modeY0 - 18.0f, 46.0f, lay::modeY1 - lay::modeY0 + 26.0f).toNearestInt());
        setMouseCursor (juce::MouseCursor::PointingHandCursor);
    }
    std::function<int()> get;
    std::function<void (int)> set;
    void refresh() { const int v = get ? get() : 0; if (v != shown) { shown = v; repaint(); } }
    void paint (juce::Graphics& g) override
    {
        const int m = juce::jlimit (0, 2, get ? get() : 0);
        const float lx = lay::modeX - (float) getX();
        g.setFont (skin::font (8.4f, true)); g.setColour (ink);
        g.drawText ("MODE", juce::Rectangle<float> (lx - 8.0f, 0.0f, 40.0f, 8.0f), juce::Justification::centredLeft, false);
        const float y0 = lay::modeY0 - (float) getY(), y1 = lay::modeY1 - (float) getY();
        g.setColour (juce::Colour (0xff050505)); g.fillRoundedRectangle (lx - 3.0f, y0 - 6.0f, 6.0f, y1 - y0 + 12.0f, 2.5f);
        const char* names[3] = { "VINTAGE", "CLEAN", "TAPE" };
        for (int k = 0; k < 3; ++k)
        {
            const float y = y0 + (y1 - y0) * (float) k / 2.0f;
            g.setFont (skin::font (7.8f, k == m));
            g.setColour (k == m ? juce::Colour (0xff7fe8f5) : ink.withAlpha (0.55f));
            g.drawText (names[k], juce::Rectangle<float> (lx + 6.0f, y - 4.0f, 34.0f, 8.0f), juce::Justification::centredLeft, false);
        }
        const float y = y0 + (y1 - y0) * (float) m / 2.0f;
        auto cap = juce::Rectangle<float> (lx - 4.5f, y - 5.0f, 9.0f, 10.0f);
        g.setColour (juce::Colours::black.withAlpha (0.6f)); g.fillRoundedRectangle (cap.translated (0.5f, 1.2f), 1.5f);
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff5a5a5c), cap.getX(), cap.getY(), juce::Colour (0xff18181a), cap.getX(), cap.getBottom(), false));
        g.fillRoundedRectangle (cap, 1.5f);
        g.setColour (juce::Colours::white.withAlpha (0.5f));
        for (int k = -1; k <= 1; ++k) g.drawHorizontalLine ((int) (y + (float) k * 2.0f), cap.getX() + 2.0f, cap.getRight() - 2.0f);
        if (hot) { g.setColour (juce::Colour (0xff6fd6e8).withAlpha (0.5f)); g.drawRoundedRectangle (cap.expanded (1.0f), 2.0f, 0.8f); }
    }
    void mouseEnter (const juce::MouseEvent&) override { hot = true; repaint(); }
    void mouseExit (const juce::MouseEvent&) override { hot = false; repaint(); }
    void mouseDown (const juce::MouseEvent& e) override { pick (e); }
    void mouseDrag (const juce::MouseEvent& e) override { pick (e); }
private:
    void pick (const juce::MouseEvent& e)
    {
        const float y0 = lay::modeY0 - (float) getY(), y1 = lay::modeY1 - (float) getY();
        const int m = juce::jlimit (0, 2, juce::roundToInt ((e.position.y - y0) / ((y1 - y0) / 2.0f)));
        if (set && get && m != get()) { set (m); repaint(); }
    }
    int shown = -1;
    bool hot = false;
};

/** POWER rocker with its red LED */
class Rocker : public juce::Component, public juce::SettableTooltipClient
{
public:
    Rocker()
    {
        setBounds (juce::Rectangle<float> (lay::pwrX - 12.0f, lay::pwrY - 34.0f, 24.0f, 56.0f).toNearestInt());
        setMouseCursor (juce::MouseCursor::PointingHandCursor);
    }
    std::function<void()> onClick;
    void set (bool v) { if (v != on) { on = v; repaint(); } }
    void paint (juce::Graphics& g) override
    {
        const float lx = lay::pwrX - (float) getX(), ly = lay::pwrY - (float) getY();
        g.setFont (skin::font (8.4f, true)); g.setColour (ink);
        g.drawText ("POWER", juce::Rectangle<float> (0.0f, ly - 33.0f, (float) getWidth(), 8.0f), juce::Justification::centred, false);
        // LED
        const float ledY = ly - 19.0f;
        g.setColour (juce::Colour (0xff120606)); g.fillEllipse (lx - 2.6f, ledY - 2.6f, 5.2f, 5.2f);
        if (on)
        {
            g.setColour (juce::Colour (0xffff2a1a).withAlpha (0.35f)); g.fillEllipse (lx - 5.0f, ledY - 5.0f, 10.0f, 10.0f);
            g.setColour (juce::Colour (0xffff3b26)); g.fillEllipse (lx - 2.0f, ledY - 2.0f, 4.0f, 4.0f);
        }
        // rocker
        auto r = juce::Rectangle<float> (lx - 6.5f, ly - 11.0f, 13.0f, 22.0f);
        g.setColour (juce::Colour (0xff050505)); g.fillRoundedRectangle (r.expanded (1.6f), 2.0f);
        g.setGradientFill (juce::ColourGradient (juce::Colour (on ? 0xff3a3a3c : 0xff1c1c1d), r.getX(), r.getY(), juce::Colour (on ? 0xff141415 : 0xff2e2e30), r.getX(), r.getBottom(), false));
        g.fillRoundedRectangle (r, 1.5f);
        g.setColour (ink.withAlpha (0.8f));
        g.drawLine (lx, r.getY() + 3.0f, lx, r.getY() + 7.0f, 1.0f);                       // "I"
        g.drawEllipse (lx - 2.2f, r.getBottom() - 8.0f, 4.4f, 4.4f, 0.9f);                 // "O"
        g.setColour (juce::Colours::black.withAlpha (0.45f));
        if (on) g.fillRect (r.withTrimmedTop (r.getHeight() * 0.55f)); else g.fillRect (r.withHeight (r.getHeight() * 0.45f));
        if (hot) { g.setColour (juce::Colours::white.withAlpha (0.08f)); g.fillRoundedRectangle (r, 1.5f); }
    }
    void mouseEnter (const juce::MouseEvent&) override { hot = true; repaint(); }
    void mouseExit (const juce::MouseEvent&) override { hot = false; repaint(); }
    void mouseUp (const juce::MouseEvent& e) override { if (contains (e.getPosition()) && onClick) onClick(); }
private:
    bool on = true, hot = false;
};

/** the cyan vacuum-fluorescent display: program name + a second line; click = program list */
class Vfd : public juce::Component, public juce::SettableTooltipClient
{
public:
    Vfd()
    {
        setBounds (juce::Rectangle<float> ({ lay::glassX0, lay::glassY0 }, juce::Point<float> { lay::glassX1, lay::glassY1 }).toNearestInt());
        setMouseCursor (juce::MouseCursor::PointingHandCursor);
    }
    std::function<void()> onClick;
    void set (const juce::String& a, const juce::String& b, bool lit)
    {
        if (a != l1 || b != l2 || lit != on) { l1 = a; l2 = b; on = lit; repaint(); }
    }
    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat();
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff071012), r.getX(), r.getY(), juce::Colour (0xff030606), r.getX(), r.getBottom(), false));
        g.fillRoundedRectangle (r, 2.0f);
        // the VFD grid mesh
        g.setColour (juce::Colour (0xff6fd6e8).withAlpha (0.035f));
        for (float x = 2.0f; x < r.getWidth(); x += 2.2f) g.drawVerticalLine ((int) x, 2.0f, r.getHeight() - 2.0f);
        if (on)
        {
            const juce::Colour cy (0xff8ff2ff);
            auto f1 = juce::Font (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), 17.0f, juce::Font::bold));
            f1.setHorizontalScale (0.92f);
            auto a = r.withTrimmedTop (5.0f).withHeight (30.0f).reduced (8.0f, 0.0f);
            g.setFont (f1);
            for (float s : { 2.2f, 1.2f })
            {
                g.setColour (cy.withAlpha (0.10f));
                g.drawText (l1, a.translated (-s * 0.5f, 0.0f), juce::Justification::centred, false);
                g.drawText (l1, a.translated (s * 0.5f, 0.0f), juce::Justification::centred, false);
            }
            g.setColour (cy); g.drawText (l1, a, juce::Justification::centred, false);
            auto f2 = juce::Font (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), 9.5f, juce::Font::bold));
            g.setFont (f2);
            g.setColour (cy.withAlpha (0.72f));
            g.drawText (l2, r.withTrimmedTop (37.0f).withHeight (14.0f).reduced (8.0f, 0.0f), juce::Justification::centred, false);
        }
        g.setColour (juce::Colours::white.withAlpha (hot ? 0.07f : 0.035f));
        g.fillRoundedRectangle (r.withHeight (r.getHeight() * 0.4f), 2.0f);
    }
    void mouseEnter (const juce::MouseEvent&) override { hot = true; repaint(); }
    void mouseExit (const juce::MouseEvent&) override { hot = false; repaint(); }
    void mouseUp (const juce::MouseEvent& e) override { if (contains (e.getPosition()) && onClick) onClick(); }
private:
    juce::String l1, l2;
    bool on = true, hot = false;
};

/** backlit gain-reduction meter (needle falls to the left as the compressor works) */
class VuMeter : public juce::Component
{
public:
    VuMeter() { setInterceptsMouseClicks (false, false); setBounds (juce::Rectangle<float> ({ lay::vuX0, lay::vuY0 }, juce::Point<float> { lay::vuX1, lay::vuY1 }).toNearestInt()); }
    void set (float grDb, bool lit)
    {
        // ballistics (called at 30 Hz)
        shownDb += (grDb - shownDb) * (grDb > shownDb ? 0.55f : 0.18f);
        const float a = angleFor (shownDb);
        if (std::abs (a - drawnA) > 0.004f || lit != on) { drawnA = a; on = lit; repaint(); }
    }
    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat();
        g.setColour (juce::Colour (0xff0b0b0b)); g.fillRoundedRectangle (r, 2.0f);
        auto face = r.reduced (2.5f);
        const juce::Colour lamp = on ? juce::Colour (0xfff3d9a1) : juce::Colour (0xff6d6250);
        g.setGradientFill (juce::ColourGradient (lamp, face.getCentreX(), face.getBottom(), lamp.withMultipliedBrightness (on ? 0.82f : 0.9f), face.getCentreX(), face.getY(), true));
        g.fillRoundedRectangle (face, 1.5f);
        const float px = face.getCentreX(), py = face.getBottom() + 6.0f, R = face.getHeight() * 0.98f;
        const float marks[] = { 20, 10, 7, 5, 3, 2, 1, 0 };
        g.setFont (skin::font (6.0f, true));
        for (float m : marks)
        {
            const float a = angleFor (m);
            const juce::Colour c = m <= 1.0f ? juce::Colour (0xffc0281c) : juce::Colour (0xff2a2016);
            g.setColour (c);
            g.drawLine (px + std::sin (a) * R * 0.80f, py - std::cos (a) * R * 0.80f, px + std::sin (a) * R * 0.92f, py - std::cos (a) * R * 0.92f, 0.8f);
            g.drawText (juce::String ((int) m), juce::Rectangle<float> (px + std::sin (a) * R * 1.02f - 6.0f, py - std::cos (a) * R * 1.02f - 3.5f, 12.0f, 7.0f), juce::Justification::centred, false);
        }
        juce::Path arc; arc.addCentredArc (px, py, R * 0.86f, R * 0.86f, 0.0f, angleFor (20.0f), angleFor (0.0f), true);
        g.setColour (juce::Colour (0xff2a2016)); g.strokePath (arc, juce::PathStrokeType (0.7f));
        g.setFont (skin::font (7.0f, true)); g.setColour (juce::Colour (0xff3a2a1a));
        g.drawText ("COMP", face.withTrimmedTop (face.getHeight() * 0.55f).withHeight (9.0f), juce::Justification::centred, false);
        // needle
        g.setColour (juce::Colours::black.withAlpha (0.25f));
        g.drawLine (px + 1.0f, py, px + std::sin (drawnA) * R * 0.95f + 1.0f, py - std::cos (drawnA) * R * 0.95f + 1.0f, 1.2f);
        g.setColour (juce::Colour (0xff111111));
        g.drawLine (px, py, px + std::sin (drawnA) * R * 0.95f, py - std::cos (drawnA) * R * 0.95f, 0.9f);
        g.setColour (juce::Colours::white.withAlpha (0.10f)); g.fillRoundedRectangle (face.withHeight (face.getHeight() * 0.35f), 1.5f);
    }
private:
    static float angleFor (float grDb)
    {   // non-linear VU-like scale: 0 dB at the right, 20 dB at the left
        const float t = 1.0f - std::pow (juce::jlimit (0.0f, 20.0f, grDb) / 20.0f, 0.55f);
        return juce::degreesToRadians (-48.0f + 96.0f * t);
    }
    float shownDb = 0.0f, drawnA = 99.0f;
    bool on = true;
};
} // namespace vxui
