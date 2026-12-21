#pragma once
#include "MainPanel.h"

namespace tc
{

class TapecraftEditor : public juce::AudioProcessorEditor
{
public:
    explicit TapecraftEditor (TapecraftProcessor&);
    ~TapecraftEditor() override;
    void paint (juce::Graphics&) override {}
    void resized() override;
    void setScale (float s);

private:
    TapecraftProcessor& proc;
    TapecraftLookAndFeel lnf;
    std::unique_ptr<MainPanel> main;
    juce::TooltipWindow tooltips { this, 600 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TapecraftEditor)
};

} // namespace tc
