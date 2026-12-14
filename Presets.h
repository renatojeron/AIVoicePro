// AI VOICE PRO - Presets de fábrica (valores em %, OUTPUT em dB)
#pragma once

namespace aivp
{
struct FactoryPreset
{
    const char* name;
    float amount, character, metallic, warmth, clarity, presence, smooth, depth, deesser, compression, outputDb;
};

//                                 AMOUNT CHAR  METAL WARM  CLAR  PRES  SMOOTH DEPTH DE-ESS COMP  OUT
constexpr FactoryPreset kFactoryPresets[] =
{
    { "ELEVENLABS INSPIRED",       80,    70,   25,   45,   60,   55,   60,    45,   55,    60,   0.0f },
    { "AI METALLIC",               85,    65,   75,   30,   70,   60,   55,    35,   65,    60,   0.0f },
    { "AI WARM",                   80,    55,   10,   80,   45,   40,   70,    60,   50,    55,   0.0f },
    { "AI NARRATOR",               80,    60,   20,   60,   55,   55,   65,    65,   55,    70,   0.0f },
    { "AI RADIO",                  90,    70,   35,   55,   65,   75,   50,    70,   60,    85,   0.0f },
    { "AI DEEP",                   85,    60,   15,   70,   45,   45,   65,    90,   50,    70,   0.0f },
    { "AI CRYSTAL",                85,    70,   45,   25,   90,   65,   60,    30,   70,    55,   0.0f },
    { "AI NATURAL",                45,    40,    5,   40,   35,   35,   40,    35,   40,    35,   0.0f },
};

constexpr int kNumFactoryPresets = (int) (sizeof (kFactoryPresets) / sizeof (kFactoryPresets[0]));
} // namespace aivp
