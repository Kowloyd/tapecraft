#include "PluginEditor.h"

namespace tc
{

TapecraftEditor::TapecraftEditor (TapecraftProcessor& p) : AudioProcessorEditor (p), proc (p)
{
    setLookAndFeel (&lnf);
    main = std::make_unique<MainPanel> (proc, [this] (float s) { setScale (s); });
    addAndMakeVisible (*main);

    setResizable (true, true);
    setResizeLimits (MainPanel::kWidth / 2, MainPanel::kHeight / 2, MainPanel::kWidth * 3 / 2, MainPanel::kHeight * 3 / 2);
    if (auto* c = getConstrainer()) c->setFixedAspectRatio ((double) MainPanel::kWidth / MainPanel::kHeight);
    const float s = juce::jlimit (0.5f, 1.5f, proc.uiScale);
    setSize ((int) (MainPanel::kWidth * s), (int) (MainPanel::kHeight * s));
}

TapecraftEditor::~TapecraftEditor()
{
    setLookAndFeel (nullptr);
}

void TapecraftEditor::setScale (float s)
{
    s = juce::jlimit (0.5f, 1.5f, s);
    setSize ((int) (MainPanel::kWidth * s), (int) (MainPanel::kHeight * s));
}

void TapecraftEditor::resized()
{
    const float s = (float) getWidth() / (float) MainPanel::kWidth;
    proc.uiScale = s;
    main->setTransform (juce::AffineTransform::scale (s));
    main->setBounds (0, 0, MainPanel::kWidth, MainPanel::kHeight);
}

} // namespace tc
