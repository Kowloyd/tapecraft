// Visual identity: dark anthracite metal, brushed aluminium, matte black, walnut, cream labels,
// warm amber illumination, subtle green and petrol-blue accents.
#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

namespace tc::theme
{
const juce::Colour bgDark      { 0xff141516 };
const juce::Colour metalDark   { 0xff1d1e20 };
const juce::Colour metal       { 0xff2a2b2d };
const juce::Colour metalLight  { 0xff3a3b3e };
const juce::Colour edge        { 0xff4c4d50 };
const juce::Colour inset       { 0xff0d0d0e };
const juce::Colour cream       { 0xffeadfc4 };
const juce::Colour creamDim    { 0xffb8ad94 };
const juce::Colour amber       { 0xffffa53a };
const juce::Colour amberDim    { 0xff7a4a16 };
const juce::Colour amberGlow   { 0x66ff9a2e };
const juce::Colour petrol      { 0xff2f6f73 };
const juce::Colour green       { 0xff79a56f };
const juce::Colour red         { 0xffd2452e };
const juce::Colour woodDark    { 0xff2e140a };
const juce::Colour woodLight   { 0xff6b3418 };
const juce::Colour vuFace      { 0xfff3dfae };

inline juce::Font font (float size, bool bold = true)
{
    return juce::Font (juce::FontOptions (size, bold ? juce::Font::bold : juce::Font::plain)).withExtraKerningFactor (0.03f);
}
inline juce::Font condensed (float size, bool bold = true)
{
    return font (size, bold).withHorizontalScale (0.88f);
}
} // namespace tc::theme
