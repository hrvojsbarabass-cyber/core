#pragma once
#include <cmath>
#include <cfloat>
#include <cstdint>
#include <algorithm>
#include <cstring>
struct Vector2D {
    float x, y;
    Vector2D() : x(0.f), y(0.f) {}
    Vector2D(float x, float y) : x(x), y(y) {}
    float operator[](int i) const { return (&x)[i]; }
    float& operator[](int i) { return (&x)[i]; }
    Vector2D operator+(const Vector2D& v) const { return { x + v.x, y + v.y }; }
    Vector2D operator-(const Vector2D& v) const { return { x - v.x, y - v.y }; }
    Vector2D operator*(float f) const { return { x * f, y * f }; }
    Vector2D operator/(float f) const { return { x / f, y / f }; }
    Vector2D& operator+=(const Vector2D& v) { x += v.x; y += v.y; return *this; }
    Vector2D& operator-=(const Vector2D& v) { x -= v.x; y -= v.y; return *this; }
    Vector2D& operator*=(float f) { x *= f; y *= f; return *this; }
    bool operator==(const Vector2D& v) const { return x == v.x && y == v.y; }
    bool operator!=(const Vector2D& v) const { return !(*this == v); }
    float Length() const { return sqrtf(x * x + y * y); }
    float LengthSqr() const { return x * x + y * y; }
    float DistTo(const Vector2D& v) const { return (*this - v).Length(); }
    bool IsZero() const { return x == 0.f && y == 0.f; }
    Vector2D& NormalizeInPlace() {
        float len = Length();
        if (len != 0.f) { x /= len; y /= len; }
        else { x = y = 0.f; }
        return *this;
    }
};
struct Vector {
    float x, y, z;
    Vector() : x(0.f), y(0.f), z(0.f) {}
    Vector(float x, float y, float z) : x(x), y(y), z(z) {}
    Vector(const float* arr) : x(arr[0]), y(arr[1]), z(arr[2]) {}
    bool IsValid() const { return isfinite(x) && isfinite(y) && isfinite(z); }
    bool IsZero() const { return x == 0.f && y == 0.f && z == 0.f; }
    float operator[](int i) const { return (&x)[i]; }
    float& operator[](int i) { return (&x)[i]; }
    Vector operator+(const Vector& v) const { return { x + v.x, y + v.y, z + v.z }; }
    Vector operator-(const Vector& v) const { return { x - v.x, y - v.y, z - v.z }; }
    Vector operator*(float f) const { return { x * f, y * f, z * f }; }
    Vector operator/(float f) const { return { x / f, y / f, z / f }; }
    Vector operator*(const Vector& v) const { return { x * v.x, y * v.y, z * v.z }; }
    Vector& operator+=(const Vector& v) { x += v.x; y += v.y; z += v.z; return *this; }
    Vector& operator-=(const Vector& v) { x -= v.x; y -= v.y; z -= v.z; return *this; }
    Vector& operator*=(float f) { x *= f; y *= f; z *= f; return *this; }
    Vector& operator/=(float f) { x /= f; y /= f; z /= f; return *this; }
    bool operator==(const Vector& v) const { return x == v.x && y == v.y && z == v.z; }
    bool operator!=(const Vector& v) const { return !(*this == v); }
    float Length() const { return sqrtf(x * x + y * y + z * z); }
    float LengthSqr() const { return x * x + y * y + z * z; }
    float Length2D() const { return sqrtf(x * x + y * y); }
    float Length2DSqr() const { return x * x + y * y; }
    float DistTo(const Vector& v) const { return (*this - v).Length(); }
    float DistToSqr(const Vector& v) const { return (*this - v).LengthSqr(); }
    float Dot(const Vector& v) const { return x * v.x + y * v.y + z * v.z; }
    float Dot(const float* arr) const { return x * arr[0] + y * arr[1] + z * arr[2]; }
    Vector Cross(const Vector& v) const {
        return { y * v.z - z * v.y, z * v.x - x * v.z, x * v.y - y * v.x };
    }
    Vector& NormalizeInPlace() {
        float len = Length();
        if (len != 0.f) { *this *= (1.f / len); }
        else { x = y = z = 0.f; }
        return *this;
    }
    Vector Normalized() const { Vector v = *this; v.NormalizeInPlace(); return v; }
    Vector Clamp() const {
        return {
            (x < -89.f) ? -89.f : (x > 89.f) ? 89.f : x,
            (y < -180.f) ? y + 360.f : (y > 180.f) ? y - 360.f : y,
            (z < -180.f) ? z + 360.f : (z > 180.f) ? z - 360.f : z
        };
    }
    Vector Add(const Vector& v) const { return *this + v; }
    Vector Sub(const Vector& v) const { return *this - v; }
    Vector Mul(float f) const { return *this * f; }
    Vector Div(float f) const { return *this / f; }
};
struct QAngle {
    float pitch, yaw, roll;
    QAngle() : pitch(0.f), yaw(0.f), roll(0.f) {}
    QAngle(float pitch, float yaw, float roll) : pitch(pitch), yaw(yaw), roll(roll) {}
    float operator[](int i) const { return (&pitch)[i]; }
    float& operator[](int i) { return (&pitch)[i]; }
    QAngle operator+(const QAngle& a) const { return { pitch + a.pitch, yaw + a.yaw, roll + a.roll }; }
    QAngle operator-(const QAngle& a) const { return { pitch - a.pitch, yaw - a.yaw, roll - a.roll }; }
    QAngle operator*(float f) const { return { pitch * f, yaw * f, roll * f }; }
    QAngle operator/(float f) const { return { pitch / f, yaw / f, roll / f }; }
    QAngle& operator+=(const QAngle& a) { pitch += a.pitch; yaw += a.yaw; roll += a.roll; return *this; }
    QAngle& operator-=(const QAngle& a) { pitch -= a.pitch; yaw -= a.yaw; roll -= a.roll; return *this; }
    QAngle& operator*=(float f) { pitch *= f; yaw *= f; roll *= f; return *this; }
    bool operator==(const QAngle& a) const { return pitch == a.pitch && yaw == a.yaw && roll == a.roll; }
    bool operator!=(const QAngle& a) const { return !(*this == a); }
    bool IsZero() const { return pitch == 0.f && yaw == 0.f && roll == 0.f; }
    void NormalizeInPlace() {
        while (yaw > 180.f) yaw -= 360.f;
        while (yaw < -180.f) yaw += 360.f;
        while (pitch > 89.f) pitch = 89.f;
        while (pitch < -89.f) pitch = -89.f;
        roll = 0.f;
    }
    QAngle Normalized() const { QAngle a = *this; a.NormalizeInPlace(); return a; }
    void Clamp() {
        pitch = std::clamp(pitch, -89.f, 89.f);
        while (yaw > 180.f) yaw -= 360.f;
        while (yaw < -180.f) yaw += 360.f;
        roll = 0.f;
    }
    float Length() const { return sqrtf(pitch * pitch + yaw * yaw + roll * roll); }
    float DistTo(const QAngle& a) const { return (*this - a).Length(); }
};
struct Color {
    uint8_t r, g, b, a;
    Color() : r(255), g(255), b(255), a(255) {}
    Color(uint8_t r, uint8_t g, uint8_t b, uint8_t a = 255) : r(r), g(g), b(b), a(a) {}
    Color(uint32_t hex) {
        a = (hex >> 24) & 0xFF;
        r = (hex >> 16) & 0xFF;
        g = (hex >> 8) & 0xFF;
        b = (hex >> 0) & 0xFF;
    }
    bool operator==(const Color& c) const { return r == c.r && g == c.g && b == c.b && a == c.a; }
    bool operator!=(const Color& c) const { return !(*this == c); }
    uint32_t ToHex() const { return (uint32_t(a) << 24) | (uint32_t(r) << 16) | (uint32_t(g) << 8) | uint32_t(b); }
    void SetColor(uint8_t _r, uint8_t _g, uint8_t _b, uint8_t _a = 255) { r = _r; g = _g; b = _b; a = _a; }
    Color WithAlpha(uint8_t alpha) const { return Color(r, g, b, alpha); }
    static Color FromHSB(float hue, float saturation, float brightness) {
        float h = hue / 360.f;
        int hi = (int)(h * 6.f);
        float f = h * 6.f - (float)hi;
        float p = brightness * (1.f - saturation);
        float q = brightness * (1.f - f * saturation);
        float t = brightness * (1.f - (1.f - f) * saturation);
        float r, g, b;
        switch (hi % 6) {
        case 0: r = brightness; g = t; b = p; break;
        case 1: r = q; g = brightness; b = p; break;
        case 2: r = p; g = brightness; b = t; break;
        case 3: r = p; g = q; b = brightness; break;
        case 4: r = t; g = p; b = brightness; break;
        case 5: r = brightness; g = p; b = q; break;
        }
        return Color((uint8_t)(r * 255.f), (uint8_t)(g * 255.f), (uint8_t)(b * 255.f));
    }
    static Color White()  { return Color(255, 255, 255); }
    static Color Black()  { return Color(0, 0, 0); }
    static Color Red()    { return Color(255, 0, 0); }
    static Color Green()  { return Color(0, 255, 0); }
    static Color Blue()   { return Color(0, 0, 255); }
    static Color Yellow() { return Color(255, 255, 0); }
};
struct matrix3x4_t {
    float m[3][4];
    matrix3x4_t() { memset(m, 0, sizeof(m)); }
    matrix3x4_t(float m00, float m01, float m02, float m03,
                float m10, float m11, float m12, float m13,
                float m20, float m21, float m22, float m23) {
        m[0][0] = m00; m[0][1] = m01; m[0][2] = m02; m[0][3] = m03;
        m[1][0] = m10; m[1][1] = m11; m[1][2] = m12; m[1][3] = m13;
        m[2][0] = m20; m[2][1] = m21; m[2][2] = m22; m[2][3] = m23;
    }
    void Init(const Vector& xAxis, const Vector& yAxis, const Vector& zAxis, const Vector& vecOrigin) {
        m[0][0] = xAxis.x; m[0][1] = yAxis.x; m[0][2] = zAxis.x; m[0][3] = vecOrigin.x;
        m[1][0] = xAxis.y; m[1][1] = yAxis.y; m[1][2] = zAxis.y; m[1][3] = vecOrigin.y;
        m[2][0] = xAxis.z; m[2][1] = yAxis.z; m[2][2] = zAxis.z; m[2][3] = vecOrigin.z;
    }
    Vector GetOrigin() const { return Vector(m[0][3], m[1][3], m[2][3]); }
    const float* operator[](int i) const { return m[i]; }
    float* operator[](int i) { return m[i]; }
    Vector VectorMul(const Vector& v) const {
        return Vector(
            m[0][0] * v.x + m[0][1] * v.y + m[0][2] * v.z,
            m[1][0] * v.x + m[1][1] * v.y + m[1][2] * v.z,
            m[2][0] * v.x + m[2][1] * v.y + m[2][2] * v.z
        );
    }
    Vector VectorTranslate(const Vector& v) const { return VectorMul(v) + GetOrigin(); }
};
struct VMatrix {
    float m[4][4];
    VMatrix() { memset(m, 0, sizeof(m)); }
    float* operator[](int i) { return m[i]; }
    const float* operator[](int i) const { return m[i]; }
    VMatrix operator*(const VMatrix& o) const {
        VMatrix r;
        for (int i = 0; i < 4; i++)
            for (int j = 0; j < 4; j++)
                r.m[i][j] = m[i][0] * o.m[0][j] + m[i][1] * o.m[1][j] +
                             m[i][2] * o.m[2][j] + m[i][3] * o.m[3][j];
        return r;
    }
    Vector VectorMul(const Vector& v) const {
        return Vector(
            m[0][0] * v.x + m[0][1] * v.y + m[0][2] * v.z + m[0][3],
            m[1][0] * v.x + m[1][1] * v.y + m[1][2] * v.z + m[1][3],
            m[2][0] * v.x + m[2][1] * v.y + m[2][2] * v.z + m[2][3]
        );
    }
    float* Base() { return &m[0][0]; }
    const float* Base() const { return &m[0][0]; }
    bool WorldToScreen(const Vector& world, Vector2D& screen) const {
        float w = m[3][0] * world.x + m[3][1] * world.y + m[3][2] * world.z + m[3][3];
        if (w < 0.001f) return false;
        float invW = 1.f / w;
        float x = m[0][0] * world.x + m[0][1] * world.y + m[0][2] * world.z + m[0][3];
        float y = m[1][0] * world.x + m[1][1] * world.y + m[1][2] * world.z + m[1][3];
        screen.x = (x * invW);
        screen.y = (y * invW);
        return true;
    }
    void Identity() {
        memset(m, 0, sizeof(m));
        m[0][0] = m[1][1] = m[2][2] = m[3][3] = 1.f;
    }
};
class CGlobalVarsBase {
public:
    float realtime;
    int framecount;
    float absoluteframetime;
    float absoluteframestarttimestddev;
    double curtime;
    float frametime;
    int maxClients;
    int tickcount;
    int  reserved_0x24;
    double interval_per_tick;
    float interpolation_amount;
    int simTicksThisFrame;
    int network_protocol;
    int  reserved_0x3C;
    void* pSaveData;
    bool client;
};
static_assert(sizeof(CGlobalVarsBase) == 0x50, "CGlobalVarsBase layout (curtime double + GMod extras) must be 0x50");
