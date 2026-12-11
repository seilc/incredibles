#include "xCommon.h"
#include "zSurface.h"

#include "xBase.h"
#include "xCollide.h"
#include "xCollideSweptSphere.h"
#include "xEvent.h"
#include "xGroup.h"
#include "xMath.h"
#include "xModel.h"
#include "xRand.h"
#include "xstransvc.h"
#include "xSurface.h"
#include "zMain.h"
#include "zScene.h"

#include <string.h>

#define MAX_MAPPER 20

struct zMaterialMapAsset
{
    U32 id;
    U32 count;
};

struct zMaterialMapEntry
{
    U32 surfaceAssetID;
    U32 materialIndex;
};

static zSurfaceProps* zsps;
static S32 sMapperCount;
static zMaterialMapAsset* sMapper[MAX_MAPPER] = {};
static xSurface sDefaultSurface;
static zSurfaceProps sDefaultSurfaceProps;
static zSurfAssetIN sDefaultSurfaceAsset;
static xSurface* pDefaultSurface;

static void zSurfaceEventCB(xBase*, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32);
static void zSurfaceInitDefaultSurface();

void zSurfaceInit()
{
    U32 size;
    U16 nsurfs = xSTAssetCountByType('SURF');

    xSurfaceInit(nsurfs);
    zSurfAssetIN* defaultAsset = (zSurfAssetIN*)xSTFindAsset(0x58DA240E);
    if (nsurfs) {
        zsps = (zSurfaceProps*)xMEMALLOC(nsurfs * sizeof(zSurfaceProps), 0);

        for (U16 i = 0; i < nsurfs; i++) {
            zSurfAssetIN* asset;
            xSurface* surf = xSurfaceGetByIdx(i);

            zSurfaceProps* moprops = &zsps[i];
            surf->moprops = moprops;

            asset = (zSurfAssetIN*)xSTFindAssetByType('SURF', i, &size);
            if (asset == defaultAsset) {
                pDefaultSurface = surf;
            }
            moprops->asset = asset;

            xBaseInit(surf, asset);
            if (surf->linkCount)
                surf->link = (xLinkAsset*)(asset + 1);
            else
                surf->link = NULL;
            surf->eventFunc = zSurfaceEventCB;

            surf->friction = asset->friction;
            surf->state = asset->on ? 0 : 1;

            moprops->uvfx_flags = asset->uvfx_flags;
            moprops->texanim_flags = asset->texture_anim_flags;
            for (S32 j = 0; j < 2; j++) {
                moprops->texanim[j].mode = asset->texture_anim[j].mode;
                moprops->texanim[j].speed = asset->texture_anim[j].speed;
                moprops->texanim[j].group = asset->texture_anim[j].group;
                moprops->texanim[j].group_idx = 0;

                moprops->uvfx[j].mode = asset->uvfx[j].mode;
                // BUG: inverted clamps, before rot is copied
                if (moprops->uvfx[j].rot <= 360.0f) {
                    moprops->uvfx[j].rot = 360.0f;
                }
                if (moprops->uvfx[j].rot >= 0.0f) {
                    moprops->uvfx[j].rot = 0.0f;
                }
                moprops->uvfx[j].rot = asset->uvfx[j].rot;
                moprops->uvfx[j].rot_spd = asset->uvfx[j].rot_spd;
                moprops->uvfx[j].trans = asset->uvfx[j].trans;
                moprops->uvfx[j].trans_spd = asset->uvfx[j].trans_spd;
                moprops->uvfx[j].scale = asset->uvfx[j].scale;
                moprops->uvfx[j].scale_spd = asset->uvfx[j].scale_spd;
                moprops->uvfx[j].min = asset->uvfx[j].min;
                moprops->uvfx[j].max = asset->uvfx[j].max;
                moprops->uvfx[j].minmax_spd = asset->uvfx[j].minmax_spd;
                moprops->uvfx[j].minmax_timer[0] = 0.0f;
                moprops->uvfx[j].minmax_timer[1] = 0.0f;
            }
        }
    } else {
        zsps = NULL;
    }

    if (!pDefaultSurface) {
        zSurfaceInitDefaultSurface();
        pDefaultSurface = &sDefaultSurface;
    }
}

static void zSurfaceInitDefaultSurface()
{
    memset(&sDefaultSurfaceAsset, 0, sizeof(sDefaultSurfaceAsset));
    memset(&sDefaultSurfaceProps, 0, sizeof(sDefaultSurfaceProps));

    sDefaultSurface.friction = 1.0f;
    sDefaultSurface.state = 0;
    sDefaultSurface.moprops = &sDefaultSurfaceProps;
    sDefaultSurfaceProps.asset = &sDefaultSurfaceAsset;

    sDefaultSurfaceAsset.game_damage_type = 0;
    sDefaultSurfaceAsset.game_sticky = 0;
    sDefaultSurfaceAsset.game_damage_flags = 0;
    sDefaultSurfaceAsset.sld_start = 20;
    sDefaultSurfaceAsset.sld_stop = 10;
    sDefaultSurfaceAsset.phys_flags = 0;
    sDefaultSurfaceAsset.friction = 1.0f;
    sDefaultSurfaceAsset.oob_delay = -1.0f;
}

void zSurfaceRegisterMapper(U32 assetId)
{
    if (sMapperCount < MAX_MAPPER && assetId) {
        sMapper[sMapperCount] = (zMaterialMapAsset*)xSTFindAsset(assetId);

        if (sMapper[sMapperCount]) {
            sMapperCount++;
        }
    }
}

void zSurfaceExit()
{
    xSurfaceExit();

    sMapperCount = 0;
}

void zSurfaceResetSurface(xSurface* surf)
{
    xSurfaceReset(surf);

    surf->friction = ((zSurfaceProps*)surf->moprops)->asset->friction;
}

xSurface* zSurfaceGetSurface(U32 mat_id)
{
    for (S32 map = 0; map < sMapperCount; map++) {
        zMaterialMapAsset* mapper = sMapper[map];

        if (mapper) {
            for (U16 i = 0; i < mapper->count; i++) {
                zMaterialMapEntry* entry = &((zMaterialMapEntry*)(mapper + 1))[i];
                if (entry->materialIndex == mat_id) {
                    U16 nsurfs = xSurfaceGetNumSurfaces();

                    for (U16 j = 0; j < nsurfs; j++) {
                        xSurface* surf = xSurfaceGetByIdx(j);
                        if (surf->id == entry->surfaceAssetID) {
                            return surf;
                        }
                    }
                }
            }
        }
    }

    return pDefaultSurface;
}

xSurface* zSurfaceGetSurface(U32 oid, void* optr, xModelInstance* mptr)
{
    xSurface* surf = NULL;
    if (optr) {
        if (mptr) {
            surf = mptr->Surf;
        }
    } else {
        surf = zSurfaceGetSurface(oid);
    }

    if (surf) {
        return surf;
    }

    return pDefaultSurface;
}

xSurface* zSurfaceGetSurface(const xSweptSphere* sphere)
{
    if (sphere->hitIt || sphere->init_collide) {
        xSurface* surf = NULL;
        if (sphere->optr) {
            if (sphere->mptr) {
                surf = sphere->mptr->Surf;
            }
        } else {
            surf = zSurfaceGetSurface(sphere->oid);
        }
        if (surf) {
            return surf;
        }
    }

    return pDefaultSurface;
}

xSurface* zSurfaceGetSurface(const xCollis* coll)
{
    xSurface* surf = NULL;

    if (coll->flags & k_HIT_IT) {
        if (coll->optr) {
            if (coll->mptr) {
                surf = coll->mptr->Surf;
            }
        } else {
            surf = zSurfaceGetSurface(coll->oid);
        }
    }

    if (surf) {
        return surf;
    }

    return pDefaultSurface;
}

bool zSurfaceOutOfBounds(const xSurface& s)
{
    if (s.moprops) {
        zSurfAssetIN* a = ((zSurfaceProps*)s.moprops)->asset;
        return (a->phys_flags & k_ZSURFASSETBASE_OOB) != 0;
    }

    return false;
}

// UNUSED: needed to match (code from TSSM GC, BFBB GC)
F32 zSurfaceGetSlideStartAngle(const xSurface* surf)
{
    if (surf->moprops) {
        zSurfAssetIN* sass = ((zSurfaceProps*)surf->moprops)->asset;
        return DEG2RAD(sass->sld_start);
    } else {
        return DEG2RAD(20.0f);
    }
}

S32 zSurfaceGetDamageType(const xSurface* surf)
{
    if (surf->moprops) {
        zSurfAssetIN* sass = ((zSurfaceProps*)surf->moprops)->asset;
        return sass->game_damage_type;
    }

    return 0;
}

// UNUSED: needed to match (speculative code)
void zSurfaceSlicken(xSurface* surf, S32 dslick)
{
    S32 slickness = (S32)(1.0f / surf->friction) + dslick;
    if (slickness < 1) {
        slickness = 1;
    }

    surf->friction = 1.0f / slickness;
}

void zSurfaceSave(xSurface* ent, xSerial* s)
{
    xSurfaceSave(ent, s);
}

void zSurfaceLoad(xSurface* ent, xSerial* s)
{
    xSurfaceLoad(ent, s);
}

#if !IN_JUL19
inline void CacheTextureRefs(zSurfacePropTexAnim* texanim)
{
    texanim->txtr_animList = NULL;

    xGroup* grp = (xGroup*)texanim->group_ptr;
    if (!grp) {
        return;
    }

    U32 num_items = xGroupGetCount(grp);
    if (num_items < 1) {
        return;
    }

    U32 amt = num_items * sizeof(RwTexture*);
    void* mem = xMEMALLOC(amt, 0);
    memset(mem, 0, amt);
    texanim->txtr_animList = (RwTexture**)mem;

    for (S32 i = 0; i < (S32)num_items; i++) {
        U32 aid_item = xGroupGetItem(grp, i);
        if (!aid_item)
            continue;

        void* memptr = xSTFindAsset(aid_item);
        if (!memptr) {
            continue;
        }

        RwTexture* txtr = (RwTexture*)memptr;
        texanim->txtr_animList[i] = txtr;
    }
}
#endif

void zSurfaceSetup(xSurface* s)
{
    zSurfaceProps* pp = (zSurfaceProps*)s->moprops;

    if (pp) {
        for (S32 i = 0; i < 2; i++) {
            pp->texanim[i].group_ptr = NULL;

            if (!pp->texanim[i].group) {
                continue;
            }

            pp->texanim[i].group_ptr = zSceneFindObject(pp->texanim[i].group);

#if !IN_JUL19
            if (!pp->texanim[i].group_ptr) {
                continue;
            }

            CacheTextureRefs(&pp->texanim[i]);
#endif
        }

#if !IN_JUL19
        if (pp->asset->matfx.dualmapID) {
            void* memptr = xSTFindAsset(pp->asset->matfx.dualmapID);
            pp->txtr_matFXDualMap = (RwTexture*)memptr;
        }
#endif
    }
}

void zSurfaceUpdate(xBase* to, xScene* sc, F32 dt)
{
    xSurface* t = (xSurface*)to;
    zSurfaceProps* moprops = (zSurfaceProps*)t->moprops;

    zSurfaceUpdateTextureAnim(dt, t, moprops);
}

static void zSurfaceEventCB(xBase*, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32)
{
    xSurface* t = (xSurface*)to;

    switch (toEvent) {
    case eEventOn:
        t->state = 0;
        break;
    case eEventOff:
        t->state = 1;
        break;
    case eEventToggle:
        if (t->state == 0) {
            t->state = 1;
        } else {
            t->state = 0;
        }
        break;
    case eEventReset:
        zSurfaceResetSurface(t);
        t->state = 0;
        break;
    case eEventTextureAnimateOn:
        if (t->moprops) {
            zSurfaceProps* p = (zSurfaceProps*)t->moprops;
            if (toParam[3] == 0.0f)
                p->texanim_flags |= SURF_TEXANIM_ON;
            else
                p->texanim_flags |= SURF_TEXANIM_ON2;
        }
        break;
    case eEventTextureAnimateStep:
        if (t->moprops) {
            zSurfaceProps* p = (zSurfaceProps*)t->moprops;
            if (p->texanim_flags & SURF_TEXANIM_ON) {
                if (toParam[3] == 0.0f)
                    p->texanim[0].frame += toParam[0];
                else
                    p->texanim[1].frame += toParam[0];
            }
        }
        break;
    case eEventTextureAnimateOff:
        if (t->moprops) {
            zSurfaceProps* p = (zSurfaceProps*)t->moprops;
            if (toParam[3] == 0.0f) {
                FLAG_REMOVE(p->texanim_flags, SURF_TEXANIM_ON);
            } else {
                FLAG_REMOVE(p->texanim_flags, SURF_TEXANIM_ON2);
            }
        }
        break;
    case eEventTextureAnimateToggle:
        if (t->moprops) {
            zSurfaceProps* p = (zSurfaceProps*)t->moprops;
            if (toParam[3] == 0.0f) {
                if (p->texanim_flags & SURF_TEXANIM_ON) {
                    FLAG_REMOVE(p->texanim_flags, SURF_TEXANIM_ON);
                } else {
                    p->texanim_flags |= SURF_TEXANIM_ON;
                }
            } else {
                if (p->texanim_flags & SURF_TEXANIM_ON2) {
                    FLAG_REMOVE(p->texanim_flags, SURF_TEXANIM_ON2);
                } else {
                    p->texanim_flags |= SURF_TEXANIM_ON2;
                }
            }
        }
        break;
    case eEventSetTextureAnimGroup:
        if (t->moprops) {
            zSurfaceProps* p = (zSurfaceProps*)t->moprops;
            if (toParamWidget) {
                S32 idx;
                if (toParam[3] == 0.0f)
                    idx = 0;
                else
                    idx = 1;
                p->texanim[idx].group = toParamWidget->id;
                p->texanim[idx].group_ptr = toParamWidget;
            } else {
                if (toParam[3] == 0.0f) {
                    p->texanim[0].group = 0;
                    p->texanim[0].group_ptr = NULL;
                } else {
                    p->texanim[1].group = 0;
                    p->texanim[1].group_ptr = NULL;
                }
            }
        }
        break;
    case eEventSetTextureAnimSpeed:
        if (t->moprops) {
            zSurfaceProps* p = (zSurfaceProps*)t->moprops;
            if (toParam[3] == 0.0f)
                p->texanim[0].speed = toParam[0];
            else
                p->texanim[1].speed = toParam[0];
        }
        break;
    }
}

xSurface& zSurfaceGetDefault()
{
    return *pDefaultSurface;
}

inline void zSurfaceUpdateTextureAnim(F32 dt, xSurface*, zSurfaceProps* moprops)
{
    F32 timestep_forUV = dt;
    S32 j;
    xVec3 d;

    for (j = 0; j < 2; j++) {
        if (j == 0 && !(moprops->uvfx_flags & UVANIM_FLAG_ON)) continue;
        if (j == 1 && !(moprops->uvfx_flags & UVANIM_FLAG_ON2)) {
            continue;
        }

        switch (moprops->uvfx[j].mode) {
        case 0:
            moprops->uvfx[j].rot += moprops->uvfx[j].rot_spd * dt;
            while (moprops->uvfx[j].rot >= 360.0f)
                moprops->uvfx[j].rot -= 360.0f;
            while (moprops->uvfx[j].rot < 0.0f)
                moprops->uvfx[j].rot += 360.0f;

            xVec3SMul(&d, &moprops->uvfx[j].trans_spd, timestep_forUV);
            xVec3Add(&moprops->uvfx[j].trans, &d, &moprops->uvfx[j].trans);

            while (moprops->uvfx[j].trans.x >= 1.0f)
                moprops->uvfx[j].trans.x -= 1.0f;
            while (moprops->uvfx[j].trans.x < 0.0f)
                moprops->uvfx[j].trans.x += 1.0f;

            while (moprops->uvfx[j].trans.y >= 1.0f)
                moprops->uvfx[j].trans.y -= 1.0f;
            while (moprops->uvfx[j].trans.y < 0.0f)
                moprops->uvfx[j].trans.y += 1.0f;

            xVec3SMul(&d, &moprops->uvfx[j].scale_spd, dt);
            xVec3Add(&moprops->uvfx[j].scale, &d, &moprops->uvfx[j].scale);

            while (moprops->uvfx[j].scale.x >= 8.0f)
                moprops->uvfx[j].scale.x -= 8.0f;
            while (moprops->uvfx[j].scale.x < 0.0f)
                moprops->uvfx[j].scale.x += 8.0f;

            while (moprops->uvfx[j].scale.y >= 8.0f)
                moprops->uvfx[j].scale.y -= 8.0f;
            while (moprops->uvfx[j].scale.y < 0.0f)
                moprops->uvfx[j].scale.y += 8.0f;
            break;
        case 1:
            moprops->uvfx[j].trans.x = isin(2.0f * gFrameCount * SECS_PER_VBLANK);

            moprops->uvfx[j].trans.y = isin(2.0f * gFrameCount * SECS_PER_VBLANK);

            moprops->uvfx[j].scale.x = isin(2.0f * gFrameCount * SECS_PER_VBLANK);

            moprops->uvfx[j].scale.y = isin(2.0f * gFrameCount * SECS_PER_VBLANK);
            break;
        case 2:
        {
            zSurfacePropUVFX& sfx = moprops->uvfx[j];

            if (sfx.minmax_spd.x != 0.0f) {
                sfx.minmax_timer[0] += dt;

                F32 uTime = sfx.minmax_timer[0] * sfx.minmax_spd.x;
                S32 uTimeInt = uTime;
                if (uTimeInt > 1)
                    sfx.minmax_timer[0] -= 2.0f / sfx.minmax_spd.x;
                uTime -= uTimeInt & ~1;

                sfx.trans.x = sfx.min.x + (sfx.max.x - sfx.min.x) * isin(M_PI_2 * uTime);
            } else {
                sfx.trans.x = sfx.min.x;
            }

            if (sfx.minmax_spd.y != 0.0f) {
                sfx.minmax_timer[1] += dt;

                F32 vTime = sfx.minmax_timer[1] * sfx.minmax_spd.y;
                S32 vTimeInt = vTime;
                if (vTimeInt > 1)
                    sfx.minmax_timer[1] -= 2.0f / sfx.minmax_spd.y;
                vTime -= vTimeInt & ~1;

                sfx.trans.y = sfx.min.y + (sfx.max.y - sfx.min.y) * isin(M_PI_2 * vTime);
            } else {
                sfx.trans.y = sfx.min.y;
            }

            moprops->uvfx[j].scale.x = 1.0f;
            moprops->uvfx[j].scale.y = 1.0f;
            break;
        }
        default:
            break;
        }
    }

    for (j = 0; j < 2; j++) {
        if (j == 0 && !(moprops->texanim_flags & SURF_TEXANIM_ON)) continue;
        if (j == 1 && !(moprops->texanim_flags & SURF_TEXANIM_ON2)) {
            continue;
        }

        xGroup* g = (xGroup*)moprops->texanim[j].group_ptr;
        if (!g) {
            continue;
        }

        U32 max = xGroupGetCount(g);
        if (max < 1) {
            continue;
        }

        if (moprops->texanim[j].mode == 0) {
            moprops->texanim[j].frame += moprops->texanim[j].speed * dt;
            if (moprops->texanim[j].frame >= 1.0f) {
                moprops->texanim[j].group_idx += (U32)moprops->texanim[j].frame;
                moprops->texanim[j].frame -= (S32)moprops->texanim[j].frame;
            }
        }
        else if (moprops->texanim[j].mode == 1) {
            moprops->texanim[j].frame += moprops->texanim[j].speed * dt;
            if (moprops->texanim[j].frame >= 1.0f) {
                moprops->texanim[j].group_idx -= (U32)moprops->texanim[j].frame;
                moprops->texanim[j].frame -= (S32)moprops->texanim[j].frame;
            }
        }
        else if (moprops->texanim[j].mode == 2) {
            moprops->texanim[j].frame += moprops->texanim[j].speed * dt;
            if (moprops->texanim[j].frame >= 1.0f) {
                moprops->texanim[j].group_idx = xrand_RandomChoice(max);
                moprops->texanim[j].frame -= (S32)moprops->texanim[j].frame;
            }
        }

        if (moprops->texanim[j].group_idx >= max) {
            moprops->texanim[j].group_idx = 0;
        }
    }
}
