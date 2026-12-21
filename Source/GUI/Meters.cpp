#include "Meters.h"

namespace tc
{
using namespace juce;

// ------------------------------------------------------------------------------------------
void VUMeter::tick (float dt)
{
    const float lin = source ? source() : 0.f;
    // 0 VU = -18 dBFS RMS (common digital alignment)
    const float vu = Decibels::gainToDecibels (lin, -60.f) + 18.f;
    const float target = jlimit (0.f, 1.05f, (vu + 20.f) / 23.f);
    const float coef = 1.f - std::exp (-dt / 0.3f * 2.2f);
    needle += (target - needle) * coef;
    peakHold = jmax (target, peakHold - dt * 0.4f);
    repaint();
}

void VUMeter::paint (Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    TapecraftLookAndFeel::drawInset (g, r, 5.f);
    const auto face = r.reduced (6.f);

    // everything below is clipped to the meter window (nothing can leave the housing)
    Path facePath;
    facePath.addRoundedRectangle (face, 3.f);
    g.saveState();
    g.reduceClipRegion (facePath);

    ColourGradient grad (theme::vuFace.brighter (0.15f), face.getCentreX(), face.getBottom(), Colour (0xff9c7f4a), face.getX(), face.getY(), true);
    g.setGradientFill (grad);
    g.fillRect (face);
    g.setColour (theme::amber.withAlpha (0.18f));
    g.fillEllipse (face.getCentreX() - face.getWidth() * 0.4f, face.getBottom() - face.getHeight() * 0.7f, face.getWidth() * 0.8f, face.getHeight() * 0.9f);

    // ---- geometry fitted to the window, scale centred horizontally
    const bool narrow = face.getWidth() / jmax (1.f, face.getHeight()) < 1.4f;
    const float a1 = narrow ? 0.66f : 0.80f, a0 = -a1;
    const float fontH = jlimit (8.f, 12.f, face.getHeight() * 0.12f);
    const float labelHalfW = fontH * 0.95f;
    const float labelGap = fontH * 0.95f;              // label centre distance outside the tick ring
    const float topMargin = fontH * 0.75f + 4.f;
    const float sinA = std::sin (a1), cosA = std::cos (a1);
    const float rH = (face.getWidth() * 0.5f - labelHalfW - 5.f) / sinA - labelGap;
    const float rV = (face.getHeight() * 0.72f - topMargin - labelGap) / (1.f - 0.9f * cosA);
    const float radius = jmax (10.f, jmin (rH, rV));
    float pivotY = face.getY() + topMargin + radius + labelGap;
    const float spare = face.getBottom() - 12.f - pivotY;            // pivot inside the window: centre the dial
    if (spare > 0.f) pivotY += spare * 0.5f;
    const Point<float> pivot (face.getCentreX(), pivotY);
    const bool pivotVisible = pivotY < face.getBottom() - 2.f;
    auto angleFor = [&] (float t) { return a0 + t * (a1 - a0); };
    auto polar = [&] (float rad, float a) { return Point<float> (pivot.x + rad * std::sin (a), pivot.y - rad * std::cos (a)); };

    const float tRed = 20.f / 23.f;
    Path arc;
    arc.addCentredArc (pivot.x, pivot.y, radius * 0.9f, radius * 0.9f, 0.f, a0, angleFor (tRed), true);
    g.setColour (Colour (0xff2a2016));
    g.strokePath (arc, PathStrokeType (1.3f));
    Path red;
    red.addCentredArc (pivot.x, pivot.y, radius * 0.93f, radius * 0.93f, 0.f, angleFor (tRed), a1, true);
    g.setColour (theme::red);
    g.strokePath (red, PathStrokeType (jmax (2.f, radius * 0.05f)));

    const std::vector<float> marks = radius < 70.f ? std::vector<float> { -20, -10, -5, 0, 3 }
                                                   : std::vector<float> { -20, -10, -7, -5, -3, 0, 3 };
    g.setFont (theme::condensed (fontH));
    for (float m : marks)
    {
        const float a = angleFor ((m + 20.f) / 23.f);
        g.setColour (m > 0 ? theme::red : Colour (0xff2a2016));
        g.drawLine (Line<float> (polar (radius * 0.9f, a), polar (radius, a)), 1.2f);
        const auto tp = polar (radius + labelGap, a);
        g.drawText (m > 0 ? "+" + String ((int) m) : String ((int) m),
                    Rectangle<float> (labelHalfW * 2.f, fontH + 2.f).withCentre (tp), Justification::centred, false);
    }
    // minor ticks
    g.setColour (Colour (0xff2a2016).withAlpha (0.6f));
    for (int i = 0; i <= 23; ++i)
    {
        const float a = angleFor (i / 23.f);
        g.drawLine (Line<float> (polar (radius * 0.9f, a), polar (radius * 0.95f, a)), 0.8f);
    }

    // caption inside the arc
    const float capH = jlimit (10.f, 22.f, face.getHeight() * 0.2f);
    const float capY = jmin (pivot.y - radius * (pivotVisible ? 0.42f : 0.5f), face.getBottom() - capH - 4.f);
    g.setColour (Colour (0xff2a2016));
    g.setFont (theme::font (capH));
    g.drawText (text, Rectangle<float> (face.getX(), capY - capH * 0.5f, face.getWidth(), capH), Justification::centred, false);

    // needle (pivot hidden below the window)
    const float na = angleFor (jlimit (0.f, 1.05f, needle));
    const auto tip = polar (radius * 0.97f, na);
    g.setColour (Colours::black.withAlpha (0.25f));
    g.drawLine (Line<float> (pivot.translated (2.f, 2.f), tip.translated (2.f, 2.f)), 1.6f);
    g.setColour (Colour (0xff141010));
    g.drawLine (Line<float> (pivot, tip), 1.4f);
    if (pivotVisible)
    {
        const float hub = jmax (4.f, radius * 0.09f);
        ColourGradient hg (Colour (0xff4a4440), pivot.x, pivot.y - hub, Colour (0xff100e0c), pivot.x, pivot.y + hub, false);
        g.setGradientFill (hg);
        g.fillEllipse (pivot.x - hub, pivot.y - hub, hub * 2.f, hub * 2.f);
    }

    // glass glare
    g.setColour (Colours::white.withAlpha (0.07f));
    g.fillRect (face.withHeight (face.getHeight() * 0.35f));
    g.restoreState();

    g.setColour (Colours::black.withAlpha (0.5f));
    g.drawRoundedRectangle (face, 3.f, 1.f);
}

// ------------------------------------------------------------------------------------------
void BarMeter::tick (float dt)
{
    const float pl = meter.peakL.exchange (0.f), pr = meter.peakR.exchange (0.f);
    const float fall = dt * 1.5f;
    auto norm = [] (float v) { return jlimit (0.f, 1.f, (Decibels::gainToDecibels (v, -60.f) + 60.f) / 66.f); };
    l = jmax (norm (pl), l - fall);
    r = jmax (norm (pr), r - fall);
    repaint();
}

void BarMeter::paint (Graphics& g)
{
    auto b = getLocalBounds().toFloat();
    TapecraftLookAndFeel::drawInset (g, b, 2.f);
    auto inner = b.reduced (2.f);
    const int segs = 24;
    const float segH = inner.getHeight() / segs;
    for (int ch = 0; ch < 2; ++ch)
    {
        auto col = inner.withWidth (inner.getWidth() * 0.5f - 1.f).translated (ch * inner.getWidth() * 0.5f + (ch ? 1.f : 0.f), 0);
        const float v = ch == 0 ? l : r;
        for (int s = 0; s < segs; ++s)
        {
            const float t = (float) s / segs;
            auto seg = Rectangle<float> (col.getX(), col.getBottom() - (s + 1) * segH + 1.f, col.getWidth(), segH - 1.5f);
            const bool lit = t < v;
            Colour c = t > 0.92f ? theme::red : (t > 0.78f ? theme::amber : theme::green);
            g.setColour (lit ? c : c.withAlpha (0.08f));
            g.fillRect (seg);
        }
    }
}

// ------------------------------------------------------------------------------------------
void WaveDisplay::paint (Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    TapecraftLookAndFeel::drawInset (g, r, 4.f);
    auto area = r.reduced (6.f);
    g.setColour (theme::amber.withAlpha (0.06f));
    for (int i = 1; i < 8; ++i) g.drawVerticalLine ((int) (area.getX() + area.getWidth() * i / 8.f), area.getY(), area.getBottom());
    g.drawHorizontalLine ((int) area.getCentreY(), area.getX(), area.getRight());

    const int N = SharedState::kWaveSize;
    const int start = shared.expWavePos.load (std::memory_order_acquire);
    Path p;
    const float cy = area.getCentreY(), hh = area.getHeight() * 0.48f;
    for (int i = 0; i < N; ++i)
    {
        const float v = jlimit (0.f, 1.f, std::sqrt (shared.expWave[(size_t) ((start + i) % N)].load (std::memory_order_relaxed)));
        const float x = area.getX() + area.getWidth() * i / (float) (N - 1);
        p.startNewSubPath (x, cy - v * hh);
        p.lineTo (x, cy + v * hh);
    }
    g.setColour (theme::amberGlow);
    g.strokePath (p, PathStrokeType (3.f));
    g.setColour (theme::amber);
    g.strokePath (p, PathStrokeType (1.f));
}

// ------------------------------------------------------------------------------------------
SpectrumDisplay::SpectrumDisplay (SharedState& s) : shared (s)
{
    fftData.assign (4096, 0.f);
    window.resize (2048);
    for (int i = 0; i < 2048; ++i) window[(size_t) i] = 0.5f - 0.5f * std::cos (MathConstants<float>::twoPi * i / 2048.f);
}

void SpectrumDisplay::tick (float dt)
{
    shared.cinemaScope.copyLatest (fftData.data(), 2048);
    for (int i = 0; i < 2048; ++i) fftData[(size_t) i] *= window[(size_t) i];
    std::fill (fftData.begin() + 2048, fftData.end(), 0.f);
    fft.performFrequencyOnlyForwardTransform (fftData.data(), true);
    const int nb = (int) bands.size();
    for (int b = 0; b < nb; ++b)
    {
        const int k0 = (int) (2.0 * std::pow (512.0, b / (double) nb));
        const int k1 = jmax (k0 + 1, (int) (2.0 * std::pow (512.0, (b + 1) / (double) nb)));
        float m = 0.f;
        for (int k = k0; k < jmin (k1, 1024); ++k) m = jmax (m, fftData[(size_t) k]);
        const float db = jlimit (0.f, 1.f, (Decibels::gainToDecibels (m / 256.f, -80.f) + 80.f) / 80.f);
        bands[(size_t) b] = jmax (db, bands[(size_t) b] - dt * 0.9f);
    }
    repaint();
}

void SpectrumDisplay::paint (Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    TapecraftLookAndFeel::drawInset (g, r, 4.f);
    auto area = r.reduced (6.f);
    const float floorY = area.getY() + area.getHeight() * 0.72f;
    // perspective floor grid
    g.setColour (theme::amber.withAlpha (0.1f));
    for (int i = 0; i < 6; ++i)
    {
        const float y = floorY + (area.getBottom() - floorY) * (i / 5.f) * (i / 5.f);
        g.drawHorizontalLine ((int) y, area.getX(), area.getRight());
    }
    for (int i = -6; i <= 6; ++i)
        g.drawLine (area.getCentreX() + i * area.getWidth() / 14.f, floorY, area.getCentreX() + i * area.getWidth() / 6.f, area.getBottom(), 0.6f);

    const int nb = (int) bands.size();
    const float w = area.getWidth() / nb;
    for (int b = 0; b < nb; ++b)
    {
        const float v = bands[(size_t) b];
        const float x = area.getX() + (b + 0.5f) * w;
        const float h = v * (floorY - area.getY());
        g.setColour (theme::amberGlow);
        g.drawLine (x, floorY, x, floorY - h, 2.6f);
        g.setColour (theme::amber.withAlpha (0.55f + 0.45f * v));
        g.drawLine (x, floorY, x, floorY - h, 0.9f);
        g.setColour (theme::amber.withAlpha (0.15f * v));
        g.drawLine (x, floorY, x, floorY + h * 0.25f, 1.f);   // reflection
    }
}

// ------------------------------------------------------------------------------------------
TapeReels::TapeReels (UiContext& c) : ctx (c)
{
    transport = std::make_unique<ParameterAttachment> (ctx.p (CL_TRANSPORT), [this] (float v) { running = v; repaint(); }, nullptr);
    transport->sendInitialUpdate();
    setTooltip ("Click: Classic transport Tape Stop / Tape Start");
}

void TapeReels::tick (float dt)
{
    const float speed = ctx.proc.getShared().classicTransportSpeed.load (std::memory_order_relaxed);
    const bool engineOn = ctx.proc.getBridge().raw (CL_ON) >= 0.5f;
    const int ipsIdx = (int) std::lround (ctx.proc.getBridge().raw (CL_SPEED));
    const float ips = ipsIdx == 0 ? 0.5f : (ipsIdx == 2 ? 2.f : 1.f);
    angle += dt * speed * ips * (engineOn ? 2.2f : 0.f);
    repaint();
}

void TapeReels::drawReel (Graphics& g, Point<float> c, float rad, float a, float fill) const
{
    g.setColour (Colours::black.withAlpha (0.6f));
    g.fillEllipse (c.x - rad - 2, c.y - rad + 3, (rad + 2) * 2, (rad + 2) * 2);
    ColourGradient grad (Colour (0xffd4d2cc), c.x - rad * 0.5f, c.y - rad * 0.6f, Colour (0xff6d6b66), c.x + rad, c.y + rad, true);
    g.setGradientFill (grad);
    g.fillEllipse (c.x - rad, c.y - rad, rad * 2, rad * 2);
    // tape pack
    const float pack = rad * (0.42f + 0.45f * fill);
    g.setColour (Colour (0xff2b1d14));
    g.fillEllipse (c.x - pack, c.y - pack, pack * 2, pack * 2);
    g.setColour (Colour (0xff4a3423).withAlpha (0.6f));
    for (float rr = rad * 0.3f; rr < pack; rr += 2.f) g.drawEllipse (c.x - rr, c.y - rr, rr * 2, rr * 2, 0.4f);
    // spokes / windows
    for (int i = 0; i < 3; ++i)
    {
        Path w;
        w.addPieSegment (c.x - rad * 0.88f, c.y - rad * 0.88f, rad * 1.76f, rad * 1.76f, 0.f, 0.75f, 0.42f);
        g.setColour (Colour (0xff1a1a1a).withAlpha (0.82f));
        g.fillPath (w, AffineTransform::rotation (a + i * MathConstants<float>::twoPi / 3.f, c.x, c.y));
    }
    g.setColour (Colours::white.withAlpha (0.25f));
    g.drawEllipse (c.x - rad, c.y - rad, rad * 2, rad * 2, 1.2f);
    // hub
    ColourGradient hub (Colour (0xff3c3c3c), c.x, c.y - rad * 0.18f, Colour (0xff0b0b0b), c.x, c.y + rad * 0.18f, false);
    g.setGradientFill (hub);
    g.fillEllipse (c.x - rad * 0.2f, c.y - rad * 0.2f, rad * 0.4f, rad * 0.4f);
    g.setColour (Colour (0xff9a9894));
    for (int i = 0; i < 3; ++i)
    {
        const float aa = a + i * MathConstants<float>::twoPi / 3.f;
        g.fillEllipse (c.x + rad * 0.12f * std::sin (aa) - 2.f, c.y - rad * 0.12f * std::cos (aa) - 2.f, 4.f, 4.f);
    }
}

void TapeReels::paint (Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    const float rad = jmin (r.getWidth() * 0.215f, r.getHeight() * 0.40f);
    const Point<float> c1 (r.getX() + rad + 8.f, r.getY() + rad + 6.f), c2 (r.getRight() - rad - 8.f, r.getY() + rad + 6.f);
    drawReel (g, c1, rad, angle, 0.65f);
    drawReel (g, c2, rad, angle * 1.25f, 0.35f);

    // head block + tape path
    auto head = Rectangle<float> (r.getCentreX() - 55.f, r.getBottom() - 46.f, 110.f, 38.f);
    g.setColour (Colour (0xff2b1d14));
    g.drawLine (c1.x, c1.y + rad * 0.85f, head.getX() + 10.f, head.getY() + 6.f, 2.f);
    g.drawLine (c2.x, c2.y + rad * 0.6f, head.getRight() - 10.f, head.getY() + 6.f, 2.f);
    TapecraftLookAndFeel::drawMetalPanel (g, head, 4.f);
    for (int i = 0; i < 3; ++i)
    {
        auto h = Rectangle<float> (head.getX() + 18.f + i * 28.f, head.getY() + 8.f, 18.f, 22.f);
        ColourGradient hg (Colour (0xffc9b48a), h.getX(), h.getY(), Colour (0xff5d4a2c), h.getRight(), h.getBottom(), false);
        g.setGradientFill (hg);
        g.fillRoundedRectangle (h, 3.f);
    }
    // transport lamp
    const auto lamp = Rectangle<float> (r.getCentreX() - 6.f, r.getY() + 22.f, 12.f, 12.f);
    TapecraftLookAndFeel::drawLed (g, lamp, running >= 0.5f);
    g.setColour (theme::creamDim);
    g.setFont (theme::condensed (11.f));
    g.drawText (running >= 0.5f ? "RUN" : "STOP", lamp.translated (0, 16.f).withSizeKeepingCentre (50.f, 12.f), Justification::centred, false);
}

void TapeReels::mouseUp (const MouseEvent& e)
{
    if (e.mods.isPopupMenu()) { showParameterMenu (ctx, CL_TRANSPORT, this); return; }
    transport->setValueAsCompleteGesture (running >= 0.5f ? 0.f : 1.f);
}

// ------------------------------------------------------------------------------------------
void RoutingDiagram::paint (Graphics& g)
{
    auto& b = ctx.proc.getBridge();
    const int mode = (int) std::lround (b.raw (ROUTING_MODE));
    const int order = (int) std::lround (b.raw (SERIAL_ORDER));
    const int hyb = (int) std::lround (b.raw (HYBRID_TOPO));
    static const char* names[] = { "C", "E", "X" };
    static const int serial[6][3] = { { 0, 1, 2 }, { 0, 2, 1 }, { 1, 0, 2 }, { 1, 2, 0 }, { 2, 0, 1 }, { 2, 1, 0 } };
    static const int hybrid[6][4] = { { 0, 1, 2, -1 }, { 1, 0, 2, -1 }, { 2, 0, 1, -1 }, { -1, 0, 1, 2 }, { -1, 0, 2, 1 }, { -1, 1, 2, 0 } };

    auto r = getLocalBounds().toFloat().reduced (4.f);
    const float bs = jmin (26.f, r.getHeight() / 4.f);
    auto box = [&] (Point<float> c, int engine)
    {
        auto rr = Rectangle<float> (bs, bs).withCentre (c);
        const bool on = b.raw (engineParams (engine).on) >= 0.5f;
        TapecraftLookAndFeel::drawMetalPanel (g, rr, 3.f);
        g.setColour (on ? theme::amber : theme::creamDim.withAlpha (0.5f));
        g.drawRoundedRectangle (rr, 3.f, on ? 1.4f : 1.f);
        g.setFont (theme::font (13.f));
        g.drawText (names[engine], rr, Justification::centred, false);
    };
    auto wire = [&] (Point<float> a, Point<float> z)
    {
        g.setColour (theme::cream.withAlpha (0.7f));
        Path p; p.startNewSubPath (a); p.lineTo (z.x - 4.f, z.y);
        g.strokePath (p, PathStrokeType (1.2f));
        Path arrow; arrow.addTriangle (z.x - 6.f, z.y - 3.f, z.x - 6.f, z.y + 3.f, z.x, z.y);
        g.fillPath (arrow);
    };
    const float cy = r.getCentreY();
    const float x0 = r.getX() + 4.f, x3 = r.getRight() - 6.f;

    if (mode == 0)
    {
        const float bx = r.getCentreX();
        const float ys[3] = { cy - bs * 1.4f, cy, cy + bs * 1.4f };
        for (int i = 0; i < 3; ++i)
        {
            wire ({ x0, cy }, { bx - bs * 0.5f, ys[i] });
            box ({ bx, ys[i] }, i);
            wire ({ bx + bs * 0.5f, ys[i] }, { x3 - 10.f, cy });
        }
        g.setColour (theme::cream);
        g.drawEllipse (x3 - 10.f, cy - 5.f, 10.f, 10.f, 1.2f);
    }
    else if (mode == 1)
    {
        const auto* o = serial[jlimit (0, 5, order)];
        const float step = (x3 - x0) / 4.f;
        Point<float> prev { x0, cy };
        for (int k = 0; k < 3; ++k)
        {
            const Point<float> c { x0 + step * (k + 1), cy };
            wire (prev, { c.x - bs * 0.5f, cy });
            box (c, o[k]);
            prev = { c.x + bs * 0.5f, cy };
        }
        wire (prev, { x3, cy });
    }
    else
    {
        const auto* h = hybrid[jlimit (0, 5, hyb)];
        const float step = (x3 - x0) / 3.f;
        if (h[0] >= 0)
        {
            const Point<float> a { x0 + step, cy };
            wire ({ x0, cy }, { a.x - bs * 0.5f, cy });
            box (a, h[0]);
            const float px = x0 + step * 2.f;
            for (int k = 0; k < 2; ++k)
            {
                const float y = cy + (k ? 1.f : -1.f) * bs * 0.9f;
                wire ({ a.x + bs * 0.5f, cy }, { px - bs * 0.5f, y });
                box ({ px, y }, h[1 + k]);
                wire ({ px + bs * 0.5f, y }, { x3, cy });
            }
        }
        else
        {
            const float px = x0 + step;
            const Point<float> z { x0 + step * 2.f, cy };
            for (int k = 0; k < 2; ++k)
            {
                const float y = cy + (k ? 1.f : -1.f) * bs * 0.9f;
                wire ({ x0, cy }, { px - bs * 0.5f, y });
                box ({ px, y }, h[1 + k]);
                wire ({ px + bs * 0.5f, y }, { z.x - bs * 0.5f, cy });
            }
            box (z, h[3]);
            wire ({ z.x + bs * 0.5f, cy }, { x3, cy });
        }
    }
}

} // namespace tc
