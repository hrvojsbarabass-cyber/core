#pragma once
#include <cmath>
#include "sdk/math/math.hpp"
#include "console.hpp"
namespace SDK {
    inline int MathTest() {
        int pass = 0, fail = 0;
        auto CHECK = [&](const char* name, bool cond) {
            if (cond) pass++;
            else {
                fail++;
                Log(LogLevel::Error, "[math] FAIL: %s", name);
            }
            };
        {
            Vector v0;
            CHECK("Vector default IsZero", v0.IsZero());
            Vector v1(1, 2, 3);
            CHECK("Vector x", v1.x == 1.f);
            CHECK("Vector y", v1.y == 2.f);
            CHECK("Vector z", v1.z == 3.f);
            float arr[] = { 4,5,6 };
            Vector v2(arr);
            CHECK("Vector array ctor", v2.x == 4.f && v2.y == 5.f && v2.z == 6.f);
            CHECK("Vec +", (v1 + v2) == Vector(5, 7, 9));
            CHECK("Vec -", (v1 - v2) == Vector(-3, -3, -3));
            CHECK("Vec *", (v1 * 2.f) == Vector(2, 4, 6));
            CHECK("Vec /", (v1 / 2.f) == Vector(0.5f, 1.f, 1.5f));
            CHECK("Vec *=", (Vector(1, 2, 3) *= 2) == Vector(2, 4, 6));
            CHECK("Vec ==", v1 == Vector(1, 2, 3));
            CHECK("Vec !=", v1 != v2);
            CHECK("Vec LenSqr", v1.LengthSqr() == 14.f);
            CHECK("Vec Len", fabsf(v1.Length() - sqrtf(14.f)) < 0.0001f);
            CHECK("Vec Len2D", fabsf(v1.Length2D() - sqrtf(5.f)) < 0.0001f);
            CHECK("Vec Dist", fabsf(v1.DistTo(v2) - Vector(-3, -3, -3).Length()) < 0.0001f);
            CHECK("Vec Dot", v1.Dot(v2) == 32.f);
            Vector cross = v1.Cross(v2);
            CHECK("Vec Cross x", cross.x == -3);
            CHECK("Vec Cross y", cross.y == 6);
            CHECK("Vec Cross z", cross.z == -3);
            Vector n(5, 0, 0);
            n.NormalizeInPlace();
            CHECK("Vec Norm unit", n == Vector(1, 0, 0));
            Vector n2(0, 0, 0);
            n2.NormalizeInPlace();
            CHECK("Vec Norm zero", n2.IsZero());
            Vector clamped(Vector(-100, 190, -190).Clamp());
            CHECK("Vec Clamp pitch", clamped.x == -89.f);
            CHECK("Vec Clamp yaw", clamped.y == -170.f || clamped.y == 190.f);
            CHECK("Vec IsValid", Vector(1, 2, 3).IsValid());
            CHECK("Vec []", v1[0] == 1.f && v1[1] == 2.f && v1[2] == 3.f);
            Vector unit(0, 0, 1);
            unit.NormalizeInPlace();
            CHECK("Vec Norm already unit", unit == Vector(0, 0, 1));
            Vector zero_cross = Vector(1, 0, 0).Cross(Vector(2, 0, 0));
            CHECK("Vec Cross parallel zero", zero_cross.IsZero());
            Vector div_prec(1, 2, 3);
            Vector div_result = div_prec / 3.f;
            CHECK("Vec / precision", fabsf(div_result.x - 0.333333f) < 0.001f);
            Vector mult_zero(5, 5, 5);
            mult_zero *= 0.f;
            CHECK("Vec *= zero", mult_zero.IsZero());
            Vector a(5, 5, 5), b(5, 5, 5);
            a -= b;
            CHECK("Vec -= same", a.IsZero());
        }
        {
            Vector2D v1(1, 2), v2(3, 4);
            CHECK("V2D +", (v1 + v2) == Vector2D(4, 6));
            CHECK("V2D -", (v1 - v2) == Vector2D(-2, -2));
            CHECK("V2D *", (v1 * 2) == Vector2D(2, 4));
            CHECK("V2D Len", fabsf(v1.Length() - sqrtf(5)) < 0.0001f);
            CHECK("V2D Dist", fabsf(v1.DistTo(v2) - Vector2D(-2, -2).Length()) < 0.0001f);
            Vector2D n(3, 0);
            n.NormalizeInPlace();
            CHECK("V2D Norm", n == Vector2D(1, 0));
            Vector2D nz(0, 0);
            nz.NormalizeInPlace();
            CHECK("V2D Norm zero", nz.IsZero());
        }
        {
            QAngle a1(10, 20, 0);
            CHECK("QAngle +", (a1 + QAngle(5, 5, 0)) == QAngle(15, 25, 0));
            CHECK("QAngle -", (a1 - QAngle(5, 5, 0)) == QAngle(5, 15, 0));
            QAngle a2(0, 190, 0);
            a2.NormalizeInPlace();
            CHECK("QAngle Norm yaw>180", a2.yaw == -170.f);
            QAngle a3(0, -190, 0);
            a3.NormalizeInPlace();
            CHECK("QAngle Norm yaw<-180", a3.yaw == 170.f);
            QAngle a4(100, 0, 0);
            a4.NormalizeInPlace();
            CHECK("QAngle Norm pitch>89", a4.pitch == 89.f);
            QAngle a5(-100, 0, 0);
            a5.NormalizeInPlace();
            CHECK("QAngle Norm pitch<-89", a5.pitch == -89.f);
            QAngle ca(-100, 190, 5);
            ca.Clamp();
            CHECK("QAngle Clamp pitch", ca.pitch == -89.f);
            CHECK("QAngle Clamp yaw", ca.yaw == -170.f);
            CHECK("QAngle Clamp roll", ca.roll == 0.f);
            CHECK("QAngle IsZero", QAngle(0, 0, 0).IsZero());
            CHECK("QAngle !IsZero", !QAngle(1, 0, 0).IsZero());
            QAngle aw1(0, 540, 0);
            aw1.NormalizeInPlace();
            CHECK("QAngle Norm 540->180", aw1.yaw == 180.f);
            QAngle aw2(0, -540, 0);
            aw2.NormalizeInPlace();
            CHECK("QAngle Norm -540->-180", aw2.yaw == -180.f);
            QAngle cl1(89, 180, 0);
            cl1.Clamp();
            CHECK("QAngle Clamp 89/180 intact", cl1.pitch == 89.f && (cl1.yaw == 180.f || cl1.yaw == -180.f));
            QAngle cl2(-89, -180, 0);
            cl2.Clamp();
            CHECK("QAngle Clamp -89/-180 intact", cl2.pitch == -89.f && (cl2.yaw == -180.f || cl2.yaw == 180.f));
        }
        {
            Color c1(255, 128, 0, 64);
            CHECK("Color r", c1.r == 255);
            CHECK("Color g", c1.g == 128);
            CHECK("Color b", c1.b == 0);
            CHECK("Color a", c1.a == 64);
            Color c2(0xFF800040);
            CHECK("Color hex r", c2.r == 0x80);
            CHECK("Color hex g", c2.g == 0x00);
            CHECK("Color hex b", c2.b == 0x40);
            CHECK("Color hex a", c2.a == 0xFF);
            Color c3;
            CHECK("Color default a", c3.a == 255);
            CHECK("Color WithAlpha", Color::White().WithAlpha(128).a == 128);
            CHECK("Color Static White", Color::White() == Color(255, 255, 255));
            CHECK("Color Static Red", Color::Red() == Color(255, 0, 0));
            CHECK("Color Static Green", Color::Green() == Color(0, 255, 0));
            CHECK("Color Static Blue", Color::Blue() == Color(0, 0, 255));
            CHECK("Color == same", Color(255, 128, 0) == Color(255, 128, 0));
            CHECK("Color != diff", Color(255, 0, 0) != Color(0, 255, 0));
            CHECK("Color default alpha", Color().a == 255);
            CHECK("Color HSB red", Color::FromHSB(0, 1, 1) == Color(255, 0, 0));
            CHECK("Color HSB green", Color::FromHSB(120, 1, 1) == Color(0, 255, 0));
            CHECK("Color HSB blue", Color::FromHSB(240, 1, 1) == Color(0, 0, 255));
            CHECK("Color hex 0", Color(0x00000000) == Color(0, 0, 0, 0));
            CHECK("Color hex full", Color(0xFFFFFFFF) == Color(255, 255, 255, 255));
        }
        {
            matrix3x4_t m;
            m.Init(
                Vector(1, 0, 0),
                Vector(0, 1, 0),
                Vector(0, 0, 1),
                Vector(10, 20, 30)
            );
            CHECK("M3x4 origin x", m.GetOrigin().x == 10.f);
            CHECK("M3x4 origin y", m.GetOrigin().y == 20.f);
            CHECK("M3x4 origin z", m.GetOrigin().z == 30.f);
            Vector rotated = m.VectorMul(Vector(1, 0, 0));
            CHECK("M3x4 VectorMul", rotated == Vector(1, 0, 0));
            Vector translated = m.VectorTranslate(Vector(0, 0, 0));
            CHECK("M3x4 VectorTranslate origin", translated == Vector(10, 20, 30));
            matrix3x4_t m2;
            m2.Init(Vector(1, 0, 0), Vector(0, 1, 0), Vector(0, 0, 1), Vector(0, 0, 0));
            Vector rotOnly = m2.VectorTranslate(Vector(1, 2, 3));
            CHECK("M3x4 VectorTranslate", rotOnly == Vector(1, 2, 3));
        }
        {
            VMatrix id, m1, m2;
            id.Identity();
            CHECK("VMatrix Id diag00", id[0][0] == 1.f);
            CHECK("VMatrix Id diag11", id[1][1] == 1.f);
            CHECK("VMatrix Id diag33", id[3][3] == 1.f);
            m1.Identity();
            m2.Identity();
            VMatrix id2 = m1 * m2;
            CHECK("VMatrix Id*Id diag00", id2[0][0] == 1.f);
            CHECK("VMatrix Id*Id diag11", id2[1][1] == 1.f);
            Vector world(0, 0, 100);
            Vector2D screen;
            bool result = m1.WorldToScreen(world, screen);
            CHECK("VMatrix W2S visible", result == true);
            CHECK("VMatrix W2S x", screen.x == 0.f);
            CHECK("VMatrix W2S y", screen.y == 0.f);
            VMatrix proj;
            proj.Identity();
            proj[3][2] = -1.f;
            result = proj.WorldToScreen(Vector(0, 0, 10), screen);
            CHECK("VMatrix W2S hidden", result == false);
            result = proj.WorldToScreen(Vector(0, 0, -10), screen);
            CHECK("VMatrix W2S visible", result == true);
            VMatrix trans;
            trans.Identity();
            trans[0][3] = 10.f;
            VMatrix combined = id * trans;
            Vector combined_result = combined.VectorMul(Vector(1, 2, 3));
            CHECK("VMatrix Mul translate", combined_result == Vector(11, 2, 3));
            VMatrix proj2;
            proj2.Identity();
            proj2[3][3] = 0.f;
            result = proj2.WorldToScreen(Vector(0, 0, 0), screen);
            CHECK("VMatrix W2S w=0", result == false);
            Vector world2(0, 0, 0);
            result = m1.WorldToScreen(world2, screen);
            CHECK("VMatrix W2S origin", result == true && screen.x == 0.f && screen.y == 0.f);
        }
        {
            CHECK("GlobalVars sizeof", sizeof(CGlobalVarsBase) == 0x50);
            CHECK("GlobalVars curtime off", offsetof(CGlobalVarsBase, curtime) == 0x10);
            CHECK("GlobalVars ipt off", offsetof(CGlobalVarsBase, interval_per_tick) == 0x28);
            CHECK("GlobalVars proto off", offsetof(CGlobalVarsBase, network_protocol) == 0x38);
        }
        Log(LogLevel::Info, "[math] %d/%d PASS, %d FAIL", pass, pass + fail, fail);
        if (fail > 0) {
            Log(LogLevel::Warn, "[math] FAILURES DETECTED");
        }
        else {
            Log(LogLevel::Info, "[math] === ALL PASS ===");
        }
        return fail;
    }
}
