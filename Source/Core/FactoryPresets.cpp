// Original factory presets for TAPECRAFT (not derived from any commercial product).
// Every preset starts from the default state; only the listed parameters differ.
#include "FactoryPresets.h"

namespace tc
{

namespace
{
// helpers for engine selection
using V = std::vector<std::pair<const char*, float>>;
V onlyClassic() { return { { "cl_on", 1 }, { "ex_on", 0 }, { "ci_on", 0 } }; }
V onlyExp()     { return { { "cl_on", 0 }, { "ex_on", 1 }, { "ci_on", 0 } }; }
V onlyCinema()  { return { { "cl_on", 0 }, { "ex_on", 0 }, { "ci_on", 1 } }; }
V allEngines()  { return { { "cl_on", 1 }, { "ex_on", 1 }, { "ci_on", 1 } }; }
V dryMaster()   { return { { "rev_on", 0 }, { "dly_on", 0 }, { "mod_on", 0 }, { "spc_on", 0 }, { "sat_on", 0 } }; }

V join (std::initializer_list<V> parts)
{
    V out;
    for (const auto& p : parts) out.insert (out.end(), p.begin(), p.end());
    return out;
}
} // namespace

const std::vector<FactoryPreset>& factoryPresets()
{
    static const std::vector<FactoryPreset> presets = {
        // ---------------- CLASSIC ----------------
        { "Init", "Init", {} },
        { "Clean Studer 15", "Classic/Clean Tape", join ({ onlyClassic(), dryMaster(), {
            { "cl_machine", 0 }, { "cl_tape", 2 }, { "cl_speed", 1 }, { "cl_drive", 1.5f }, { "cl_saturation", 2 },
            { "cl_noise", 0.5f }, { "cl_wow", 0.3f }, { "cl_flutter", 0.3f }, { "cl_hf_roll", 0.5f } } }) },
        { "Warm 456 Bus", "Classic/Analog Warmth", join ({ onlyClassic(), dryMaster(), {
            { "cl_machine", 0 }, { "cl_tape", 0 }, { "cl_speed", 1 }, { "cl_drive", 4.5f }, { "cl_saturation", 5 },
            { "cl_compression", 4 }, { "cl_lf_bump", 6 }, { "cl_hf_roll", 2.5f } } }) },
        { "ATR Mastering 30", "Classic/Mastering", join ({ onlyClassic(), dryMaster(), {
            { "cl_machine", 2 }, { "cl_tape", 3 }, { "cl_speed", 2 }, { "cl_eq", 0 }, { "cl_drive", 2.5f },
            { "cl_saturation", 3 }, { "cl_compression", 2 }, { "cl_noise", 0.3f }, { "cl_wow", 0.2f },
            { "cl_flutter", 0.2f }, { "cl_crosstalk", 1 }, { "cl_mix", 100 }, { "eq_on", 1 }, { "limiter_on", 1 } } }) },
        { "A80 Drum Smash", "Classic/Saturated Tape", join ({ onlyClassic(), dryMaster(), {
            { "cl_machine", 1 }, { "cl_tape", 0 }, { "cl_speed", 0 }, { "cl_drive", 8.5f }, { "cl_saturation", 8 },
            { "cl_compression", 8 }, { "cl_record", 4 }, { "cl_lf_bump", 7 }, { "cl_hysteresis", 7 } } }) },
        { "Otari Studio Glue", "Classic/Studio", join ({ onlyClassic(), dryMaster(), {
            { "cl_machine", 3 }, { "cl_tape", 1 }, { "cl_speed", 1 }, { "cl_drive", 3.5f }, { "cl_compression", 5 },
            { "cl_tape_width", 3 }, { "cl_track", 4 } } }) },
        { "Revox Home Demo", "Classic/Vintage Tape", join ({ onlyClassic(), dryMaster(), {
            { "cl_machine", 4 }, { "cl_tape", 4 }, { "cl_speed", 0 }, { "cl_tape_width", 0 }, { "cl_track", 2 },
            { "cl_drive", 5 }, { "cl_age", 6 }, { "cl_noise", 4 }, { "cl_wow", 4 }, { "cl_flutter", 4 },
            { "cl_hf_roll", 5 }, { "cl_dropouts", 2 }, { "cl_hum", 1.5f }, { "cl_print_through", 3 } } }) },

        // ---------------- EXPERIMENTAL ----------------
        { "Grain Cloud", "Experimental/Granular", join ({ onlyExp(), {
            { "ex_mode", 0 }, { "ex_grain_size", 180 }, { "ex_grain_density", 0.8f }, { "ex_grain_scatter", 0.7f },
            { "ex_grain_spread", 0.9f }, { "ex_mix", 70 }, { "ex_output", 4 }, { "ex_feedback", 0.2f }, { "cl_send_rev", 0 }, { "ex_send_rev", 0.35f } } }) },
        { "Reverse Ghosts", "Experimental/Reverse", join ({ onlyExp(), {
            { "ex_mode", 0 }, { "ex_reverse", 1 }, { "ex_grain_size", 420 }, { "ex_grain_density", 0.55f },
            { "ex_grain_position", 0.35f }, { "ex_texture", 0.1f }, { "ex_mix", 60 }, { "ex_send_rev", 0.5f } } }) },
        { "Stutter Machine", "Experimental/Glitch", join ({ onlyExp(), {
            { "ex_mode", 1 }, { "ex_random", 0.55f }, { "ex_glitch_div", 10 }, { "ex_glitch_repeats", 4 },
            { "ex_mix", 100 }, { "ex_texture", 0.7f } } }) },
        { "Rotten Cassette", "Experimental/Degradation", join ({ onlyExp(), {
            { "ex_mode", 2 }, { "ex_damage", 0.45f }, { "ex_age", 0.6f }, { "ex_oxidation", 0.5f }, { "ex_dropouts", 0.35f },
            { "ex_wow", 0.4f }, { "ex_flutter", 0.4f }, { "ex_noise", 0.4f }, { "ex_mix", 100 } } }) },
        { "Oxide Feedback Loop", "Experimental/Feedback", join ({ onlyExp(), {
            { "ex_mode", 3 }, { "ex_feedback", 0.88f }, { "ex_fb_time", 420 }, { "ex_fb_saturation", 0.6f },
            { "ex_fb_filter", 900 }, { "ex_fb_diffusion", 0.5f }, { "ex_fb_mod", 0.4f }, { "ex_mix", 55 } } }) },
        { "Factory Floor", "Experimental/Industrial", join ({ onlyExp(), {
            { "ex_mode", 3 }, { "ex_feedback", 0.7f }, { "ex_fb_time", 60 }, { "ex_mech_resonance", 0.6f },
            { "ex_damage", 0.3f }, { "ex_fb_tone", 0.5f }, { "ex_mix", 70 } } }) },
        { "Static Bloom", "Experimental/Noise", join ({ onlyExp(), {
            { "ex_mode", 2 }, { "ex_noise", 0.8f }, { "ex_oxidation", 0.7f }, { "ex_freq_decay", 0.7f },
            { "ex_spec_mix", 0.5f }, { "ex_spec_blur", 0.6f }, { "ex_mix", 80 } } }) },
        { "Spectral Smear Tape", "Experimental/Experimental Textures", join ({ onlyExp(), {
            { "ex_mode", 0 }, { "ex_spec_mix", 0.8f }, { "ex_spec_smear", 0.8f }, { "ex_spec_stretch", 1.5f },
            { "ex_spec_resonance", 0.4f }, { "ex_mix", 70 } } }) },

        // ---------------- TAPE CINEMA ----------------
        { "Cinematic Tape Space", "Cinema/Cinematic", join ({ onlyCinema(), {
            { "ci_mode", 0 }, { "ci_size", 78 }, { "ci_decay", 8 }, { "ci_evolution", 0.4f }, { "ci_mix", 45 }, { "ci_output", 3 },
            { "ci_l2_on", 1 }, { "ci_l2_pitch", 12 }, { "ci_l2_level", 0.4f } } }) },
        { "Endless Strings Hall", "Cinema/Orchestral Space", join ({ onlyCinema(), {
            { "ci_mode", 0 }, { "ci_size", 90 }, { "ci_decay", 12 }, { "ci_predelay", 45 }, { "ci_early", 0.4f },
            { "ci_depth", 0.6f }, { "ci_mix", 35 }, { "ci_l2_on", 0 } } }) },
        { "Infinite Drone", "Cinema/Infinite Sustain", join ({ onlyCinema(), {
            { "ci_mode", 1 }, { "ci_sustain", 0.9f }, { "ci_sustain_fb", 0.98f }, { "ci_harmonic_move", 0.4f },
            { "ci_decay", 20 }, { "ci_mix", 70 } } }) },
        { "Dark Matter", "Cinema/Dark Atmosphere", join ({ onlyCinema(), {
            { "ci_mode", 0 }, { "ci_damping", 0.85f }, { "ci_size", 100 }, { "ci_decay", 25 },
            { "ci_l2_on", 1 }, { "ci_l2_pitch", -12 }, { "ci_l3_on", 1 }, { "ci_l3_pitch", -24 }, { "ci_mix", 60 } } }) },
        { "Slow Evolution", "Cinema/Evolving Textures", join ({ onlyCinema(), {
            { "ci_mode", 2 }, { "ci_evolution", 0.8f }, { "ci_evolve_rate", 0.04f }, { "ci_evolve_duration", 30 },
            { "ci_l3_on", 1 }, { "ci_l4_on", 1 }, { "ci_mix", 55 } } }) },
        { "Frozen Spectrum", "Cinema/Ambient", join ({ onlyCinema(), {
            { "ci_mode", 3 }, { "ci_spec_mix", 1 }, { "ci_spec_evolution", 0.6f }, { "ci_spec_diffusion", 0.5f },
            { "ci_spec_stretch", 1.25f }, { "ci_mix", 65 }, { "ci_output", 7 } } }) },
        { "Low Drone Field", "Cinema/Drone", join ({ onlyCinema(), {
            { "ci_mode", 1 }, { "ci_sustain", 1 }, { "ci_sustain_fb", 1 }, { "ci_sustain_decay", 0.7f },
            { "ci_motion", 0.7f }, { "ci_mix", 80 } } }) },

        // ---------------- HYBRID ----------------
        { "Tape Into Cinema", "Hybrid/Cinematic Tape", join ({ allEngines(), {
            { "routing_mode", 1 }, { "serial_order", 1 }, { "ex_on", 0 }, { "cl_drive", 5 }, { "ci_mix", 40 } } }) },
        { "Three Machines", "Hybrid/Multi-Engine", join ({ allEngines(), {
            { "routing_mode", 0 }, { "ex_mix", 100 }, { "ci_mix", 100 }, { "ex_level", -2 }, { "ci_level", 0 },
            { "cl_send_rev", 0.1f }, { "ex_send_dly", 0.3f } } }) },
        { "Glitch Master Bus", "Hybrid/Experimental Mastering", join ({ allEngines(), {
            { "routing_mode", 2 }, { "hybrid_topology", 0 }, { "ex_mode", 1 }, { "ex_random", 0.25f },
            { "ex_mix", 30 }, { "ci_mix", 15 }, { "cl_drive", 3 } } }) },
        { "Degraded Orchestra", "Hybrid/Analog Sound Design", join ({ allEngines(), {
            { "routing_mode", 2 }, { "hybrid_topology", 3 }, { "ex_mode", 2 }, { "ex_damage", 0.2f },
            { "ex_mix", 40 }, { "ci_mix", 50 }, { "cl_age", 5 } } }) },
    };
    return presets;
}

} // namespace tc
