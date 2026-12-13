#pragma once

#include <vector>

namespace deepamp
{
// Welche Ansicht zeigt den Regler? Die Regler bleiben auch ausgeblendet aktiv.
enum class Tier    { easy = 0, pro = 1, expert = 2 };
enum class Section { input = 0, preamp, tone, power, cab };

struct FloatParam
{
    const char* id;
    const char* name;
    float min, max, def, skew;
    const char* unit;
    int decimals;
    Tier tier;
    Section section;
    const char* tip;
};

// Reihenfolge = Reihenfolge in der Oberflaeche
inline constexpr FloatParam kFloatParams[] =
{
    // INPUT & GATE
    { "inputGain",   "Input",     -12.0f,   24.0f,    0.0f, 1.0f,  "dB", 1, Tier::pro,    Section::input,  "Input level. Aim for peaks around -12 dBFS in your DAW." },
    { "gateThresh",  "Threshold", -80.0f,  -20.0f,  -55.0f, 1.0f,  "dB", 1, Tier::pro,    Section::input,  "Gate opens above this level. Raise it until the hiss is gone between riffs." },
    { "gateRelease", "Release",    10.0f,  500.0f,   80.0f, 0.5f,  "ms", 0, Tier::pro,    Section::input,  "How fast the gate closes. Longer = more natural decay." },

    // PREAMP
    { "gain",        "Gain",        0.0f,   10.0f,    6.0f, 1.0f,  "",   1, Tier::easy,   Section::preamp, "Amount of distortion. On the Clean channel it is more like input drive." },
    { "tight",       "Tight",      30.0f,  400.0f,  100.0f, 0.45f, "Hz", 0, Tier::pro,    Section::preamp, "Low cut before the distortion. Higher = tighter, clearer chugs. Lower = fatter." },
    { "bias",        "Bias",        0.0f,   10.0f,    4.0f, 1.0f,  "",   1, Tier::expert, Section::preamp, "Tube-like asymmetry. More = more even harmonics and a rounder feel." },
    { "hardness",    "Hardness",    0.0f,   10.0f,    5.0f, 1.0f,  "",   1, Tier::expert, Section::preamp, "Clipping knee of the last gain stage. Higher = harder, more aggressive." },
    { "fizz",        "Top End",  3000.0f, 14000.0f, 10000.0f, 0.6f, "Hz", 0, Tier::expert, Section::preamp, "Low-pass between gain stages. Lower it to tame fizz." },
    { "interLow",    "Stage Cut",  20.0f,  200.0f,   60.0f, 0.6f,  "Hz", 0, Tier::expert, Section::preamp, "Low cut between gain stages. Higher = less mud when using low tunings." },

    // TONE
    { "bass",        "Bass",        0.0f,   10.0f,    5.0f, 1.0f,  "",   1, Tier::easy,   Section::tone,   "Low end. 5 is neutral." },
    { "mid",         "Mid",         0.0f,   10.0f,    4.0f, 1.0f,  "",   1, Tier::easy,   Section::tone,   "Mids. Turn down for a scooped modern sound, up for cut." },
    { "treble",      "Treble",      0.0f,   10.0f,    6.0f, 1.0f,  "",   1, Tier::easy,   Section::tone,   "High end / bite." },
    { "presence",    "Presence",    0.0f,   10.0f,    5.0f, 1.0f,  "",   1, Tier::pro,    Section::tone,   "Extra top-end sparkle after the power stage." },
    { "bassFreq",    "Bass Freq",  60.0f,  250.0f,  100.0f, 0.7f,  "Hz", 0, Tier::expert, Section::tone,   "Center of the bass control. Lower it for 8-strings." },
    { "midFreq",     "Mid Freq",  300.0f, 1500.0f,  650.0f, 0.7f,  "Hz", 0, Tier::expert, Section::tone,   "Center of the mid control." },
    { "trebleFreq",  "Treble Freq", 1500.0f, 5000.0f, 2800.0f, 0.8f, "Hz", 0, Tier::expert, Section::tone,  "Where the treble control starts to work." },
    { "presFreq",    "Pres Freq", 3000.0f, 8000.0f, 5200.0f, 0.8f,  "Hz", 0, Tier::expert, Section::tone,   "Center of the presence control." },

    // POWER & OUTPUT
    { "powerDrive",  "Power Amp",   0.0f,   10.0f,    2.0f, 1.0f,  "",   1, Tier::expert, Section::power,  "Power stage saturation. More = more compression and glue." },
    { "output",      "Volume",    -24.0f,   12.0f,    0.0f, 1.0f,  "dB", 1, Tier::easy,   Section::power,  "Output level." },

    // CAB
    { "cabLow",      "Cab Low Cut", 40.0f,  120.0f,   60.0f, 1.0f,  "Hz", 0, Tier::expert, Section::cab,    "Low cut of the built-in cabinet. Lower it for extended-range guitars." },
    { "cabTop",      "Cab Top",  3500.0f, 9000.0f,  5500.0f, 1.0f,  "Hz", 0, Tier::expert, Section::cab,    "High cut of the built-in cabinet. Lower = darker." },
};

inline constexpr int kNumFloatParams = (int) (sizeof (kFloatParams) / sizeof (kFloatParams[0]));

namespace ids
{
    inline constexpr const char* channel = "channel";   // 0 = Clean, 1 = Lead
    inline constexpr const char* boost   = "boost";
    inline constexpr const char* gateOn  = "gateOn";
    inline constexpr const char* cabOn   = "cabOn";
}

//==============================================================================
struct PresetValue { const char* id; float value; };
struct Preset      { const char* name; std::vector<PresetValue> values; };

// Alles, was nicht aufgefuehrt ist, wird beim Laden auf den Standardwert gesetzt.
inline const std::vector<Preset>& getPresets()
{
    static const std::vector<Preset> presets =
    {
        { "Init", {} },

        { "Crystal Clean", {
            { ids::channel, 0 }, { "gain", 5.0f }, { "bass", 5.5f }, { "mid", 5.5f },
            { "treble", 6.0f }, { "presence", 6.0f }, { "powerDrive", 1.0f }, { "output", 5.0f } } },

        { "Edge Of Breakup", {
            { ids::channel, 0 }, { "gain", 7.5f }, { "bass", 5.0f }, { "mid", 5.5f },
            { "treble", 5.5f }, { "presence", 5.0f }, { "powerDrive", 3.0f }, { "output", 1.0f } } },

        { "Machine Chug", {
            { "gain", 7.0f }, { "bass", 5.5f }, { "mid", 3.0f }, { "treble", 6.5f }, { "presence", 5.5f },
            { "tight", 120.0f }, { ids::boost, 1 }, { "gateThresh", -55.0f }, { "gateRelease", 60.0f },
            { "hardness", 6.0f } } },

        { "Clinical Lead", {
            { "gain", 6.5f }, { "bass", 4.5f }, { "mid", 6.0f }, { "treble", 5.5f }, { "presence", 4.5f },
            { "tight", 90.0f }, { ids::boost, 1 }, { "bias", 5.0f }, { "fizz", 8500.0f }, { "output", 1.0f } } },

        { "8-String Abyss", {
            { "gain", 6.0f }, { "bass", 4.0f }, { "mid", 4.5f }, { "treble", 6.0f }, { "presence", 5.0f },
            { "tight", 75.0f }, { "interLow", 45.0f }, { "bassFreq", 80.0f }, { "cabLow", 45.0f },
            { ids::boost, 1 }, { "gateThresh", -60.0f }, { "gateRelease", 110.0f } } },

        { "Industrial Wall", {
            { "gain", 9.0f }, { "bass", 5.0f }, { "mid", 3.5f }, { "treble", 7.0f }, { "presence", 6.5f },
            { "tight", 130.0f }, { "hardness", 8.0f }, { "fizz", 8000.0f }, { "powerDrive", 4.0f },
            { "output", -2.0f } } },

        { "Doom Sludge", {
            { "gain", 5.0f }, { "bass", 7.0f }, { "mid", 5.0f }, { "treble", 4.5f }, { "presence", 3.0f },
            { "tight", 45.0f }, { "fizz", 6500.0f }, { "bias", 6.0f }, { "cabTop", 4500.0f } } },
    };
    return presets;
}
} // namespace deepamp
