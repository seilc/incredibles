#ifndef XVEC3_H
#define XVEC3_H

#include "xMath.h"
#include "iMath.h"

#include <rwcore.h>

struct xVec3
{
    union
    {
        RwV3d m_RwV3d;
        struct
        {
            F32 x, y, z;
        };
        F32 a[3];
    };

    static const xVec3 m_Null;
    static const xVec3 m_Ones;
    static const xVec3 m_NegOnes;
    static const xVec3 m_UnitAxisX;
    static const xVec3 m_UnitAxisY;
    static const xVec3 m_UnitAxisZ;
    static const xVec3 m_HalfVec;
    static const xVec3 m_NegHalfVec;
    static const xVec3 m_DoubleVec;
    static const xVec3 m_NegDoubleVec;

    F32 length() const { return xsqrt(length2()); }
    F32 normalize()
    {
        F32 f = xinvsqrt(length2());
        *this *= f;
        return 1.0f / f;
    }
    xVec3 normal() const
    {
        xVec3 v = *this;
        v.normalize();
        return v;
    }
    F32 length2() const { return x * x + y * y + z * z; }
    F32 distance(const xVec3& c) const { return (c - *this).length(); }
    F32 distance2(const xVec3& c) const { return (c - *this).length2(); }

    void assign(F32 x, F32 y, F32 z) { this->x = x; this->y = y; this->z = z; }
    void assign(F32 xyz) { assign(xyz, xyz, xyz); }

    xVec3 operator+(const xVec3& v) const { xVec3 r = *this; r += v; return r; }
    xVec3 operator-(const xVec3& v) const { xVec3 r = *this; r -= v; return r; }
    xVec3 operator*(F32 s) const { xVec3 r = *this; r *= s; return r; }
    xVec3 operator/(F32 f) const { xVec3 r = *this; r /= f; return r; }
    xVec3 operator-() const { xVec3 r = *this; r.x = -r.x; r.y = -r.y; r.z = -r.z; return r; }
    xVec3& operator+=(const xVec3& v) { x += v.x; y += v.y; z += v.z; return *this; }
    xVec3& operator-=(const xVec3& v) { x -= v.x; y -= v.y; z -= v.z; return *this; }
    xVec3& operator*=(const xVec3& v) { x *= v.x; y *= v.y; z *= v.z; return *this; }
    xVec3& operator+=(F32 f) { x += f; y += f; z += f; return *this; }
    xVec3& operator-=(F32 f) { x -= f; y -= f; z -= f; return *this; }
    xVec3& operator*=(F32 f) { x *= f; y *= f; z *= f; return *this; }
    xVec3& operator/=(F32 f) { F32 i = 1.0f / f; x *= i; y *= i; z *= i; return *this; }
    xVec3& operator=(F32 f) { x = y = z = f; return *this; }
    bool operator==(const xVec3& v) const { return x == v.x && y == v.y && z == v.z; }

    xVec3& cross(const xVec3& c0, const xVec3& c1)
    {
        x = c0.y * c1.z - c1.y * c0.z;
        y = c0.z * c1.x - c1.z * c0.x;
        z = c0.x * c1.y - c1.x * c0.y;
        return *this;
    }

    void cross_xpos(const xVec3& c0) { x = 0.0f; y = c0.z; z = -c0.y; }
    void cross_ypos(const xVec3& c0) { x = -c0.z; y = 0.0f; z = c0.x; }

    F32 dot(const xVec3& c) const { return x * c.x + y * c.y + z * c.z; }
    xVec3& negate() { x = -x; y = -y; z = -z; return *this; }

    xVec3 cross(const xVec3& c) const
    {
        xVec3 v = { y * c.z - c.y * z, z * c.x - c.z * x, x * c.y - c.x * y };
        return v;
    }

    xVec3 get_abs() const { xVec3 temp = *this; return temp.set_abs(); }
    xVec3& set_abs() { x = xabs(x); y = xabs(y); z = xabs(z); return *this; }

    F32 safe_normalize(const xVec3& safety)
    {
        F32 len = length();
        if (len < EPSILON)
            *this = safety;
        else
            *this *= 1.0f / len;
        return len;
    }

    F32 right_normalize() { return safe_normalize(m_UnitAxisX); }
    F32 up_normalize() { return safe_normalize(m_UnitAxisY); }
    void Sub(const xVec3& a, const xVec3& b);
    void Average(const xVec3& a, const xVec3& b, const xVec3& c);
};

F32 xVec3Normalize(xVec3* o, const xVec3* v);
F32 xVec3NormalizeFast(xVec3* o, const xVec3* v); // UNUSED
void xVec3Copy(xVec3* o, const xVec3* v);
F32 xVec3Dot(F32 ax, F32 ay, F32 az, F32 bx, F32 by, F32 bz);
F32 xVec3Dot(const xVec3* a, const xVec3* b);
F32 xVec3Length(const xVec3* v);
F32 xVec3Length(F32 x, F32 y, F32 z);
F32 xVec3LengthFast(const xVec3* v);
void xVec3Cross(xVec3* o, const xVec3* a, const xVec3* b);
void xVec3SMul(xVec3* o, const xVec3* v, F32 s);
void xVec3Sub(xVec3* o, const xVec3* a, const xVec3* b);
void xVec3AddScaled(xVec3* o, const xVec3* v, F32 s);
void xVec3Init(xVec3* o, F32 x, F32 y, F32 z);
void xVec3Init(xVec3& o, F32 x, F32 y, F32 z);
void xVec3AddTo(xVec3& o, const xVec3& v);
void xVec3AddTo(xVec3* o, const xVec3* v);
void xVec3Inv(xVec3* o, const xVec3* v);
void xVec3Inv(xVec3& v);
F32 xVec3Hdng(xVec3* hdng, const xVec3* a, const xVec3* b);
F32 xVec3NormalizeSafe(xVec3& v);
F32 xVec3NormalizeSafe(xVec3& o, const xVec3& v);
F32 xVec3Dist(const xVec3* a, const xVec3* b);
F32 xVec3Dist2(const xVec3* a, const xVec3* b);
void xVec3Lerp(xVec3* o, const xVec3* a, const xVec3* b, F32 f);

// GUESSED NAMES
#define xVec3AddMacro(o, a, b) ((o)->x = (a)->x + (b)->x, (o)->y = (a)->y + (b)->y, (o)->z = (a)->z + (b)->z)
#define xVec3SubMacro(o, a, b) ((o)->x = (a)->x - (b)->x, (o)->y = (a)->y - (b)->y, (o)->z = (a)->z - (b)->z)
#define xVec3AddToMacro(a, b) ((a)->x += (b)->x, (a)->y += (b)->y, (a)->z += (b)->z)
#define xVec3SMulByMacro(v, s) ((v)->x *= (s), (v)->y *= (s), (v)->z *= (s))

// GUESSED NAME
#define xVec3AddScaleMacro(o, a, b, s)          \
{                                               \
    (o)->x = (a)->x + (s) * (b)->x;             \
    (o)->y = (a)->y + (s) * (b)->y;             \
    (o)->z = (a)->z + (s) * (b)->z;             \
}

// GUESSED NAME
#define xVec3NormalizeMacro(o, v, outlen)                                                         \
{                                                                                                 \
    F32 len2 = xsqr((v)->x) + xsqr((v)->y) + xsqr((v)->z);                                        \
    if (xeq(len2, 1.0f, EPSILON)) {                                                               \
        (o)->x = (v)->x;                                                                          \
        (o)->y = (v)->y;                                                                          \
        (o)->z = (v)->z;                                                                          \
        *(outlen) = 1.0f;                                                                         \
    } else if (xeq(len2, 0.0f, EPSILON)) {                                                        \
        (o)->x = 0.0f;                                                                            \
        (o)->y = 1.0f;                                                                            \
        (o)->z = 0.0f;                                                                            \
        *(outlen) = 0.0f;                                                                         \
    } else {                                                                                      \
        *(outlen) = xsqrt(len2);                                                                  \
        F32 len_inv = 1.0f / *(outlen);                                                           \
        (o)->x = (v)->x * len_inv;                                                                \
        (o)->y = (v)->y * len_inv;                                                                \
        (o)->z = (v)->z * len_inv;                                                                \
    }                                                                                             \
}

// GUESSED NAME
#define xVec3NormalizeFastMacro(o, v, outlen)                                                     \
{                                                                                                 \
    F32 len2 = xsqr((v)->x) + xsqr((v)->y) + xsqr((v)->z);                                        \
    if (xeq(len2, 1.0f, EPSILON)) {                                                               \
        (o)->x = (v)->x;                                                                          \
        (o)->y = (v)->y;                                                                          \
        (o)->z = (v)->z;                                                                          \
        *(outlen) = 1.0f;                                                                         \
    } else if (xeq(len2, 0.0f, EPSILON)) {                                                        \
        (o)->x = 0.0f;                                                                            \
        (o)->y = 1.0f;                                                                            \
        (o)->z = 0.0f;                                                                            \
        *(outlen) = 0.0f;                                                                         \
    } else {                                                                                      \
        xsqrtfast(*(outlen), len2);                                                               \
        F32 len_inv = 1.0f / *(outlen);                                                           \
        (o)->x = (v)->x * len_inv;                                                                \
        (o)->y = (v)->y * len_inv;                                                                \
        (o)->z = (v)->z * len_inv;                                                                \
    }                                                                                             \
}

// GUESSED NAME
#define xVec3HdngMacro(o, a, b, outlen)                                                           \
do {                                                                                              \
    F32 dx__ = (b)->x - (a)->x;                                                                   \
    F32 dy__ = (b)->y - (a)->y;                                                                   \
    F32 dz__ = (b)->z - (a)->z;                                                                   \
    F32 dist2 = dx__*dx__ + dy__*dy__ + dz__*dz__;                                                \
    if (xeq(dist2, 1.0f, EPSILON)) {                                                              \
        (o)->x = dx__;                                                                            \
        (o)->y = dy__;                                                                            \
        (o)->z = dz__;                                                                            \
        *(outlen) = 1.0f;                                                                         \
    } else if (xeq(dist2, 0.0f, EPSILON)) {                                                       \
        (o)->x = 0.0f;                                                                            \
        (o)->y = 1.0f;                                                                            \
        (o)->z = 0.0f;                                                                            \
        *(outlen) = 0.0f;                                                                         \
    } else {                                                                                      \
        *(outlen) = xsqrt(dist2);                                                                 \
        F32 dist_inv = 1.0f / *(outlen);                                                          \
        (o)->x = dx__ * dist_inv;                                                                 \
        (o)->y = dy__ * dist_inv;                                                                 \
        (o)->z = dz__ * dist_inv;                                                                 \
    }                                                                                             \
} while (0)

// GUESSED NAME
#define xVec3DistMacro(a, b, outlen)                                                              \
do {                                                                                              \
    F32 dx__ = (a)->x - (b)->x;                                                                   \
    F32 dy__ = (a)->y - (b)->y;                                                                   \
    F32 dz__ = (a)->z - (b)->z;                                                                   \
    *(outlen) = xsqrt(dx__ * dx__ + dy__ * dy__ + dz__ * dz__);                                   \
} while (0)

// GUESSED NAME
#define xVec3Dist2Macro(a, b, outlen)                                                             \
do {                                                                                              \
    F32 dx__ = (a)->x - (b)->x;                                                                   \
    F32 dy__ = (a)->y - (b)->y;                                                                   \
    F32 dz__ = (a)->z - (b)->z;                                                                   \
    *(outlen) = dx__ * dx__ + dy__ * dy__ + dz__ * dz__;                                          \
} while (0)

#define v3dot(a, b) (a##x * b##x + a##y * b##y + a##z * b##z)
#define v3maddto(o, v, s) (o##x += v##x * (s), o##y += v##y * (s), o##z += v##z * (s))
#define v3cross(o, a, b)                        \
    (o##x = a##y * b##z - b##y * a##z, o##y = a##z * b##x - b##z * a##x, o##z = a##x * b##y - b##x * a##y)

#define v3quantize(o, v, t)                                                                       \
{                                                                                                 \
    F32 inv_t = 1.0f / (t);                                                                       \
    if (v##x < 0.0f) {                                                                            \
        o##x = (t) * (S32)(v##x * inv_t - 0.5f);                                                  \
    } else {                                                                                      \
        o##x = (t) * (S32)(v##x * inv_t + 0.5f);                                                  \
    }                                                                                             \
    if (v##y < 0.0f) {                                                                            \
        o##y = (t) * (S32)(v##y * inv_t - 0.5f);                                                  \
    } else {                                                                                      \
        o##y = (t) * (S32)(v##y * inv_t + 0.5f);                                                  \
    }                                                                                             \
    if (v##z < 0.0f) {                                                                            \
        o##z = (t) * (S32)(v##z * inv_t - 0.5f);                                                  \
    } else {                                                                                      \
        o##z = (t) * (S32)(v##z * inv_t + 0.5f);                                                  \
    }                                                                                             \
}

inline void xVec3::Sub(const xVec3& a, const xVec3& b)
{
    x = a.x - b.x;
    y = a.y - b.y;
    z = a.z - b.z;
}

inline void xVec3::Average(const xVec3& a, const xVec3& b, const xVec3& c)
{
    x = (a.x + b.x + c.x) * 0.3333333f;
    y = (a.y + b.y + c.y) * 0.3333333f;
    z = (a.z + b.z + c.z) * 0.3333333f;
}

#include "xVec3Inlines.h"

#endif
