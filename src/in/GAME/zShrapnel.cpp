#include "xCommon.h"
#include "zShrapnel.h"

#include "xClumpColl.h"
#include "xCollideSweptSphere.h"
#include "xCurveAsset.h"
#include "xDraw.h"
#include "xFX.h"
#include "xFont.h"
#include "xMath.h"
#include "xModel.h"
#include "xRand.h"
#include "xScreenWarp.h"
#include "xString.h"
#include "xstransvc.h"
#include "zEnv.h"
#include "zFire.h"
#include "zGlobals.h"
#include "zHashes.h"
#include "zLightning.h"
#include "zMain.h"
#include "zPlayer.h"
#include "zRocket.h"
#include "zScene.h"

#include <string.h>

#define MAX_FRAGS 150 // GUESSED NAME

struct zShrapnelInitTable
{
    char* name;
    zShrapnelInitCallback initCB;
    U32 ID;
};

struct zShrapnelParentList
{
    U32 parentID;
    xModelInstance* parentModel;
};

static xMat4x3 tmpMat;
static S32 sNumActiveFrags;
static zFrag sFragPool[MAX_FRAGS];
static zFrag sFirstFreeFrag;
static zFrag sFirstActiveFrag;
static zFrag sProjectileList;
static zFrag sLightningList;
static zFrag sParticleList;
static zFrag sSoundList;
static zFrag sExplosionList;
static zFrag sDistortionList;
static zFrag sFireList;
static LightningAdd sLightningAddInfo;
static zShrapnelInitTable sShrapnelTable[] = { { NULL, NULL, 0 } };

static void zFrag_DefaultExplosionUpdate(zFrag* frag, F32 dt);
static void zFrag_ExplosionManager(F32 dt);
static void zFrag_DefaultDistortionUpdate(zFrag* frag, F32 dt);
static void zFrag_DefaultFireUpdate(zFrag* frag, F32 dt);
static void zFrag_DistortionManager(F32 dt);

// UNUSED: needed to match (speculative code)
static void drawParabola(xVec3* initPos, xVec3* initVel, F32 g, F32 minT, F32 maxT)
{
    xVec3 lastPos, currPos;
    F32 param;

    xVec3Copy(&lastPos, initPos);
    xVec3AddScaled(&lastPos, initVel, minT);
    lastPos.y -= 0.5f * g * minT * minT;

    for (param = minT + 0.1f; param < maxT; param += 0.1f) {
        xVec3Copy(&currPos, initPos);
        xVec3AddScaled(&currPos, initVel, param);
        currPos.y -= 0.5f * g * param * param;
        xDrawLine(&lastPos, &currPos);
        xVec3Copy(&lastPos, &currPos);
    }

    xVec3Copy(&currPos, initPos);
    xVec3AddScaled(&currPos, initVel, maxT);
    currPos.y -= 0.5f * g * maxT * maxT;
    xDrawLine(&lastPos, &currPos);
}

zFrag* zFrag_Alloc(zFragType type)
{
    if (sNumActiveFrags == MAX_FRAGS) {
        return NULL;
    }

    zFrag* result = sFirstFreeFrag.next;

    if (result->prev) result->prev->next = result->next;
    if (result->next) result->next->prev = result->prev;

    result->next = sFirstActiveFrag.next;
    result->prev = &sFirstActiveFrag;

    if (result->next) result->next->prev = result;
    if (result->prev) result->prev->next = result;

    sNumActiveFrags++;
    result->type = type;

    return result;
}

void zFrag_Free(zFrag* frag)
{
#if !IN_JUL19
    if (frag->destroy) {
        frag->destroy(frag);
        frag->destroy = NULL;
    }
#endif

    frag->type = eFragInactive;

    if (frag->next) frag->next->prev = frag->prev;
    if (frag->prev) frag->prev->next = frag->next;
    sNumActiveFrags--;

    frag->next = sFirstFreeFrag.next;
    frag->prev = &sFirstFreeFrag;

    if (frag->next) frag->next->prev = frag;
    if (frag->prev) frag->prev->next = frag;
}

void zShrapnel_GameInit()
{
    S32 i;
    zShrapnelInitTable* curr;

    i = 0;
    curr = sShrapnelTable;
    while (curr->name) {
        curr->ID = xStrHash(curr->name);

        i++;
        curr = &sShrapnelTable[i];
    }

    sLightningAddInfo.type = eLT_Rotating;
    sLightningAddInfo.flags = f_LIGHTNING_NODECAY;
    sLightningAddInfo.total_points = 4;
    sLightningAddInfo.thickness = 0.1f;
    sLightningAddInfo.color = g_YELLOW;
    sLightningAddInfo.rand_radius = 0.25f;
    sLightningAddInfo.arc_height = 0.1f;
    sLightningAddInfo.rot_radius = 0.3f;
    sLightningAddInfo.setup_degrees = 65.0f;
    sLightningAddInfo.move_degrees = 7000.0f;

    zShrapnel_GameInit_Cinematic();
}

void zShrapnel_FragShrapnelSceneInit(zFragShrapnelAsset* asset)
{
    if (asset->shrapnelID) {
        asset->shrapAsset = (zShrapnelAsset*)xSTFindAsset(asset->shrapnelID);
    }
}

void zShrapnel_ProjectileSceneInit(zFragProjectileAsset* asset)
{
    if (asset->modelInfoID) {
        asset->modelFile = (RpAtomic*)xSTFindAsset(asset->modelInfoID);
    }

    if (asset->scaleCurveID) {
        asset->scaleCurve = (xCurveAsset*)xSTFindAsset(asset->scaleCurveID);
    }

    if (asset->childID) {
        asset->child = (zShrapnelAsset*)xSTFindAsset(asset->childID);
    }
}

static z::smoke_trail::smoke_config smoke_config;

void zShrapnel_ParticleSceneInit(zFragParticleAsset* asset)
{
    z::smoke_trail::setup();
    smoke_config = z::smoke_trail::default_config;
    smoke_config.SMOKE_ALPHA_DELTA = -0.3f;
    smoke_config.SMOKE_COLOR = 0.5f;
    smoke_config.SMOKE_EMIT_RATE = 50.0f;
    smoke_config.SMOKE_ROTATION_DELTA_MAX = 1.0f;
    smoke_config.SMOKE_ROTATION_DELTA_MIN = -1.0f;
    smoke_config.START_ALPHA = 0.3f;
    smoke_config.SMOKE_SIZE_DELTA = 1.1f;
    smoke_config.SMOKE_START_SIZE = 0.5f;
}

void zShrapnel_SetShrapnelAssetInitCB(zShrapnelAsset* sasset)
{
    S32 i; zShrapnelInitTable* curr;
    sasset->initCB = zShrapnel_DefaultInit;
    curr = sShrapnelTable; i = 0;
    while (curr->name) {
        if (curr->ID == sasset->shrapnelID) {
            sasset->initCB = curr->initCB;
            break;
        }

        i++;
        curr = &sShrapnelTable[i];
    }
}

void zShrapnel_SceneInit(zScene*)
{
    S32 i;

    sFirstActiveFrag.next = NULL;
    sFirstFreeFrag.next = &sFragPool[0];
    sFragPool[0].type = eFragInactive;
    for (i = 1; i < MAX_FRAGS; i++) {
        sFragPool[i - 1].next = &sFragPool[i];
        sFragPool[i].prev = &sFragPool[i - 1];
        sFragPool[i].type = eFragInactive;
    }
    sFragPool[0].prev = &sFirstFreeFrag;

    sFragPool[MAX_FRAGS - 1].next = NULL;

    sNumActiveFrags = 0;
    sProjectileList.next = NULL;
    sLightningList.next = NULL;
    sParticleList.next = NULL;
    sSoundList.next = NULL;
    sExplosionList.next = NULL;
    sDistortionList.next = NULL;
    sFireList.next = NULL;

    zShrapnel_SceneInit_Cinematic();

    S32 numShrapnel = xSTAssetCountByType('SHRP');
    S32 j;
    for (i = 0; i < numShrapnel; i++) {
        zShrapnelAsset* sa = (zShrapnelAsset*)xSTFindAssetByType('SHRP', i, NULL);

        zShrapnel_SetShrapnelAssetInitCB(sa);

        zFragAsset* fa = (zFragAsset*)(sa + 1);
        j = 0;
        while (j < sa->fassetCount) {
            switch (fa->type) {
            case eFragProjectile:
            {
                zFragProjectileAsset* projAss = (zFragProjectileAsset*)fa;
                zShrapnel_ProjectileSceneInit(projAss);
                fa = (zFragAsset*)(projAss + 1);
                break;
            }
            case eFragParticle:
            {
                zFragParticleAsset* partAss = (zFragParticleAsset*)fa;
                zShrapnel_ParticleSceneInit(partAss);
                fa = (zFragAsset*)(partAss + 1);
                break;
            }
            case eFragSound:
            {
                zFragSoundAsset* soundAss = (zFragSoundAsset*)fa;
                fa = (zFragAsset*)(soundAss + 1);
                break;
            }
            case eFragLightning:
            {
                zFragLightningAsset* lightAss = (zFragLightningAsset*)fa;
                fa = (zFragAsset*)(lightAss + 1);
                break;
            }
            case eFragExplosion:
            {
                zFragExplosionAsset* ass = (zFragExplosionAsset*)fa;
                fa = (zFragAsset*)(ass + 1);
                break;
            }
            case eFragDistortion:
            {
                zFragDistortionAsset* ass = (zFragDistortionAsset*)fa;
                fa = (zFragAsset*)(ass + 1);
                break;
            }
            case eFragFire:
            {
                zFragFireAsset* ass = (zFragFireAsset*)fa;
                fa = (zFragAsset*)(ass + 1);
                break;
            }
            case eFragShrapnel:
            {
                zFragShrapnelAsset* shrapAss = (zFragShrapnelAsset*)fa;
                zShrapnel_FragShrapnelSceneInit(shrapAss);
                fa = (zFragAsset*)(shrapAss + 1);
                break;
            }
            default:
                break;
            }

            j++;
        }
    }
}

void zShrapnel_Update(F32 dt)
{
    if (!sNumActiveFrags) {
        return;
    }

    zFrag* curr = sFirstActiveFrag.next;
    zFrag* next;

    while (curr) {
        next = curr->next;
        if (curr->delay > 0.0f) {
            curr->delay -= dt;
        } else if (curr->update) {
            curr->update(curr, dt);
        }

        curr = next;
    }

    if (sProjectileList.next) {
        zFrag_ProjectileManager(dt);
    }

    if (sLightningList.next) {
        zFrag_LightningManager(dt);
    }

    if (sParticleList.next) {
        zFrag_ParticleManager(dt);
    }

    if (sSoundList.next) {
        zFrag_SoundManager(dt);
    }

    if (sExplosionList.next) {
        zFrag_ExplosionManager(dt);
    }

    if (sDistortionList.next) {
        zFrag_DistortionManager(dt);
    }
}

void zShrapnel_Reset()
{
    if (sNumActiveFrags) {
        zFrag* frag = sProjectileList.next;
        while (frag) {
            zFrag* next = frag->next;
            if (frag->info.projectile.model) {
                xModelInstanceFree(frag->info.projectile.model);
                frag->info.projectile.model = NULL;
            }

            zFrag_Free(frag);
            frag = next;
        }
    }
}

void zShrapnel_Render()
{
    if (sNumActiveFrags) {
        if (sProjectileList.next) {
            zFrag_ProjectileRenderer();
        }
    }
}

void zShrapnel_DefaultInit(zShrapnelAsset* shrap, xModelInstance* parent, xVec3* initVel, zShrapnelFragCallback cb)
{
    zShrapnelParentList* plist;
    zFrag* frag;
    zFragAsset* fasset;
    S32 i, j, k;

    plist = (zShrapnelParentList*)xMEMPUSHTEMP(shrap->fassetCount * sizeof(zShrapnelParentList));

    fasset = (zFragAsset*)(shrap + 1);
    for (i = 0; i < shrap->fassetCount; i++) {
        frag = zFrag_Alloc(fasset->type);
        if (!frag) {
            break;
        }

        for (j = 0; j < 2; j++) {
            if (fasset->parentID[j] == 0) {
                frag->parent[j] = parent;
            } else {
                for (k = 0; k < i; k++) {
                    if (fasset->parentID[j] == plist[k].parentID) break;
                }

#if IN_JUL19
                frag->parent[j] = plist[k].parentModel;
#else
                if (k == i) {
                    frag->parent[j] = parent;
                } else {
                    frag->parent[j] = plist[k].parentModel;
                }
#endif
            }
        }

        if (!zFrag_DefaultInit(frag, fasset)) {
            xMEMPOPTEMP(plist);
            return;
        }

        plist[i].parentID = fasset->id;
        if (frag->type == eFragInactive) {
            plist[i].parentModel = parent;
        } else if (fasset->type == eFragProjectile) {
            plist[i].parentModel = frag->info.projectile.model;
            if (initVel && !(((zFragProjectileAsset*)fasset)->flags & k_ZFRAGPROJECTILEASSET_IGNORE_SPAWN_VELOCITY)) {
                xVec3AddTo(&frag->info.projectile.path.initVel, initVel);
            }
        } else {
            plist[i].parentModel = frag->parent[0];
        }

        if (cb) {
            cb(frag, fasset);
        }

        switch (fasset->type) {
        case eFragProjectile:
            fasset = (zFragAsset*)((zFragProjectileAsset*)fasset + 1);
            break;
        case eFragParticle:
            fasset = (zFragAsset*)((zFragParticleAsset*)fasset + 1);
            break;
        case eFragSound:
            fasset = (zFragAsset*)((zFragSoundAsset*)fasset + 1);
            break;
        case eFragLightning:
            fasset = (zFragAsset*)((zFragLightningAsset*)fasset + 1);
            break;
        case eFragExplosion:
            fasset = (zFragAsset*)((zFragExplosionAsset*)fasset + 1);
            break;
        case eFragDistortion:
            fasset = (zFragAsset*)((zFragDistortionAsset*)fasset + 1);
            break;
        case eFragFire:
            fasset = (zFragAsset*)((zFragFireAsset*)fasset + 1);
            break;
        case eFragShrapnel:
            fasset = (zFragAsset*)((zFragShrapnelAsset*)fasset + 1);
            break;
        default:
            break;
        }
    }

    xMEMPOPTEMP(plist);
}

static zFragProjectileAsset sCinProj;
static zShrapnelFragCallback sCinCB;
static zFrag* sCinFrag;
static RpAtomic* sCinModel;

inline void zShrapnel_GameInit_Cinematic()
{
    sCinProj.type = eFragProjectile;
    sCinProj.id = 0;
    for (S32 i = 0; i < 2; i++) {
        sCinProj.parentID[i] = 0;
    }
    sCinProj.lifetime = 0.0f;
    sCinProj.delay = 0.0f;

    sCinProj.modelInfoID = 0;
    sCinProj.modelFile = NULL;

    sCinProj.launch.type = eFragLocBone;
    xVec3Init(&sCinProj.launch.info.bone.offset, 0.0f, 0.0f, 0.0f);
    sCinProj.launch.info.bone.index = 0;

    sCinProj.vel.type = eFragLocBone;
    xVec3Init(&sCinProj.vel.info.bone.offset, 0.0f, 0.0f, 0.0f);
    sCinProj.vel.info.bone.index = 0;

    sCinProj.bounce = 0.0f;
    sCinProj.maxBounces = -1;
    sCinProj.flags = k_ZFRAGPROJECTILEASSET_HAS_VELOCITY | k_ZFRAGPROJECTILEASSET_HIDDEN;
    sCinProj.childID = 0;
    sCinProj.child = NULL;

    sCinProj.minScale = 1.0f;
    sCinProj.maxScale = 1.0f;
    sCinProj.scaleCurveID = 0;
    sCinProj.scaleCurve = NULL;
    sCinProj.gravity = 0.0f;
}

inline void zShrapnel_SceneInit_Cinematic()
{
#if IN_JUL19
    const char* dummyModel = "pwrup_hlth_full";
#else
    const char* dummyModel = "target_reticle";
#endif
    sCinModel = (RpAtomic*)xSTFindAsset(xStrHash(dummyModel));
}

static void CinFragCB(zFrag* frag, zFragAsset* asset)
{
    F32 time = frag->delay + frag->lifetime + 1.0f;
    if (time > sCinFrag->lifetime) {
        sCinFrag->lifetime = time;
    }

    if (sCinCB) {
        sCinCB(frag, asset);
    }
}

void zShrapnel_CinematicInit(zShrapnelAsset* shrap, RpAtomic* cinModel, RwMatrix* animMat, xVec3* initVel,
                             zShrapnelFragCallback cb)
{
    S32 i;

    if (!cinModel || !shrap || !animMat) {
        return;
    }

    zFrag* frag = zFrag_Alloc(eFragProjectile);
    zFragProjectile* proj = &frag->info.projectile;

    frag->parent[0] = NULL;
    frag->parent[1] = NULL;

    if (initVel) {
        F32 spd = initVel->length();
        if (spd > 0.1f) {
            proj->axis = *initVel / spd;
        } else {
            proj->axis = g_Z3;
        }
    } else {
        proj->axis = g_Z3;
    }

    sCinProj.modelFile = cinModel;
    zFrag_DefaultInit(frag, &sCinProj);

    xModelInstance* model = proj->model;
    if (!model) {
        zFrag_Free(frag);
        return;
    }

    model->Data = sCinModel;
    xMat3x3Copy((xMat3x3*)model->Mat, &g_I3);
    xVec3Copy((xVec3*)&model->Mat->pos, (xVec3*)&animMat->pos);
    for (i = 1; i < model->BoneCount; i++) {
        xMat4x3Copy((xMat4x3*)&model->Mat[i], (xMat4x3*)&animMat[i]);
    }

    sCinCB = cb;
    sCinFrag = frag;
    shrap->initCB(shrap, model, initVel, CinFragCB);
    sCinCB = NULL;
    sCinFrag = NULL;
    sCinProj.modelFile = NULL;
}

void zFragLoc_Setup(zFragLocation* loc, xModelInstance* parent)
{
    if ((loc->type & ~1) == eFragLocTag) {
        iModelTagSetup(&loc->info.tag, parent->Data, loc->info.tag.v.x, loc->info.tag.v.y, loc->info.tag.v.z);
    }
}

static void random_sphere_offset(xVec3& offset, F32 radius)
{
    F32 ang = 2.0f * M_PI * xurand();
    F32 uz = 2.0f * xurand() - 1.0f;
    F32 r = xsqrt(1.0f - xsqr(uz));
    F32 rr = xurand(); rr = 1.0f - rr * rr * rr;
    rr *= radius;
    offset.assign(rr * r * icos(ang), rr * r * isin(ang), rr * uz);
}

void zFragLoc_InitMat(zFragLocation* loc, xMat4x3* mat, xModelInstance* parent)
{
    switch (loc->type & ~1) {
    case eFragLocBone:
    case eFragLocBoneLocal:
    {
        S32 index = loc->info.bone.index;
        if (index > parent->BoneCount) index = 0;
        if (index == 0) {
            xMat4x3Copy(mat, (xMat4x3*)parent->Mat);
        } else {
            xMat4x3Mul(mat, (xMat4x3*)&parent->Mat[index], (xMat4x3*)&parent->Mat[0]);
        }
    }
        break;
    case eFragLocTag:
        xMat4x3Identity(mat);
        iModelTagEval(parent->Data, &loc->info.tag, parent->Mat, &mat->pos);
        break;
    }

    xVec3 offset;
    switch (loc->type & ~1) {
    case eFragLocBone:
        xMat3x3RMulVec(&offset, (xMat3x3*)parent->Mat, &loc->info.bone.offset);
        xVec3AddTo(&mat->pos, &offset);
        break;
    case eFragLocBoneLocal:
        xMat3x3RMulVec(&offset, mat, &loc->info.bone.offset);
        xVec3AddTo(&mat->pos, &offset);
        break;
    }

    if (loc->rand_radius > 0.0f) {
        random_sphere_offset(offset, loc->rand_radius);
        mat->pos += offset;
    }
}

void zFragLoc_InitVec(zFragLocation* loc, xVec3* vec, xModelInstance* parent)
{
    xMat4x3 tmpMat;

    switch (loc->type & ~1) {
    case eFragLocBone:
    case eFragLocBoneLocal:
    {
        S32 index = loc->info.bone.index;
        if (index > parent->BoneCount) index = 0;
        if (index == 0) {
            xMat4x3Copy(&tmpMat, (xMat4x3*)parent->Mat);
        } else {
            xMat4x3Mul(&tmpMat, (xMat4x3*)&parent->Mat[index], (xMat4x3*)&parent->Mat[0]);
        }
    }
        break;
    case eFragLocTag:
        iModelTagEval(parent->Data, &loc->info.tag, parent->Mat, vec);
        return;
    }

    xVec3 offset;
    switch (loc->type & ~1) {
    case eFragLocBone:
        xMat3x3RMulVec(&offset, (xMat3x3*)parent->Mat, &loc->info.bone.offset);
        xVec3AddTo(&tmpMat.pos, &offset);
        break;
    case eFragLocBoneLocal:
        xMat3x3RMulVec(&offset, &tmpMat, &loc->info.bone.offset);
        xVec3AddTo(&tmpMat.pos, &offset);
        break;
    }

    xVec3Copy(vec, &tmpMat.pos);

    if (loc->rand_radius > 0.0f) {
        random_sphere_offset(offset, loc->rand_radius);
        *vec += offset;
    }
}

void zFragLoc_InitDir(zFragLocation* loc, xVec3* vec, xModelInstance* parent)
{
    switch (loc->type & ~1) {
    case eFragLocBone:
        xMat3x3RMulVec(vec, (xMat3x3*)parent->Mat, &loc->info.bone.offset);
        break;
    case eFragLocBoneLocal:
    {
        S32 index = loc->info.bone.index;
        if (index > parent->BoneCount) index = 0;
        if (index == 0) {
            xMat4x3Copy(&::tmpMat, (xMat4x3*)parent->Mat);
            xMat3x3RMulVec(vec, (xMat3x3*)parent->Mat, &loc->info.bone.offset);
        } else {
            xMat4x3 tmpMat;
            xMat4x3Mul(&tmpMat, (xMat4x3*)&parent->Mat[index], (xMat4x3*)&parent->Mat[0]);
            xMat3x3RMulVec(vec, &tmpMat, &loc->info.bone.offset);
        }
    }
        break;
    case eFragLocTag:
        iModelTagEval(parent->Data, &loc->info.tag, parent->Mat, vec);
        break;
    }
}

struct ParabolaData
{
    zFragProjectile* proj;
    xVec3 N;
    F32 d;
};

// UNUSED: needed to match (speculative code)
static S32 parabolaEnvFunc(xClumpCollBSPTriangle* triangles, void* data)
{
    ParabolaData* pd = (ParabolaData*)data;
    zFragProjectile* proj = pd->proj;

    do {
        if (xClumpColl_IsCollidableTriangle(triangles->flags)) {
            xVec3 *v0, *v1, *v2;
            U8 tester;
            F32 a, b, c, det;
            xVec3 v1p, v2p, N;
            F32 pdist, t1, t2;
            xVec3 s1, s2;
            F32 c1, c2, c0, d11, d12, d22, p1, p2;
            xVec3 pp;

            v0 = (xVec3*)&triangles->v.p[0];
            if (triangles->flags & 0x2) {
                v1 = (xVec3*)&triangles->v.p[2];
                v2 = (xVec3*)&triangles->v.p[1];
            } else {
                v1 = (xVec3*)&triangles->v.p[1];
                v2 = (xVec3*)&triangles->v.p[2];
            }

            tester = 0;
            if (xVec3Dot(&pd->N, v0) - pd->d > 0.0f) tester |= 0x1;
            else tester |= 0x2;
            if (xVec3Dot(&pd->N, v1) - pd->d > 0.0f) tester |= 0x1;
            else tester |= 0x2;
            if (xVec3Dot(&pd->N, v2) - pd->d > 0.0f) tester |= 0x1;
            else tester |= 0x2;

            if ((tester & 0x1) && (tester & 0x2)) {
                t1 = -1.0f;
                t2 = -1.0f;

                xVec3Sub(&v1p, v1, v0);
                xVec3Sub(&v2p, v2, v0);
                xVec3Cross(&N, &v1p, &v2p);
                if (xVec3Normalize(&N, &N)) {
                    pdist = -xVec3Dot(&N, v0);

                    a = 0.5f * (-N.y * proj->path.gravity);
                    b = v3dot(N., proj->path.initVel.);
                    c = pdist + v3dot(N., proj->path.initPos.);

                    if (a < EPSILON && a > -EPSILON) {
                        if (b > EPSILON || b < -EPSILON) {
                            t1 = -c / b;
                        }
                    } else {
                        det = xsqr(b) - 4.0f * a * c;
                        if (det > 0.0f) {
                            t1 = (-b + xsqrt(det)) / (2.0f * a);
                            t2 = (-b - xsqrt(det)) / (2.0f * a);
                        } else if (det == 0.0f) {
                            t1 = -b / a;
                        }
                    }

                    d11 = xVec3Dot(&v1p, &v1p);
                    d12 = xVec3Dot(&v1p, &v2p);
                    d22 = xVec3Dot(&v2p, &v2p);

                    if (t1 >= proj->path.minTime && t1 < proj->path.maxTime && t1 < proj->tColl) {
                        xVec3Copy(&s1, &proj->path.initPos);
                        xVec3AddScaled(&s1, &proj->path.initVel, t1);
                        s1.y -= 0.5f * proj->path.gravity * t1 * t1;

                        xVec3Sub(&pp, &s1, v0);
                        p1 = xVec3Dot(&pp, &v1p);
                        p2 = xVec3Dot(&pp, &v2p);

                        c1 = (p1 * d22 - p2 * d12) / (d11 * d22 - xsqr(d12));
                        c2 = (p2 * d11 - p1 * d12) / (d11 * d22 - xsqr(d12));
                        c0 = 1.0f - c1 - c2;

                        if (c1 >= 0.0f && c2 >= 0.0f && c0 >= 0.0f) {
                            proj->tColl = t1;
                        }
                    }

                    if (t2 >= proj->path.minTime && t2 < proj->path.maxTime && t2 < proj->tColl) {
                        xVec3Copy(&s2, &proj->path.initPos);
                        xVec3AddScaled(&s2, &proj->path.initVel, t2);
                        s2.y -= 0.5f * proj->path.gravity * t2 * t2;

                        xVec3Sub(&pp, &s2, v0);
                        p1 = xVec3Dot(&pp, &v1p);
                        p2 = xVec3Dot(&pp, &v2p);

                        c1 = (p1 * d22 - p2 * d12) / (d11 * d22 - xsqr(d12));
                        c2 = (p2 * d11 - p1 * d12) / (d11 * d22 - xsqr(d12));
                        c0 = 1.0f - c1 - c2;

                        if (c1 >= 0.0f && c2 >= 0.0f && c0 >= 0.0f) {
                            proj->tColl = t2;
                        }
                    }
                }
            }
        }
    } while (triangles++->flags & 0x1);

    return TRUE;
}

bool zFrag_DefaultInit(zFrag* frag, zFragAsset* fasset)
{
    frag->alivetime = 0.0f;
    frag->lifetime = fasset->lifetime;
    frag->delay = fasset->delay;
#if !IN_JUL19
    frag->destroy = NULL;
#endif
    switch (fasset->type) {
    case eFragProjectile:
    {
        zFragProjectileAsset* passet = (zFragProjectileAsset*)fasset;

        frag->info.projectile.fasset = passet;
        frag->update = zFrag_DefaultProjectileUpdate;

        RpAtomic* m = passet->modelFile;
        if (m) {
            frag->info.projectile.model = xModelInstanceAlloc(m, NULL, 0);
        } else {
            frag->info.projectile.model = NULL;
        }

        if (!frag->info.projectile.model) {
            zFrag_Free(frag);
            return false;
        }

        if (frag->info.projectile.model && frag->parent[0]) {
            zFragProjectile* proj = &frag->info.projectile;
#if !IN_JUL19
            if ((frag->info.projectile.model->Pipe.Flags & eSRCBLEND_MASK) == (ePIPEBLEND_ONE << eSRCBLEND_SHIFT)) {
                passet->flags |= k_ZFRAGPROJECTILEASSET_ADDITIVE_BLEND;
            }
#endif

            xVec3Init(&proj->path.initVel, 0.0f, 0.0f, 0.0f);

            if (!(passet->flags & k_ZFRAGPROJECTILEASSET_DEFER_PATH_SETUP)) {
                zFrag_ProjectileSetupPath(frag, passet);
            }
            frag->info.projectile.model->LightKit = ZPLAYER->model->LightKit;
            frag->info.projectile.alpha = 1.0f;
            frag->info.projectile.numBounces = 0;
#if !IN_JUL19
            zShrapnel_CalcBounceCoefficients(frag->info.projectile.bounceC1, frag->info.projectile.bounceC2,
                                             proj->fasset->bounce, 0.0f);
#endif

            frag->info.projectile.scale = passet->minScale;

            if (passet->scaleCurve != NULL) {
                frag->info.projectile.scale *= xCurveAssetEvaluate(passet->scaleCurve, 0.0f);
            }
        }

        break;
    }
    case eFragLightning:
    {
        zFragLightningAsset* lasset = (zFragLightningAsset*)fasset;

        frag->info.lightning.fasset = lasset;
        frag->update = zFrag_DefaultLightningUpdate;

        if (frag->parent[0] && frag->parent[1]) {
            zFragLoc_Setup(&lasset->start, frag->parent[0]);
            zFragLoc_Setup(&lasset->end, frag->parent[1]);
        }
        break;
    }
    case eFragParticle:
    {
        zFragParticleAsset* prasset = (zFragParticleAsset*)fasset;

        frag->info.particle.fasset = prasset;
        frag->info.particle.emit_remaining = 0.0f;
        frag->info.particle.no_last_position = true;
        frag->update = zFrag_DefaultParticleUpdate;

        if (frag->parent[0]) {
            zFragLoc_Setup(&prasset->source, frag->parent[0]);
            zFragLoc_Setup(&prasset->vel, frag->parent[0]);
        }
        break;
    }
    case eFragSound:
    {
        zFragSoundAsset* sasset = (zFragSoundAsset*)fasset;

        frag->info.sound.fasset = sasset;
        frag->update = zFrag_DefaultSoundUpdate;

        if (frag->parent[0]) {
            zFragLoc_Setup(&sasset->source, frag->parent[0]);
        }
        break;
    }
    case eFragExplosion:
    {
        zFragExplosionAsset* easset = (zFragExplosionAsset*)fasset;
        frag->info.explosion.fasset = easset;

        if (!(easset->flags & 0x1)) {
            zFragLoc_Setup(&easset->loc, frag->parent[0]);
            zFragLoc_InitVec(&easset->loc, &frag->info.explosion.initPos, frag->parent[0]);
        }

        frag->update = zFrag_DefaultExplosionUpdate;
        break;
    }
    case eFragDistortion:
        frag->info.distortion.fasset = (zFragDistortionAsset*)fasset;
        frag->update = zFrag_DefaultDistortionUpdate;
        break;
    case eFragFire:
        frag->info.fire.fasset = (zFragFireAsset*)fasset;
        frag->update = zFrag_DefaultFireUpdate;
        break;
    case eFragShrapnel:
        frag->info.shrapnel.fasset = (zFragShrapnelAsset*)fasset;
        frag->update = zFrag_DefaultShrapnelUpdate;
        break;
    default:
        break;
    }

    return true;
}

void zFrag_DefaultParticleUpdate(zFrag* frag, F32)
{
    if (frag->prev)
        frag->prev->next = frag->next;
    if (frag->next) {
        frag->next->prev = frag->prev;
    }

    frag->next = sParticleList.next;
    frag->prev = &sParticleList;

    if (frag->prev)
        frag->prev->next = frag;
    if (frag->next)
        frag->next->prev = frag;
}

void zFrag_ParticleManager(F32 dt)
{
    zFrag* frag = sParticleList.next;

    while (frag) {
        zFragParticle* part = &frag->info.particle;
        zFrag* next = frag->next;
        zFragParticleAsset* passet = part->fasset;

        frag->lifetime -= dt;
        frag->alivetime += dt;
        if (frag->lifetime < 0.0f) {
            zFrag_Free(frag);
        } else {
            xVec3 pos, dir;
            zFragLoc_InitVec(&passet->source, &pos, frag->parent[0]);
            zFragLoc_InitDir(&passet->vel, &dir, frag->parent[0]);

            if (part->no_last_position) {
                part->last_position = pos;
            }

            xVec3 velocity = (pos - part->last_position) / dt;
            part->last_position = pos;

            z::smoke_trail::emit(part->emit_remaining, pos, velocity, dt, &smoke_config);
        }

        frag = next;
    }
}

void zFrag_ProjectileCollData(zFrag* frag)
{
    frag->info.projectile.tColl = HUGE;

    zFragProjectile* proj = &frag->info.projectile;

#if IN_JUL19
    proj->path.initPos.y -= proj->model->Data->boundingSphere.radius;
#else
    F32 radius = proj->model->Data->boundingSphere.radius * proj->scale;
    proj->path.initPos.y -= radius;
#endif

    xCollis colls;
    xParabolaHitsEnv(&proj->path, globals.sceneCur->env, &colls);
    if (colls.flags & k_HIT_IT) {
        proj->tColl = colls.dist;
        xVec3Copy(&proj->N, &colls.norm);
    } else {
        proj->tColl = HUGE;
    }

#if IN_JUL19
    proj->path.initPos.y += proj->model->Data->boundingSphere.radius;
#else
    proj->path.initPos.y += radius;
#endif
}

inline void zFrag_ProjectileSetupPath(zFrag* frag, zFragProjectileAsset* passet)
{
    zFragProjectile* proj = &frag->info.projectile;

    zFragLoc_Setup(&passet->launch, frag->parent[0]);

    zFragLoc_InitMat(&passet->launch, (xMat4x3*)proj->model->Mat, frag->parent[0]);

    xVec3Copy(&proj->path.initPos, (xVec3*)&proj->model->Mat->pos);

    proj->t = 0.0f;

    xVec3 baseVel;

    if (passet->flags & k_ZFRAGPROJECTILEASSET_HAS_VELOCITY) {
        zFragLoc_Setup(&passet->vel, frag->parent[0]);

        zFragLoc_InitDir(&passet->vel, &baseVel, frag->parent[0]);

        if (proj->fasset->flags & k_ZFRAGPROJECTILEASSET_RANDOM_VELOCITY) {
            zFragLocation randLoc = passet->velPlusMinus;

            randLoc.info.bone.offset.x *= 2.0f * xurand() - 1.0f;
            randLoc.info.bone.offset.y *= 2.0f * xurand() - 1.0f;
            randLoc.info.bone.offset.z *= 2.0f * xurand() - 1.0f;
            zFragLoc_Setup(&randLoc, frag->parent[0]);

            xVec3 randVel;
            zFragLoc_InitDir(&randLoc, &randVel, frag->parent[0]);
            xVec3AddTo(&baseVel, &randVel);
        }
    } else {
        xVec3Sub(&baseVel, (xVec3*)&proj->model->Mat->pos, (xVec3*)&frag->parent[0]->Mat->pos);

        xVec3SMulBy(&baseVel, 0.25f);
        if (baseVel.y < 0.0f)
            baseVel.y = 0.0f;
        baseVel.y += 3.0f * xurand() + 4.0f;
        baseVel.x += 6.0f * xurand() - 3.0f;
        baseVel.z += 6.0f * xurand() - 3.0f;
    }

    xVec3AddTo(&proj->path.initVel, &baseVel);

    if (proj->fasset->flags & k_ZFRAGPROJECTILEASSET_ORIENT_TO_PATH) {
        xVec3Copy(&proj->axis, &baseVel);
        F32 len2 = xVec3Length2(&proj->axis);
        if (len2 > EPSILON) {
            xVec3SMulBy(&proj->axis, 1.0f / xsqrt(len2));
        } else {
            if (proj->path.gravity < 0.0f)
                xVec3Init(&proj->axis, 0.0f, 1.0f, 0.0f);
            else
                xVec3Init(&proj->axis, 0.0f, -1.0f, 0.0f);
        }

        xVec3 back;
        xVec3Inv(&back, &proj->axis);
        xMat3x3LookVec((xMat3x3*)proj->model->Mat, &back);
    } else if (proj->fasset->flags & k_ZFRAGPROJECTILEASSET_ROTATE_FROM_ASSET) {
        zFragLoc_Setup(&passet->rot, frag->parent[0]);

        zFragLoc_InitDir(&passet->rot, &proj->axis, frag->parent[0]);

        zFragLoc_Setup(&passet->rot, frag->parent[0]);

        zFragLoc_InitDir(&passet->rot, &proj->axis, frag->parent[0]);

        if (proj->fasset->flags & k_ZFRAGPROJECTILEASSET_RANDOM_ROTATION) {
            zFragLocation randLoc = passet->rotPlusMinus;

            randLoc.info.bone.offset.x *= 2.0f * xurand() - 1.0f;
            randLoc.info.bone.offset.y *= 2.0f * xurand() - 1.0f;
            randLoc.info.bone.offset.z *= 2.0f * xurand() - 1.0f;
            zFragLoc_Setup(&randLoc, frag->parent[0]);

            xVec3 randAxis;
            zFragLoc_InitDir(&randLoc, &randAxis, frag->parent[0]);

            xVec3AddTo(&proj->axis, &randAxis);
        }

        proj->angVel = xVec3Length(&proj->axis);
        if (proj->angVel > EPSILON) {
            xVec3SMulBy(&proj->axis, 1.0f / proj->angVel);
        } else {
            xVec3Init(&proj->axis, 0.0f, 1.0f, 0.0f);
        }

        proj->angVel = DEG2RAD(proj->angVel);
    } else {
        if (baseVel.x < 0.01f && baseVel.x > -0.01f && baseVel.z < 0.01f && baseVel.z > -0.01f) {
            xVec3Init(&proj->axis, 1.0f, 0.0f, 0.0f);

            proj->angVel = 5.0f;
        } else {
            xVec3Init(&proj->axis, baseVel.z, 0.0f, -baseVel.x);

            proj->angVel = 3.0f * xVec3Normalize(&proj->axis, &proj->axis) + 4.0f;
        }

        proj->angVel *= 0.5f + xurand();
    }

    proj->path.gravity = passet->gravity;
}

void zFrag_DefaultProjectileUpdate(zFrag* frag, F32)
{
    zFragProjectileAsset* passet = frag->info.projectile.fasset;

    if (passet->flags & k_ZFRAGPROJECTILEASSET_DEFER_PATH_SETUP) {
        zFrag_ProjectileSetupPath(frag, passet);
    }

    if (passet->flags & k_ZFRAGPROJECTILEASSET_ENV_COLLISION) {
        frag->info.projectile.path.minTime = 0.0f;
        frag->info.projectile.path.maxTime = 1.0f;

        zFrag_ProjectileCollData(frag);
        frag->info.projectile.t = 0.0f;
    }

    if (frag->prev) frag->prev->next = frag->next;
    if (frag->next) frag->next->prev = frag->prev;

    frag->next = sProjectileList.next;
    frag->prev = &sProjectileList;

    if (frag->prev) frag->prev->next = frag;
    if (frag->next) frag->next->prev = frag;
}

void zFrag_DeleteProjectile(zFrag* frag)
{
    zShrapnelAsset* child = frag->info.projectile.fasset->child;
    if (child && child->initCB) {
        xVec3 finalVel;

        xParabolaEvalVel(&frag->info.projectile.path, &finalVel, frag->info.projectile.t);

        child->initCB(child, frag->info.projectile.model, &finalVel, NULL);
    }
    if (frag->info.projectile.model) {
        xModelInstanceFree(frag->info.projectile.model);
        frag->info.projectile.model = NULL;
    }
    zFrag_Free(frag);
}

void zFrag_ProjectileManager(F32 dt)
{
    zFrag* frag = sProjectileList.next;

    while (frag) {
        zFragProjectile* proj;
        zFrag* next = frag->next;

        frag->lifetime -= dt;
        frag->alivetime += dt;

        proj = &frag->info.projectile;
        if (frag->lifetime < 0.0f) {
            zFrag_DeleteProjectile(frag);
        } else if (!(proj->fasset->flags & k_ZFRAGPROJECTILEASSET_FROZEN)) {
            proj->t += dt;

            S32 killed = FALSE;

            if (proj->fasset->flags & k_ZFRAGPROJECTILEASSET_ENV_COLLISION) {
                if (proj->t > proj->tColl) {
                    proj->numBounces++;
                    if (proj->fasset->maxBounces >= 0 && proj->numBounces > proj->fasset->maxBounces) {
                        xVec3Init(&proj->path.initVel, 0.0f, 0.0f, 0.0f);
                        zFrag_DeleteProjectile(frag);
                        killed = TRUE;
                    } else {
                        xParabolaRecenter(&proj->path, proj->tColl);

                        F32 normComp = xVec3Dot(&proj->N, &proj->path.initVel);

#if IN_JUL19
                        xVec3AddScaled(&proj->path.initVel, &proj->N, -(1.0f + proj->fasset->bounce) * normComp);
#else
                        xVec3AddScaled(&proj->path.initVel, &proj->N, proj->bounceC1 * normComp);
                        xVec3SMulBy(&proj->path.initVel, proj->bounceC2);
#endif

                        xVec3AddScaled(&proj->path.initPos, &proj->path.initVel, proj->t - proj->tColl);
                        proj->path.minTime = 0.0f;
                        proj->path.maxTime = frag->lifetime;

                        if (!(proj->fasset->flags & k_ZFRAGPROJECTILEASSET_ORIENT_TO_PATH)) {
                            xVec3 tanVel;

                            xVec3Cross(&proj->axis, &proj->N, &proj->path.initVel);
                            xVec3Normalize(&proj->axis, &proj->axis);
                            xVec3Copy(&tanVel, &proj->path.initVel);
                            xVec3AddScaled(&tanVel, &proj->N, normComp * proj->fasset->bounce);
#if IN_JUL19
                            proj->angVel = xVec3Length(&tanVel) / proj->model->Data->boundingSphere.radius;
#else
                            proj->angVel = xVec3Length(&tanVel) / (proj->model->Data->boundingSphere.radius * proj->scale);
#endif
                        }

                        zFrag_ProjectileCollData(frag);

                        proj->t = 0.0f;
                    }
                } else if (proj->t > proj->path.maxTime) {
                    proj->path.minTime = proj->path.maxTime;
                    proj->path.maxTime += 1.0f;
                    zFrag_ProjectileCollData(frag);
                }
            }

            if (!killed) {
                if (proj->fasset->minScale != proj->fasset->maxScale || proj->fasset->scaleCurve) {
                    F32 totalTime = frag->lifetime + frag->alivetime;
                    F32 percent = frag->alivetime / totalTime;

                    F32 minScale = proj->fasset->minScale;
                    F32 maxScale = proj->fasset->maxScale;

                    F32 newScale = percent * (maxScale - minScale) + minScale;
                    if (proj->fasset->scaleCurve) {
                        if (proj->fasset->flags & k_ZFRAGPROJECTILEASSET_SCALE_CURVE_PERCENT) {
                            newScale *= xCurveAssetEvaluate(proj->fasset->scaleCurve, percent);
                        } else {
                            newScale *= xCurveAssetEvaluate(proj->fasset->scaleCurve, frag->alivetime);
                        }
                    }

                    proj->scale = newScale;
                }

                xVec3 oldpos;
                xVec3Copy(&oldpos, (xVec3*)&proj->model->Mat->pos);
                xVec3Copy((xVec3*)&proj->model->Mat->pos, &proj->path.initPos);

                xVec3AddScaled((xVec3*)&proj->model->Mat->pos, &proj->path.initVel, proj->t);
                proj->model->Mat->pos.y -= 0.5f * proj->path.gravity * proj->t * proj->t;

                if (proj->fasset->flags & k_ZFRAGPROJECTILEASSET_ORIENT_TO_PATH) {
                    xVec3 newAxis;
                    xVec3Sub(&newAxis, (xVec3*)&proj->model->Mat->pos, &oldpos);
                    F32 len2 = xVec3Length2(&newAxis);
                    if (len2 > EPSILON) {
                        xVec3SMul(&proj->axis, &newAxis, 1.0f / xsqrt(len2));
                    }

                    xVec3 back;
                    xVec3Inv(&back, &proj->axis);
                    xMat3x3LookVec((xMat3x3*)proj->model->Mat, &back);
                } else {
                    xMat3x3 spin;
                    xMat3x3Rot(&spin, &proj->axis, dt * proj->angVel);
                    xMat3x3Mul((xMat3x3*)proj->model->Mat, (xMat3x3*)proj->model->Mat, &spin);
                }
            }
        }

        frag = next;
    }
}

void zFrag_DefaultLightningUpdate(zFrag* frag, F32)
{
    zFragLightningAsset* lasset = frag->info.lightning.fasset;
    xVec3 start, end;

    sLightningAddInfo.start = &start;
    sLightningAddInfo.end = &end;
    sLightningAddInfo.segmentsPerMeter = 3.0f;
    zFragLoc_InitVec(&lasset->start, sLightningAddInfo.start, frag->parent[0]);

    zFragLoc_InitVec(&lasset->end, sLightningAddInfo.end, frag->parent[1]);

#if !IN_JUL19
    sLightningAddInfo.mainTexture = HASH_lightning;
    sLightningAddInfo.branchTexture = HASH_lightning;
#endif

    frag->info.lightning.lightning = zLightningAdd(&sLightningAddInfo);

    if (frag->prev) frag->prev->next = frag->next;
    if (frag->next) frag->next->prev = frag->prev;

    frag->next = sLightningList.next;
    frag->prev = &sLightningList;

    if (frag->prev) frag->prev->next = frag;
    if (frag->next) frag->next->prev = frag;
}

void zFrag_LightningManager(F32 dt)
{
    zFrag* frag = sLightningList.next;

    while (frag) {
        zFragLightning* ligh = &frag->info.lightning;
        zFragLightningAsset* lasset;
        zLightning* inst;
        zFrag* next = frag->next;

        inst = ligh->lightning;
        lasset = ligh->fasset;

        frag->lifetime -= dt;
        frag->alivetime += dt;
#if IN_JUL19
        if (frag->lifetime < 0.0f) {
            zLightningKill(inst);
#else
        if (frag->lifetime < 0.0f || !inst) {
            if (inst)
                zLightningKill(inst);
#endif
            zFrag_Free(frag);
        } else {
            if ((lasset->start.type & 1) || (lasset->end.type & 1)) {
                xVec3 start, end;

                if (lasset->start.type & 1) {
                    zFragLoc_InitVec(&lasset->start, &start, frag->parent[0]);
                } else {
                    xVec3Copy(&start, &inst->func.endPoint[0]);
                }

                if (lasset->end.type & 1) {
                    zFragLoc_InitVec(&lasset->end, &end, frag->parent[1]);
                } else {
                    xVec3Copy(&end, &inst->func.endPoint[1]);
                }

                zLightningModifyEndpoints(inst, &start, &end);
            }
        }

        frag = next;
    }
}

void zFrag_DefaultSoundUpdate(zFrag* frag, F32)
{
    zFragSound* sound = &frag->info.sound;
    zFragSoundAsset* sasset = sound->fasset;
    xVec3 source;

    zFragLoc_InitVec(&sasset->source, &source, frag->parent[0]);

    sound->soundID = xSndMgrPlay(xSndMgrGetSoundGroup(sasset->assetID), 0, &source);

    if (frag->prev) frag->prev->next = frag->next;
    if (frag->next) frag->next->prev = frag->prev;

    frag->next = sSoundList.next;
    frag->prev = &sSoundList;

    if (frag->prev) frag->prev->next = frag;
    if (frag->next) frag->next->prev = frag;
}

void zFrag_SoundManager(F32 dt)
{
    zFrag* frag = sSoundList.next;

    while (frag) {
        zFragSound* sound = &frag->info.sound;
        zFragSoundAsset* sasset = sound->fasset;
        zFrag* next = frag->next;

        frag->lifetime -= dt;
        frag->alivetime += dt;
        if (frag->lifetime < 0.0f) {
            if (sound->soundID != XSNDMGR_INVALID_SND_HANDLE) {
#if IN_JUL19
                xSndMgrStop(sound->soundID);
#else
                if (xSndMgrIsLooping(sound->soundID)) {
                    xSndMgrStop(sound->soundID);
                }
#endif
            }

            zFrag_Free(frag);
        }

        frag = next;
    }
}

static void zFrag_DefaultExplosionUpdate(zFrag* frag, F32)
{
    zFragExplosion* f = &frag->info.explosion;
    zFragExplosionAsset* a = f->fasset;
    xVec3 loc;
    if ((a->flags & 0x1) || (a->loc.type & 1)) {
        zFragLoc_Setup(&a->loc, frag->parent[0]);
        zFragLoc_InitVec(&a->loc, &loc, frag->parent[0]);
    } else {
        xVec3Copy(&loc, &f->initPos);
    }

    S32 type = zExplosion::find_type(a->type);
    if (a->loc.type & 1) {
        f->trail.start(type, loc);

        if (frag->prev) frag->prev->next = frag->next;
        if (frag->next) frag->next->prev = frag->prev;
        frag->next = sExplosionList.next;
        frag->prev = &sExplosionList;
        if (frag->prev) frag->prev->next = frag;
        if (frag->next) frag->next->prev = frag;
    } else {
        zExplosion::emit(type, loc);
        zFrag_Free(frag);
    }
}

static void zFrag_ExplosionManager(F32 dt)
{
    zFrag* frag = sExplosionList.next;

    while (frag) {
        zFrag* next = frag->next;
        zFragExplosion* f = &frag->info.explosion;
        zFragExplosionAsset* a = f->fasset;
        xVec3 loc;

        frag->lifetime -= dt;
        frag->alivetime += dt;
        if (frag->lifetime < 0.0f) {
            f->trail.stop();
            zFrag_Free(frag);
            frag = next;
            continue;
        }

        zFragLoc_InitVec(&a->loc, &loc, frag->parent[0]);
        f->trail.update(loc, dt, 1.0f);

        frag = next;
    }
}

static void zFrag_DefaultDistortionUpdate(zFrag* frag, F32)
{
    zFragDistortion* f = &frag->info.distortion;
    zFragDistortionAsset* a = f->fasset;

    f->type = xScreenWarp::find_type(a->type);
    if (f->type == xScreenWarp::TYPE_INVALID) {
        zFrag_Free(frag);
        return;
    }

    f->repeat_time = 0.0f;

    zFragLoc_Setup(&a->loc, frag->parent[0]);
    zFragLoc_InitVec(&a->loc, &f->loc, frag->parent[0]);

    S32 flags = 0;
    if ((a->loc.type & 1) && (a->flags & 0x1)) {
        flags |= xScreenWarp::FLAG_1;
        a->repeat_delay = 0.0f;
    }

    xScreenWarp::emit(f->loc, a->radius, a->duration, (xScreenWarp::type_enum)f->type, a->intensity, a->freq, flags);

    if (frag->prev) frag->prev->next = frag->next;
    if (frag->next) frag->next->prev = frag->prev;

    frag->next = sDistortionList.next;
    frag->prev = &sDistortionList;

    if (frag->prev) frag->prev->next = frag;
    if (frag->next) frag->next->prev = frag;
}

static void zFrag_DefaultFireUpdate(zFrag* frag, F32)
{
    zFragFire* f = &frag->info.fire;
    zFragFireAsset* a = frag->info.fire.fasset;
    zFire::spawn_data spawn;

    spawn.flags = 0;
    spawn.radius = a->scale;
    spawn.fuel = a->fuel;
    spawn.heat = a->heat;
    spawn.heat_absorb = 0.0f;
    spawn.driver = NULL;
    spawn.props = (const zFire::property_set*)&a->damage;
    if (a->flags & 0x1) spawn.flags |= 0x1;
    spawn.up.assign(0.0f, 1.0f, 0.0f);
    zFragLoc_Setup(&a->loc, frag->parent[0]);
    zFragLoc_InitVec(&a->loc, &spawn.loc, frag->parent[0]);

    zFire::emit_sphere(spawn, spawn.loc, a->radius);

    zFrag_Free(frag);
}

static void zFrag_DistortionManager(F32 dt)
{
    zFrag* frag = sDistortionList.next;

    while (frag) {
        zFrag* next = frag->next;

        frag->lifetime -= dt;
        frag->alivetime += dt;
        if (frag->lifetime < 0.0f) {
            zFrag_Free(frag);
        }

        zFragDistortion* f = &frag->info.distortion;
        zFragDistortionAsset* a = f->fasset;

        if (a->loc.type & 1) {
            zFragLoc_InitVec(&a->loc, &f->loc, frag->parent[0]);
        }

        if (a->repeat_delay > 0.0f) {
            f->repeat_time += dt;
            if (f->repeat_time >= a->repeat_delay) {
                xScreenWarp::emit(f->loc, a->radius, a->duration, (xScreenWarp::type_enum)f->type, a->intensity,
                                  a->freq, 0);
                f->repeat_time -= a->repeat_delay;
            }
        }

        frag = next;
    }
}

void zFrag_DefaultShrapnelUpdate(zFrag* frag, F32)
{
    zShrapnelAsset* sasset = frag->info.shrapnel.fasset->shrapAsset;

    if (sasset && sasset->initCB) {
        sasset->initCB(sasset, frag->parent[0], NULL, NULL);
    }

    zFrag_Free(frag);
}

void zFrag_ProjectileRenderer()
{
    zFrag* frag = sProjectileList.next;

    while (frag) {
        zFragProjectile* proj = &frag->info.projectile;

        if (proj->model && !(proj->fasset->flags & k_ZFRAGPROJECTILEASSET_HIDDEN)) {
#if IN_JUL19
            proj->model->Scale.x = proj->model->Scale.y = proj->model->Scale.z = proj->scale;
#else
            if (!(proj->fasset->flags & k_ZFRAGPROJECTILEASSET_MATRIX_SCALE)) {
                proj->model->Scale.x = proj->model->Scale.y = proj->model->Scale.z = proj->scale;
            }
#endif

            proj->model->Alpha = proj->alpha;
#if IN_JUL19
            if (frag->lifetime < 1.0f && !proj->fasset->child) {
                proj->model->Alpha *= frag->lifetime;
            }

            xModelRender(proj->model);
#else
            if (frag->lifetime < 1.0f && !proj->fasset->child) {
                if (proj->fasset->flags & k_ZFRAGPROJECTILEASSET_ADDITIVE_BLEND) {
                    xMat4x3& model_mat = *(xMat4x3*)proj->model->Mat;
                    F32 mag2 = model_mat.right.length2();
                    if (mag2 > xsqr(0.0001f)) {
                        F32 scale = frag->lifetime * xinvsqrt(mag2);
                        if (proj->fasset->flags & k_ZFRAGPROJECTILEASSET_MATRIX_SCALE)
                            scale *= proj->scale;
                        model_mat.right *= scale;
                        model_mat.up *= scale;
                        model_mat.at *= scale;
                    }

                    xModelBucket_Add(proj->model);
                } else {
                    xModelBucket_AddAlphaFade(proj->model, frag->lifetime);
                }
            } else {
                xModelBucket_Add(proj->model);
            }
#endif
        }

        frag = frag->next;
    }
}

static void exampleFragCB(zFrag*, zFragAsset*); // UNUSED
