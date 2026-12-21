#include "PresetBrowser.h"

namespace tc
{
using namespace juce;

PresetBrowser::PresetBrowser (UiContext& c, std::function<void()> closeFn) : ctx (c), onClose (std::move (closeFn))
{
    for (auto* comp : std::initializer_list<Component*> { &list, &category, &search, &favOnly, &load, &saveAs, &rename, &remove,
                                                          &importBtn, &exportBtn, &favorite, &close })
        addAndMakeVisible (comp);
    list.setRowHeight (24);
    list.setColour (ListBox::backgroundColourId, theme::inset);
    search.setTextToShowWhenEmpty ("Search presets...", theme::creamDim);
    search.onTextChange = [this] { refresh(); };
    category.onChange = [this] { refresh(); };
    favOnly.onClick = [this] { refresh(); };

    auto& pm = ctx.proc.getPresets();
    load.onClick = [this] { if (auto* e = selectedEntry()) ctx.proc.getPresets().load (*e); };
    saveAs.onClick = [this]
    {
        auto* w = new AlertWindow ("Save Preset As", {}, MessageBoxIconType::NoIcon, this);
        w->setLookAndFeel (&getLookAndFeel());
        w->addTextEditor ("name", ctx.proc.getPresets().currentName(), "Name");
        w->addTextEditor ("category", "User", "Category");
        w->addButton ("Save", 1, KeyPress (KeyPress::returnKey));
        w->addButton ("Cancel", 0, KeyPress (KeyPress::escapeKey));
        w->enterModalState (true, ModalCallbackFunction::create ([this, w] (int r)
        {
            if (r == 1) ctx.proc.getPresets().save (w->getTextEditorContents ("name"), w->getTextEditorContents ("category"));
        }), true);
    };
    rename.onClick = [this]
    {
        auto* e = selectedEntry();
        if (e == nullptr || e->factory) return;
        auto entry = *e;
        auto* w = new AlertWindow ("Rename Preset", {}, MessageBoxIconType::NoIcon, this);
        w->setLookAndFeel (&getLookAndFeel());
        w->addTextEditor ("name", entry.name, "New name");
        w->addButton ("Rename", 1, KeyPress (KeyPress::returnKey));
        w->addButton ("Cancel", 0, KeyPress (KeyPress::escapeKey));
        w->enterModalState (true, ModalCallbackFunction::create ([this, w, entry] (int r)
        {
            if (r == 1) ctx.proc.getPresets().rename (entry, w->getTextEditorContents ("name"));
        }), true);
    };
    remove.onClick = [this]
    {
        auto* e = selectedEntry();
        if (e == nullptr || e->factory) return;
        auto entry = *e;
        AlertWindow::showOkCancelBox (MessageBoxIconType::WarningIcon, "Delete Preset",
            "Delete \"" + entry.name + "\" permanently? This cannot be undone.", "Delete", "Cancel", this,
            ModalCallbackFunction::create ([this, entry] (int r) { if (r == 1) ctx.proc.getPresets().remove (entry); }));
    };
    importBtn.onClick = [this]
    {
        chooser = std::make_unique<FileChooser> ("Import TAPECRAFT preset", File(), "*.tcpreset");
        chooser->launchAsync (FileBrowserComponent::openMode | FileBrowserComponent::canSelectFiles,
            [this] (const FileChooser& fc) { if (fc.getResult().existsAsFile()) ctx.proc.getPresets().importFile (fc.getResult()); });
    };
    exportBtn.onClick = [this]
    {
        chooser = std::make_unique<FileChooser> ("Export current state", File::getSpecialLocation (File::userDocumentsDirectory)
                                                    .getChildFile (ctx.proc.getPresets().currentName() + ".tcpreset"), "*.tcpreset");
        chooser->launchAsync (FileBrowserComponent::saveMode | FileBrowserComponent::warnAboutOverwriting,
            [this] (const FileChooser& fc) { if (fc.getResult() != File()) ctx.proc.getPresets().exportCurrent (fc.getResult()); });
    };
    favorite.onClick = [this]
    {
        if (auto* e = selectedEntry())
            ctx.proc.getPresets().setFavorite (*e, ! ctx.proc.getPresets().isFavorite (*e));
    };
    close.onClick = [this] { if (onClose) onClose(); };

    pm.addChangeListener (this);
    refresh();
}

PresetBrowser::~PresetBrowser() { ctx.proc.getPresets().removeChangeListener (this); }

void PresetBrowser::refresh()
{
    auto& pm = ctx.proc.getPresets();
    const auto currentCat = category.getText();
    category.clear (dontSendNotification);
    const auto cats = pm.categories();
    category.addItemList (cats, 1);
    const int idx = cats.indexOf (currentCat);
    category.setSelectedItemIndex (idx >= 0 ? idx : 0, dontSendNotification);
    shown = pm.filtered (search.getText(), category.getText(), favOnly.getToggleState());
    list.updateContent();
    list.repaint();
}

const PresetManager::Entry* PresetBrowser::selectedEntry() const
{
    const int row = list.getSelectedRow();
    return isPositiveAndBelow (row, shown.size()) ? &shown.getReference (row) : nullptr;
}

void PresetBrowser::paintListBoxItem (int row, Graphics& g, int w, int h, bool selected)
{
    if (! isPositiveAndBelow (row, shown.size())) return;
    const auto& e = shown.getReference (row);
    if (selected) { g.setColour (theme::amberDim.withAlpha (0.6f)); g.fillRect (0, 0, w, h); }
    const bool isCurrent = e.key() == ctx.proc.getPresets().currentEntry().key();
    g.setColour (isCurrent ? theme::amber : theme::cream);
    g.setFont (theme::condensed (14.f, isCurrent));
    g.drawText ((ctx.proc.getPresets().isFavorite (e) ? String (CharPointer_UTF8 ("\xe2\x98\x85 ")) : String ("   ")) + e.name,
                8, 0, w / 2, h, Justification::centredLeft, true);
    g.setColour (theme::creamDim);
    g.setFont (theme::condensed (12.f, false));
    g.drawText (e.category + (e.factory ? "  [factory]" : "  [user]"), w / 2, 0, w / 2 - 8, h, Justification::centredRight, true);
}

void PresetBrowser::listBoxItemDoubleClicked (int row, const MouseEvent&)
{
    if (isPositiveAndBelow (row, shown.size())) ctx.proc.getPresets().load (shown.getReference (row));
}

void PresetBrowser::resized()
{
    auto r = getLocalBounds().reduced (20);
    r.removeFromTop (36);
    auto top = r.removeFromTop (30);
    category.setBounds (top.removeFromLeft (260));
    top.removeFromLeft (10);
    favOnly.setBounds (top.removeFromRight (130));
    search.setBounds (top.reduced (4, 0));
    r.removeFromTop (10);
    auto buttons = r.removeFromBottom (34);
    const int bw = buttons.getWidth() / 8;
    for (auto* b : { &load, &saveAs, &rename, &remove, &importBtn, &exportBtn, &favorite, &close })
        b->setBounds (buttons.removeFromLeft (bw).reduced (3, 0));
    r.removeFromBottom (10);
    list.setBounds (r);
}

void PresetBrowser::paint (Graphics& g)
{
    g.fillAll (Colours::black.withAlpha (0.4f));
    TapecraftLookAndFeel::drawMetalPanel (g, getLocalBounds().toFloat().reduced (2.f), 6.f);
    g.setColour (theme::cream);
    g.setFont (theme::font (20.f));
    g.drawText ("PRESET BROWSER", getLocalBounds().reduced (24, 18).removeFromTop (28), Justification::centredLeft, false);
}

} // namespace tc
