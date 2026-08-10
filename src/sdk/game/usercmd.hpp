#pragma once
#include <core/math.hpp>
using CVector = Vector;
using CVector2D = Vector2D;
struct CUserCmd {
    char pad0[0x8];
    int command_number;
    int tick_count;
    CVector viewangles;
    float forwardmove;
    float sidemove;
    float upmove;
    int buttons;
    char impulse;
    int weaponselect;
    int weaponsubtype;
    int random_seed;
    short mousedx;
    short mousedy;
    bool hasbeenpredicted;
};
