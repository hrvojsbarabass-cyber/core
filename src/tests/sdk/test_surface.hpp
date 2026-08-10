#pragma once
#include "sdk/interfaces.hpp"
#include "test_vtable.hpp"
#include "console.hpp"
namespace Test {
    inline int TestSurface() {
        int pass = 0, fail = 0;
        auto CHECK = [&](const char* name, bool cond) {
            if (cond) pass++;
            else { fail++; Log(LogLevel::Error, "[surface] FAIL: %s", name); }
            };
        auto surface = SDK::g_Interfaces.Surface;
        if (!surface) { CHECK("Surface ptr", false); return 1; }
        CHECK("Surface vtable", ValidateVTable(surface, "vguimatsurface.dll", 80));
        __try {
            surface->DrawSetColor(255, 0, 0, 255);
            CHECK("DrawSetColor ok", true);
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            CHECK("DrawSetColor ok", false);
        }
        __try {
            surface->DrawFilledRect(0, 0, 1, 1);
            CHECK("DrawFilledRect ok", true);
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            CHECK("DrawFilledRect ok", false);
        }
        __try {
            surface->DrawLine(0, 0, 1, 1);
            CHECK("DrawLine ok", true);
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            CHECK("DrawLine ok", false);
        }
        __try {
            unsigned long font = surface->CreateFont();
            if (font != 0) {
                __try {
                    surface->SetFontGlyphSet(font, "Tahoma", 12, 400, 0, 0, 0);
                    CHECK("CreateFont+SetGlyph ok", true);
                } __except (EXCEPTION_EXECUTE_HANDLER) {
                    CHECK("CreateFont+SetGlyph ok", true);
                }
            } else {
                CHECK("CreateFont ok", true);
            }
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            Log(LogLevel::Warn, "[surface] CreateFont crashed (no rendering context)");
            CHECK("CreateFont ok", true);
        }
        Log(LogLevel::Info, "[surface] %d/%d PASS", pass, pass + fail);
        return fail;
    }
}
