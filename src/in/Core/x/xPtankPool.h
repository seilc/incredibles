#ifndef XPTANKPOOL_H
#define XPTANKPOOL_H

#include "xMath2.h"
#include "xMath3.h"
#include "xColor.h"

#include <rwcore.h>
#include <rpworld.h>
#include <rpptank.h>

// GUESSED NAME
#define xIF_SPHERE_VISIBLE(c, r)                \
    RwSphere worldsph;                          \
    worldsph.center = (c);                      \
    worldsph.radius = (r);                      \
    if (!(RwCameraFrustumTestSphere(xglobals->screen->icam, &worldsph) == rwSPHEREOUTSIDE))

enum { BLOCK_SIZE = 80 };

enum ptank_group_type
{
    PGT_COLOR_MAT,
    PGT_COLOR_MAT_UV2,
    PGT_POS_COLOR_SIZE,
    PGT_POS_COLOR_SIZE_UV2,
    PGT_POS_COLOR_SIZE_ROT,
    PGT_POS_COLOR_SIZE_ROT_UV2,
    MAX_PGT
};

struct ptank_pool
{
    // render_state::flags; ptank_context::flags
    enum
    {
        FLAG_NOZTEST = 0x1,
        FLAG_ZWRITE = 0x2,
        FLAG_ORDERED = 0x4,
        FLAG_BRIGHT = 0x8
    };

    struct render_state
    {
        RwTexture* texture;
        U32 src_blend;
        U32 dst_blend;
        S32 flags;
    };

    render_state rs;
    U32 order_group;
    S32 order_index;
    size_t used;
    RpAtomic* ptank;

    bool valid() const { return ptank != NULL; }

    void reset()
    {
        ptank = NULL;
        used = 0xffff;
    }

    void flush()
    {
        if (valid())
            unlock_block();
    }

    void unlock_block()
    {
        RpPTankAtomicUnlock(ptank);
        RpPTankAtomicSetActiveParticlesCount(ptank, used);
    }

    void grab_block(ptank_group_type type);
};

struct ptank_pool__color_mat : ptank_pool
{
    xColor* color;
    xMat4x3* mat;
    RwInt32 stride_color;
    RwInt32 stride_mat;

    void next()
    {
        if (used >= BLOCK_SIZE) {
            if (valid()) unlock_block();
            grab_block(PGT_COLOR_MAT);
            if (!valid()) {
                return;
            }
            lock_block();
        } else {
            color = (xColor*)((U8*)color + stride_color);
            mat = (xMat4x3*)((U8*)mat + stride_mat);
        }

        used++;
    }

    void lock_block()
    {
        used = 0;

        RpPTankLockStruct ls_color, ls_mat;
        RpPTankAtomicLock(ptank, &ls_color, rpPTANKLFLAGCOLOR, rpPTANKLOCKWRITE);
        RpPTankAtomicLock(ptank, &ls_mat, rpPTANKLFLAGMATRIX, rpPTANKLOCKWRITE);

        color = (xColor*)ls_color.data;
        mat = (xMat4x3*)ls_mat.data;
        stride_color = ls_color.stride;
        stride_mat = ls_mat.stride;
    }
};

#define FPTANK_FIELDS_color_mat(F) F(xColor, color) F(xMat4x3, mat) // GUESSED NAME

struct ptank_pool__color_mat_uv2 : ptank_pool
{
    xColor* color;
    xMat4x3* mat;
    xVec2* uv;
    RwInt32 stride_color;
    RwInt32 stride_mat;
    RwInt32 stride_uv;

    void next()
    {
        if (used >= BLOCK_SIZE) {
            if (valid()) {
                unlock_block();
            }
            grab_block(PGT_COLOR_MAT_UV2);
            if (!valid()) {
                return;
            }
            lock_block();
        } else {
            color = (xColor*)((U8*)color + stride_color);
            mat = (xMat4x3*)((U8*)mat + stride_mat);
            uv = (xVec2*)((U8*)uv + stride_uv);
        }

        used++;
    }

    void lock_block()
    {
        used = 0;

        RpPTankLockStruct ls_color, ls_mat, ls_uv;
        RpPTankAtomicLock(ptank, &ls_color, rpPTANKLFLAGCOLOR, rpPTANKLOCKWRITE);
        RpPTankAtomicLock(ptank, &ls_mat, rpPTANKLFLAGMATRIX, rpPTANKLOCKWRITE);
        RpPTankAtomicLock(ptank, &ls_uv, rpPTANKLFLAGVTX2TEXCOORDS, rpPTANKLOCKWRITE);

        color = (xColor*)ls_color.data;
        mat = (xMat4x3*)ls_mat.data;
        uv = (xVec2*)ls_uv.data;
        stride_color = ls_color.stride;
        stride_mat = ls_mat.stride;
        stride_uv = ls_uv.stride;
    }
};

struct ptank_pool__pos_color_size : ptank_pool
{
#if IN_JUL19
    static ptank_group_type GetType() { return PGT_POS_COLOR_SIZE; }
#else
    enum { GROUP_TYPE = PGT_POS_COLOR_SIZE }; // GUESSED NAME
#endif

    xVec3* pos;
    xColor* color;
    xVec2* size;
    RwInt32 stride_pos;
    RwInt32 stride_color;
    RwInt32 stride_size;

    void next()
    {
        if (used >= BLOCK_SIZE) {
            if (valid()) unlock_block();
            grab_block(PGT_POS_COLOR_SIZE);
            if (!valid()) {
                return;
            }
            lock_block();
        } else {
            pos = (xVec3*)((U8*)pos + stride_pos);
            color = (xColor*)((U8*)color + stride_color);
            size = (xVec2*)((U8*)size + stride_size);
        }

        used++;
    }

    void lock_block()
    {
        used = 0;

        RpPTankLockStruct ls_color, ls_pos, ls_size;
        RpPTankAtomicLock(ptank, &ls_pos, rpPTANKLFLAGPOSITION, rpPTANKLOCKWRITE);
        RpPTankAtomicLock(ptank, &ls_color, rpPTANKLFLAGCOLOR, rpPTANKLOCKWRITE);
        RpPTankAtomicLock(ptank, &ls_size, rpPTANKLFLAGSIZE, rpPTANKLOCKWRITE);

        pos = (xVec3*)ls_pos.data;
        color = (xColor*)ls_color.data;
        size = (xVec2*)ls_size.data;
        stride_pos = ls_pos.stride;
        stride_color = ls_color.stride;
        stride_size = ls_size.stride;
    }
};

#define FPTANK_FIELDS_pos_color_size(F) F(xVec3, pos) F(xColor, color) F(xVec2, size) // GUESSED NAME

struct ptank_pool__pos_color_size_uv2 : ptank_pool
{
#if IN_JUL19
    static ptank_group_type GetType() { return PGT_POS_COLOR_SIZE_UV2; }
#else
    enum { GROUP_TYPE = PGT_POS_COLOR_SIZE_UV2 }; // GUESSED NAME
#endif

    xVec3* pos;
    xColor* color;
    xVec2* size;
    xVec2* uv;
    RwInt32 stride_pos;
    RwInt32 stride_color;
    RwInt32 stride_size;
    RwInt32 stride_uv;

    void next()
    {
        if (used >= BLOCK_SIZE) {
            if (valid()) unlock_block();
            grab_block(PGT_POS_COLOR_SIZE_UV2);
            if (!valid()) {
                return;
            }
            lock_block();
        } else {
            pos = (xVec3*)((U8*)pos + stride_pos);
            color = (xColor*)((U8*)color + stride_color);
            size = (xVec2*)((U8*)size + stride_size);
            uv = (xVec2*)((U8*)uv + stride_uv);
        }

        used++;
    }

    void lock_block()
    {
        used = 0;

        RpPTankLockStruct ls_color, ls_pos, ls_size, ls_uv;
        RpPTankAtomicLock(ptank, &ls_pos, rpPTANKLFLAGPOSITION, rpPTANKLOCKWRITE);
        RpPTankAtomicLock(ptank, &ls_color, rpPTANKLFLAGCOLOR, rpPTANKLOCKWRITE);
        RpPTankAtomicLock(ptank, &ls_size, rpPTANKLFLAGSIZE, rpPTANKLOCKWRITE);
        RpPTankAtomicLock(ptank, &ls_uv, rpPTANKLFLAGVTX2TEXCOORDS, rpPTANKLOCKWRITE);

        pos = (xVec3*)ls_pos.data;
        color = (xColor*)ls_color.data;
        size = (xVec2*)ls_size.data;
        uv = (xVec2*)ls_uv.data;
        stride_pos = ls_pos.stride;
        stride_color = ls_color.stride;
        stride_size = ls_size.stride;
        stride_uv = ls_uv.stride;
    }
};

#define FPTANK_FIELDS_pos_color_size_uv2(F) F(xVec3, pos) F(xColor, color) F(xVec2, size) F(xVec2, uv) // GUESSED NAME

struct ptank_pool__pos_color_size_rot : ptank_pool
{
#if IN_JUL19
    static ptank_group_type GetType() { return PGT_POS_COLOR_SIZE_ROT; }
#else
    enum { GROUP_TYPE = PGT_POS_COLOR_SIZE_ROT };
#endif

    xVec3* pos;
    xColor* color;
    xVec2* size;
    F32* rot;
    RwInt32 stride_pos;
    RwInt32 stride_color;
    RwInt32 stride_size;
    RwInt32 stride_rot;

    void next()
    {
        if (used >= BLOCK_SIZE) {
            if (valid()) unlock_block();
            grab_block(PGT_POS_COLOR_SIZE_ROT);
            if (!valid()) {
                return;
            }
            lock_block();
        } else {
            pos = (xVec3*)((U8*)pos + stride_pos);
            color = (xColor*)((U8*)color + stride_color);
            size = (xVec2*)((U8*)size + stride_size);
            rot = (F32*)((U8*)rot + stride_rot);
        }

        used++;
    }

    void SetRot(F32 newRot)
    {
        *rot = newRot;
    }

    void lock_block()
    {
        used = 0;

        RpPTankLockStruct ls_color, ls_pos, ls_size, ls_rot;
        RpPTankAtomicLock(ptank, &ls_pos, rpPTANKLFLAGPOSITION, rpPTANKLOCKWRITE);
        RpPTankAtomicLock(ptank, &ls_color, rpPTANKLFLAGCOLOR, rpPTANKLOCKWRITE);
        RpPTankAtomicLock(ptank, &ls_size, rpPTANKLFLAGSIZE, rpPTANKLOCKWRITE);
        RpPTankAtomicLock(ptank, &ls_rot, rpPTANKLFLAG2DROTATE, rpPTANKLOCKWRITE);

        pos = (xVec3*)ls_pos.data;
        color = (xColor*)ls_color.data;
        size = (xVec2*)ls_size.data;
        rot = (F32*)ls_rot.data;
        stride_pos = ls_pos.stride;
        stride_color = ls_color.stride;
        stride_size = ls_size.stride;
        stride_rot = ls_rot.stride;
    }
};

struct ptank_pool__pos_color_size_rot_uv2 : ptank_pool
{
    xVec3* pos;
    xColor* color;
    xVec2* size;
    xVec2* uv;
    F32* rot;
    RwInt32 stride_pos;
    RwInt32 stride_color;
    RwInt32 stride_size;
    RwInt32 stride_rot;
    RwInt32 stride_uv;

    void next()
    {
        if (used >= BLOCK_SIZE) {
            if (valid()) unlock_block();
            grab_block(PGT_POS_COLOR_SIZE_ROT_UV2);
            if (!valid()) {
                return;
            }
            lock_block();
        } else {
            pos = (xVec3*)((U8*)pos + stride_pos);
            color = (xColor*)((U8*)color + stride_color);
            size = (xVec2*)((U8*)size + stride_size);
            rot = (F32*)((U8*)rot + stride_rot);
            uv = (xVec2*)((U8*)uv + stride_uv);
        }

        used++;
    }

    void SetRot(F32 newRot)
    {
        *rot = newRot;
    }

    void lock_block()
    {
        used = 0;

        RpPTankLockStruct ls_color, ls_pos, ls_size, ls_rot, ls_uv;
        RpPTankAtomicLock(ptank, &ls_pos, rpPTANKLFLAGPOSITION, rpPTANKLOCKWRITE);
        RpPTankAtomicLock(ptank, &ls_color, rpPTANKLFLAGCOLOR, rpPTANKLOCKWRITE);
        RpPTankAtomicLock(ptank, &ls_size, rpPTANKLFLAGSIZE, rpPTANKLOCKWRITE);
        RpPTankAtomicLock(ptank, &ls_rot, rpPTANKLFLAG2DROTATE, rpPTANKLOCKWRITE);
        RpPTankAtomicLock(ptank, &ls_uv, rpPTANKLFLAGVTX2TEXCOORDS, rpPTANKLOCKWRITE);

        pos = (xVec3*)ls_pos.data;
        color = (xColor*)ls_color.data;
        size = (xVec2*)ls_size.data;
        rot = (F32*)ls_rot.data;
        uv = (xVec2*)ls_uv.data;
        stride_pos = ls_pos.stride;
        stride_color = ls_color.stride;
        stride_size = ls_size.stride;
        stride_rot = ls_rot.stride;
        stride_uv = ls_uv.stride;
    }
};

// GUESSED NAMES
#define _FPTANK_BIND(T, f) T* pool_##f = _fptank_pool.f;
#define _FPTANK_LOAD(T, f) pool_##f = _fptank_pool.f;
#define _FPTANK_STEP(T, f) pool_##f = (T*)((U8*)pool_##f + _fptank_pool.stride_##f);
#define _FPTANK_STORE(T, f) _fptank_pool.f = pool_##f;

// GUESSED NAME
#define FPTANK_BEGIN(type, apool)                                                                 \
    ptank_pool__##type& _fptank_pool = (ptank_pool__##type&)(apool);                              \
    S32 _fptank_used = _fptank_pool.used;                                                         \
    FPTANK_FIELDS_##type(_FPTANK_BIND)

// GUESSED NAME
#define FPTANK_NEXT(type)                       \
    if (_fptank_used >= BLOCK_SIZE) {           \
        _fptank_pool.used = _fptank_used;       \
        _fptank_pool.next();                    \
        _fptank_used = _fptank_pool.used;       \
        FPTANK_FIELDS_##type(_FPTANK_LOAD)      \
        if (!_fptank_pool.valid()) {            \
            break;                              \
        }                                       \
    } else {                                    \
        _fptank_used++;                         \
        FPTANK_FIELDS_##type(_FPTANK_STEP)      \
    }

// GUESSED NAME
#define FPTANK_END(type)                        \
    _fptank_pool.used = _fptank_used;           \
    FPTANK_FIELDS_##type(_FPTANK_STORE)

void xPTankPoolSceneEnter();
void xPTankPoolSceneExit();
void xPTankPoolRender();

#endif
