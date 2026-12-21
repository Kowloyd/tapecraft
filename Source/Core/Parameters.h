// TAPECRAFT — Multi-Engine Tape Processor
// Parameters.h — single source of truth for every automatable parameter.
//
// The X-macro TC_PARAM_LIST generates:
//   * the ParamIndex enum used by the DSP (fast array access, no string lookups on the audio thread)
//   * the ParamDef table (ID, name, section, range, default, unit, choices)
//   * the APVTS ParameterLayout
// Parameter IDs are STABLE. Never rename an ID after release — add new ones instead.
#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <array>
#include <vector>

namespace tc
{

enum class Section : int
{
    Global, Routing, Mixer, Sends,
    Classic, Experimental, Cinema, CinemaLayers,
    Reverb, Delay, Modulation, Spatial, Saturation, EQ,
    Output, ModSources, ModMatrix, Morph,
    NumSections
};

const char* sectionName (Section s);

// Note divisions shared by every tempo-synced parameter (index -> beats in divisionBeats()).
#define TC_DIVS "1/1|1/2|1/2D|1/2T|1/4|1/4D|1/4T|1/8|1/8D|1/8T|1/16|1/16D|1/16T|1/32"
#define TC_LFO_SHAPES "Sine|Triangle|Saw|Square|Random|Sample & Hold|Chaos"
#define TC_MOD_SOURCES "LFO 1|LFO 2|Random|Sample & Hold|Envelope Follower|Input Follower|Tempo Ramp|MIDI CC"

// F(enum, id, name, section, min, max, default, skew, unit)
// I(enum, id, name, section, min, max, default)
// C(enum, id, name, section, "a|b|c", defaultIndex)      ("@DEST" = modulation destination list)
// B(enum, id, name, section, default)

#define TC_STRIP(F, I, C, B, P, pfx, nm) \
    F(P##_LEVEL,      pfx "_level",       nm " Level",            Mixer, -60.f, 6.f, 0.f, 2.5f, "dB") \
    F(P##_PAN,        pfx "_pan",         nm " Pan",              Mixer, -1.f, 1.f, 0.f, 1.f, "") \
    F(P##_WIDTH,      pfx "_width",       nm " Width",            Mixer, 0.f, 200.f, 100.f, 1.f, "%") \
    B(P##_MUTE,       pfx "_mute",        nm " Mute",             Mixer, false) \
    B(P##_SOLO,       pfx "_solo",        nm " Solo",             Mixer, false) \
    F(P##_SND_REV,    pfx "_send_rev",    nm " Send Reverb",      Sends, 0.f, 1.f, 0.f, 1.f, "") \
    F(P##_SND_DLY,    pfx "_send_dly",    nm " Send Delay",       Sends, 0.f, 1.f, 0.f, 1.f, "") \
    F(P##_SND_MOD,    pfx "_send_mod",    nm " Send Modulation",  Sends, 0.f, 1.f, 0.f, 1.f, "") \
    F(P##_SND_SPC,    pfx "_send_spc",    nm " Send Spatial",     Sends, 0.f, 1.f, 0.f, 1.f, "") \
    F(P##_SND_MASTER, pfx "_send_master", nm " Send Master",      Sends, 0.f, 1.f, 1.f, 1.f, "") \
    B(P##_SND_PRE,    pfx "_send_pre",    nm " Sends Pre-Fader",  Sends, false) \
    B(P##_SND_ON,     pfx "_send_on",     nm " Sends On",         Sends, true)

#define TC_LAYER(F, I, C, B, n, defOn, defTime, defPitch) \
    B(CI_L##n##_ON,     "ci_l" #n "_on",       "Layer " #n " On",       CinemaLayers, defOn) \
    F(CI_L##n##_LEVEL,  "ci_l" #n "_level",    "Layer " #n " Level",    CinemaLayers, 0.f, 1.f, 0.7f, 1.f, "") \
    F(CI_L##n##_PAN,    "ci_l" #n "_pan",      "Layer " #n " Pan",      CinemaLayers, -1.f, 1.f, 0.f, 1.f, "") \
    F(CI_L##n##_WIDTH,  "ci_l" #n "_width",    "Layer " #n " Width",    CinemaLayers, 0.f, 1.f, 0.8f, 1.f, "") \
    F(CI_L##n##_TIME,   "ci_l" #n "_time",     "Layer " #n " Time",     CinemaLayers, 0.f, 2000.f, defTime, 0.5f, "ms") \
    F(CI_L##n##_PITCH,  "ci_l" #n "_pitch",    "Layer " #n " Pitch",    CinemaLayers, -24.f, 24.f, defPitch, 1.f, "st") \
    F(CI_L##n##_DENS,   "ci_l" #n "_density",  "Layer " #n " Density",  CinemaLayers, 0.f, 1.f, 0.5f, 1.f, "") \
    F(CI_L##n##_FB,     "ci_l" #n "_feedback", "Layer " #n " Feedback", CinemaLayers, 0.f, 0.9f, 0.3f, 1.f, "") \
    F(CI_L##n##_FILT,   "ci_l" #n "_filter",   "Layer " #n " Filter",   CinemaLayers, -1.f, 1.f, 0.f, 1.f, "")

#define TC_MODSLOT(F, I, C, B, n) \
    B(MM##n##_ON,  "mm" #n "_on",       "Mod " #n " On",       ModMatrix, false) \
    C(MM##n##_SRC, "mm" #n "_source",   "Mod " #n " Source",   ModMatrix, TC_MOD_SOURCES, 0) \
    C(MM##n##_DST, "mm" #n "_dest",     "Mod " #n " Dest",     ModMatrix, "@DEST", 0) \
    F(MM##n##_AMT, "mm" #n "_amount",   "Mod " #n " Amount",   ModMatrix, -1.f, 1.f, 0.f, 1.f, "") \
    C(MM##n##_POL, "mm" #n "_polarity", "Mod " #n " Polarity", ModMatrix, "Bipolar|Unipolar", 0) \
    I(MM##n##_CC,  "mm" #n "_cc",       "Mod " #n " MIDI CC",  ModMatrix, 0, 127, 1)

#define TC_PARAM_LIST(F, I, C, B) \
    /* ---------------- Global / Routing ---------------- */ \
    C(OVERSAMPLING,  "oversampling",    "Oversampling",     Global, "Off|2x|4x|8x", 1) \
    B(LOW_LATENCY,   "low_latency",     "Low Latency Mode", Global, false) \
    C(ROUTING_MODE,  "routing_mode",    "Routing Mode",     Routing, "Parallel|Serial|Hybrid", 0) \
    C(SERIAL_ORDER,  "serial_order",    "Serial Order",     Routing, "CLA>EXP>CIN|CLA>CIN>EXP|EXP>CLA>CIN|EXP>CIN>CLA|CIN>CLA>EXP|CIN>EXP>CLA", 0) \
    C(HYBRID_TOPO,   "hybrid_topology", "Hybrid Topology",  Routing, "CLA > EXP+CIN|EXP > CLA+CIN|CIN > CLA+EXP|CLA+EXP > CIN|CLA+CIN > EXP|EXP+CIN > CLA", 0) \
    B(MIX_UNITY,     "mix_unity",       "Unity Sum",        Mixer, true) \
    /* ---------------- Morph ---------------- */ \
    B(MORPH_ON,      "morph_on",        "Morph Active",     Morph, false) \
    F(MORPH_AMOUNT,  "morph_amount",    "Morph A-B",        Morph, 0.f, 1.f, 0.f, 1.f, "") \
    /* ---------------- Output ---------------- */ \
    F(MASTER_VOL,    "master_volume",   "Master Volume",    Output, -24.f, 12.f, 0.f, 1.f, "dB") \
    B(LIMITER_ON,    "limiter_on",      "Limiter",          Output, true) \
    F(LIMITER_CEIL,  "limiter_ceiling", "Limiter Ceiling",  Output, -12.f, 0.f, -0.3f, 1.f, "dB") \
    F(LIMITER_REL,   "limiter_release", "Limiter Release",  Output, 10.f, 1000.f, 120.f, 0.4f, "ms") \
    B(MONO_MON,      "mono_monitor",    "Mono Monitor",     Output, false) \
    B(GLOBAL_BYPASS, "global_bypass",   "Global Bypass",    Output, false) \
    /* ---------------- ENGINE 1 — CLASSIC ---------------- */ \
    B(CL_ON,         "cl_on",           "Classic On",       Classic, true) \
    C(CL_MACHINE,    "cl_machine",      "Machine",          Classic, "Studer A800|Studer A80|Ampex ATR-102|Otari MTR-90|Revox B77", 0) \
    C(CL_TAPE,       "cl_tape",         "Tape Formulation", Classic, "456 Type|911 Type|900 Type|GP9 Type|Vintage Ferric", 0) \
    C(CL_SPEED,      "cl_speed",        "Tape Speed",       Classic, "7.5 IPS|15 IPS|30 IPS", 1) \
    C(CL_TAPEWIDTH,  "cl_tape_width",   "Tape Width",       Classic, "1/4 in|1/2 in|1 in|2 in", 1) \
    C(CL_TRACK,      "cl_track",        "Track Format",     Classic, "Full Track|2-Track|4-Track|8-Track|16-Track|24-Track", 1) \
    C(CL_EQSTD,      "cl_eq",           "Equalization",     Classic, "NAB|IEC (CCIR)", 0) \
    C(CL_ALIGN,      "cl_alignment",    "Alignment",        Classic, "185 nWb/m|250 nWb/m|320 nWb/m|355 nWb/m", 1) \
    F(CL_INPUT,      "cl_input",        "Classic Input",    Classic, -12.f, 12.f, 0.f, 1.f, "dB") \
    F(CL_DRIVE,      "cl_drive",        "Drive",            Classic, 0.f, 10.f, 3.f, 1.f, "") \
    F(CL_RECORD,     "cl_record",       "Record Level",     Classic, -12.f, 12.f, 0.f, 1.f, "dB") \
    F(CL_PLAYBACK,   "cl_playback",     "Playback Level",   Classic, -12.f, 12.f, 0.f, 1.f, "dB") \
    F(CL_BIAS,       "cl_bias",         "Bias",             Classic, -5.f, 5.f, 0.f, 1.f, "") \
    F(CL_SAT,        "cl_saturation",   "Saturation",       Classic, 0.f, 10.f, 4.f, 1.f, "") \
    F(CL_HYST,       "cl_hysteresis",   "Hysteresis",       Classic, 0.f, 10.f, 5.f, 1.f, "") \
    F(CL_COMP,       "cl_compression",  "Tape Compression", Classic, 0.f, 10.f, 3.f, 1.f, "") \
    F(CL_HEADROOM,   "cl_headroom",     "Headroom",         Classic, -6.f, 6.f, 0.f, 1.f, "dB") \
    F(CL_AGE,        "cl_age",          "Tape Age",         Classic, 0.f, 10.f, 1.f, 1.f, "") \
    F(CL_NOISE,      "cl_noise",        "Tape Noise",       Classic, 0.f, 10.f, 1.f, 1.f, "") \
    F(CL_HUM,        "cl_hum",          "Hum",              Classic, 0.f, 10.f, 0.f, 1.f, "") \
    C(CL_HUMFREQ,    "cl_hum_freq",     "Hum Frequency",    Classic, "50 Hz|60 Hz", 0) \
    F(CL_WOW,        "cl_wow",          "Wow",              Classic, 0.f, 10.f, 1.f, 1.f, "") \
    F(CL_FLUTTER,    "cl_flutter",      "Flutter",          Classic, 0.f, 10.f, 1.f, 1.f, "") \
    F(CL_INSTAB,     "cl_instability",  "Speed Instability",Classic, 0.f, 10.f, 0.5f, 1.f, "") \
    F(CL_CROSSTALK,  "cl_crosstalk",    "Crosstalk",        Classic, 0.f, 10.f, 2.f, 1.f, "") \
    F(CL_HFROLL,     "cl_hf_roll",      "HF Roll-off",      Classic, 0.f, 10.f, 2.f, 1.f, "") \
    F(CL_LFBUMP,     "cl_lf_bump",      "LF Head Bump",     Classic, 0.f, 10.f, 5.f, 1.f, "") \
    F(CL_PRINT,      "cl_print_through","Print-Through",    Classic, 0.f, 10.f, 0.f, 1.f, "") \
    F(CL_DROPOUTS,   "cl_dropouts",     "Dropouts",         Classic, 0.f, 10.f, 0.f, 1.f, "") \
    B(CL_TRANSPORT,  "cl_transport",    "Transport Run",    Classic, true) \
    F(CL_STOPTIME,   "cl_stop_time",    "Stop/Start Time",  Classic, 0.1f, 4.f, 1.f, 0.5f, "s") \
    F(CL_OUTPUT,     "cl_output",       "Classic Output",   Classic, -12.f, 12.f, 0.f, 1.f, "dB") \
    F(CL_MIX,        "cl_mix",          "Classic Dry/Wet",  Classic, 0.f, 100.f, 100.f, 1.f, "%") \
    /* ---------------- ENGINE 2 — EXPERIMENTAL ---------------- */ \
    B(EX_ON,         "ex_on",           "Experimental On",  Experimental, true) \
    C(EX_MODE,       "ex_mode",         "Exp Mode",         Experimental, "Granular|Glitch|Degrade|Feedback", 0) \
    F(EX_INPUT,      "ex_input",        "Exp Input",        Experimental, -12.f, 12.f, 0.f, 1.f, "dB") \
    F(EX_OUTPUT,     "ex_output",       "Exp Output",       Experimental, -12.f, 12.f, 0.f, 1.f, "dB") \
    F(EX_MIX,        "ex_mix",          "Exp Dry/Wet",      Experimental, 0.f, 100.f, 50.f, 1.f, "%") \
    F(EX_GSIZE,      "ex_grain_size",   "Grain Size",       Experimental, 10.f, 1000.f, 120.f, 0.4f, "ms") \
    F(EX_GDENS,      "ex_grain_density","Grain Density",    Experimental, 0.f, 1.f, 0.72f, 1.f, "") \
    F(EX_GPOS,       "ex_grain_position","Grain Position",  Experimental, 0.f, 1.f, 0.2f, 1.f, "") \
    F(EX_GSCAT,      "ex_grain_scatter","Grain Scatter",    Experimental, 0.f, 1.f, 0.58f, 1.f, "") \
    F(EX_PITCH,      "ex_pitch",        "Grain Pitch",      Experimental, -12.f, 12.f, 0.f, 1.f, "st") \
    F(EX_PRAND,      "ex_pitch_random", "Pitch Random",     Experimental, 0.f, 1.f, 0.f, 1.f, "") \
    B(EX_REVERSE,    "ex_reverse",      "Reverse",          Experimental, false) \
    F(EX_TEXTURE,    "ex_texture",      "Texture",          Experimental, 0.f, 1.f, 0.4f, 1.f, "") \
    F(EX_RANDOM,     "ex_random",       "Random",           Experimental, 0.f, 1.f, 0.3f, 1.f, "") \
    F(EX_GSPREAD,    "ex_grain_spread", "Stereo Grain Spread", Experimental, 0.f, 1.f, 0.5f, 1.f, "") \
    F(EX_FREEZE,     "ex_freeze",       "Freeze",           Experimental, 0.f, 1.f, 0.f, 1.f, "") \
    C(EX_GENV,       "ex_grain_env",    "Grain Envelope",   Experimental, "Hann|Tukey|Triangle|Expo Decay", 0) \
    F(EX_GXFADE,     "ex_grain_xfade",  "Grain Crossfade",  Experimental, 0.f, 1.f, 0.5f, 1.f, "") \
    F(EX_GFB,        "ex_grain_feedback","Grain Feedback",  Experimental, 0.f, 0.95f, 0.f, 1.f, "") \
    B(EX_GSYNC,      "ex_grain_sync",   "Grain Tempo Sync", Experimental, false) \
    C(EX_GDIV,       "ex_grain_div",    "Grain Division",   Experimental, TC_DIVS, 10) \
    I(EX_GLREPEATS,  "ex_glitch_repeats","Glitch Repeats",  Experimental, 1, 16, 4) \
    C(EX_GLDIV,      "ex_glitch_div",   "Glitch Division",  Experimental, TC_DIVS, 10) \
    F(EX_FEEDBACK,   "ex_feedback",     "Magnetic Feedback",Experimental, 0.f, 1.f, 0.3f, 1.f, "") \
    F(EX_FBTIME,     "ex_fb_time",      "Feedback Delay",   Experimental, 1.f, 2000.f, 250.f, 0.4f, "ms") \
    F(EX_FBTONE,     "ex_fb_tone",      "Feedback Tone",    Experimental, -1.f, 1.f, 0.f, 1.f, "") \
    F(EX_FBSAT,      "ex_fb_saturation","Feedback Saturation", Experimental, 0.f, 1.f, 0.3f, 1.f, "") \
    F(EX_FBFILT,     "ex_fb_filter",    "Feedback Filter",  Experimental, 100.f, 8000.f, 1200.f, 0.3f, "Hz") \
    F(EX_FBMOD,      "ex_fb_mod",       "Feedback Modulation", Experimental, 0.f, 1.f, 0.2f, 1.f, "") \
    F(EX_FBDIFF,     "ex_fb_diffusion", "Feedback Diffusion", Experimental, 0.f, 1.f, 0.3f, 1.f, "") \
    F(EX_AGE,        "ex_age",          "Exp Tape Age",     Experimental, 0.f, 1.f, 0.2f, 1.f, "") \
    F(EX_OXID,       "ex_oxidation",    "Oxidation",        Experimental, 0.f, 1.f, 0.1f, 1.f, "") \
    F(EX_DROPS,      "ex_dropouts",     "Exp Dropouts",     Experimental, 0.f, 1.f, 0.1f, 1.f, "") \
    B(EX_DROPSYNC,   "ex_dropout_sync", "Tempo-Sync Dropouts", Experimental, false) \
    F(EX_DAMAGE,     "ex_damage",       "Tape Damage",      Experimental, 0.f, 1.f, 0.f, 1.f, "") \
    F(EX_FDECAY,     "ex_freq_decay",   "Frequency Decay",  Experimental, 0.f, 1.f, 0.2f, 1.f, "") \
    F(EX_DYNINST,    "ex_dyn_instability","Dynamic Instability", Experimental, 0.f, 1.f, 0.1f, 1.f, "") \
    F(EX_NOISE,      "ex_noise",        "Noise Artifacts",  Experimental, 0.f, 1.f, 0.1f, 1.f, "") \
    F(EX_WOW,        "ex_wow",          "Wow Depth",        Experimental, 0.f, 1.f, 0.2f, 1.f, "") \
    F(EX_FLUTTER,    "ex_flutter",      "Flutter Depth",    Experimental, 0.f, 1.f, 0.1f, 1.f, "") \
    F(EX_DRIFT,      "ex_drift",        "Speed Drift",      Experimental, 0.f, 1.f, 0.1f, 1.f, "") \
    F(EX_RSPEED,     "ex_random_speed", "Random Speed",     Experimental, 0.f, 1.f, 0.f, 1.f, "") \
    F(EX_OSC,        "ex_oscillation",  "Tape Oscillation", Experimental, 0.f, 1.f, 0.f, 1.f, "") \
    F(EX_MRES,       "ex_mech_resonance","Mechanical Resonance", Experimental, 0.f, 1.f, 0.f, 1.f, "") \
    F(EX_PINST,      "ex_pitch_instability","Pitch Instability", Experimental, 0.f, 2.f, 1.f, 1.f, "x") \
    F(EX_IRREG,      "ex_irregularity", "Irregularity",     Experimental, 0.f, 1.f, 0.2f, 1.f, "") \
    C(EX_LFOSHAPE,   "ex_lfo_shape",    "Exp LFO Shape",    Experimental, "Sine|Triangle|Square|Random|Sample & Hold|Chaos", 0) \
    F(EX_LFORATE,    "ex_lfo_rate",     "Exp LFO Rate",     Experimental, 0.01f, 20.f, 0.5f, 0.3f, "Hz") \
    F(EX_LFODEPTH,   "ex_lfo_depth",    "Exp LFO Depth",    Experimental, 0.f, 1.f, 0.f, 1.f, "") \
    B(EX_LFOSYNC,    "ex_lfo_sync",     "Exp LFO Sync",     Experimental, false) \
    C(EX_LFODIV,     "ex_lfo_div",      "Exp LFO Division", Experimental, TC_DIVS, 4) \
    B(EX_LOOP_ON,    "ex_loop_on",      "Tape Loop",        Experimental, false) \
    F(EX_LOOPLEN,    "ex_loop_length",  "Loop Length",      Experimental, 20.f, 4000.f, 500.f, 0.4f, "ms") \
    B(EX_LOOPSYNC,   "ex_loop_sync",    "Loop Sync",        Experimental, false) \
    C(EX_LOOPDIV,    "ex_loop_div",     "Loop Division",    Experimental, TC_DIVS, 4) \
    F(EX_LOOPPOS,    "ex_loop_position","Loop Position",    Experimental, 0.f, 1.f, 0.f, 1.f, "") \
    C(EX_LOOPSPEED,  "ex_loop_speed",   "Loop Speed",       Experimental, "Half Speed|Normal|Double Speed", 1) \
    B(EX_LOOPREV,    "ex_loop_reverse", "Reverse Loop",     Experimental, false) \
    F(EX_LOOPXF,     "ex_loop_xfade",   "Loop Crossfade",   Experimental, 1.f, 100.f, 10.f, 0.5f, "ms") \
    B(EX_INFINITE,   "ex_infinite",     "Infinite Tape",    Experimental, false) \
    B(EX_TAPESTOP,   "ex_tape_stop",    "Exp Tape Stop",    Experimental, false) \
    F(EX_STOPTIME,   "ex_stop_time",    "Exp Stop/Start Time", Experimental, 0.05f, 4.f, 0.8f, 0.5f, "s") \
    F(EX_SPMIX,      "ex_spec_mix",     "Spectral Mix",     Experimental, 0.f, 1.f, 0.f, 1.f, "") \
    B(EX_SPFREEZE,   "ex_spec_freeze",  "Spectral Freeze",  Experimental, false) \
    F(EX_SPSMEAR,    "ex_spec_smear",   "Spectral Smear",   Experimental, 0.f, 1.f, 0.f, 1.f, "") \
    F(EX_SPSHIFT,    "ex_spec_shift",   "Frequency Shift",  Experimental, -1000.f, 1000.f, 0.f, 1.f, "Hz") \
    F(EX_SPBLUR,     "ex_spec_blur",    "Spectral Blur",    Experimental, 0.f, 1.f, 0.f, 1.f, "") \
    F(EX_SPSTRETCH,  "ex_spec_stretch", "Exp Harmonic Stretch", Experimental, 0.5f, 2.f, 1.f, 1.f, "x") \
    F(EX_SPDECAY,    "ex_spec_decay",   "Spectral Decay",   Experimental, 0.f, 1.f, 0.f, 1.f, "") \
    F(EX_SPRES,      "ex_spec_resonance","Spectral Resonance", Experimental, 0.f, 1.f, 0.f, 1.f, "") \
    F(EX_SPRAND,     "ex_spec_random",  "Spectral Randomization", Experimental, 0.f, 1.f, 0.f, 1.f, "") \
    /* ---------------- ENGINE 3 — TAPE CINEMA ---------------- */ \
    B(CI_ON,         "ci_on",           "Cinema On",        Cinema, true) \
    C(CI_MODE,       "ci_mode",         "Cinema Mode",      Cinema, "Atmosphere|Infinite|Evolve|Spectral", 0) \
    F(CI_INPUT,      "ci_input",        "Cinema Input",     Cinema, -12.f, 12.f, 0.f, 1.f, "dB") \
    F(CI_OUTPUT,     "ci_output",       "Cinema Output",    Cinema, -12.f, 12.f, 0.f, 1.f, "dB") \
    F(CI_MIX,        "ci_mix",          "Cinema Dry/Wet",   Cinema, 0.f, 100.f, 40.f, 1.f, "%") \
    F(CI_SIZE,       "ci_size",         "Size",             Cinema, 0.f, 100.f, 78.f, 1.f, "%") \
    F(CI_SPACE,      "ci_space",        "Space",            Cinema, 0.f, 1.f, 0.6f, 1.f, "") \
    F(CI_DECAY,      "ci_decay",        "Cinema Decay",     Cinema, 0.3f, 60.f, 6.f, 0.3f, "s") \
    F(CI_PREDELAY,   "ci_predelay",     "Cinema Pre-delay", Cinema, 0.f, 500.f, 30.f, 0.5f, "ms") \
    F(CI_DAMP,       "ci_damping",      "Cinema Damping",   Cinema, 0.f, 1.f, 0.4f, 1.f, "") \
    F(CI_DENSITY,    "ci_density",      "Cinema Density",   Cinema, 0.f, 1.f, 0.7f, 1.f, "") \
    F(CI_DIFFUSE,    "ci_diffuse",      "Diffuse",          Cinema, 0.f, 1.f, 0.7f, 1.f, "") \
    F(CI_EARLY,      "ci_early",        "Early Reflections",Cinema, 0.f, 1.f, 0.3f, 1.f, "") \
    F(CI_LATE,       "ci_late",         "Late Reflections", Cinema, 0.f, 1.f, 1.f, 1.f, "") \
    F(CI_MOD,        "ci_mod",          "Cinema Modulation",Cinema, 0.f, 1.f, 0.3f, 1.f, "") \
    F(CI_FIELD,      "ci_field",        "Stereo Field",     Cinema, 0.f, 1.f, 0.8f, 1.f, "") \
    F(CI_DEPTH,      "ci_depth",        "Depth",            Cinema, 0.f, 1.f, 0.5f, 1.f, "") \
    F(CI_TEXTURE,    "ci_texture",      "Cinema Texture",   Cinema, 0.f, 1.f, 0.5f, 1.f, "") \
    B(CI_FREEZE,     "ci_freeze",       "Cinema Freeze",    Cinema, false) \
    F(CI_SUSTAIN,    "ci_sustain",      "Infinite Sustain", Cinema, 0.f, 1.f, 0.7f, 1.f, "") \
    F(CI_SUSFB,      "ci_sustain_fb",   "Sustain Feedback", Cinema, 0.f, 1.f, 0.85f, 1.f, "") \
    F(CI_SUSDECAY,   "ci_sustain_decay","Sustain Spectral Decay", Cinema, 0.f, 1.f, 0.3f, 1.f, "") \
    F(CI_HARMMOV,    "ci_harmonic_move","Harmonic Movement",Cinema, 0.f, 1.f, 0.2f, 1.f, "") \
    F(CI_SPMIX,      "ci_spec_mix",     "Spectral Atmosphere", Cinema, 0.f, 1.f, 0.8f, 1.f, "") \
    B(CI_SPFREEZE,   "ci_spec_freeze",  "Cinema Spectral Freeze", Cinema, false) \
    F(CI_SPEVOL,     "ci_spec_evolution","Spectral Evolution", Cinema, 0.f, 1.f, 0.3f, 1.f, "") \
    F(CI_SPDIFF,     "ci_spec_diffusion","Spectral Diffusion", Cinema, 0.f, 1.f, 0.3f, 1.f, "") \
    F(CI_SPSTRETCH,  "ci_spec_stretch", "Cinema Harmonic Stretch", Cinema, 0.5f, 2.f, 1.f, 1.f, "x") \
    F(CI_SPMOVE,     "ci_spec_movement","Frequency Movement", Cinema, 0.f, 1.f, 0.1f, 1.f, "") \
    F(CI_SPDENS,     "ci_spec_density", "Spectral Density", Cinema, 0.f, 1.f, 1.f, 1.f, "") \
    F(CI_SPMORPH,    "ci_spec_morph",   "Texture Morph",    Cinema, 0.f, 1.f, 1.f, 1.f, "") \
    F(CI_EVOL,       "ci_evolution",    "Evolution",        Cinema, 0.f, 1.f, 0.4f, 1.f, "") \
    F(CI_EVRATE,     "ci_evolve_rate",  "Evolution Rate",   Cinema, 0.005f, 2.f, 0.1f, 0.3f, "Hz") \
    F(CI_MOTION,     "ci_motion",       "Movement",         Cinema, 0.f, 1.f, 0.42f, 1.f, "") \
    F(CI_EVRAND,     "ci_evolve_random","Evolution Randomness", Cinema, 0.f, 1.f, 0.3f, 1.f, "") \
    C(CI_EVSHAPE,    "ci_evolve_shape", "Evolution Shape",  Cinema, "Sine|Triangle|Random Smooth|Chaos", 2) \
    F(CI_EVENV,      "ci_evolve_env",   "Evolution Envelope", Cinema, 0.f, 1.f, 0.2f, 1.f, "") \
    B(CI_EVSYNC,     "ci_evolve_sync",  "Evolution Tempo Sync", Cinema, false) \
    C(CI_EVDIV,      "ci_evolve_div",   "Evolution Sync Length", Cinema, "1 Bar|2 Bars|4 Bars|8 Bars|16 Bars|32 Bars", 2) \
    F(CI_EVDUR,      "ci_evolve_duration","Evolution Duration", Cinema, 0.f, 120.f, 8.f, 0.5f, "s") \
    F(CI_EVMORPH,    "ci_evolve_morph", "Evolution Morphing", Cinema, 0.f, 1.f, 0.3f, 1.f, "") \
    TC_LAYER(F, I, C, B, 1, true,  0.f,    0.f) \
    TC_LAYER(F, I, C, B, 2, true,  180.f,  12.f) \
    TC_LAYER(F, I, C, B, 3, false, 420.f, -12.f) \
    TC_LAYER(F, I, C, B, 4, false, 800.f,  7.f) \
    /* ---------------- Mixer strips & sends ---------------- */ \
    TC_STRIP(F, I, C, B, CL, "cl", "Classic") \
    TC_STRIP(F, I, C, B, EX, "ex", "Experimental") \
    TC_STRIP(F, I, C, B, CI, "ci", "Cinema") \
    /* ---------------- MASTER — Reverb ---------------- */ \
    B(REV_ON,        "rev_on",          "Reverb On",        Reverb, true) \
    C(REV_MODE,      "rev_mode",        "Reverb Mode",      Reverb, "Vintage Plate|Studio Room|Large Hall|Dark Hall|Shimmer|Infinite Reverb|Cinematic Space", 0) \
    F(REV_TIME,      "rev_time",        "Reverb Time",      Reverb, 0.f, 10.f, 5.f, 1.f, "") \
    F(REV_PREDELAY,  "rev_predelay",    "Reverb Pre-delay", Reverb, 0.f, 250.f, 15.f, 0.5f, "ms") \
    F(REV_DECAY,     "rev_decay",       "Reverb Decay",     Reverb, 0.2f, 20.f, 2.5f, 0.4f, "s") \
    F(REV_DAMP,      "rev_damping",     "Reverb Damping",   Reverb, 0.f, 1.f, 0.4f, 1.f, "") \
    F(REV_DENSITY,   "rev_density",     "Reverb Density",   Reverb, 0.f, 1.f, 0.7f, 1.f, "") \
    F(REV_DIFF,      "rev_diffusion",   "Reverb Diffusion", Reverb, 0.f, 1.f, 0.7f, 1.f, "") \
    F(REV_MOD,       "rev_mod",         "Reverb Modulation",Reverb, 0.f, 1.f, 0.3f, 1.f, "") \
    F(REV_WIDTH,     "rev_width",       "Reverb Width",     Reverb, 0.f, 1.5f, 1.f, 1.f, "") \
    F(REV_MIX,       "rev_mix",         "Reverb Return",    Reverb, 0.f, 10.f, 7.f, 1.f, "") \
    /* ---------------- MASTER — Delay ---------------- */ \
    B(DLY_ON,        "dly_on",          "Delay On",         Delay, true) \
    C(DLY_MODE,      "dly_mode",        "Delay Mode",       Delay, "Tape Echo|Analog Delay|Digital Delay|Ping Pong|Stereo Delay|Multi-Tap|Diffusion Delay", 0) \
    F(DLY_TIME,      "dly_time",        "Delay Time",       Delay, 1.f, 2000.f, 375.f, 0.4f, "ms") \
    B(DLY_SYNC,      "dly_sync",        "Delay Tempo Sync", Delay, false) \
    C(DLY_DIV,       "dly_div",         "Delay Division",   Delay, TC_DIVS, 8) \
    F(DLY_FB,        "dly_feedback",    "Delay Feedback",   Delay, 0.f, 1.f, 0.35f, 1.f, "") \
    F(DLY_TONE,      "dly_tone",        "Delay Tone",       Delay, -1.f, 1.f, 0.f, 1.f, "") \
    F(DLY_LOWCUT,    "dly_lowcut",      "Delay Low Cut",    Delay, 20.f, 2000.f, 120.f, 0.4f, "Hz") \
    F(DLY_HICUT,     "dly_hicut",       "Delay High Cut",   Delay, 1000.f, 20000.f, 9000.f, 0.4f, "Hz") \
    F(DLY_SAT,       "dly_saturation",  "Delay Saturation", Delay, 0.f, 1.f, 0.25f, 1.f, "") \
    F(DLY_MOD,       "dly_mod",         "Delay Modulation", Delay, 0.f, 1.f, 0.2f, 1.f, "") \
    F(DLY_SPREAD,    "dly_spread",      "Delay Stereo Spread", Delay, 0.f, 1.f, 0.4f, 1.f, "") \
    B(DLY_PINGPONG,  "dly_pingpong",    "Delay Ping Pong",  Delay, false) \
    F(DLY_MIX,       "dly_mix",         "Delay Return",     Delay, 0.f, 10.f, 6.f, 1.f, "") \
    /* ---------------- MASTER — Modulation ---------------- */ \
    B(MOD_ON,        "mod_on",          "Modulation On",    Modulation, true) \
    C(MOD_MODE,      "mod_mode",        "Modulation Type",  Modulation, "Chorus|Ensemble|Flanger|Phaser|Dimension|Stereo Modulation", 1) \
    F(MOD_RATE,      "mod_rate",        "Mod Rate",         Modulation, 0.01f, 10.f, 0.6f, 0.4f, "Hz") \
    F(MOD_DEPTH,     "mod_depth",       "Mod Depth",        Modulation, 0.f, 1.f, 0.5f, 1.f, "") \
    F(MOD_FB,        "mod_feedback",    "Mod Feedback",     Modulation, -0.95f, 0.95f, 0.f, 1.f, "") \
    F(MOD_PHASE,     "mod_phase",       "Mod Phase",        Modulation, 0.f, 180.f, 90.f, 1.f, "deg") \
    F(MOD_WIDTH,     "mod_width",       "Mod Width",        Modulation, 0.f, 1.f, 1.f, 1.f, "") \
    B(MOD_SYNC,      "mod_sync",        "Mod Tempo Sync",   Modulation, false) \
    C(MOD_DIV,       "mod_div",         "Mod Division",     Modulation, TC_DIVS, 0) \
    F(MOD_MIX,       "mod_mix",         "Mod Return",       Modulation, 0.f, 10.f, 7.f, 1.f, "") \
    /* ---------------- MASTER — Spatial ---------------- */ \
    B(SPC_ON,        "spc_on",          "Spatial On",       Spatial, true) \
    C(SPC_MODE,      "spc_mode",        "Spatial Type",     Spatial, "Stereo Width|Micro Shift|Haas|Stereo Diffusion|Stereo Movement|Spatial Depth", 0) \
    F(SPC_WIDTH,     "spc_width",       "Spatial Width",    Spatial, 0.f, 10.f, 6.f, 1.f, "") \
    F(SPC_DEPTH,     "spc_depth",       "Spatial Depth",    Spatial, 0.f, 10.f, 4.f, 1.f, "") \
    F(SPC_SHIFT,     "spc_shift",       "Micro Shift",      Spatial, 0.f, 30.f, 8.f, 1.f, "cent") \
    F(SPC_HAAS,      "spc_haas",        "Haas Delay",       Spatial, 0.f, 30.f, 12.f, 1.f, "ms") \
    F(SPC_RATE,      "spc_rate",        "Movement Rate",    Spatial, 0.01f, 5.f, 0.2f, 0.4f, "Hz") \
    F(SPC_MONOLOW,   "spc_mono_low",    "Mono Below",       Spatial, 20.f, 500.f, 120.f, 0.5f, "Hz") \
    F(SPC_MIX,       "spc_mix",         "Spatial Return",   Spatial, 0.f, 10.f, 6.f, 1.f, "") \
    /* ---------------- MASTER — Saturation (insert) ---------------- */ \
    B(SAT_ON,        "sat_on",          "Saturation On",    Saturation, true) \
    C(SAT_MODE,      "sat_mode",        "Saturation Type",  Saturation, "Tube|Transformer|Tape|Harmonic Exciter", 0) \
    F(SAT_DRIVE,     "sat_drive",       "Sat Drive",        Saturation, -12.f, 24.f, 0.f, 1.f, "dB") \
    F(SAT_BIAS,      "sat_bias",        "Sat Bias",         Saturation, -1.f, 1.f, 0.f, 1.f, "") \
    F(SAT_TONE,      "sat_tone",        "Sat Tone",         Saturation, -1.f, 1.f, 0.f, 1.f, "") \
    F(SAT_HARM,      "sat_harmonics",   "Sat Harmonics",    Saturation, 0.f, 1.f, 0.3f, 1.f, "") \
    F(SAT_ASYM,      "sat_asymmetry",   "Sat Asymmetry",    Saturation, 0.f, 1.f, 0.2f, 1.f, "") \
    F(SAT_OUT,       "sat_output",      "Sat Output",       Saturation, -24.f, 12.f, 0.f, 1.f, "dB") \
    F(SAT_MIX,       "sat_mix",         "Sat Mix",          Saturation, 0.f, 100.f, 100.f, 1.f, "%") \
    /* ---------------- MASTER — EQ (insert) ---------------- */ \
    B(EQ_ON,         "eq_on",           "Master EQ On",     EQ, true) \
    F(EQ_LOWFREQ,    "eq_low_freq",     "Low Freq",         EQ, 20.f, 500.f, 100.f, 0.5f, "Hz") \
    F(EQ_LOWGAIN,    "eq_low_gain",     "Low Gain",         EQ, -12.f, 12.f, 0.f, 1.f, "dB") \
    F(EQ_LMFREQ,     "eq_lm_freq",      "Low-Mid Freq",     EQ, 100.f, 2000.f, 400.f, 0.5f, "Hz") \
    F(EQ_LMGAIN,     "eq_lm_gain",      "Low-Mid Gain",     EQ, -12.f, 12.f, 0.f, 1.f, "dB") \
    F(EQ_LMQ,        "eq_lm_q",         "Low-Mid Q",        EQ, 0.3f, 8.f, 1.f, 0.5f, "") \
    F(EQ_HMFREQ,     "eq_hm_freq",      "High-Mid Freq",    EQ, 800.f, 10000.f, 3000.f, 0.5f, "Hz") \
    F(EQ_HMGAIN,     "eq_hm_gain",      "High-Mid Gain",    EQ, -12.f, 12.f, 0.f, 1.f, "dB") \
    F(EQ_HMQ,        "eq_hm_q",         "High-Mid Q",       EQ, 0.3f, 8.f, 1.f, 0.5f, "") \
    F(EQ_HIFREQ,     "eq_high_freq",    "High Freq",        EQ, 2000.f, 20000.f, 10000.f, 0.5f, "Hz") \
    F(EQ_HIGAIN,     "eq_high_gain",    "High Gain",        EQ, -12.f, 12.f, 0.f, 1.f, "dB") \
    F(EQ_LOWCUT,     "eq_low_cut",      "Low Cut",          EQ, 10.f, 1000.f, 10.f, 0.4f, "Hz") \
    F(EQ_HICUT,      "eq_high_cut",     "High Cut",         EQ, 2000.f, 22000.f, 22000.f, 0.5f, "Hz") \
    F(EQ_TILT,       "eq_tilt",         "Tilt",             EQ, -6.f, 6.f, 0.f, 1.f, "dB") \
    /* ---------------- Modulation sources ---------------- */ \
    F(LFO1_RATE,     "lfo1_rate",       "LFO 1 Rate",       ModSources, 0.01f, 20.f, 0.5f, 0.3f, "Hz") \
    C(LFO1_SHAPE,    "lfo1_shape",      "LFO 1 Shape",      ModSources, TC_LFO_SHAPES, 0) \
    B(LFO1_SYNC,     "lfo1_sync",       "LFO 1 Sync",       ModSources, false) \
    C(LFO1_DIV,      "lfo1_div",        "LFO 1 Division",   ModSources, TC_DIVS, 4) \
    F(LFO2_RATE,     "lfo2_rate",       "LFO 2 Rate",       ModSources, 0.01f, 20.f, 0.13f, 0.3f, "Hz") \
    C(LFO2_SHAPE,    "lfo2_shape",      "LFO 2 Shape",      ModSources, TC_LFO_SHAPES, 1) \
    B(LFO2_SYNC,     "lfo2_sync",       "LFO 2 Sync",       ModSources, false) \
    C(LFO2_DIV,      "lfo2_div",        "LFO 2 Division",   ModSources, TC_DIVS, 0) \
    F(RND_RATE,      "rnd_rate",        "Random Rate",      ModSources, 0.01f, 20.f, 0.5f, 0.3f, "Hz") \
    F(SH_RATE,       "sh_rate",         "S&H Rate",         ModSources, 0.1f, 30.f, 4.f, 0.4f, "Hz") \
    F(ENV_ATTACK,    "env_attack",      "Follower Attack",  ModSources, 0.1f, 500.f, 10.f, 0.4f, "ms") \
    F(ENV_RELEASE,   "env_release",     "Follower Release", ModSources, 5.f, 5000.f, 250.f, 0.4f, "ms") \
    TC_MODSLOT(F, I, C, B, 1) TC_MODSLOT(F, I, C, B, 2) TC_MODSLOT(F, I, C, B, 3) TC_MODSLOT(F, I, C, B, 4) \
    TC_MODSLOT(F, I, C, B, 5) TC_MODSLOT(F, I, C, B, 6) TC_MODSLOT(F, I, C, B, 7) TC_MODSLOT(F, I, C, B, 8)

// ---------------------------------------------------------------------------------------------
#define TC_ENUM_ENTRY(e, ...) e,
enum ParamIndex : int
{
    TC_PARAM_LIST (TC_ENUM_ENTRY, TC_ENUM_ENTRY, TC_ENUM_ENTRY, TC_ENUM_ENTRY)
    kNumParams
};
#undef TC_ENUM_ENTRY

struct ParamDef
{
    enum Type { Float, Int, Choice, Bool };
    int index;
    const char* id;
    const char* name;
    Section section;
    Type type;
    float minValue, maxValue, defaultValue, skew;
    const char* unit;
    const char* choices;
};

const ParamDef& paramDef (int index);
int findParamIndex (const juce::String& id);          // -1 if unknown (message thread only)
juce::StringArray choiceList (int index);             // resolved choices (incl. @DEST expansion)

// Modulation destinations (index 0 = "None").
const std::vector<int>& modDestinations();

// Parameter classification helpers
bool isMorphable (int index);
bool isRandomizable (int index);
float randomizeSafeMax (int index);                    // normalized cap used by Randomize/Mutate

// Tempo divisions
double divisionBeats (int divisionIndex);

juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

// Per-engine parameter index tables (engine 0 = Classic, 1 = Experimental, 2 = Cinema)
struct EngineParamSet
{
    int on, input, mix, level, pan, width, mute, solo;
    int sndRev, sndDly, sndMod, sndSpc, sndMaster, sndPre, sndOn;
};
const EngineParamSet& engineParams (int engine);

constexpr int kNumEngines = 3;
constexpr int kNumModSlots = 8;
constexpr int kControlBlock = 64;   // internal control-rate block (samples)

} // namespace tc
