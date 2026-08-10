#pragma once
#include <cstdint>
namespace generated::vstdlib {
    constexpr uintptr_t ConVar_vtable = 0x39290;
    constexpr int ConVar_GetFloat           = 12;
    constexpr int ConVar_GetInt             = 13;
    constexpr int ConVar_SetValueString     = 14;
    constexpr int ConVar_SetValueFloat      = 15;
    constexpr int ConVar_SetValueInt        = 16;
    constexpr int ConVar_ClampValue         = 18;
    constexpr int ConVar_ChangeStringValue  = 19;
    constexpr uintptr_t ConVar_Name             = 0x18;
    constexpr uintptr_t ConVar_HelpText         = 0x20;
    constexpr uintptr_t ConVar_Flags            = 0x28;
    constexpr uintptr_t ConVar_Parent           = 0x38;
    constexpr uintptr_t ConVar_DefaultValue     = 0x40;
    constexpr uintptr_t ConVar_StringValue      = 0x48;
    constexpr uintptr_t ConVar_StringLength     = 0x50;
    constexpr uintptr_t ConVar_FloatValue       = 0x54;
    constexpr uintptr_t ConVar_IntValue         = 0x58;
    constexpr uintptr_t ConVar_HasMin           = 0x60;
    constexpr uintptr_t ConVar_MinVal           = 0x64;
    constexpr uintptr_t ConVar_HasMax           = 0x68;
    constexpr uintptr_t ConVar_MaxVal           = 0x6C;
    constexpr uintptr_t ConVar_Callbacks        = 0x70;
    constexpr uintptr_t ConVar_CallbackCount    = 0x80;
}
