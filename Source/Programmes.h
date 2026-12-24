// The twelve programmes. Each one changes how the drum moves, what makes a garment play, and how it plays.
#pragma once
#include <array>

namespace wash
{
enum class Motion { steady, rock, swish, still, backAndForth, climb, rumble, lurch };

struct Programme
{
    const char *name, *blurb;
    Motion motion;
    float speed;                     // times what SPEED or ONE TURN says
    float land, peg, bump, bob;      // how loudly each kind of event plays a garment
    float attackMs, releaseMs, length;
    float rate;                      // playback speed
    int stretch;                     // above 1: played this many times slower, at the same pitch
    int stutter;                     // extra goes at each landing
    float echo, drive;
    float bounce, cling, boil, current, water;   // added to what the knobs ask for. Water -1: none at all
    float gain;                      // so that turning the dial does not turn it up
};

constexpr int kProgrammes = 12;
inline const std::array<Programme, kProgrammes>& programmes()
{
    //                                                                                                    land  peg  bump  bob    att  rel  len  rate st stu echo drv   bnce clng boil curr water gain
    static const std::array<Programme, kProgrammes> p { {
        { "Cottons",     "Round and round. Clothes play when they land.",                Motion::steady,       1,    1,    0.9f, 0.30f, 0.35f,  1.5f, 25, 1,    1,    1, 0, 0,     0,    0.0f, 0,    0,    0.4f, 0, 1.05f },
        { "Synthetics",  "Static cling. One lands, and sets off its neighbours.",        Motion::steady,       1,    0.9f, 0.8f, 0.85f, 0.35f,  1,    12, 0.6f, 1,    1, 0, 0,     0.1f, 0.1f, 1,    0,    0.4f, 0, 0.68f },
        { "Wool",        "Swished gently and stretched four times as long.",             Motion::swish,        0.7f, 0.8f, 0.7f, 0,     0.8f,   60,   220, 1,   1,    4, 0, 0,     0,    0.0f, 0,    0,    0.8f, 0.1f, 0.8f },
        { "Delicates",   "Rocked like a baby. Soft edges, plenty of water.",             Motion::rock,         0.8f, 0.8f, 0.7f, 0,     0.9f,   45,   180, 1,   1,    2, 0, 0.12f, 0,    0.0f, 0,    0,    1.0f, 0.2f, 1.1f },
        { "Soak",        "The drum stands still. Things float about and murmur.",        Motion::still,        0,    0.5f, 0.6f, 0,     1,      120,  450, 1,   1,    8, 0, 0.2f,  0,    0.0f, 0,    0,    2.6f, 0.45f, 0.7f },
        { "Eco 40-60",   "Half the speed, an octave down, takes for ever.",              Motion::steady,       0.5f, 1,    0.9f, 0.2f,  0.6f,   6,    80, 1,    0.5f, 1, 0, 0,     0,    0.0f, 0,    0,    0.5f, 0, 0.9f },
        { "Quick 15",    "In a terrible hurry. Changes direction, stutters.",            Motion::backAndForth, 2,    1,    0.9f, 0.25f, 0.4f,   0.8f, 10, 0.5f, 1,    1, 3, 0,     0.1f, 0.2f, 0,    0,    0.6f, 0, 0.55f },
        { "Boil Wash",   "Bubbling over. Hot, loud and very distorted.",                 Motion::rumble,       1,    1,    0.9f, 0.45f, 0.5f,   1,    20, 0.8f, 1,    1, 1, 0,     1,    0.3f, 0,    1,    0.8f, 0.2f, 0.7f },
        { "Rinse",       "Clean water in, dirty water out. Everything echoes.",          Motion::steady,       1,    0.9f, 0.8f, 0,     0.7f,   3,    50, 0.8f, 1,    1, 0, 0.55f, 0,    0.1f, 0,    0,    0.9f, 0.1f, 0.8f },
        { "Spin",        "Faster and faster. The pattern sticks, then blurs to a note.", Motion::climb,        1,    0.7f, 1,    0,     0.3f,   0.6f, 8,  1,    1,    1, 0, 0,     0.2f, 0.1f, 0,    0,    0.4f, 0, 0.45f },
        { "Tumble Dry",  "No water. Everything bounces, and bounces, and bounces.",      Motion::steady,       1,    1,    0.6f, 0.60f, 0,      1,    15, 0.45f, 1,   1, 0, 0,     0,    0.9f, 0.1f, 0,    0,    -1, 1.05f },
        { "Fault E18",   "Call an engineer. Lurches, sticks, runs backwards.",           Motion::lurch,        1,    1,    1,    0.50f, 0.5f,   0.5f, 6,  0.7f, 1,    1, 7, 0.1f,  0.45f, 0.3f, 0,   0.3f, 1.0f, 0, 0.6f },
    } };
    return p;
}
} // namespace wash
