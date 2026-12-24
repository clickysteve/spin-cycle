#pragma once
#include <utility>
#include <vector>

// Values are in the parameters' own units; anything not mentioned goes to its default.
struct Preset { const char* name; std::vector<std::pair<const char*, float>> values; };

inline const std::vector<Preset>& factoryPresets()
{
    // programme: 0 cottons 1 synthetics 2 wool 3 delicates 4 soak 5 eco 6 quick 7 boil 8 rinse 9 spin 10 tumble dry 11 fault
    // chop: 0 hits 1 1/2 2 1/4 3 1/8 4 1/8T 5 1/16 6 1/32     turn: 0 by hand 1 4 bars 2 2 bars 3 1 bar 4 1/2 5 1/4 6 1/8 7 1/16 8 1/32
    // ironTo: 0 1/4 1 1/8 2 1/8T 3 1/16 4 1/16T 5 1/32        cycle: 0 stay 1 4 bars 2 8 3 16 4 32     pocket: 0 nothing 1 change 2 keys 3 duck 4 brick
    static const std::vector<Preset> p {
        { "First Wash",            { } },
        { "Tumbled Beat",          { { "chop", 5 }, { "water", 0 }, { "suds", 0 }, { "iron", 100 }, { "load", 12 }, { "mix", 100 }, { "wobble", 0 } } },
        { "Stuck To The Wall",     { { "chop", 3 }, { "turn", 3 }, { "gravity", 8 }, { "water", 0 }, { "suds", 0 }, { "iron", 100 }, { "load", 8 }, { "mix", 100 }, { "fresh", 15 }, { "wobble", 5 } } },
        { "Baby Clothes",          { { "programme", 3 }, { "water", 45 }, { "suds", 55 }, { "softener", 70 }, { "iron", 0 }, { "load", 7 }, { "mix", 45 } } },
        { "Left To Soak",          { { "programme", 4 }, { "chop", 2 }, { "water", 70 }, { "suds", 60 }, { "softener", 60 }, { "iron", 0 }, { "load", 6 }, { "wobble", 35 }, { "mix", 55 } } },
        { "Woolly Jumper",         { { "programme", 2 }, { "chop", 3 }, { "heat", 60 }, { "water", 40 }, { "suds", 35 }, { "softener", 50 }, { "iron", 0 }, { "load", 7 }, { "mix", 60 } } },
        { "Final Spin",            { { "programme", 9 }, { "chop", 5 }, { "turn", 3 }, { "gravity", 30 }, { "water", 0 }, { "suds", 0 }, { "iron", 100 }, { "load", 8 }, { "fresh", 40 }, { "mix", 100 } } },
        { "The Whole Cycle",       { { "cycle", 2 }, { "chop", 3 }, { "water", 55 }, { "suds", 45 }, { "iron", 80 }, { "load", 10 }, { "wobble", 35 }, { "mix", 75 } } },
        { "In A Hurry",            { { "programme", 6 }, { "chop", 5 }, { "water", 5 }, { "suds", 0 }, { "iron", 100 }, { "load", 12 }, { "mix", 100 } } },
        { "Red Sock, White Wash",  { { "colourRun", 100 }, { "chop", 3 }, { "water", 35 }, { "heat", 45 }, { "suds", 20 }, { "iron", 70 }, { "load", 8 }, { "mix", 70 } } },
        { "Shrunk",                { { "heat", 88 }, { "chop", 3 }, { "water", 25 }, { "suds", 30 }, { "iron", 60 }, { "load", 10 }, { "fresh", 35 }, { "mix", 60 } } },
        { "Cold Heavy Denim",      { { "programme", 5 }, { "heat", 4 }, { "chop", 2 }, { "water", 35 }, { "suds", 10 }, { "iron", 80 }, { "load", 6 }, { "wobble", 30 }, { "mix", 70 } } },
        { "Inside Out",            { { "insideOut", 100 }, { "chop", 3 }, { "water", 10 }, { "suds", 15 }, { "softener", 40 }, { "iron", 80 }, { "load", 9 }, { "mix", 70 } } },
        { "Static Cling",          { { "programme", 1 }, { "chop", 5 }, { "water", 0 }, { "suds", 0 }, { "iron", 90 }, { "ironTo", 5 }, { "load", 14 }, { "length", 50 }, { "mix", 80 } } },
        { "Boiled To Death",       { { "programme", 7 }, { "heat", 95 }, { "chop", 3 }, { "water", 45 }, { "suds", 30 }, { "iron", 60 }, { "load", 9 }, { "fade", 25 }, { "mix", 85 }, { "level", -1 } } },
        { "Rinse And Repeat",      { { "programme", 8 }, { "chop", 3 }, { "water", 50 }, { "suds", 25 }, { "iron", 90 }, { "load", 6 }, { "mix", 50 } } },
        { "Bouncy Dryer Balls",    { { "programme", 10 }, { "chop", 5 }, { "iron", 0 }, { "suds", 0 }, { "load", 6 }, { "gravity", 120 }, { "length", 60 }, { "mix", 70 } } },
        { "Moon Laundry",          { { "gravity", 16 }, { "turn", 2 }, { "chop", 3 }, { "water", 25 }, { "suds", 60 }, { "softener", 45 }, { "iron", 30 }, { "load", 8 }, { "wobble", 40 }, { "mix", 55 } } },
        { "Brick In The Drum",     { { "pocket", 4 }, { "pocketLevel", 60 }, { "wobble", 85 }, { "turn", 0 }, { "speed", 55 }, { "chop", 5 }, { "water", 0 }, { "suds", 0 }, { "iron", 50 }, { "load", 8 }, { "mix", 80 } } },
        { "Forgot My Change",      { { "pocket", 1 }, { "pocketLevel", 45 }, { "chop", 3 }, { "water", 20 }, { "iron", 60 }, { "load", 8 }, { "mix", 60 } } },
        { "Bath Time",             { { "programme", 3 }, { "pocket", 3 }, { "pocketLevel", 40 }, { "water", 60 }, { "suds", 100 }, { "softener", 40 }, { "iron", 40 }, { "load", 6 }, { "mix", 55 } } },
        { "Buzzing Drum",          { { "turn", 0 }, { "speed", 900 }, { "chop", 5 }, { "water", 0 }, { "suds", 0 }, { "iron", 0 }, { "load", 6 }, { "wobble", 30 }, { "fresh", 50 }, { "mix", 60 }, { "level", -2 } } },
        { "Washed A Hundred Times",{ { "fade", 55 }, { "chop", 3 }, { "water", 35 }, { "suds", 45 }, { "softener", 30 }, { "iron", 60 }, { "load", 16 }, { "mix", 55 } } },
        { "Call An Engineer",      { { "programme", 11 }, { "chop", 5 }, { "water", 15 }, { "suds", 10 }, { "iron", 100 }, { "insideOut", 60 }, { "wobble", 60 }, { "load", 11 }, { "mix", 100 } } },
    };
    return p;
}
