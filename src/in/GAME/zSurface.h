#ifndef ZSURFACE_H
#define ZSURFACE_H

#include "xVec3.h"
#include "zSurfAsset.h"

struct xBase;
struct xCollis;
struct xModelInstance;
struct RwTexture;
struct xSurface;
struct xSweptSphere;
struct xSerial;
struct xScene;

struct zSurfacePropTexAnim
{
    U16 mode;
    F32 speed;
    F32 frame;
    U32 group;
    U32 group_idx;
    xBase* group_ptr;
#if !IN_JUL19
    RwTexture** txtr_animList;
#endif
};

struct zSurfacePropUVFX
{
    S32 mode;
    F32 rot;
    F32 rot_spd;
    F32 minmax_timer[2];
    xVec3 trans;
    xVec3 trans_spd;
    xVec3 scale;
    xVec3 scale_spd;
    xVec3 min;
    xVec3 max;
    xVec3 minmax_spd;
};

// zSurfaceProps::texanim_flags
#define SURF_TEXANIM_ON 0x1
#define SURF_TEXANIM_ON2 0x2

// zSurfaceProps::uvfx_flags
#define UVANIM_FLAG_ON 0x1
#define UVANIM_FLAG_ON2 0x2

struct zSurfaceProps
{
    zSurfAssetIN* asset;
    U32 texanim_flags;
    zSurfacePropTexAnim texanim[2];
    U32 uvfx_flags;
    zSurfacePropUVFX uvfx[2];
#if !IN_JUL19
    RwTexture* txtr_matFXDualMap;
#endif
};

#define zSurfaceGetProps(surf) ((zSurfaceProps*)((surf)->moprops)) // GUESSED NAME

void zSurfaceInit();
void zSurfaceRegisterMapper(U32 assetId);
void zSurfaceExit();
void zSurfaceResetSurface(xSurface* surf);
xSurface* zSurfaceGetSurface(U32 mat_id);
xSurface* zSurfaceGetSurface(U32 oid, void* optr, xModelInstance* mptr);
xSurface* zSurfaceGetSurface(const xSweptSphere* sphere);
xSurface* zSurfaceGetSurface(const xCollis* coll);
bool zSurfaceOutOfBounds(const xSurface& s);
F32 zSurfaceGetSlideStartAngle(const xSurface* surf); // UNUSED
S32 zSurfaceGetDamageType(const xSurface* surf);
void zSurfaceSlicken(xSurface* surf, S32 dslick); // UNUSED
void zSurfaceSave(xSurface* ent, xSerial* s);
void zSurfaceLoad(xSurface* ent, xSerial* s);
void zSurfaceSetup(xSurface* s);
void zSurfaceUpdate(xBase* to, xScene* sc, F32 dt);
xSurface& zSurfaceGetDefault();
inline void zSurfaceUpdateTextureAnim(F32 dt, xSurface*, zSurfaceProps* moprops);

#endif
