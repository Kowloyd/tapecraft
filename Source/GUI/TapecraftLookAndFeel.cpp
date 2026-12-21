#include "TapecraftLookAndFeel.h"

namespace tc
{
using namespace juce;

TapecraftLookAndFeel::TapecraftLookAndFeel()
{
    setColour (PopupMenu::backgroundColourId, theme::metalDark);
    setColour (PopupMenu::textColourId, theme::cream);
    setColour (PopupMenu::highlightedBackgroundColourId, theme::amberDim);
    setColour (PopupMenu::highlightedTextColourId, theme::cream);
    setColour (ComboBox::textColourId, theme::cream);
    setColour (ComboBox::arrowColourId, theme::creamDim);
    setColour (Label::textColourId, theme::cream);
    setColour (TextEditor::backgroundColourId, theme::inset);
    setColour (TextEditor::textColourId, theme::cream);
    setColour (TextEditor::outlineColourId, theme::edge);
    setColour (TextEditor::focusedOutlineColourId, theme::amber);
    setColour (TextEditor::highlightColourId, theme::amberDim);
    setColour (ListBox::backgroundColourId, theme::inset);
    setColour (ListBox::textColourId, theme::cream);
    setColour (TextButton::textColourOffId, theme::cream);
    setColour (TextButton::textColourOnId, theme::amber);
    setColour (ScrollBar::thumbColourId, theme::edge);
    setColour (TooltipWindow::backgroundColourId, theme::metalDark);
    setColour (TooltipWindow::textColourId, theme::cream);
    setColour (AlertWindow::backgroundColourId, theme::metal);
    setColour (AlertWindow::textColourId, theme::cream);
    setColour (TabbedButtonBar::tabTextColourId, theme::creamDim);
    setColour (TabbedButtonBar::frontTextColourId, theme::amber);
    setColour (BubbleComponent::backgroundColourId, theme::inset);
    setColour (BubbleComponent::outlineColourId, theme::amberDim);
}

// ------------------------------------------------------------------------------------------
void TapecraftLookAndFeel::drawLed (Graphics& g, Rectangle<float> r, bool on, Colour c)
{
    g.setColour (Colours::black.withAlpha (0.8f));
    g.fillRoundedRectangle (r.expanded (1.5f), 2.5f);
    if (on)
    {
        g.setColour (c.withAlpha (0.35f));
        g.fillRoundedRectangle (r.expanded (4.f), 5.f);
        ColourGradient grad (c.brighter (0.6f), r.getCentreX(), r.getCentreY(), c.darker (0.3f), r.getX(), r.getY(), true);
        g.setGradientFill (grad);
    }
    else
    {
        ColourGradient grad (c.withSaturation (0.4f).darker (2.2f), r.getCentreX(), r.getCentreY(), Colour (0xff1a1410), r.getX(), r.getY(), true);
        g.setGradientFill (grad);
    }
    g.fillRoundedRectangle (r, 2.f);
    g.setColour (Colours::white.withAlpha (on ? 0.35f : 0.06f));
    g.fillRoundedRectangle (r.removeFromTop (r.getHeight() * 0.35f).reduced (1.5f, 0.5f), 1.f);
}

void TapecraftLookAndFeel::drawScrew (Graphics& g, Point<float> c, float rad)
{
    g.setColour (Colours::black.withAlpha (0.6f));
    g.fillEllipse (c.x - rad - 1, c.y - rad - 1, (rad + 1) * 2, (rad + 1) * 2);
    ColourGradient grad (Colour (0xff8a8b8e), c.x - rad * 0.5f, c.y - rad * 0.6f, Colour (0xff2c2d2f), c.x + rad, c.y + rad, true);
    g.setGradientFill (grad);
    g.fillEllipse (c.x - rad, c.y - rad, rad * 2, rad * 2);
    g.setColour (Colour (0xff151516));
    Path slot;
    slot.addRectangle (-rad * 0.75f, -rad * 0.14f, rad * 1.5f, rad * 0.28f);
    g.fillPath (slot, AffineTransform::rotation (0.7f).translated (c));
}

void TapecraftLookAndFeel::drawMetalPanel (Graphics& g, Rectangle<float> r, float corner, bool raised)
{
    g.setColour (Colours::black.withAlpha (0.55f));
    g.fillRoundedRectangle (r.translated (0, 2.f).expanded (1.f), corner + 1);
    ColourGradient grad (raised ? theme::metalLight : theme::metalDark, r.getX(), r.getY(),
                         raised ? theme::metalDark : theme::bgDark, r.getX(), r.getBottom(), false);
    grad.addColour (0.08, raised ? theme::metal : theme::metalDark);
    g.setGradientFill (grad);
    g.fillRoundedRectangle (r, corner);

    // brushed texture (deterministic fine lines)
    Random rnd (1234);
    g.saveState();
    g.reduceClipRegion (r.toNearestInt());
    for (float y = r.getY(); y < r.getBottom(); y += 2.f)
    {
        g.setColour (Colours::white.withAlpha (0.008f + rnd.nextFloat() * 0.018f));
        g.drawHorizontalLine ((int) y, r.getX(), r.getRight());
    }
    g.restoreState();

    g.setColour (Colours::white.withAlpha (0.09f));
    g.drawRoundedRectangle (r.reduced (0.5f), corner, 1.f);
    g.setColour (Colours::black.withAlpha (0.6f));
    g.drawRoundedRectangle (r.expanded (0.5f), corner, 1.f);
}

void TapecraftLookAndFeel::drawInset (Graphics& g, Rectangle<float> r, float corner)
{
    g.setColour (Colours::black.withAlpha (0.7f));
    g.fillRoundedRectangle (r.expanded (1.f), corner + 1);
    ColourGradient grad (Colour (0xff070708), r.getX(), r.getY(), Colour (0xff161618), r.getX(), r.getBottom(), false);
    g.setGradientFill (grad);
    g.fillRoundedRectangle (r, corner);
    g.setColour (Colours::white.withAlpha (0.07f));
    g.drawLine (r.getX() + corner, r.getBottom() + 0.5f, r.getRight() - corner, r.getBottom() + 0.5f, 1.f);
}

// ------------------------------------------------------------------------------------------
void TapecraftLookAndFeel::drawRotarySlider (Graphics& g, int x, int y, int w, int h, float pos, float start, float end, Slider& s)
{
    const bool silver = (bool) s.getProperties().getWithDefault ("silver", false);
    const auto bounds = Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (2.f);
    const float size = jmin (bounds.getWidth(), bounds.getHeight());
    const auto c = bounds.getCentre();
    const float ringR = size * 0.5f;
    const float bodyR = ringR * 0.74f;
    const float angle = start + pos * (end - start);
    const bool bipolar = s.getMinimum() < 0.0 && s.getMaximum() > 0.0;

    // tick ring + amber value glow
    const int ticks = 21;
    const float zeroPos = bipolar ? (float) s.valueToProportionOfLength (0.0) : 0.f;
    for (int i = 0; i < ticks; ++i)
    {
        const float t = (float) i / (ticks - 1);
        const float a = start + t * (end - start);
        const bool lit = bipolar ? ((t >= jmin (zeroPos, pos) - 0.001f) && (t <= jmax (zeroPos, pos) + 0.001f)) : t <= pos + 0.001f;
        const float r0 = ringR * 0.86f, r1 = ringR * (i % 5 == 0 ? 1.0f : 0.95f);
        const Point<float> p0 (c.x + r0 * std::sin (a), c.y - r0 * std::cos (a));
        const Point<float> p1 (c.x + r1 * std::sin (a), c.y - r1 * std::cos (a));
        if (lit && s.isEnabled())
        {
            g.setColour (theme::amberGlow);
            g.drawLine (Line<float> (p0, p1), 3.2f);
            g.setColour (theme::amber);
        }
        else
        {
            g.setColour (theme::creamDim.withAlpha (0.35f));
        }
        g.drawLine (Line<float> (p0, p1), 1.2f);
    }

    // shadow
    g.setColour (Colours::black.withAlpha (0.65f));
    g.fillEllipse (c.x - bodyR - 1, c.y - bodyR + 2, (bodyR + 1) * 2, (bodyR + 1) * 2);

    // knurled skirt
    {
        ColourGradient grad (silver ? Colour (0xffcfd0d2) : Colour (0xff4a4b4d), c.x - bodyR * 0.6f, c.y - bodyR * 0.8f,
                             silver ? Colour (0xff4b4c4f) : Colour (0xff070707), c.x + bodyR * 0.6f, c.y + bodyR, true);
        g.setGradientFill (grad);
        g.fillEllipse (c.x - bodyR, c.y - bodyR, bodyR * 2, bodyR * 2);
        g.setColour (Colours::black.withAlpha (silver ? 0.25f : 0.5f));
        const int knurls = 36;
        for (int i = 0; i < knurls; ++i)
        {
            const float a = angle + MathConstants<float>::twoPi * i / knurls;
            g.drawLine (c.x + bodyR * 0.86f * std::sin (a), c.y - bodyR * 0.86f * std::cos (a),
                        c.x + bodyR * std::sin (a), c.y - bodyR * std::cos (a), 1.f);
        }
    }

    // cap
    const float capR = bodyR * 0.78f;
    {
        ColourGradient grad (silver ? Colour (0xffe9eaec) : Colour (0xff333436), c.x, c.y - capR,
                             silver ? Colour (0xff8d8e91) : Colour (0xff0e0e0f), c.x, c.y + capR, false);
        g.setGradientFill (grad);
        g.fillEllipse (c.x - capR, c.y - capR, capR * 2, capR * 2);
        // concentric brushing
        for (float rr = capR * 0.15f; rr < capR; rr += 1.6f)
        {
            g.setColour (Colours::white.withAlpha (silver ? 0.05f : 0.025f));
            g.drawEllipse (c.x - rr, c.y - rr, rr * 2, rr * 2, 0.6f);
        }
        g.setColour (Colours::white.withAlpha (0.18f));
        g.drawEllipse (c.x - capR, c.y - capR, capR * 2, capR * 2, 0.8f);
    }

    // pointer
    {
        Path p;
        p.addRoundedRectangle (-1.6f, -capR * 0.98f, 3.2f, capR * 0.55f, 1.2f);
        g.setColour (s.isEnabled() ? (silver ? Colour (0xff1a1a1a) : theme::cream) : theme::creamDim.withAlpha (0.4f));
        g.fillPath (p, AffineTransform::rotation (angle).translated (c));
    }
}

void TapecraftLookAndFeel::drawLinearSlider (Graphics& g, int x, int y, int w, int h, float pos, float, float,
                                             Slider::SliderStyle style, Slider& s)
{
    if (style != Slider::LinearVertical)
    {
        LookAndFeel_V4::drawLinearSlider (g, x, y, w, h, pos, 0, 0, style, s);
        return;
    }
    const auto r = Rectangle<float> ((float) x, (float) y, (float) w, (float) h);
    const float cx = r.getCentreX();
    // slot
    drawInset (g, Rectangle<float> (cx - 3.f, r.getY() + 4.f, 6.f, r.getHeight() - 8.f), 3.f);
    // scale ticks
    g.setColour (theme::creamDim.withAlpha (0.5f));
    for (int i = 0; i <= 10; ++i)
    {
        const float ty = r.getY() + 6.f + (r.getHeight() - 12.f) * i / 10.f;
        const float len = i % 5 == 0 ? 7.f : 4.f;
        g.drawLine (cx - 9.f - len, ty, cx - 9.f, ty, 1.f);
    }
    // cap
    const float capH = 34.f, capW = jmin (30.f, r.getWidth() - 4.f);
    const float cy = jlimit (r.getY() + capH * 0.5f, r.getBottom() - capH * 0.5f, pos);
    const auto cap = Rectangle<float> (cx - capW * 0.5f, cy - capH * 0.5f, capW, capH);
    g.setColour (Colours::black.withAlpha (0.6f));
    g.fillRoundedRectangle (cap.translated (0, 3.f), 3.f);
    ColourGradient grad (Colour (0xffe8e2d2), cap.getX(), cap.getY(), Colour (0xff6c665a), cap.getX(), cap.getBottom(), false);
    grad.addColour (0.45, Colour (0xffb7ae98));
    grad.addColour (0.5, Colour (0xff4e4a42));
    grad.addColour (0.55, Colour (0xffcfc6b0));
    g.setGradientFill (grad);
    g.fillRoundedRectangle (cap, 3.f);
    g.setColour (Colours::black.withAlpha (0.4f));
    for (int i = 1; i < 6; ++i)
        g.drawHorizontalLine ((int) (cap.getY() + i * capH / 6.f), cap.getX() + 3.f, cap.getRight() - 3.f);
    g.setColour (theme::amber);
    g.fillRect (cap.getX() + 3.f, cy - 0.75f, capW - 6.f, 1.5f);
    ignoreUnused (s);
}

void TapecraftLookAndFeel::drawToggleButton (Graphics& g, ToggleButton& b, bool highlighted, bool)
{
    auto r = b.getLocalBounds().toFloat();
    const bool on = b.getToggleState();
    const auto colour = b.getProperties().contains ("ledColour") ? Colour::fromString (b.getProperties()["ledColour"].toString()) : theme::amber;
    const float led = jmin (12.f, r.getHeight() - 4.f);
    const bool textOnly = b.getButtonText().isEmpty();
    auto ledR = textOnly ? r.withSizeKeepingCentre (led, led) : Rectangle<float> (r.getX() + 2.f, r.getCentreY() - led * 0.5f, led, led);
    drawLed (g, ledR, on, colour);
    if (! textOnly)
    {
        g.setColour (on ? theme::cream : theme::creamDim.withAlpha (highlighted ? 0.95f : 0.75f));
        g.setFont (theme::condensed (jmin (13.f, r.getHeight() * 0.75f), true));
        g.drawText (b.getButtonText(), r.withTrimmedLeft (led + 8.f), Justification::centredLeft, false);
    }
}

void TapecraftLookAndFeel::drawButtonBackground (Graphics& g, Button& b, const Colour&, bool highlighted, bool down)
{
    auto r = b.getLocalBounds().toFloat().reduced (0.5f);
    const bool on = b.getToggleState();
    g.setColour (Colours::black.withAlpha (0.6f));
    g.fillRoundedRectangle (r.translated (0, 1.5f), 3.f);
    ColourGradient grad (down ? theme::metalDark : theme::metalLight, r.getX(), r.getY(),
                         down ? theme::metalLight : theme::metalDark, r.getX(), r.getBottom(), false);
    g.setGradientFill (grad);
    g.fillRoundedRectangle (r, 3.f);
    g.setColour (on ? theme::amber.withAlpha (0.8f) : Colours::white.withAlpha (highlighted ? 0.18f : 0.1f));
    g.drawRoundedRectangle (r, 3.f, on ? 1.4f : 1.f);
}

void TapecraftLookAndFeel::drawButtonText (Graphics& g, TextButton& b, bool, bool)
{
    g.setFont (getTextButtonFont (b, b.getHeight()));
    g.setColour (b.getToggleState() ? theme::amber : (b.isEnabled() ? theme::cream : theme::creamDim.withAlpha (0.4f)));
    g.drawFittedText (b.getButtonText(), b.getLocalBounds().reduced (3, 0), Justification::centred, 1, 0.6f);
}

Font TapecraftLookAndFeel::getTextButtonFont (TextButton&, int h) { return theme::condensed (jmin (14.f, h * 0.55f)); }

void TapecraftLookAndFeel::drawComboBox (Graphics& g, int w, int h, bool, int, int, int, int, ComboBox& box)
{
    auto r = Rectangle<float> (0, 0, (float) w, (float) h);
    drawInset (g, r.reduced (0.5f), 3.f);
    g.setColour (box.hasKeyboardFocus (false) ? theme::amberDim : Colours::white.withAlpha (0.06f));
    g.drawRoundedRectangle (r.reduced (0.5f), 3.f, 1.f);
    Path arrow;
    const float ax = (float) w - 14.f, ay = (float) h * 0.5f;
    arrow.addTriangle (ax - 4.f, ay - 2.f, ax + 4.f, ay - 2.f, ax, ay + 3.f);
    g.setColour (theme::creamDim);
    g.fillPath (arrow);
}

void TapecraftLookAndFeel::positionComboBoxText (ComboBox& box, Label& label)
{
    label.setBounds (6, 1, box.getWidth() - 24, box.getHeight() - 2);
    label.setFont (getComboBoxFont (box));
    label.setJustificationType (Justification::centredLeft);
}

Font TapecraftLookAndFeel::getComboBoxFont (ComboBox& b) { return theme::condensed (jmin (14.f, b.getHeight() * 0.55f), false); }
Font TapecraftLookAndFeel::getPopupMenuFont() { return theme::condensed (14.f, false); }

void TapecraftLookAndFeel::drawPopupMenuBackground (Graphics& g, int w, int h)
{
    g.fillAll (theme::metalDark);
    g.setColour (theme::edge);
    g.drawRect (0, 0, w, h);
}

Label* TapecraftLookAndFeel::createSliderTextBox (Slider& s)
{
    auto* l = LookAndFeel_V4::createSliderTextBox (s);
    l->setColour (Label::textColourId, theme::cream);
    l->setColour (Label::backgroundColourId, Colours::transparentBlack);
    l->setColour (Label::outlineColourId, Colours::transparentBlack);
    l->setFont (theme::condensed (12.f, false));
    return l;
}

void TapecraftLookAndFeel::drawBubble (Graphics& g, BubbleComponent&, const Point<float>&, const Rectangle<float>& body)
{
    drawInset (g, body, 3.f);
    g.setColour (theme::amberDim);
    g.drawRoundedRectangle (body, 3.f, 1.f);
}

Font TapecraftLookAndFeel::getSliderPopupFont (Slider&) { return theme::condensed (14.f, true); }

void TapecraftLookAndFeel::drawTabButton (TabBarButton& b, Graphics& g, bool over, bool)
{
    auto r = b.getLocalBounds().toFloat().reduced (2.f, 3.f);
    const bool front = b.isFrontTab();
    g.setColour (front ? theme::metalLight : theme::metalDark);
    g.fillRoundedRectangle (r, 3.f);
    g.setColour (front ? theme::amber : Colours::white.withAlpha (over ? 0.2f : 0.08f));
    g.drawRoundedRectangle (r, 3.f, 1.f);
    g.setFont (theme::condensed (13.f));
    g.setColour (front ? theme::amber : theme::cream);
    g.drawText (b.getButtonText(), r, Justification::centred, false);
}

void TapecraftLookAndFeel::drawScrollbar (Graphics& g, ScrollBar&, int x, int y, int w, int h, bool vertical,
                                          int thumbStart, int thumbSize, bool over, bool)
{
    g.setColour (theme::inset);
    g.fillRect (x, y, w, h);
    auto t = vertical ? Rectangle<int> (x + 2, thumbStart, w - 4, thumbSize) : Rectangle<int> (thumbStart, y + 2, thumbSize, h - 4);
    g.setColour (over ? theme::amberDim : theme::edge);
    g.fillRoundedRectangle (t.toFloat(), 3.f);
}

} // namespace tc
