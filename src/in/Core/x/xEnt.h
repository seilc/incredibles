#ifndef XENT_H
#define XENT_H

#include "xBase.h"
#include "xEntAsset.h"
#include "xCollide.h"
#include "xGridBound.h"
#include "xBound.h"
#include "xShadowSimple.h"
#include "xScene.h"

struct xEnt;
struct xScene;
struct xEntCollis;
struct xEntDriveInfo;

struct xEntFrame
{
    xMat4x3 mat;
    xMat4x3 oldmat;
    xVec3 oldvel;
    xRot oldrot;
    xRot drot;
    xRot rot;
    xVec3 dvel;
    xVec3 vel;
    U32 mode;
    xVec3 dpos;

    const xVec3& getDpos() const
    {
        return dpos;
    }

    xVec3& setDpos()
    {
        return dpos;
    }

    void setDpos(const xVec3& val)
    {
        dpos = val;
    }
};

// GUESSED NAMES
typedef void(*xEntCollisPostCallback)(xEnt*, xScene*, F32, xEntCollis*);
typedef U32(*xEntCollisDepenQueryCallback)(xEnt*, xEnt*, xScene*, F32, xCollis*);

// xEntFrame::mode
// GUESSED NAMES, except k_XENT_SET_ROT
#define k_XENT_SET_POS (1 << 0)
#define k_XENT_SET_DPOS (1 << 1)
#define k_XENT_SET_VEL (1 << 2)
#define k_XENT_SET_DVEL (1 << 3)
#define k_XENT_SET_ROT (1 << 4)
#define k_XENT_SET_DROT (1 << 5)

// GUESSED NAMES
#define k_XENT_DROT_EULER (1 << 10)
#define k_XENT_LOCAL_DPOS (1 << 11)

// xEnt::flags
// GUESSED NAMES
#define k_XENT_IS_VISIBLE ((U8)(1 << 0))
#define k_XENT_IS_STACKED ((U8)(1 << 1))
#define k_XENT_IS_VISIBILITY_CULLED ((U8)(1 << 2))
#define k_XENT_NO_SHADOW ((U8)(1 << 6))
#define k_XENT_IS_HIDDEN ((U8)(1 << 7))

// xEnt::pflags
#define k_XENT_IS_MOVING ((U8)(1 << 0))
#define k_XENT_HAS_VELOCITY ((U8)(1 << 1))
#define k_XENT_HAS_GRAVITY ((U8)(1 << 2))
#define k_XENT_HAS_DRAG ((U8)(1 << 3)) // GUESSED NAME

// xEnt::collType, chkby, penby; xEntCollis::chk, pen
// GUESSED NAMES, except k_XENT_COLLTYPE_TRIG
#define k_XENT_COLLTYPE_NONE ((U8)0)
#define k_XENT_COLLTYPE_TRIG ((U8)(1 << (0)))
#define k_XENT_COLLTYPE_STAT ((U8)(1 << (1)))
#define k_XENT_COLLTYPE_DYN ((U8)(1 << (2)))
#define k_XENT_COLLTYPE_NPC ((U8)(1 << (3)))
#define k_XENT_COLLTYPE_PC ((U8)(1 << (4)))
#define k_XENT_COLLTYPE_ENV ((U8)(1 << (5)))
#define k_XENT_COLLTYPE_UNK_0x80 ((U8)(1 << (7)))

// xEnt::collLev
// GUESSED NAMES
#define k_XENT_COLLLEV_FASTEST 0
#define k_XENT_COLLLEV_AABB 1
#define k_XENT_COLLLEV_SPH 2
#define k_XENT_COLLLEV_OBB 3
#define k_XENT_COLLLEV_BOUND 4
#define k_XENT_COLLLEV_MODEL 5

// xEnt::moreFlags
// GUESSED NAMES, except k_MORE_FLAGS_ANIM_COLL
#define k_MORE_FLAGS_MODEL_COLL ((U8)1<<1)
#define k_MORE_FLAGS_COLL_OFF ((U8)1<<2)
#define k_MORE_FLAGS_THROWABLE ((U8)1<<3)
#define k_MORE_FLAGS_HITTABLE ((U8)1<<4)
#define k_MORE_FLAGS_ANIM_COLL ((U8)1<<5)
#define k_MORE_FLAGS_LEDGE_GRAB ((U8)1<<7)

#define k_XENT_MAX_COLL 18

struct xEntCollis
{
    U8 chk;
    U8 pen;
    U8 env_sidx;
    U8 env_eidx;
    U8 npc_sidx;
    U8 npc_eidx;
    U8 dyn_sidx;
    U8 dyn_eidx;
    U8 stat_sidx;
    U8 stat_eidx;
    U8 idx;
    xCollis colls[k_XENT_MAX_COLL];
    xEntCollisPostCallback post;
    xEntCollisDepenQueryCallback depenq;
};

struct xEntDriveInfo
{
    xMat4x3 driveMat;
    xVec3 centerOffset;
    U32 flags;
};

struct xEntShadow
{
    enum radius_enum
    {
        RADIUS_CACHE,
        RADIUS_RASTER,
        MAX_RADIUS
    };

    xVec3 pos;
    xVec3 vec;
    RpAtomic* shadowModel;
    F32 dst_cast;
    F32 radius[2];
    S32 flg_castOnOneDFF : 1;
    S32 flg_castOnAllDFF : 1;
    S32 flg_disableEnvCast : 1;
    S32 flg_shadowUnused : 29;
};

struct xFFX;
struct xShadowSimpleCache;

// GUESSED NAMES
typedef void(*xEntVisUpdateCallback)(xEnt*);
typedef void(*xEntUpdateCallback)(xEnt*, xScene*, F32);
typedef void(*xEntBoundUpdateCallback)(xEnt*, xVec3*);
typedef void(*xEntMoveCallback)(xEnt*, xScene*, F32, xEntFrame*);
typedef void(*xEntRenderCallback)(xEnt*);
typedef void(*xEntTranslateCallback)(xEnt*, xVec3*, xMat4x3*);

struct xEnt : xBase
{
    struct anim_coll_data;

    xEntAsset* asset;
    U16 idx;
    U8 flags;
    U8 miscflags;
    U8 subType;
    U8 pflags;
    U16 moreFlags;
    U8 _isCulled : 2;
    U8 collisionEventReceived : 2;
#if IN_JUL19 || IN_AUG05 || IN_AUG10
    U8 driving_count;
#else
    U8 driving_count : 7;
    U8 driving_reset : 1;
#endif
    U8 num_ffx;
    U8 collType;
    U8 collLev;
    U8 chkby;
    U8 penby;
    xEntVisUpdateCallback visUpdate;
    xModelInstance* model;
    xModelInstance* collModel;
    xModelInstance* camcollModel;
    xEntUpdateCallback update;
    xEntUpdateCallback endUpdate;
    xEntBoundUpdateCallback bupdate;
    xEntMoveCallback move;
    xEntRenderCallback render;
    xEntFrame* frame;
    xEntCollis* collis;
    xGridBound gridb;
    xBound bound;
    xEntTranslateCallback transl;
    xFFX* ffx;
    xEnt* driver;
    xEnt* driven;
#if IN_JUL19 || IN_AUG05 || IN_AUG10
    S32 driveMode;
#else
    xEntDriveInfo* driveInfo;
#endif
    xShadowSimpleCache* simpShadow;
    xEntShadow* entShadow;
    anim_coll_data* anim_coll;
    void* user_data;
};

struct xEntOpacity
{
    F32 delta_opacity;
    F32 delta_opacity_2;
};

typedef xEnt*(*xEntCollCheckCallback)(xEnt*, xScene*, void*); // GUESSED NAME

void xEntSceneInit();
void xEntSceneExit();
void xEntInit(xEnt* ent, xEntAsset* asset);
void xEntGrowGlobalBoundingBox(const xVec3* pos);
void xEntInitForType(xEnt* ent);
void xEntSetup(xEnt* ent);
void xEntSave(xEnt* ent, xSerial* s);
void xEntLoad(xEnt* ent, xSerial* s);
void xEntReset(xEnt* ent);
xModelInstance* xEntLoadModel(xEnt* ent, RpAtomic* imodel, xModelInstance* reuse_instance);

inline xModelInstance* xEntLoadModel(xEnt* ent, RpAtomic* imodel)
{
    return xEntLoadModel(ent, imodel, NULL);
}

void xEntSetupPipeline(xModelInstance* model);
void xEntSetupPipeline(xSurface* surf, RpAtomic* model);
void xEntRestorePipeline(xModelInstance* model);
void xEntRestorePipeline(xSurface*, RpAtomic* model);
void xEntRender(xEnt* ent);
void xEntUpdate(xEnt* ent, xScene* sc, F32 dt);
void xEntBeginUpdate(xEnt* ent, xScene*, F32 dt);
void xEntEndUpdate(xEnt* ent, xScene* sc, F32 dt);
void xEntDefaultBoundUpdate(xEnt* ent, xVec3* pos);
void xEntDefaultTranslate(xEnt* ent, xVec3* dpos, xMat4x3* dmat);
void xEntMotionToMatrix(xEnt* ent, xEntFrame* frame);
void xEntMove(xEnt* ent, xScene* sc, F32 dt);
void xEntApplyPhysics(xEnt* ent, xScene* sc, F32 dt);
void xEntCollide(xEnt* ent, xScene* sc, F32 dt);
void xEntBeginCollide(xEnt* ent, xScene*, F32);
void xEntEndCollide(xEnt* ent, xScene* sc, F32 dt);
void xEntCollCheckEnv(xEnt* p, xScene* sc);
void xEntCollCheckByGrid(xEnt* p, xScene* sc, xEntCollCheckCallback hitIt);
void xEntCollCheckNPCsByGrid(xEnt* p, xScene* sc, xEntCollCheckCallback hitIt);
xEnt* xEntCollCheckOneEntNoDepen(xEnt* ent, xScene* sc, void* data);
void xEntCollideFloor(xEnt* p, xScene* sc, F32 dt);
void xEntCollideCeiling(xEnt* p, xScene* sc, F32 dt);
void xEntCollideWalls(xEnt* p, xScene* sc, F32 dt);
void xEntSetNostepNormAngle(F32 angle);
xBox* xEntGetAllEntsBox();
void xEntAnimateCollision(xEnt& ent, bool on);
bool xEntValidType(U8 type);
bool xEntTurnToFace(xEnt* ent, const xVec3* target, F32 speedLimit, F32 dt);
void xEntOpacityInit(xEntOpacity* opacity, xEnt* ent);
void xEntOpacityUpdate(xEntOpacity* opacity, xEnt* ent, F32 dt);
void xEntLoadCheckPoint();
void xEntStoreCheckPoint();

inline xVec3* xEntGetCenter(const xEnt* ent)
{
    return xBoundCenter(&ent->bound);
}

inline xVec3* xEntGetPos(const xEnt* ent)
{
    return &xModelGetFrame(ent->model)->pos;
}
inline xVec3* xEntGetFacingDirection(const xEnt* ent)
{
    return &xModelGetFrame(ent->model)->at;
}

inline xMat4x3* xEntGetFrame(const xEnt* ent)
{
    return xModelGetFrame(ent->model);
}

inline U32 xEntGetAnimFlags(const xEnt* ent)
{
    return ent->model->Anim->Single->State->UserFlags;
}
inline void xEntEnable(xEnt* ent)
{
    xBaseEnable(ent);
}
inline void xEntDisable(xEnt* ent)
{
    xBaseDisable(ent);
}
inline U32 xEntIsEnabled(const xEnt* ent)
{
    return xBaseIsEnabled(ent);
}

inline void xEntVisibilityCullOn(xEnt* ent)
{
    ent->flags |= k_XENT_IS_VISIBILITY_CULLED;
    if (ent->visUpdate) {
        ent->visUpdate(ent);
    }
}

inline void xEntVisibilityCullOff(xEnt* ent)
{
    ent->flags &= (U8)~k_XENT_IS_VISIBILITY_CULLED;
    if (ent->visUpdate) {
        ent->visUpdate(ent);
    }
}
inline void xEntShow(xEnt* ent)
{
    ent->flags |= k_XENT_IS_VISIBLE;
    if (ent->visUpdate) {
        ent->visUpdate(ent);
    }
}
inline void xEntHide(xEnt* ent)
{
    ent->flags &= (U8)~k_XENT_IS_VISIBLE;
    if (ent->visUpdate) {
        ent->visUpdate(ent);
    }
}

inline bool xEntMoves(const xEnt& ent)
{
    return ent.pflags & k_XENT_IS_MOVING || ent.collType & (k_XENT_COLLTYPE_DYN | k_XENT_COLLTYPE_NPC | k_XENT_COLLTYPE_PC);
}

inline U32 xEntIsVisible(const xEnt* ent)
{
    return (ent->flags & (k_XENT_IS_VISIBLE | k_XENT_IS_VISIBILITY_CULLED | k_XENT_IS_HIDDEN)) == k_XENT_IS_VISIBLE;
}

#endif
