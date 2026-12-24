#include "xCommon.h"
#include "xVec3.h"

const xVec3 xVec3::m_Null = { 0.0f, 0.0f, 0.0f };
const xVec3 xVec3::m_Ones = { 1.0f, 1.0f, 1.0f };
const xVec3 xVec3::m_NegOnes = { -1.0f, -1.0f, -1.0f };
const xVec3 xVec3::m_UnitAxisX = { 1.0f, 0.0f, 0.0f };
const xVec3 xVec3::m_UnitAxisY = { 0.0f, 1.0f, 0.0f };
const xVec3 xVec3::m_UnitAxisZ = { 0.0f, 0.0f, 1.0f };
const xVec3 xVec3::m_HalfVec = { 0.5f, 0.5f, 0.5f };
const xVec3 xVec3::m_NegHalfVec = { -0.5f, -0.5f, -0.5f };
const xVec3 xVec3::m_DoubleVec = { 2.0f, 2.0f, 2.0f };
const xVec3 xVec3::m_NegDoubleVec = { -2.0f, -2.0f, -2.0f };

F32 xVec3Normalize(xVec3* o, const xVec3* v)
{
    F32 len;
    xVec3NormalizeMacro(o, v, &len);
    return len;
}

#ifndef NO_HACKS
#pragma push
#pragma force_active off
// GUESSED NAME
static void hack_unused_function()
{
    F32 f;
    xsqrtfast(f, 0.0f);
}
#pragma pop
#endif

#if GAMECUBE
asm void xVec3Copy(register xVec3* o, register const xVec3* v)
{
    psq_l f0, xVec3.x(v), 0, 0;
    psq_l f1, xVec3.z(v), 1, 0;
    psq_st f0, xVec3.x(o), 0, 0;
    psq_st f1, xVec3.z(o), 1, 0;
    blr;
}

asm F32 xVec3Dot(register F32 ax, register F32 ay, register F32 az, register F32 bx, register F32 by, register F32 bz)
{
    fmuls f1, ax, bx
    fmadds f1, ay, by, f1
    fmadds f1, az, bz, f1
}

asm F32 xVec3Dot(register const xVec3* a, register const xVec3* b)
{
    psq_l f2, xVec3.y(a), 0, 0;
    psq_l f3, xVec3.y(b), 0, 0;
    ps_mul f2, f2, f3;
    psq_l f5, xVec3.x(a), 0, 0;
    psq_l f4, xVec3.x(b), 0, 0;
    ps_madd f3, f5, f4, f2;
    ps_sum0 f1, f3, f2, f2;
    blr;
}
#endif
