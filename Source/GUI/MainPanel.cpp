#include "MainPanel.h"

namespace tc
{
using namespace juce;

MainPanel::MainPanel (TapecraftProcessor& p, std::function<void (float)> setScale)
    : ctx { p, nullptr },
      header (ctx, [this] { hideOverlays(); browser->setVisible (true); browser->refresh(); browser->toFront (true); },
                   [this] { if (advanced->isVisible()) hideOverlays(); else showAdvanced (ctx.proc.advancedTab); }),
      classic (ctx), experimental (ctx), cinema (ctx), mixer (ctx), sendMatrix (ctx), routing (ctx), reels (ctx),
      masterFx (ctx), masterOut (ctx)
{
    ctx.openAdvanced = [this] (int tab) { showAdvanced (tab); };

    for (Component* c : std::initializer_list<Component*> { &header, &classic, &experimental, &cinema, &mixer, &sendMatrix,
                                                            &routing, &reels, &masterFx, &masterOut })
        addAndMakeVisible (c);

    advanced = std::make_unique<AdvancedView> (ctx, std::move (setScale), [this] { hideOverlays(); });
    browser = std::make_unique<PresetBrowser> (ctx, [this] { hideOverlays(); });
    addChildComponent (*advanced);
    addChildComponent (*browser);

    for (auto* sp : std::initializer_list<SectionPanel*> { &classic, &experimental, &cinema, &mixer, &sendMatrix, &routing, &masterFx, &masterOut })
        sp->collectAnimated (animated);
    animated.add (&reels);
    animated.add (&header);

    // walnut grain texture, generated once
    woodTexture = Image (Image::RGB, 64, 1000, true);
    {
        Graphics g (woodTexture);
        Random rnd (77);
        for (int x = 0; x < 64; ++x)
        {
            const float t = (float) x / 63.f;
            const auto base = theme::woodDark.interpolatedWith (theme::woodLight, 0.35f + 0.4f * std::sin (t * 3.1f) * std::sin (t * 9.0f));
            g.setColour (base);
            g.drawVerticalLine (x, 0.f, 1000.f);
        }
        for (int i = 0; i < 160; ++i)
        {
            const float x = rnd.nextFloat() * 64.f;
            Path grain;
            grain.startNewSubPath (x, 0.f);
            for (float y = 0; y <= 1000.f; y += 40.f)
                grain.lineTo (x + 3.f * std::sin (y * 0.01f + (float) i), y);
            g.setColour (Colours::black.withAlpha (0.05f + rnd.nextFloat() * 0.08f));
            g.strokePath (grain, PathStrokeType (0.6f + rnd.nextFloat()));
        }
    }

    setSize (kWidth, kHeight);
    lastTick = Time::getMillisecondCounterHiRes();
    startTimerHz (30);
}

MainPanel::~MainPanel() { stopTimer(); }

void MainPanel::showAdvanced (int tab)
{
    browser->setVisible (false);
    advanced->setVisible (true);
    advanced->toFront (true);
    advanced->showTab (tab);
    header.setAdvancedShown (true);
}

void MainPanel::hideOverlays()
{
    advanced->setVisible (false);
    browser->setVisible (false);
    header.setAdvancedShown (false);
}

void MainPanel::timerCallback()
{
    const double now = Time::getMillisecondCounterHiRes();
    const float dt = (float) jlimit (0.001, 0.2, (now - lastTick) * 0.001);
    lastTick = now;
    for (auto* a : animated) a->tick (dt);
    if (advanced->isVisible()) advanced->tick (dt);
}

void MainPanel::drawWood (Graphics& g, Rectangle<float> r) const
{
    g.drawImage (woodTexture, r, RectanglePlacement::stretchToFit);
    ColourGradient shade (Colours::black.withAlpha (0.45f), r.getX(), 0, Colours::transparentBlack, r.getCentreX(), 0, false);
    shade.addColour (1.0, Colours::black.withAlpha (0.5f));
    g.setGradientFill (shade);
    g.fillRect (r);
}

void MainPanel::resized()
{
    header.setBounds (22, 6, 1456, 60);
    classic.setBounds (22, 72, 480, 400);
    experimental.setBounds (510, 72, 480, 400);
    cinema.setBounds (998, 72, 480, 400);
    mixer.setBounds (22, 480, 530, 244);
    sendMatrix.setBounds (558, 480, 336, 244);
    routing.setBounds (900, 480, 210, 244);
    reels.setBounds (1116, 480, 362, 244);
    masterFx.setBounds (22, 730, 1080, 264);
    masterOut.setBounds (1108, 730, 370, 264);
    advanced->setBounds (22, 72, 1456, 922);
    browser->setBounds (180, 120, 1140, 760);
}

void MainPanel::paint (Graphics& g)
{
    g.fillAll (theme::bgDark);
    drawWood (g, { 0.f, 0.f, 22.f, (float) kHeight });
    drawWood (g, { (float) kWidth - 22.f, 0.f, 22.f, (float) kHeight });
    auto chassis = Rectangle<float> (18.f, 0.f, (float) kWidth - 36.f, (float) kHeight);
    ColourGradient grad (Colour (0xff202123), 0, 0, Colour (0xff0f1011), 0, (float) kHeight, false);
    g.setGradientFill (grad);
    g.fillRect (chassis);
    g.setColour (Colours::black);
    g.drawRect (chassis, 2.f);
}

} // namespace tc
