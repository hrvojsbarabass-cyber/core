#pragma once
#include <core/math.hpp>
#include <core/memory.hpp>
typedef unsigned int VPANEL;
class ISurface {
public:
    void DrawSetColor(int r, int g, int b, int a) {
        Memory::SafeVTableCallVoid(this, 11, r, g, b, a);
    }
    void DrawFilledRect(int x0, int y0, int x1, int y1) {
        Memory::SafeVTableCallVoid(this, 14, x0, y0, x1, y1);
    }
    void DrawOutlinedRect(int x0, int y0, int x1, int y1) {
        Memory::SafeVTableCallVoid(this, 15, x0, y0, x1, y1);
    }
    void DrawLine(int x0, int y0, int x1, int y1) {
        Memory::SafeVTableCallVoid(this, 16, x0, y0, x1, y1);
    }
    void GetScreenSize(int& w, int& h) {
        Memory::SafeVTableCallVoid(this, 44, w, h);
    }
    unsigned long CreateFont() {
        return Memory::SafeVTableCall<unsigned long>(this, 71);
    }
    bool SetFontGlyphSet(unsigned long font, const char* font_name, int tall, int weight, int blur, int scanlines, int flags) {
        return Memory::SafeVTableCall<bool>(this, 72, font, font_name, tall, weight, blur, scanlines, flags);
    }
    void DrawSetTextFont(unsigned long font) {
        Memory::SafeVTableCallVoid(this, 73, font);
    }
    void DrawSetTextColor(int r, int g, int b, int a) {
        Memory::SafeVTableCallVoid(this, 25, r, g, b, a);
    }
    void DrawSetTextPos(int x, int y) {
        Memory::SafeVTableCallVoid(this, 26, x, y);
    }
    void DrawPrintText(const wchar_t* text, int text_len) {
        Memory::SafeVTableCallVoid(this, 28, text, text_len);
    }
    void UnlockCursor() {
        Memory::SafeVTableCallVoid(this, 66);
    }
    void LockCursor() {
        Memory::SafeVTableCallVoid(this, 67);
    }
};
