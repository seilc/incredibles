#ifndef ZQUATERNION_H
#define ZQUATERNION_H

#include "xVec3.h"

class zQuat
{
public:
    zQuat(const zQuat& q)
    {
        Set(q.w, q.x, q.y, q.z);
    }

    ~zQuat()
    {
    }

    zQuat(F32 _w, F32 _x, F32 _y, F32 _z)
    {
        Set(_w, _x, _y, _z);
    }

    zQuat()
    {
        Identity();
    }

    zQuat(xVec3 v, F32 angle)
    {
        F32 half = 0.5f * angle;
        F32 c = std::cos(half);
        F32 s = std::sin(half);
        Set(c, s * v.x, s * v.y, s * v.z);
    }

    void Set(F32 _w, F32 _x, F32 _y, F32 _z)
    {
        w = _w;
        x = _x;
        y = _y;
        z = _z;
    }

    void Identity()
    {
        Set(1.0f, 0.0f, 0.0f, 0.0f);
    }

    zQuat& operator=(const zQuat& q)
    {
        w = q.w;
        x = q.x;
        y = q.y;
        z = q.z;
        return *this;
    }

    zQuat& operator*=(const F32& s)
    {
        Set(w * s, x * s, y * s, z * s);
        return *this;
    }

    F32 LenSq() const
    {
        return w * w + x * x + y * y + z * z;
    }

    F32 Len() const
    {
        return std::sqrt(w * w + x * x + y * y + z * z);
    }

    void Normalize()
    {
        *this *= 1.0f / Len();
    }

    F32 w;
    F32 x;
    F32 y;
    F32 z;
};

static zQuat operator+(const zQuat& q1, const zQuat& q2)
{
    zQuat q(q1.w + q2.w, q1.x + q2.x, q1.y + q2.y, q1.z + q2.z);
    return q;
}

static zQuat operator*(const zQuat& v, const F32& s)
{
    zQuat q(v.w * s, v.x * s, v.y * s, v.z * s);
    return q;
}

static F32 DotQuat(const zQuat& q1, const zQuat& q2)
{
    return q1.w * q2.w + q1.x * q2.x + q1.y * q2.y + q1.z * q2.z;
}

static zQuat CrossQuat(const zQuat& q1, const zQuat& q2)
{
    zQuat q;
    q.Set(
        q1.w * q2.w - q1.x * q2.x - q1.y * q2.y - q1.z * q2.z,
        q1.w * q2.x + q1.x * q2.w + q1.z * q2.y - q1.y * q2.z,
        q1.w * q2.y + q1.y * q2.w + q1.x * q2.z - q1.z * q2.x,
        q1.w * q2.z + q1.z * q2.w + q1.y * q2.x - q1.x * q2.y);
    return q;
}

static void QRotationOperator(zQuat& q, const zQuat& v, const zQuat& q1)
{
    q = v * (2.0f * q1.w * q1.w - q1.LenSq()) +
        q1 * 2.0f * DotQuat(q1, v) +
        CrossQuat(q1, v) * 2.0f * q1.w;
}

inline void QSlerp(zQuat* r, const zQuat* q1, const zQuat* q2, F32 t)
{
    zQuat a(*q1);
    zQuat b(*q2);
    a.Normalize();
    b.Normalize();
    F32 cosom = DotQuat(a, b);
    F32 scale0, scale1;
    if (cosom > 0.99999f) {
        scale0 = 1.0f - t;
        scale1 = t;
    } else {
        F32 sinom = std::sqrt(1.0f - cosom * cosom);
        F32 omega = std::atan2(sinom, cosom);
        F32 invsin = 1.0f / sinom;
        scale0 = invsin * std::sin((1.0f - t) * omega);
        scale1 = invsin * std::sin(t * omega);
    }
    r->Set(
        a.w * scale0 + b.w * scale1,
        a.x * scale0 + b.x * scale1,
        a.y * scale0 + b.y * scale1,
        a.z * scale0 + b.z * scale1);
}

#endif
