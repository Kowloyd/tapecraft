#pragma once
#include <juce_core/juce_core.h>
#include <vector>
#include <utility>

namespace tc
{

struct FactoryPreset
{
    const char* name;
    const char* category;   // e.g. "Classic/Vintage Tape"
    std::vector<std::pair<const char*, float>> values;   // param ID -> plain value (others = default)
};

const std::vector<FactoryPreset>& factoryPresets();

} // namespace tc
