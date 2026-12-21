#include "PresetManager.h"
#include "Parameters.h"

namespace tc
{

static const char* kExt = ".tcpreset";

PresetManager::PresetManager (juce::AudioProcessorValueTreeState& state, std::function<void (juce::ValueTree&)> extraSave,
                              std::function<void (const juce::ValueTree&)> extraLoad)
    : apvts (state), saveExtra (std::move (extraSave)), loadExtra (std::move (extraLoad))
{
    loadFavorites();
    rescan();
    if (! list.isEmpty()) current = list.getReference (0);
}

juce::File PresetManager::userDirectory()
{
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
        .getChildFile ("TAPECRAFT").getChildFile ("Presets");
}

void PresetManager::rescan()
{
    list.clear();
    const auto& f = factoryPresets();
    for (int i = 0; i < (int) f.size(); ++i)
    {
        Entry e;
        e.name = f[(size_t) i].name;
        e.category = f[(size_t) i].category;
        e.factory = true;
        e.factoryIndex = i;
        list.add (e);
    }
    const auto dir = userDirectory();
    if (dir.isDirectory())
    {
        for (const auto& file : dir.findChildFiles (juce::File::findFiles, true, juce::String ("*") + kExt))
        {
            Entry e;
            e.name = file.getFileNameWithoutExtension();
            e.category = "User/" + (file.getParentDirectory() == dir ? juce::String ("Uncategorized") : file.getParentDirectory().getFileName());
            e.factory = false;
            e.file = file;
            list.add (e);
        }
    }
    sendChangeMessage();
}

juce::Array<PresetManager::Entry> PresetManager::filtered (const juce::String& search, const juce::String& category, bool favoritesOnly) const
{
    juce::Array<Entry> out;
    for (const auto& e : list)
    {
        if (favoritesOnly && ! isFavorite (e)) continue;
        if (category.isNotEmpty() && category != "All" && ! e.category.startsWith (category)) continue;
        if (search.isNotEmpty() && ! e.name.containsIgnoreCase (search) && ! e.category.containsIgnoreCase (search)) continue;
        out.add (e);
    }
    return out;
}

juce::StringArray PresetManager::categories() const
{
    juce::StringArray c;
    c.add ("All");
    for (const auto& e : list)
    {
        c.addIfNotAlreadyThere (e.category.upToFirstOccurrenceOf ("/", false, false));
        c.addIfNotAlreadyThere (e.category);
    }
    return c;
}

void PresetManager::applyFactory (int index)
{
    const auto& f = factoryPresets()[(size_t) index];
    // reset everything (except bypass/oversampling, which are session-level) to defaults
    for (int i = 0; i < kNumParams; ++i)
    {
        if (i == GLOBAL_BYPASS || i == OVERSAMPLING || i == LOW_LATENCY) continue;
        if (auto* p = apvts.getParameter (paramDef (i).id))
            p->setValueNotifyingHost (p->getDefaultValue());
    }
    for (const auto& kv : f.values)
        if (auto* p = apvts.getParameter (kv.first))
            p->setValueNotifyingHost (p->convertTo0to1 (kv.second));
}

bool PresetManager::load (const Entry& e)
{
    if (e.factory)
    {
        if (e.factoryIndex < 0 || e.factoryIndex >= (int) factoryPresets().size()) return false;
        applyFactory (e.factoryIndex);
    }
    else
    {
        auto xml = juce::XmlDocument::parse (e.file);
        if (xml == nullptr) return false;
        if (! applyPresetTree (juce::ValueTree::fromXml (*xml))) return false;
    }
    current = e;
    sendChangeMessage();
    return true;
}

bool PresetManager::loadIndex (int index)
{
    if (! juce::isPositiveAndBelow (index, list.size())) return false;
    return load (list.getReference (index));
}

int PresetManager::currentIndex() const
{
    for (int i = 0; i < list.size(); ++i)
        if (list.getReference (i).key() == current.key()) return i;
    return -1;
}

void PresetManager::next()     { if (! list.isEmpty()) loadIndex ((currentIndex() + 1) % list.size()); }
void PresetManager::previous() { if (! list.isEmpty()) loadIndex ((currentIndex() - 1 + list.size()) % list.size()); }

juce::ValueTree PresetManager::createPresetTree (const juce::String& name, const juce::String& category) const
{
    juce::ValueTree t ("TAPECRAFT_PRESET");
    t.setProperty ("name", name, nullptr);
    t.setProperty ("category", category, nullptr);
    t.setProperty ("version", 1, nullptr);
    t.appendChild (apvts.copyState(), nullptr);
    if (saveExtra) saveExtra (t);
    return t;
}

bool PresetManager::applyPresetTree (const juce::ValueTree& tree)
{
    if (! tree.hasType ("TAPECRAFT_PRESET")) return false;
    auto state = tree.getChildWithName (apvts.state.getType());
    if (! state.isValid()) return false;

    // keep session-level parameters
    const float bypass = apvts.getParameter ("global_bypass")->getValue();
    const float os = apvts.getParameter ("oversampling")->getValue();
    const float ll = apvts.getParameter ("low_latency")->getValue();
    apvts.replaceState (state.createCopy());
    apvts.getParameter ("global_bypass")->setValueNotifyingHost (bypass);
    apvts.getParameter ("oversampling")->setValueNotifyingHost (os);
    apvts.getParameter ("low_latency")->setValueNotifyingHost (ll);
    if (loadExtra) loadExtra (tree);
    return true;
}

bool PresetManager::save (const juce::String& name, const juce::String& category)
{
    const auto safeName = juce::File::createLegalFileName (name.trim());
    if (safeName.isEmpty()) return false;
    auto cat = juce::File::createLegalFileName (category.trim().isEmpty() ? juce::String ("Uncategorized") : category.trim());
    auto dir = userDirectory().getChildFile (cat);
    if (! dir.createDirectory()) return false;
    auto file = dir.getChildFile (safeName + kExt);
    auto xml = createPresetTree (safeName, cat).createXml();
    if (xml == nullptr || ! xml->writeTo (file)) return false;
    rescan();
    for (const auto& e : list)
        if (! e.factory && e.file == file) { current = e; break; }
    sendChangeMessage();
    return true;
}

bool PresetManager::rename (const Entry& e, const juce::String& newName)
{
    if (e.factory) return false;
    const auto safe = juce::File::createLegalFileName (newName.trim());
    if (safe.isEmpty()) return false;
    auto target = e.file.getSiblingFile (safe + kExt);
    if (target.exists() || ! e.file.moveFileTo (target)) return false;
    if (auto xml = juce::XmlDocument::parse (target))
    {
        xml->setAttribute ("name", safe);
        xml->writeTo (target);
    }
    const bool wasFav = isFavorite (e);
    rescan();
    for (const auto& n : list)
        if (! n.factory && n.file == target)
        {
            if (wasFav) { setFavorite (e, false); setFavorite (n, true); }
            if (current.key() == e.key()) current = n;
        }
    return true;
}

bool PresetManager::remove (const Entry& e)
{
    if (e.factory) return false;
    setFavorite (e, false);
    if (! e.file.deleteFile()) return false;
    rescan();
    return true;
}

bool PresetManager::importFile (const juce::File& f)
{
    auto xml = juce::XmlDocument::parse (f);
    if (xml == nullptr || ! xml->hasTagName ("TAPECRAFT_PRESET")) return false;
    auto cat = juce::File::createLegalFileName (xml->getStringAttribute ("category", "Imported"));
    if (cat.isEmpty() || cat.startsWith ("User")) cat = "Imported";
    auto dir = userDirectory().getChildFile (cat);
    dir.createDirectory();
    auto target = dir.getNonexistentChildFile (f.getFileNameWithoutExtension(), kExt, false);
    if (! xml->writeTo (target)) return false;
    rescan();
    return true;
}

bool PresetManager::exportCurrent (const juce::File& f)
{
    auto xml = createPresetTree (current.name, current.category).createXml();
    return xml != nullptr && xml->writeTo (f.withFileExtension (kExt));
}

void PresetManager::setFavorite (const Entry& e, bool fav)
{
    if (fav) favorites.addIfNotAlreadyThere (e.key());
    else favorites.removeString (e.key());
    saveFavorites();
    sendChangeMessage();
}

void PresetManager::loadFavorites()
{
    auto f = userDirectory().getParentDirectory().getChildFile ("favorites.txt");
    favorites.clear();
    if (f.existsAsFile()) favorites.addLines (f.loadFileAsString());
    favorites.removeEmptyStrings();
}

void PresetManager::saveFavorites() const
{
    auto f = userDirectory().getParentDirectory().getChildFile ("favorites.txt");
    f.getParentDirectory().createDirectory();
    f.replaceWithText (favorites.joinIntoString ("\n"));
}

} // namespace tc
