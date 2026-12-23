#include "Widgets.h"

namespace tc
{
using namespace juce;

void showParameterMenu (UiContext& ctx, int paramIndex, Component* target)
{
    auto& ml = ctx.proc.getMidiLearn();
    auto& session = ctx.proc.getSession();
    const int cc = ml.ccForParam (paramIndex);
    PopupMenu m;
    m.addSectionHeader (paramDef (paramIndex).name);
    m.addItem (1, ml.learningParam() == paramIndex ? "Cancel MIDI Learn" : "MIDI Learn");
    m.addItem (2, cc >= 0 ? "MIDI Unlearn (CC " + String (cc) + ")" : "MIDI Unlearn", cc >= 0);
    m.addSeparator();
    if (isRandomizable (paramIndex))
        m.addItem (3, "Lock for Randomize", true, session.isLocked (paramIndex));
    m.addItem (4, "Reset to Default");
    if (ctx.openAdvanced) m.addItem (5, "Open Advanced View");

    m.showMenuAsync (PopupMenu::Options().withTargetComponent (target),
        [&ctx, paramIndex] (int r)
        {
            auto& p = ctx.p (paramIndex);
            switch (r)
            {
                case 1: if (ctx.proc.getMidiLearn().learningParam() == paramIndex) ctx.proc.getMidiLearn().cancelLearning();
                        else ctx.proc.getMidiLearn().startLearning (paramIndex); break;
                case 2: ctx.proc.getMidiLearn().unlearn (paramIndex); break;
                case 3: ctx.proc.getSession().setLocked (paramIndex, ! ctx.proc.getSession().isLocked (paramIndex)); break;
                case 4: p.beginChangeGesture(); p.setValueNotifyingHost (p.getDefaultValue()); p.endChangeGesture(); break;
                case 5: if (ctx.openAdvanced) ctx.openAdvanced (-1); break;
                default: break;
            }
        });
}

// ------------------------------------------------------------------------------------------
Knob::Knob (UiContext& c, int paramIndex, String lbl, Size sz, bool silver)
    : ctx (c), index (paramIndex), label (lbl.isEmpty() ? String (paramDef (paramIndex).name) : lbl), size (sz)
{
    slider.setSliderStyle (Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (Slider::NoTextBox, false, 0, 0);
    slider.setRotaryParameters (MathConstants<float>::pi * 1.22f, MathConstants<float>::pi * 2.78f, true);
    slider.setPopupDisplayEnabled (true, true, nullptr, 1200);
    slider.setVelocityBasedMode (false);
    slider.getProperties().set ("silver", silver);
    slider.addMouseListener (this, false);
    addAndMakeVisible (slider);

    auto& p = ctx.p (index);
    attachment = std::make_unique<SliderParameterAttachment> (p, slider);
    slider.setDoubleClickReturnValue (true, p.convertFrom0to1 (p.getDefaultValue()));

    const auto& d = paramDef (index);
    auto fmt = [] (float v) { return std::abs (v - std::round (v)) < 0.01f ? String ((int) std::round (v)) : String (v, 1); };
    loText = fmt (d.minValue);
    hiText = (d.maxValue > 0 && d.minValue < 0 ? "+" : "") + fmt (d.maxValue);
    setTooltip (d.name);
}

void Knob::mouseDown (const MouseEvent& e)
{
    if (e.mods.isPopupMenu()) showParameterMenu (ctx, index, this);
}

void Knob::resized()
{
    auto r = getLocalBounds();
    if (size == Tiny)
    {
        const int s = jmin (r.getWidth(), r.getHeight());
        slider.setBounds (r.withSizeKeepingCentre (s, s));
        return;
    }
    const int labelH = size == Small ? 13 : 16;
    r.removeFromTop (labelH);
    r.removeFromBottom (size == Small ? 10 : 12);
    const int s = jmin (r.getWidth(), r.getHeight());
    slider.setBounds (r.withSizeKeepingCentre (s, s));
}

void Knob::paint (Graphics& g)
{
    const bool learning = ctx.proc.getMidiLearn().learningParam() == index;
    auto r = getLocalBounds();
    if (size == Tiny)
    {
        if (learning) { g.setColour (theme::amber); g.drawEllipse (slider.getBounds().toFloat().reduced (1.f), 1.f); }
        return;
    }
    const float fs = size == Small ? 11.5f : 13.5f;
    g.setColour (learning ? theme::amber : theme::cream);
    g.setFont (theme::condensed (fs));
    g.drawText (label, r.removeFromTop (size == Small ? 13 : 16), Justification::centred, true);

    const auto sb = slider.getBounds();
    g.setColour (theme::creamDim);
    g.setFont (theme::condensed (size == Small ? 9.5f : 10.5f, false));
    const int y = sb.getBottom() - 4;
    const int x0 = jmax (0, sb.getX() - 8), x1 = jmin (getWidth(), sb.getRight() + 8);
    g.drawText (loText, x0, y, (x1 - x0) / 2, 12, Justification::centredLeft, true);
    g.drawText (hiText, x0 + (x1 - x0) / 2, y, (x1 - x0) / 2, 12, Justification::centredRight, true);

    if (ctx.proc.getSession().isLocked (index))
    {
        g.setColour (theme::petrol.brighter (0.4f));
        g.fillEllipse ((float) sb.getRight() - 6.f, (float) sb.getY(), 5.f, 5.f);
    }
}

void Knob::tick (float)
{
    const float m = ctx.proc.getShared().modulatedNorm[(size_t) index].load (std::memory_order_relaxed);
    if (std::abs (m - modValue) > 0.002f || (m < 0.f) != (modValue < 0.f))
    {
        modValue = m;
        repaint();
    }
}

void Knob::paintOverChildren (Graphics& g)
{
    if (modValue < 0.f) return;
    // same geometry as TapecraftLookAndFeel::drawRotarySlider
    const auto bounds = slider.getBounds().toFloat().reduced (2.f);
    const float ringR = jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const auto c = bounds.getCentre();
    const auto rp = slider.getRotaryParameters();
    const float span = rp.endAngleRadians - rp.startAngleRadians;
    const float aBase = rp.startAngleRadians + (float) slider.valueToProportionOfLength (slider.getValue()) * span;
    const float aMod = rp.startAngleRadians + jlimit (0.f, 1.f, modValue) * span;

    Path arc;
    arc.addCentredArc (c.x, c.y, ringR * 1.04f, ringR * 1.04f, 0.f, jmin (aBase, aMod), jmax (aBase, aMod), true);
    const auto col = theme::petrol.brighter (0.9f);
    g.setColour (col.withAlpha (0.35f));
    g.strokePath (arc, PathStrokeType (4.f, PathStrokeType::curved, PathStrokeType::rounded));
    g.setColour (col);
    g.strokePath (arc, PathStrokeType (1.6f, PathStrokeType::curved, PathStrokeType::rounded));
    const Point<float> dot (c.x + ringR * 1.04f * std::sin (aMod), c.y - ringR * 1.04f * std::cos (aMod));
    g.fillEllipse (dot.x - 2.5f, dot.y - 2.5f, 5.f, 5.f);
}

// ------------------------------------------------------------------------------------------
Fader::Fader (UiContext& c, int paramIndex) : ctx (c), index (paramIndex)
{
    slider.setSliderStyle (Slider::LinearVertical);
    slider.setTextBoxStyle (Slider::NoTextBox, false, 0, 0);
    slider.setPopupDisplayEnabled (true, true, nullptr, 1200);
    slider.addMouseListener (this, false);
    addAndMakeVisible (slider);
    auto& p = ctx.p (index);
    attachment = std::make_unique<SliderParameterAttachment> (p, slider);
    slider.setDoubleClickReturnValue (true, p.convertFrom0to1 (p.getDefaultValue()));
}

void Fader::mouseDown (const MouseEvent& e)
{
    if (e.mods.isPopupMenu()) showParameterMenu (ctx, index, this);
}

// ------------------------------------------------------------------------------------------
LedButton::LedButton (UiContext& c, int paramIndex, String text, Colour led) : ctx (c), index (paramIndex)
{
    setButtonText (text);
    getProperties().set ("ledColour", led.toString());
    attachment = std::make_unique<ButtonParameterAttachment> (ctx.p (index), *this);
    setTooltip (paramDef (index).name);
}

void LedButton::mouseDown (const MouseEvent& e)
{
    if (e.mods.isPopupMenu()) { showParameterMenu (ctx, index, this); return; }
    ToggleButton::mouseDown (e);
}

// ------------------------------------------------------------------------------------------
HardwareButton::HardwareButton (UiContext& c, int paramIndex, String t, bool showLed)
    : ctx (c), index (paramIndex), text (std::move (t)), led (showLed)
{
    attachment = std::make_unique<ParameterAttachment> (ctx.p (index), [this] (float v) { value = v; repaint(); }, nullptr);
    attachment->sendInitialUpdate();
    setTooltip (paramDef (index).name);
}

void HardwareButton::paint (Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (1.f);
    const bool on = value >= 0.5f;
    g.setColour (Colours::black.withAlpha (0.7f));
    g.fillRoundedRectangle (r.translated (0, 2.f), 4.f);
    ColourGradient grad (theme::metalLight, r.getX(), r.getY(), theme::metalDark, r.getX(), r.getBottom(), false);
    g.setGradientFill (grad);
    g.fillRoundedRectangle (r, 4.f);
    g.setColour (Colours::white.withAlpha (0.12f));
    g.drawRoundedRectangle (r, 4.f, 1.f);
    auto content = r.reduced (8.f, 4.f);
    if (led)
    {
        const float s = jmin (14.f, content.getHeight() - 4.f);
        TapecraftLookAndFeel::drawLed (g, content.removeFromLeft (s).withSizeKeepingCentre (s, s), on);
        content.removeFromLeft (8.f);
    }
    g.setColour (on ? theme::cream : theme::creamDim);
    g.setFont (theme::condensed (jmin (15.f, r.getHeight() * 0.48f)));
    g.drawText (text, content, led ? Justification::centredLeft : Justification::centred, false);
    if (! led && on)
    {
        g.setColour (theme::amber.withAlpha (0.85f));
        g.drawRoundedRectangle (r, 4.f, 1.4f);
    }
}

void HardwareButton::mouseDown (const MouseEvent& e)
{
    if (e.mods.isPopupMenu()) showParameterMenu (ctx, index, this);
}

void HardwareButton::mouseUp (const MouseEvent& e)
{
    if (e.mods.isPopupMenu() || ! getLocalBounds().contains (e.getPosition())) return;
    attachment->setValueAsCompleteGesture (value >= 0.5f ? 0.f : 1.f);
}

// ------------------------------------------------------------------------------------------
ModeSelector::ModeSelector (UiContext& c, int paramIndex, StringArray labels, bool horizontal)
    : ctx (c), index (paramIndex), items (labels.isEmpty() ? choiceList (paramIndex) : labels), horiz (horizontal)
{
    attachment = std::make_unique<ParameterAttachment> (ctx.p (index), [this] (float v) { selected = (int) std::lround (v); repaint(); }, nullptr);
    attachment->sendInitialUpdate();
    setTooltip (paramDef (index).name);
}

Rectangle<int> ModeSelector::itemBounds (int i) const
{
    const int n = jmax (1, items.size());
    if (horiz)
    {
        const int w = getWidth() / n;
        return { i * w, 0, w, getHeight() };
    }
    const int h = getHeight() / n;
    return { 0, i * h, getWidth(), h };
}

void ModeSelector::paint (Graphics& g)
{
    for (int i = 0; i < items.size(); ++i)
    {
        auto r = itemBounds (i).toFloat();
        const bool on = i == selected;
        const float s = jmin (11.f, r.getHeight() - 6.f);
        TapecraftLookAndFeel::drawLed (g, Rectangle<float> (r.getX() + 3.f, r.getCentreY() - s * 0.5f, s, s), on);
        if (on)
        {
            g.setColour (theme::amber.withAlpha (0.08f));
            g.fillRoundedRectangle (r.withTrimmedLeft (s + 8.f).reduced (0, 2.f), 3.f);
        }
        g.setColour (on ? theme::amber : theme::cream.withAlpha (0.85f));
        g.setFont (theme::condensed (jmin (14.f, r.getHeight() * 0.62f), on));
        g.drawText (items[i], r.withTrimmedLeft (s + 12.f), Justification::centredLeft, true);
    }
}

void ModeSelector::mouseDown (const MouseEvent& e)
{
    if (e.mods.isPopupMenu()) { showParameterMenu (ctx, index, this); return; }
    for (int i = 0; i < items.size(); ++i)
        if (itemBounds (i).contains (e.getPosition()))
        {
            attachment->setValueAsCompleteGesture ((float) i);
            break;
        }
}

// ------------------------------------------------------------------------------------------
SegmentedChoice::SegmentedChoice (UiContext& c, int paramIndex, StringArray labels)
    : ctx (c), index (paramIndex), items (std::move (labels))
{
    attachment = std::make_unique<ParameterAttachment> (ctx.p (index), [this] (float v) { selected = (int) std::lround (v); repaint(); }, nullptr);
    attachment->sendInitialUpdate();
}

void SegmentedChoice::paint (Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    TapecraftLookAndFeel::drawInset (g, r, 3.f);
    const float w = r.getWidth() / jmax (1, items.size());
    for (int i = 0; i < items.size(); ++i)
    {
        auto cell = Rectangle<float> (r.getX() + i * w, r.getY(), w, r.getHeight()).reduced (2.f);
        if (i == selected)
        {
            ColourGradient grad (theme::amber.brighter (0.2f), cell.getX(), cell.getY(), theme::amber.darker (0.4f), cell.getX(), cell.getBottom(), false);
            g.setGradientFill (grad);
            g.fillRoundedRectangle (cell, 2.f);
        }
        g.setColour (i == selected ? Colour (0xff1a1209) : theme::cream);
        g.setFont (theme::condensed (13.f));
        g.drawText (items[i], cell, Justification::centred, false);
    }
}

void SegmentedChoice::mouseDown (const MouseEvent& e)
{
    if (e.mods.isPopupMenu()) { showParameterMenu (ctx, index, this); return; }
    const int i = jlimit (0, items.size() - 1, (int) (e.position.x / (getWidth() / (float) jmax (1, items.size()))));
    attachment->setValueAsCompleteGesture ((float) i);
}

// ------------------------------------------------------------------------------------------
ParamCombo::ParamCombo (UiContext& ctx, int paramIndex)
{
    addItemList (choiceList (paramIndex), 1);
    attachment = std::make_unique<ComboBoxParameterAttachment> (ctx.p (paramIndex), *this);
    setTooltip (paramDef (paramIndex).name);
}

// ------------------------------------------------------------------------------------------
ValueDisplay::ValueDisplay (UiContext& c, int paramIndex, String lbl) : ctx (c), index (paramIndex), label (std::move (lbl))
{
    attachment = std::make_unique<ParameterAttachment> (ctx.p (index), [this] (float) { repaint(); }, nullptr);
    attachment->sendInitialUpdate();
    setMouseCursor (MouseCursor::UpDownResizeCursor);
    setTooltip (String (paramDef (index).name) + " (drag to edit, double-click to reset)");
}

void ValueDisplay::paint (Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    if (label.isNotEmpty())
    {
        g.setColour (theme::creamDim);
        g.setFont (theme::condensed (12.f, false));
        g.drawText (label, r.removeFromTop (15.f), Justification::centredLeft, false);
    }
    auto box = r.reduced (0, 1.f);
    TapecraftLookAndFeel::drawInset (g, box, 3.f);
    auto& p = ctx.p (index);
    g.setColour (dragging ? theme::amber : theme::cream);
    g.setFont (theme::condensed (14.f));
    g.drawText (p.getCurrentValueAsText() + " " + p.getLabel(), box, Justification::centred, false);
}

void ValueDisplay::mouseDown (const MouseEvent& e)
{
    if (e.mods.isPopupMenu()) { showParameterMenu (ctx, index, this); return; }
    dragStartNorm = ctx.p (index).getValue();
    dragging = true;
    attachment->beginGesture();
}

void ValueDisplay::mouseDrag (const MouseEvent& e)
{
    if (! dragging) return;
    const float sens = e.mods.isShiftDown() ? 0.0008f : 0.004f;
    const float n = jlimit (0.f, 1.f, dragStartNorm - (float) e.getDistanceFromDragStartY() * sens);
    attachment->setValueAsPartOfGesture (ctx.p (index).convertFrom0to1 (n));
}

void ValueDisplay::mouseUp (const MouseEvent&)
{
    if (dragging) attachment->endGesture();
    dragging = false;
    repaint();
}

void ValueDisplay::mouseDoubleClick (const MouseEvent&)
{
    auto& p = ctx.p (index);
    attachment->setValueAsCompleteGesture (p.convertFrom0to1 (p.getDefaultValue()));
}

} // namespace tc
