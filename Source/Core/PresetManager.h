// PresetManager — factory + user presets (message thread only; never called from audio).
// User presets: <userAppData>/TAPECRAFT/Presets/<Category>/<Name>.tcpreset (XML).
// Supports: load, save, save as, rename, delete, import, export, categories, search, favorites, next/prev.
#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "FactoryPresets.h"

namespace tc
{

class PresetManager : public juce::ChangeBroadcaster
{
public:
    struct Entry
    {
        juce::String name, category;
        bool factory = true;
        int factoryIndex = -1;
        juce::File file;
        juce::String key() const { return (factory ? "F:" : "U:") + category + "/" + name; }
    };

    PresetManager (juce::AudioProcessorValueTreeState& state, std::function<void (juce::ValueTree&)> extraSave,
                   std::function<void (const juce::ValueTree&)> extraLoad);

    static juce::File userDirectory();
    void rescan();

    const juce::Array<Entry>& entries() const noexcept { return list; }
    juce::Array<Entry> filtered (const juce::String& search, const juce::String& category, bool favoritesOnly) const;
    juce::StringArray categories() const;

    bool load (const Entry& e);
    bool loadIndex (int index);
    void next();
    void previous();

    bool save (const juce::String& name, const juce::String& category);    // save / save as (user)
    bool rename (const Entry& e, const juce::String& newName);
    bool remove (const Entry& e);
    bool importFile (const juce::File& f);
    bool exportCurrent (const juce::File& f);

    bool isFavorite (const Entry& e) const { return favorites.contains (e.key()); }
    void setFavorite (const Entry& e, bool fav);

    juce::String currentName() const { return current.name; }
    int currentIndex() const;
    const Entry& currentEntry() const noexcept { return current; }

    juce::ValueTree createPresetTree (const juce::String& name, const juce::String& category) const;
    bool applyPresetTree (const juce::ValueTree& tree);

private:
    void loadFavorites();
    void saveFavorites() const;
    void applyFactory (int index);

    juce::AudioProcessorValueTreeState& apvts;
    std::function<void (juce::ValueTree&)> saveExtra;
    std::function<void (const juce::ValueTree&)> loadExtra;
    juce::Array<Entry> list;
    juce::StringArray favorites;
    Entry current;
};

} // namespace tc
