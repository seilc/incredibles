#ifndef XMATH3_H
#define XMATH3_H

#include "iMath3.h"
#include "xVec3.h"

#if PS2
#define xVEC4ALIGNMENT 16 // GUESSED NAME
#define xQUATALIGNMENT 16 // GUESSED NAME
#else
#define xVEC4ALIGNMENT 4 // GUESSED NAME
#define xQUATALIGNMENT 4 // GUESSED NAME
#endif
#define xMATALIGNMENT 16 // GUESSED NAME

struct xVec4
{
    F32 x, y, z, w;
} ALIGN(xVEC4ALIGNMENT);

struct xFRect
{
    F32 x, y, w, h;
};

struct xLine3
{
    xVec3 p1;
    xVec3 p2;
};

struct xBox
{
    xVec3 upper;
    xVec3 lower;
};

struct xBBox
{
    xVec3 center;
    xBox box;
};

struct xSphere
{
    xVec3 center;
    F32 r;
};

struct xCylinder
{
    xVec3 center;
    F32 r;
    F32 h;
};

struct xCapsule
{
    xVec3 start;
    xVec3 end;
    F32 r;
};

// xRay3::flags
#define XRAY3_USE_MIN (1<<10) // GUESSED NAME
#define XRAY3_USE_MAX (1<<11)

struct xRay3
{
    xVec3 origin;
    xVec3 dir;
    F32 min_t;
    F32 max_t;
    S32 flags;
};

// xIsect::flags
// GUESSED NAMES
#define XISECT_YCODE_SHIFT 4
#define XISECT_ZCODE_SHIFT 8
#define XISECT_REGION_SHIFT 24
#define XISECT_REGION_MASK 0x1F000000
#define XISECT_FACE 0x20000000
#define XISECT_EDGE 0x40000000
#define XISECT_CORNER 0x80000000

struct xIsect
{
    U32 flags;
    F32 penned;
    F32 contained;
    F32 lapped;
    xVec3 point;
    xVec3 norm;
    F32 dist;
};

struct xMat3x3
{
    xVec3 right;
    S32 flags;
    xVec3 up;
    U32 pad1;
    xVec3 at;
    U32 pad2;
} ALIGN(xMATALIGNMENT);

struct xMat4x3 : xMat3x3
{
    xVec3 pos;
    U32 pad3;
} ALIGN(xMATALIGNMENT);

struct xQuat
{
    xVec3 v;
    F32 s;
} ALIGN(xQUATALIGNMENT);

struct xRot
{
    xVec3 axis;
    F32 angle;
};

class xPlane
{
public:
    xVec3 norm;
    F32 d;

    void Init(const xVec3& pt)
    {
        d = norm.dot(pt);
    }

    void Init(const xVec3& normal, const xVec3& pt)
    {
        norm = normal;
        d = norm.dot(pt);
    }

    F32 Dist(const xVec3& pt) const
    {
        return norm.dot(pt) - d;
    }

    void Project(xVec3& proj, const xVec3& pt) const
    {
        Project(proj, pt, Dist(pt));
    }

    void Project(xVec3& proj, const xVec3& pt, F32 dist_above) const
    {
        xVec3AddScaled(proj, pt, norm, -dist_above);
    }
};

extern const xVec3 g_O3;
extern const xVec3 g_X3;
extern const xVec3 g_Y3;
extern const xVec3 g_Z3;
extern const xVec3 g_NX3;
extern const xVec3 g_NY3;
extern const xVec3 g_NZ3;
extern xMat4x3 g_I3;
extern const xQuat g_IQ;

void xMath3Init();
void xLine3VecDist2(const xVec3* p1, const xVec3* p2, const xVec3* v, xIsect* isx);
void xLine3LineMinDist(const xVec3* p1, const xVec3* p2, const xVec3* q1, const xVec3* q2, F32& t, F32& u);
void xLine3TriMinDist(const xVec3* p1, const xVec3* p2, const xVec3* V0, const xVec3* V1, const xVec3* V2, F32& t,
                      F32& u, F32& v);
void xTri3VecMinDist(const xVec3* V0, const xVec3* V1, const xVec3* V2, const xVec3* p, F32& s, F32& t);
S32 xPointInBox(const xBox* b, const xVec3* p);

void xBoxInitBoundOBB(xBox* o, const xBox* b, const xMat4x3* m);
void xBoxInitBoundCapsule(xBox* b, const xCapsule* c);
void xBoxFromCone(xBox& box, const xVec3& center, const xVec3& dir, F32 dist, F32 r1, F32 r2); // UNUSED
void xMat3x3Init(xMat3x3* m, const xVec3* _right, const xVec3* _up, const xVec3* _at);
void xMat3x3Normalize(xMat3x3* o, const xMat3x3* m);
void xMat3x3GetScale(const xMat3x3* m, xVec3* s);
void xMat3x3GetEuler(const xMat3x3* m, xVec3* a);
void xMat4x3MoveLocalRight(xMat4x3* m, F32 mag);
void xMat4x3MoveLocalUp(xMat4x3* m, F32 mag);
void xMat4x3MoveLocalAt(xMat4x3* m, F32 mag);
void xMat3x3Mul(xMat3x3* o, const xMat3x3* a, const xMat3x3* b);
void xMat3x3ScaleC(xMat3x3* m, F32 x, F32 y, F32 z);
void xMat3x3Transpose(xMat3x3* o, const xMat3x3* m);
void xMat3x3Tolocal(xVec3* o, const xMat3x3* m, const xVec3* v);
F32 xMat3x3LookVec(xMat3x3* m, const xVec3* at);
void xMat3x3LookVec2(xMat3x3* m, const xVec3* at);
F32 xMat3x3LookVec4(xMat3x3& mat, F32 at_x, F32 at_y, F32 at_z, const xVec3& hint_right);
F32 xMat3x3LookVec5(xMat3x3& mat, F32 at_x, F32 at_y, F32 at_z, const xVec3& hint_up);
void xMat3x3Euler(xMat3x3* m, const xVec3* ypr);
void xMat3x3Euler(xMat3x3* m, F32 yaw, F32 pitch, F32 roll);
void xMat3x3LMulVec(xVec3* o, const xMat3x3* m, const xVec3* v);
void xQuatInit(xQuat* q, F32 s, const xVec3* v);
void xQuatFromMat(xQuat* q, const xMat3x3* m);
void xQuatFromAxisAngle(xQuat* q, const xVec3* a, F32 t);
void xQuatToMat(const xQuat* q, xMat3x3* m);
void xQuatToAxisAngle(const xQuat* q, xVec3* a, F32* t);
F32 xQuatNormalize(xQuat* o, const xQuat* q);
void xQuatSlerp(xQuat* o, const xQuat* a, const xQuat* b, F32 t);
void xQuatMul(xQuat* o, const xQuat* a, const xQuat* b);
void xQuatDiff(xQuat* o, const xQuat* a, const xQuat* b);
bool xVec3Rotate(xMat3x3* o, const xVec3* a, const xVec3* b, F32 l);
bool xVec3Eq(const xVec3& a, const xVec3& b, F32 tol);
bool xMat4x3Eq(const xMat4x3& a, const xMat4x3& b, F32 tol); // UNUSED

inline void xBoxUnion(xBox& box, const xBox& a, const xBox& b)
{
    box.upper.x = MAX(a.upper.x, b.upper.x);
    box.upper.y = MAX(a.upper.y, b.upper.y);
    box.upper.z = MAX(a.upper.z, b.upper.z);
    box.lower.x = MIN(a.lower.x, b.lower.x);
    box.lower.y = MIN(a.lower.y, b.lower.y);
    box.lower.z = MIN(a.lower.z, b.lower.z);
}

// UNUSED: needed to match (code from BFBB GC)
inline void xBoxFromCircle(xBox& box, const xVec3& center, const xVec3& dir, F32 radius)
{
    xVec3 offset = { radius * xsqrt(1.0f - dir.x * dir.x), radius * xsqrt(1.0f - dir.y * dir.y),
                     radius * xsqrt(1.0f - dir.z * dir.z) };
    xVec3Add(&box.upper, &center, &offset);
    xVec3Sub(&box.lower, &center, &offset);
}

// GUESSED NAME
#define xBoxCenter(o, b)                        \
do {                                            \
    xVec3Add((o), &(b)->lower, &(b)->upper);    \
    xVec3SMul((o), (o), 0.5f);                  \
} while (0)

inline void xRay3Eval(xVec3* o, const xRay3* r, F32 t)
{
    xVec3Copy(o, &r->dir);
    xVec3SMulBy(o, t);
    xVec3AddTo(o, &r->origin);
}

// GUESSED NAME
#define xLine3FromRay(ln, r)                                                                                                                        \
do {                                                                                                                                                \
    if ((r)->flags & XRAY3_USE_MIN) {                                                                                                               \
        xVec3 delta;                                                                                                                                \
        delta.x = (r)->dir.x * (r)->min_t, delta.y = (r)->dir.y * (r)->min_t, delta.z = (r)->dir.z * (r)->min_t;                                    \
        xVec3AddMacro(&(ln).p1, &(r)->origin, &delta);                                                                                              \
    } else {                                                                                                                                        \
        (ln).p1.x = (r)->origin.x, (ln).p1.y = (r)->origin.y, (ln).p1.z = (r)->origin.z;                                                            \
    }                                                                                                                                               \
    if ((r)->flags & XRAY3_USE_MAX) {                                                                                                               \
        F32 len;                                                                                                                                    \
        if ((r)->flags & XRAY3_USE_MIN) {                                                                                                           \
            len = (r)->max_t - (r)->min_t;                                                                                                          \
        } else {                                                                                                                                    \
            len = (r)->max_t;                                                                                                                       \
        }                                                                                                                                           \
        (ln).p2.x = (r)->dir.x * len, (ln).p2.y = (r)->dir.y * len, (ln).p2.z = (r)->dir.z * len;                                                   \
    } else {                                                                                                                                        \
        (ln).p2.x = (r)->dir.x, (ln).p2.y = (r)->dir.y, (ln).p2.z = (r)->dir.z;                                                                     \
    }                                                                                                                                               \
    xVec3AddMacro(&(ln).p2, &(ln).p1, &(ln).p2);                                                                                                    \
} while (0)

inline void xBoxFromLine(xBox& box, const xLine3& line)
{
    box.upper.x = MAX(line.p1.x, line.p2.x);
    box.upper.y = MAX(line.p1.y, line.p2.y);
    box.upper.z = MAX(line.p1.z, line.p2.z);
    box.lower.x = MIN(line.p1.x, line.p2.x);
    box.lower.y = MIN(line.p1.y, line.p2.y);
    box.lower.z = MIN(line.p1.z, line.p2.z);
}

inline void xBoxFromRay(xBox& box, const xRay3& ray)
{
    xLine3 line;
    xLine3FromRay(line, &ray);
    xBoxFromLine(box, line);
}

inline void xBoxFromCapsule(xBox& box, const xVec3& s, const xVec3& e, F32 r)
{
    xVec3& l = box.lower;
    xVec3& u = box.upper;
    if (s.x < e.x) { l.x = s.x; u.x = e.x; }
    else { l.x = e.x; u.x = s.x; }
    if (s.y < e.y) { l.y = s.y; u.y = e.y; }
    else { l.y = e.y; u.y = s.y; }
    if (s.z < e.z) { l.z = s.z; u.z = e.z; }
    else { l.z = e.z; u.z = s.z; }
    l -= r;
    u += r;
}
inline void xBoxFromCapsule(xBox& box, const xCapsule& capsule)
{
    xBoxFromCapsule(box, capsule.start, capsule.end, capsule.r);
}

inline void xMat3x3Copy(xMat3x3* o, const xMat3x3* m)
{
#if PS2
    __asm__ volatile(
        "lq $8, 0(%1)\n"
        "lq $9, 16(%1)\n"
        "lq $10, 32(%1)\n"
        "sq $8, 0(%0)\n"
        "sq $9, 16(%0)\n"
        "sq $10, 32(%0)\n"
        :
        : "r"(o), "r"(m)
        : "$8", "$9", "$10", "memory");
#else
    *o = *m;
#endif
}

inline void xMat3x3SMul(xMat3x3* o, const xMat3x3* m, F32 s)
{
    xVec3SMul(&o->right, &m->right, s);
    xVec3SMul(&o->up, &m->up, s);
    xVec3SMul(&o->at, &m->at, s);
    o->flags = 0;
}

inline void xMat3x3Identity(xMat3x3* m)
{
    xMat3x3Copy(m, &g_I3);
}

void xMat3x3RotC(xMat3x3* m, F32 _x, F32 _y, F32 _z, F32 t);
void xMat3x3RotX(xMat3x3* m, F32 t);
void xMat3x3RotY(xMat3x3* m, F32 t);
void xMat3x3RotZ(xMat3x3* m, F32 t);
void xMat3x3LMulRotY(xMat3x3* o, const xMat3x3* m, F32 t);
void xMat3x3RMulRotY(xMat3x3* o, const xMat3x3* m, F32 t);

inline F32 xMat3x3LookVec3(xMat3x3& mat, const xVec3& at)
{
    F32 mag = at.length();
    if (xfeq0(mag)) { mat = g_I3; return 0.0f; }
    mat.at = at;
    mat.at *= 1.0f / mag;

    F32 ax = xabs(mat.at.x), ay = xabs(mat.at.y), az = xabs(mat.at.z);
    if (ax < ay && ax < az) mat.right.assign(0.0f, mat.at.z, -mat.at.y);
    else if (ay < az) mat.right.assign(-mat.at.z, 0.0f, mat.at.x);
    else mat.right.assign(mat.at.y, -mat.at.x, 0.0f);

    mat.right.normalize();
    mat.up = mat.right.cross(mat.at);

    return mag;
}

inline F32 xMat3x3LookVec4(xMat3x3& mat, const xVec3& at, const xVec3& hint_right)
{
    return xMat3x3LookVec4(mat, at.x, at.y, at.z, hint_right);
}
inline F32 xMat3x3LookAt4(xMat3x3& mat, const xVec3& from, const xVec3& to, const xVec3& hint_right)
{
    return xMat3x3LookVec4(mat, to.x - from.x, to.y - from.y, to.z - from.z, hint_right);
}

inline F32 xMat3x3LookVec5(xMat3x3& mat, const xVec3& at, const xVec3& hint_up)
{
    return xMat3x3LookVec5(mat, at.x, at.y, at.z, hint_up);
}

inline void xMat3x3LookVec(const xVec3& at, xVec3& right, xVec3& up)
{
    if (at.x > 0.8f || at.x < -0.8f) {
        right.cross_ypos(at);
    } else {
        right.cross_xpos(at);
    }

    xVec3NormalizeSafe(right);

    up.cross(at, right);
}

#if IN_JUL19
inline void xMat3x3RotateVec(xVec3& o, const xVec3& dir, const xVec3& v)
{
    o.x = dir.x * v.z;
    o.z = dir.z * v.z;
    o.x += dir.z * v.x;
    o.z -= dir.x * v.z; // BUG: v.x intended
    o.y = v.y;
}
#endif

inline F32 xMat3x3LookAt(xMat3x3* m, const xVec3* from, const xVec3* to)
{
    xVec3 at;
    xVec3Sub(&at, to, from);
    return xMat3x3LookVec(m, &at);
}

inline void xMat3x3RotC(xMat3x3* m, const xVec3* vec_axis, F32 t) { xMat3x3RotC(m, vec_axis->x, vec_axis->y, vec_axis->z, t); }

inline void xMat3x3Rot(xMat3x3* m, const xVec3* a, F32 t)
{
    xMat3x3RotC(m, a->x, a->y, a->z, t);
}

inline void xMat3x3Scale(xMat3x3* m, const xVec3* s)
{
    xMat3x3ScaleC(m, s->x, s->y, s->z);
}

static inline void xMat3x3RMulVec(xVec3* o, const xMat3x3* m, const xVec3* v)
{
#if PS2
    S32 x, y, z;
    __asm__ volatile(
        ".set noreorder\n"
        "lw %0, 0(%5)\n"
        "lw %1, 4(%5)\n"
        "lw %2, 8(%5)\n"
        "pextlw %0, %1, %0\n"
        "pcpyld %0, %2, %0\n"
        "qmtc2 %0, vf1\n"
        "lqc2 vf2, 0(%4)\n"
        "lqc2 vf3, 16(%4)\n"
        "lqc2 vf4, 32(%4)\n"
        "vmulax.xyz ACC, vf2, vf1x\n"
        "vmadday.xyz ACC, vf3, vf1y\n"
        "vmaddz.xyz vf5, vf4, vf1z\n"
        "qmfc2 %0, vf5\n"
        "sw %0, 0(%3)\n"
        "prot3w %0, %0\n"
        "sw %0, 4(%3)\n"
        "prot3w %0, %0\n"
        "sw %0, 8(%3)\n"
        ".set reorder\n"
        : "=&r"(x), "=&r"(y), "=&r"(z)
        : "r"(o), "r"(m), "r"(v)
        : "memory");
#else
    F32 x = m->right.x * v->x + m->up.x * v->y + m->at.x * v->z;
    F32 y = m->right.y * v->x + m->up.y * v->y + m->at.y * v->z;
    F32 z = m->right.z * v->x + m->up.z * v->y + m->at.z * v->z;
    o->x = x, o->y = y, o->z = z;
#endif
}

inline void xMat3x3MulScaleC(xMat3x3* o, const xMat3x3* m, F32 x, F32 y, F32 z)
{
    o->right.assign(m->right.x * x, m->right.y * x, m->right.z * x);
    o->up.assign(m->up.x * y, m->up.y * y, m->up.z * y);
    o->at.assign(m->at.x * z, m->at.y * z, m->at.z * z);
}

inline void xMat3x3MulScaleC(xMat3x3& m, F32 scale)
{
    xVec3ScaleC(m.right, scale);
    xVec3ScaleC(m.up, scale);
    xVec3ScaleC(m.at, scale);
}

inline void xMat3x3MulScale(xMat3x3* o, const xMat3x3* m, xVec3* s)
{
    return xMat3x3MulScaleC(o, m, s->x, s->y, s->z);
}

inline void xMat4x3Copy(xMat4x3* o, const xMat4x3* m)
{
#if PS2
    __asm__ volatile(
        "lq $8, 0(%1)\n"
        "lq $9, 16(%1)\n"
        "lq $10, 32(%1)\n"
        "lq $11, 48(%1)\n"
        "sq $8, 0(%0)\n"
        "sq $9, 16(%0)\n"
        "sq $10, 32(%0)\n"
        "sq $11, 48(%0)\n"
        :
        : "r"(o), "r"(m)
        : "$8", "$9", "$10", "$11", "memory");
#else
    *o = *m;
#endif
}

void xMat4x3Rot(xMat4x3* m, const xVec3* a, F32 t, const xVec3* p);
void xMat4x3Mul(xMat4x3* o, const xMat4x3* a, const xMat4x3* b);

inline void xMat4x3Identity(xMat4x3* m)
{
    xMat4x3Copy(m, &g_I3);
}

inline void xMat4x3RotY(xMat4x3* m, F32 t)
{
    xMat3x3RotY(m, t);
    xVec3Copy(&m->pos, &g_O3);
}

inline void xMat4x3ScaleC(xMat4x3* m, F32 x, F32 y, F32 z)
{
    xMat3x3ScaleC(m, x, y, z);
    xVec3Copy(&m->pos, &g_O3);
}

inline void xMat4x3Scale(xMat4x3* m, const xVec3* s)
{
    xMat4x3ScaleC(m, s->x, s->y, s->z);
}

inline void xMat4x3TranslC(xMat4x3* m, F32 x, F32 y, F32 z)
{
    xMat3x3Identity(m);
    xVec3Init(&m->pos, x, y, z);
}

inline void xMat4x3OrthoInv(xMat4x3* o, const xMat4x3* m)
{
    xVec3 tinv;
    xMat3x3Transpose(o, m);
    xMat3x3RMulVec(&tinv, o, &m->pos);
    xVec3Inv(&o->pos, &tinv);
}

inline void xMat4x3Toworld(xVec3* o, const xMat4x3* m, const xVec3* v)
{
#if PS2
    S32 x, y, z;
    __asm__ volatile(
        ".set noreorder\n"
        "lw %0, 0(%5)\n"
        "lw %1, 4(%5)\n"
        "lw %2, 8(%5)\n"
        "pextlw %0, %1, %0\n"
        "pcpyld %0, %2, %0\n"
        "qmtc2 %0, vf1\n"
        "lqc2 vf2, 0(%4)\n"
        "lqc2 vf3, 16(%4)\n"
        "lqc2 vf4, 32(%4)\n"
        "lqc2 vf5, 48(%4)\n"
        "vmulax.xyz ACC, vf2, vf1x\n"
        "vmadday.xyz ACC, vf3, vf1y\n"
        "vmaddaz.xyz ACC, vf4, vf1z\n"
        "vmaddw.xyz vf1, vf5, vf0w\n"
        "qmfc2 %0, vf1\n"
        "sw %0, 0(%3)\n"
        "prot3w %0, %0\n"
        "sw %0, 4(%3)\n"
        "prot3w %0, %0\n"
        "sw %0, 8(%3)\n"
        ".set reorder\n"
        : "=&r"(x), "=&r"(y), "=&r"(z)
        : "r"(o), "r"(m), "r"(v)
        : "memory");
#else
    xMat3x3RMulVec(o, m, v);
    xVec3AddMacro(o, o, &m->pos);
#endif
}

inline void xMat4x3Tolocal(xVec3* o, const xMat4x3* m, const xVec3* v)
{
    o->x = v->x - m->pos.x;
    o->y = v->y - m->pos.y;
    o->z = v->z - m->pos.z;

    xMat3x3Tolocal(o, m, o);
}

inline void xQuatIdent(xQuat* q)
{
    q->v.x = q->v.y = q->v.z = 0.0f;
    q->s = 1.0f;
}

inline void xQuatCopy(xQuat* o, const xQuat* q)
{
    o->s = q->s;
    o->v.x = q->v.x;
    o->v.y = q->v.y;
    o->v.z = q->v.z;
}

inline void xQuatFromRot(xQuat* q, const xRot* r)
{
    xQuatFromAxisAngle(q, &r->axis, r->angle);
}

inline U32 xQuatEquals(const xQuat* a, const xQuat* b)
{
    return a->s == b->s && xVec3Equals(&a->v, &b->v);
}

inline void xQuatToLookVec(const xQuat* q, xVec3* v)
{
    F32 tx = 2.0f * q->v.x;
    F32 ty = 2.0f * q->v.y;
    F32 tz = 2.0f * q->v.z;
    F32 tsx = tx * q->s;
    F32 tsy = ty * q->s;
    F32 txx = tx * q->v.x;
    F32 txz = tz * q->v.x;
    F32 tyy = ty * q->v.y;
    F32 tyz = tz * q->v.y;
    v->x = txz - tsy;
    v->y = tyz + tsx;
    v->z = 1.0f - txx - tyy;
}

inline F32 xQuatGetAngle(const xQuat* q)
{
    if (q->s > 0.99999f) {
        return 0.0f;
    }

    if (q->s < -0.99999f) {
        return 2.0f * M_PI;
    }

    return 2.0f * xacos(q->s);
}

inline F32 xQuatGetAngleDiff(const xQuat* q0, const xQuat* q1)
{
    F32 s1 = q0->v.dot(q1->v) + q0->s * q1->s;

    if (s1 > -s1) {
        return xacos(s1);
    }
    return xacos(-s1);
}

inline void xQuatAdd(xQuat* o, const xQuat* a, const xQuat* b)
{
    o->s = a->s + b->s;
    xVec3Add(&o->v, &a->v, &b->v);
}

inline void xQuatSMul(xQuat* o, const xQuat* q, F32 s)
{
    o->s = q->s * s;
    xVec3SMul(&o->v, &q->v, s);
}

inline F32 xQuatDot(const xQuat* a, const xQuat* b)
{
    return xVec3Dot(&a->v, &b->v) + a->s * b->s;
}

inline F32 xQuatLength2(const xQuat* q)
{
    return xQuatDot(q, q);
}

inline void xQuatConj(xQuat* o, const xQuat* q)
{
    o->s = q->s;
    xVec3Inv(&o->v, &q->v);
}

inline void xQuatFlip(xQuat* o, const xQuat* q)
{
    o->s = -q->s;
    xVec3Inv(&o->v, &q->v);
}

inline void xRotCopy(xRot* o, const xRot* r)
{
    o->axis.x = r->axis.x;
    o->axis.y = r->axis.y;
    o->axis.z = r->axis.z;
    o->angle = r->angle;
}

#endif
