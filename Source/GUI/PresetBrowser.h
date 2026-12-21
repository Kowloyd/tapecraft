// PresetBrowser — categories, search, favorites, load, save as, rename, delete, import, export.
#pragma once
#include "Widgets.h"

namespace tc
{

class PresetBrowser : public juce::Component, private juce::ListBoxModel, private juce::ChangeListener
{
public:
    PresetBrowser (UiContext& c, std::function<void()> close);
    ~PresetBrowser() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void refresh();

private:
    int getNumRows() override { return shown.size(); }
    void paintListBoxItem (int row, juce::Graphics&, int w, int h, bool selected) override;
    void listBoxItemDoubleClicked (int row, const juce::MouseEvent&) override;
    void changeListenerCallback (juce::ChangeBroadcaster*) override { refresh(); }
    const PresetManager::Entry* selectedEntry() const;

    UiContext& ctx;
    std::function<void()> onClose;
    juce::ListBox list { "presets", this };
    juce::ComboBox category;
    juce::TextEditor search;
    juce::ToggleButton favOnly { "FAVORITES" };
    juce::TextButton load { "LOAD" }, saveAs { "SAVE AS" }, rename { "RENAME" }, remove { "DELETE" },
                     importBtn { "IMPORT" }, exportBtn { "EXPORT" }, favorite { "FAVORITE" }, close { "CLOSE" };
    juce::Array<PresetManager::Entry> shown;
    std::unique_ptr<juce::FileChooser> chooser;
};

} // namespace tc
