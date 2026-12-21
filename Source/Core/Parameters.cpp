#include "Parameters.h"
#include <unordered_map>

namespace tc
{

#define TC_DEF_F(e, id, nm, sec, mn, mx, df, sk, un) ParamDef { e, id, nm, Section::sec, ParamDef::Float, (float) (mn), (float) (mx), (float) (df), (float) (sk), un, "" },
#define TC_DEF_I(e, id, nm, sec, mn, mx, df)         ParamDef { e, id, nm, Section::sec, ParamDef::Int, (float) (mn), (float) (mx), (float) (df), 1.f, "", "" },
#define TC_DEF_C(e, id, nm, sec, ch, df)             ParamDef { e, id, nm, Section::sec, ParamDef::Choice, 0.f, 0.f, (float) (df), 1.f, "", ch },
#define TC_DEF_B(e, id, nm, sec, df)                 ParamDef { e, id, nm, Section::sec, ParamDef::Bool, 0.f, 1.f, (df) ? 1.f : 0.f, 1.f, "", "" },

static const ParamDef kDefs[] = { TC_PARAM_LIST (TC_DEF_F, TC_DEF_I, TC_DEF_C, TC_DEF_B) };
static_assert (sizeof (kDefs) / sizeof (kDefs[0]) == (size_t) kNumParams, "Parameter table mismatch");

#undef TC_DEF_F
#undef TC_DEF_I
#undef TC_DEF_C
#undef TC_DEF_B

const char* sectionName (Section s)
{
    switch (s)
    {
        case Section::Global:       return "Global";
        case Section::Routing:      return "Routing";
        case Section::Mixer:        return "Engine Mixer";
        case Section::Sends:        return "Send Matrix";
        case Section::Classic:      return "Classic";
        case Section::Experimental: return "Experimental";
        case Section::Cinema:       return "Tape Cinema";
        case Section::CinemaLayers: return "Cinema Layers";
        case Section::Reverb:       return "Reverb";
        case Section::Delay:        return "Delay";
        case Section::Modulation:   return "Modulation";
        case Section::Spatial:      return "Spatial";
        case Section::Saturation:   return "Saturation";
        case Section::EQ:           return "Master EQ";
        case Section::Output:       return "Master Out";
        case Section::ModSources:   return "Mod Sources";
        case Section::ModMatrix:    return "Mod Matrix";
        case Section::Morph:        return "Morph";
        default:                    return "";
    }
}

const ParamDef& paramDef (int index)
{
    jassert (index >= 0 && index < kNumParams);
    return kDefs[juce::jlimit (0, (int) kNumParams - 1, index)];
}

int findParamIndex (const juce::String& id)
{
    static const auto map = []
    {
        std::unordered_map<std::string, int> m;
        for (int i = 0; i < kNumParams; ++i)
            m.emplace (kDefs[i].id, i);
        return m;
    }();

    auto it = map.find (id.toStdString());
    return it == map.end() ? -1 : it->second;
}

const std::vector<int>& modDestinations()
{
    static const std::vector<int> dests {
        -1, // None
        CL_DRIVE, CL_SAT, CL_BIAS, CL_HYST, CL_WOW, CL_FLUTTER, CL_HFROLL, CL_LFBUMP, CL_MIX,
        EX_GSIZE, EX_GDENS, EX_GPOS, EX_GSCAT, EX_PITCH, EX_FREEZE, EX_TEXTURE, EX_RANDOM, EX_FEEDBACK,
        EX_FBTIME, EX_FBFILT, EX_DAMAGE, EX_LFODEPTH, EX_SPSHIFT, EX_SPSMEAR, EX_SPMIX, EX_MIX,
        CI_SIZE, CI_SPACE, CI_TEXTURE, CI_EVOL, CI_DIFFUSE, CI_FIELD, CI_DEPTH, CI_MOD, CI_DAMP,
        CI_SPMOVE, CI_HARMMOV, CI_MIX,
        CL_LEVEL, CL_PAN, EX_LEVEL, EX_PAN, CI_LEVEL, CI_PAN,
        REV_MIX, REV_TIME, REV_DAMP, DLY_TIME, DLY_FB, DLY_TONE, DLY_MIX, MOD_RATE, MOD_DEPTH, MOD_MIX,
        SPC_WIDTH, SPC_MIX, SAT_DRIVE, SAT_TONE, EQ_TILT, EQ_LOWGAIN, EQ_HIGAIN, MASTER_VOL
    };
    return dests;
}

juce::StringArray choiceList (int index)
{
    const auto& d = paramDef (index);
    if (juce::String (d.choices) == "@DEST")
    {
        juce::StringArray s;
        for (int dst : modDestinations())
            s.add (dst < 0 ? juce::String ("None") : juce::String (paramDef (dst).name));
        return s;
    }
    return juce::StringArray::fromTokens (d.choices, "|", "");
}

bool isMorphable (int index)
{
    const auto s = paramDef (index).section;
    if (s == Section::Global || s == Section::Morph || s == Section::Output || s == Section::ModMatrix)
        return false;
    switch (index)
    {
        case CL_ON: case EX_ON: case CI_ON:
        case CL_MUTE: case EX_MUTE: case CI_MUTE:
        case CL_SOLO: case EX_SOLO: case CI_SOLO:
        case CL_TRANSPORT: case EX_TAPESTOP:
            return false;
        default:
            return true;
    }
}

bool isRandomizable (int index)
{
    if (! isMorphable (index))
        return false;
    const auto s = paramDef (index).section;
    if (s == Section::ModSources)
        return false;
    switch (index)
    {
        case CL_INPUT: case EX_INPUT: case CI_INPUT:
        case CL_OUTPUT: case EX_OUTPUT: case CI_OUTPUT:
        case CL_LEVEL: case EX_LEVEL: case CI_LEVEL:
        case CL_PLAYBACK: case MIX_UNITY:
        case CI_FREEZE: case CI_SPFREEZE: case EX_SPFREEZE: case EX_INFINITE:
        case SAT_OUT:
            return false;
        default:
            return true;
    }
}

float randomizeSafeMax (int index)
{
    // Normalized ceiling for feedback-type controls so Randomize never produces runaway states.
    switch (index)
    {
        case EX_FEEDBACK: case EX_GFB: case DLY_FB: case CI_SUSFB:
        case CI_L1_FB: case CI_L2_FB: case CI_L3_FB: case CI_L4_FB:
            return 0.75f;
        case EX_FREEZE: case REV_DECAY: case CI_DECAY:
            return 0.6f;
        case SAT_DRIVE:
            return 0.7f;
        case EQ_LOWGAIN: case EQ_LMGAIN: case EQ_HMGAIN: case EQ_HIGAIN:
            return 0.7f;
        default:
            return 1.0f;
    }
}

double divisionBeats (int divisionIndex)
{
    static const double beats[] = { 4.0, 2.0, 3.0, 4.0 / 3.0, 1.0, 1.5, 2.0 / 3.0, 0.5, 0.75, 1.0 / 3.0,
                                    0.25, 0.375, 1.0 / 6.0, 0.125 };
    return beats[juce::jlimit (0, 13, divisionIndex)];
}

juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    for (int i = 0; i < kNumParams; ++i)
    {
        const auto& d = kDefs[i];
        const juce::ParameterID pid { d.id, 1 };

        switch (d.type)
        {
            case ParamDef::Float:
            {
                juce::NormalisableRange<float> range (d.minValue, d.maxValue, 0.0f, d.skew);
                const float span = d.maxValue - d.minValue;
                const int decimals = span >= 100.f ? 0 : (span >= 10.f ? 1 : 2);
                const bool isLevel = juce::String (d.unit) == "dB" && d.minValue <= -59.f;
                auto toText = [decimals, isLevel] (float v, int)
                {
                    if (isLevel && v <= -59.9f) return juce::String ("-inf");
                    if (std::abs (v) >= 1000.f && decimals == 0) return juce::String (v / 1000.f, 2) + "k";
                    return juce::String (v, decimals);
                };
                layout.add (std::make_unique<juce::AudioParameterFloat> (
                    pid, d.name, range, d.defaultValue,
                    juce::AudioParameterFloatAttributes().withLabel (d.unit).withStringFromValueFunction (toText)));
                break;
            }
            case ParamDef::Int:
                layout.add (std::make_unique<juce::AudioParameterInt> (
                    pid, d.name, (int) d.minValue, (int) d.maxValue, (int) d.defaultValue));
                break;
            case ParamDef::Choice:
                layout.add (std::make_unique<juce::AudioParameterChoice> (
                    pid, d.name, choiceList (i), (int) d.defaultValue));
                break;
            case ParamDef::Bool:
                layout.add (std::make_unique<juce::AudioParameterBool> (
                    pid, d.name, d.defaultValue > 0.5f));
                break;
        }
    }
    return layout;
}

const EngineParamSet& engineParams (int engine)
{
    static const EngineParamSet sets[kNumEngines] = {
        { CL_ON, CL_INPUT, CL_MIX, CL_LEVEL, CL_PAN, CL_WIDTH, CL_MUTE, CL_SOLO,
          CL_SND_REV, CL_SND_DLY, CL_SND_MOD, CL_SND_SPC, CL_SND_MASTER, CL_SND_PRE, CL_SND_ON },
        { EX_ON, EX_INPUT, EX_MIX, EX_LEVEL, EX_PAN, EX_WIDTH, EX_MUTE, EX_SOLO,
          EX_SND_REV, EX_SND_DLY, EX_SND_MOD, EX_SND_SPC, EX_SND_MASTER, EX_SND_PRE, EX_SND_ON },
        { CI_ON, CI_INPUT, CI_MIX, CI_LEVEL, CI_PAN, CI_WIDTH, CI_MUTE, CI_SOLO,
          CI_SND_REV, CI_SND_DLY, CI_SND_MOD, CI_SND_SPC, CI_SND_MASTER, CI_SND_PRE, CI_SND_ON }
    };
    return sets[juce::jlimit (0, kNumEngines - 1, engine)];
}

} // namespace tc
