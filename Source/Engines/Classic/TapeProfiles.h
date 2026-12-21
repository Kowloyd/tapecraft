// Original sonic profiles inspired by the general published characteristics of classic
// professional tape machines and tape formulations. No proprietary data or code is used.
// Values are design targets (to be validated by listening tests and measurements).
#pragma once

namespace tc::classic
{

struct MachineProfile
{
    const char* name;
    float kScale;            // coercivity multiplier (loop width / character)
    float satScale;          // saturation level multiplier (headroom of the electronics/heads)
    float bumpDb;            // nominal head-bump gain at LF Bump = 5
    float bumpQ;
    float bumpFreqMul;       // head-bump frequency multiplier
    float gapHz15;           // playback gap/spacing loss corner at 15 IPS
    float transformerDrive;  // output transformer saturation
    float transformerAsym;   // even-harmonic asymmetry
    float wow;               // relative wow amount
    float flutter;           // relative flutter amount
    float noiseDb;           // hiss floor (dBFS) at nominal settings
    float crosstalkDb;       // channel crosstalk level
    float midColourDb;       // gentle electronics colour (low-mid peak)
    float compressionScale;
};

inline const MachineProfile& machine (int idx)
{
    static const MachineProfile m[] = {
        //  name             k     sat   bump  Q    fMul gap15    trD   trA   wow  flut  noise  xtalk  mid   comp
        { "Studer A800",    1.00f, 1.00f, 2.6f, 1.2f, 1.00f, 21000.f, 0.15f, 0.10f, 0.6f, 0.5f, -66.f, -50.f, 0.6f, 1.00f },
        { "Studer A80",     1.08f, 0.95f, 2.1f, 1.0f, 0.95f, 18500.f, 0.25f, 0.16f, 0.7f, 0.7f, -64.f, -48.f, 0.9f, 1.10f },
        { "Ampex ATR-102",  0.92f, 1.10f, 1.3f, 0.9f, 1.05f, 24000.f, 0.08f, 0.05f, 0.35f,0.35f,-70.f, -56.f, 0.2f, 0.85f },
        { "Otari MTR-90",   0.98f, 1.03f, 2.0f, 1.1f, 1.00f, 21500.f, 0.12f, 0.06f, 0.5f, 0.6f, -67.f, -52.f, 0.3f, 0.95f },
        { "Revox B77",      1.15f, 0.85f, 3.0f, 1.5f, 0.85f, 15500.f, 0.30f, 0.25f, 1.4f, 1.6f, -60.f, -42.f, 1.2f, 1.25f },
    };
    return m[idx < 0 ? 0 : (idx > 4 ? 4 : idx)];
}

struct TapeFormulation
{
    const char* name;
    float Ms;            // magnetic saturation level
    float k;             // coercivity
    float headroomDb;    // MOL relative to 456-type
    float noiseDb;       // relative hiss
    float compression;   // compression behaviour multiplier
    float hfResponse;    // HF extension multiplier (gap corner)
    float biasSensitivity;
    float dropoutProne;  // dropout probability multiplier
};

inline const TapeFormulation& formulation (int idx)
{
    static const TapeFormulation f[] = {
        //  name              Ms    k      head  noise comp  hf    bias  drop
        { "456 Type",       1.00f, 0.47f,  0.0f, 0.0f, 1.00f, 1.00f, 1.0f, 1.0f },
        { "911 Type",       1.15f, 0.45f,  1.0f,-1.0f, 0.90f, 1.03f, 0.9f, 0.9f },
        { "900 Type",       1.30f, 0.42f,  2.5f,-3.0f, 0.70f, 1.10f, 0.8f, 0.8f },
        { "GP9 Type",       1.40f, 0.40f,  3.0f,-4.0f, 0.60f, 1.15f, 0.75f,0.7f },
        { "Vintage Ferric", 0.75f, 0.60f, -3.0f, 6.0f, 1.50f, 0.75f, 1.4f, 2.5f },
    };
    return f[idx < 0 ? 0 : (idx > 4 ? 4 : idx)];
}

struct SpeedProfile
{
    float ips;
    float bumpHz;         // nominal head-bump centre
    float gapMul;         // HF corner multiplier
    float preEmphDb;      // record pre-emphasis shelf gain
    float noiseDb;        // hiss offset
    float flutterHz;      // capstan-related flutter rate
    float printDelaySec;  // print-through echo spacing (one reel wrap, approx.)
};

inline const SpeedProfile& speed (int idx)
{
    static const SpeedProfile s[] = {
        { 7.5f, 42.f,  0.55f, 10.f,  3.f,  5.f, 2.0f },
        { 15.f, 65.f,  1.00f,  8.f,  0.f, 10.f, 1.0f },
        { 30.f, 110.f, 1.25f,  6.f, -2.f, 20.f, 0.5f },
    };
    return s[idx < 0 ? 0 : (idx > 2 ? 2 : idx)];
}

// Record/playback equalisation time constants (microseconds) -> shelf corner frequency.
inline float eqCornerHz (int eqStd, int speedIdx)
{
    // NAB: 7.5 -> 50us, 15 -> 50us, 30 -> 17.5us (AES); IEC: 7.5 -> 70us, 15 -> 35us, 30 -> 17.5us
    static const float tauUs[2][3] = { { 50.f, 50.f, 17.5f }, { 70.f, 35.f, 17.5f } };
    const float tau = tauUs[eqStd ? 1 : 0][speedIdx < 0 ? 0 : (speedIdx > 2 ? 2 : speedIdx)] * 1.0e-6f;
    return 1.f / (2.f * 3.14159265f * tau);
}

inline float alignmentOffsetDb (int idx)
{
    static const float d[] = { 0.f, 2.6f, 4.7f, 5.6f };     // 185 / 250 / 320 / 355 nWb/m
    return d[idx < 0 ? 0 : (idx > 3 ? 3 : idx)];
}

inline float tapeWidthNoiseDb (int idx)   { static const float d[] = { 3.f, 0.f, -3.f, -5.f }; return d[idx < 0 ? 0 : (idx > 3 ? 3 : idx)]; }
inline float trackNoiseDb (int idx)       { static const float d[] = { -3.f, 0.f, 3.f, 2.f, 3.f, 4.f }; return d[idx < 0 ? 0 : (idx > 5 ? 5 : idx)]; }
inline float trackCrosstalkDb (int idx)   { static const float d[] = { -200.f, 0.f, 6.f, 3.f, 4.f, 6.f }; return d[idx < 0 ? 0 : (idx > 5 ? 5 : idx)]; }

} // namespace tc::classic
