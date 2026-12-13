#include "xCommon.h"
#include "zEntSimpleObj.h"

#include "iAnim.h"
#include "iAnimSKB.h"
#include "iCamera.h"
#include "iModel.h"
#include "xCam.h"
#include "xCollide.h"
#include "xEntMotion.h"
#include "xEvent.h"
#include "xFX.h"
#include "xFont.h"
#include "xGrid.h"
#include "xLightKit.h"
#include "xModel.h"
#include "xModelBucket.h"
#include "xModelPipe.h"
#include "xNavigationMeshAsset.h"
#include "xRenderState.h"
#include "xSkyDome.h"
#include "xString.h"
#include "xUpdateCull.h"
#include "xstransvc.h"
#include "xutil.h"
#include "zCam.h"
#include "zCollGeom.h"
#include "zDestructible.h"
#include "zGlobals.h"
#include "zGrid.h"
#include "zHashes.h"
#include "zLOD.h"
#include "zMain.h"
#include "zPlayer.h"
#include "zReactiveAnimation.h"
#include "zScene.h"
#include "zToss.h"

#include <stdlib.h>
#include <string.h>

static U32 sMgrCount;
static zSimpleMgr* sMgrList;
static U32 sSimpleCustomCount;
static xEnt** sSimpleCustomList;

static void zEntSimpleObj_Move(xEnt*, xScene*, F32, xEntFrame*);

#if !IN_JUL19
namespace {
void hack_run_at_60();
} // namespace
#endif

static S32 CmpSimpleMgr(const void* a, const void* b)
{
    const zSimpleMgr* simpA = (const zSimpleMgr*)a;
    const zSimpleMgr* simpB = (const zSimpleMgr*)b;

    if (simpA->lodAtomic[0] > simpB->lodAtomic[0]) return 1;

    if (simpA->lodAtomic[0] < simpB->lodAtomic[0]) return -1;

    if (simpA->lkit > simpB->lkit) return 1;

    if (simpA->lkit < simpB->lkit) return -1;

    return 0;
}

static void VisUpdateSimpleMgr(xEnt* ent)
{
    zEntSimpleObj* simpent = (zEntSimpleObj*)ent;
    if (simpent->smgr) {
        if (xEntIsVisible(ent) && (ent->model->Flags & ModelInstance_Render)) {
            simpent->smgr->flags |= 0x1;
        } else {
            simpent->smgr->flags &= ~0x1;
        }
    }
}

void zEntSimpleObj_MgrInit(zEntSimpleObj** entList, U32 entCount)
{
    U32 i;

#if !IN_JUL19
    hack_run_at_60();
#endif

    sMgrCount = 0;
    sMgrList = NULL;
    sSimpleCustomCount = 0;
    sSimpleCustomList = NULL;

    if (!entCount) {
        return;
    }

    U32 reactiveExtras = zReactiveCountExtraModels(entList, entCount);

    U32 modelsRequired = entCount + reactiveExtras;
    zEntSimpleObj** tempEntList = (zEntSimpleObj**)RwMalloc(modelsRequired * sizeof(zEntSimpleObj*), rwMEMHINTDUR_NADURATION);
    U32 tempEntCount = 0, custEntCount = 0;

    for (i = 0; i < entCount; i++) {
        zEntSimpleObj_ReReset(entList[i], globals.sceneCur);

        if (!(entList[i]->sflags & 0x10)) {
            if ((entList[i]->destructible || entList[i]->move || entList[i]->moreFlags & k_MORE_FLAGS_THROWABLE ||
                 entList[i]->moreFlags & k_MORE_FLAGS_ANIM_COLL || entList[i]->moreFlags & k_MORE_FLAGS_LEDGE_GRAB || entList[i]->miscflags & 0x1 ||
                 entList[i]->atbl || entList[i]->sflags & 0x4 || entList[i]->sflags & 0x8 || !entList[i]->model ||
                 entList[i]->model->Next || entList[i]->model->Anim || entList[i]->anim ||
                 entList[i]->baseType == eBaseTypeTrackPhysics || entList[i]->driver) &&
                !zReactiveIsReactive(*entList[i])) {
                tempEntList[modelsRequired - 1 - custEntCount] = entList[i];
                custEntCount++;

                if ((entList[i]->driver && !entList[i]->move) || entList[i]->moreFlags & k_MORE_FLAGS_THROWABLE) {
                    entList[i]->move = zEntSimpleObj_Move;
                    entList[i]->pflags |= k_XENT_IS_MOVING;
                    entList[i]->frame = (xEntFrame*)xMEMALLOC(sizeof(xEntFrame), 0);
                    entList[i]->frame->mat = *(xMat4x3*)entList[i]->model->Mat;
                }
            } else {
                entList[i]->baseFlags |= k_XBASE_NO_UPDATE_CULL;
                tempEntList[tempEntCount] = entList[i];
                tempEntCount++;

                if (zReactiveIsReactive(*entList[i]) && zReactiveNeedExtraModel(*entList[i])) {
                    tempEntList[tempEntCount] = entList[i];
                    tempEntCount++;
                }
            }
        }

        if (!zReactiveIsReactive(*entList[i])) {
            zEntSimpleObj* ent = entList[i];
            if (entList[i]->sasset->flags & 0x1) {
                F32 dt = 1.0f / VBLANKS_PER_SEC;
                F32 duration = iAnimDuration(ent->anim);
                S32 frameCount = duration / dt;
                S32 boneCount = ((iAnimSKBHeader*)ent->anim)->BoneCount;

                ent->fastMatList = (RwMatrix*)xMEMALLOC(boneCount * frameCount * sizeof(RwMatrix), 16);

                xQuat* q0 = (xQuat*)g_iAnim_workBuffer;
                xVec3* t0 = (xVec3*)(q0 + IANIM_MAX_BONES + 1);
                F32 t;

                RwMatrix* fastMatList = ent->fastMatList;

                S32 i;

                for (i = 0, t = 0.0f; i < frameCount; fastMatList += boneCount, t += dt, ++i) {
                    iAnimEval(ent->anim, t, 0, t0, q0);
                    iModelAnimMatrices(ent->model->Data, q0, t0, fastMatList);
                }
            } else {
                ent->fastMatList = NULL;
            }
        }
    }

    if (custEntCount) {
        sSimpleCustomCount = custEntCount;
        sSimpleCustomList = (xEnt**)xMEMALLOC(custEntCount * sizeof(xEnt*), 0);
        for (i = 0; i < custEntCount; i++) {
            sSimpleCustomList[i] = tempEntList[modelsRequired - 1 - i];
        }
    } else {
        sSimpleCustomCount = 0;
        sSimpleCustomList = NULL;
    }

    entList = tempEntList;
    entCount = tempEntCount;

    if (!entCount) {
        RwFree(tempEntList);
        return;
    }

    sMgrCount = entCount;
    sMgrList = (zSimpleMgr*)xMEMALLOC(sMgrCount * sizeof(zSimpleMgr), 64);

    zSimpleMgr* smgr = sMgrList;
    for (i = 0; i < entCount; i++) {
        if (zReactiveIsReactive(*entList[i])) {
            zReactivePreBucket(*entList[i]);
        }

        RpAtomic* model = entList[i]->model->Data;
        RwSphere oldbound = model->boundingSphere;
        model->boundingSphere.radius *= 1.1f;
        iModelWorldBoundSphere(model, entList[i]->model->Mat, &smgr->worldBound);
        model->boundingSphere = oldbound;

        zLODTable* lod = zLOD_Get(entList[i]);

        if (lod) {
            F32 distscale;
#if IN_JUL19
            {
#else
            if (lod->flags & k_ZLODTABLE_IGNORE_SCALE)
                distscale = 1.0f;
            else {
#endif
                distscale = xsqr(entList[i]->model->Mat->right.x) + xsqr(entList[i]->model->Mat->right.y) +
                            xsqr(entList[i]->model->Mat->right.z);
                if (distscale < xsqr(0.01f)) {
                    distscale = 1.0f;
                }
            }

            smgr->lodDist0 = lod->lodDist[0] ? lod->lodDist[0] * distscale : HUGE;
            smgr->noRenderDist = lod->noRenderDist ? lod->noRenderDist * distscale : HUGE;

            smgr->lodBucket[0] = lod->baseBucket;
            smgr->lodBucket[1] = lod->lodBucket[0];

            if (!smgr->lodBucket[1]) smgr->lodDist0 = HUGE;
        } else {
            smgr->lodDist0 = HUGE;
            smgr->noRenderDist = HUGE;
            smgr->lodBucket[0] = entList[i]->model->Bucket;
            smgr->lodBucket[1] = NULL;
        }

        smgr->flags = (*smgr->lodBucket[0])->Pipe.Flags & ~ePIPELINE_MASK;

        bool uvAnimated = ((*smgr->lodBucket[0])->Pipe.Flags & eMATFX_MASK) ? true : false;
        bool modelFlags = ((*smgr->lodBucket[0])->Pipe.Flags & ePIPELINE_MASK) == ePIPELINE_BOTH;
        if (smgr->lodBucket[1]) {
            uvAnimated = uvAnimated || (((*smgr->lodBucket[1])->Pipe.Flags & eMATFX_MASK) ? true : false);
            modelFlags = modelFlags || ((*smgr->lodBucket[1])->Pipe.Flags & ePIPELINE_MASK) == ePIPELINE_BOTH;
        }

        modelFlags = (smgr->flags & (eSRCBLEND_MASK | eDESTBLEND_MASK)) ? true : false;

        if (modelFlags || uvAnimated) {
            smgr->flags |= 0x2;
        } else if (((*smgr->lodBucket[0])->Pipe.Flags & ePIPELINE_MASK) == ePIPELINE_CLONE &&
                   (!smgr->lodBucket[1] || ((*smgr->lodBucket[1])->Pipe.Flags & ePIPELINE_MASK) == ePIPELINE_CLONE)) {
            smgr->flags |= 0x4;
        }

        if (entList[i]->model->FadeStart < 1e19f) {
            smgr->fadeDist = xsqr(entList[i]->model->FadeStart);
        } else {
            smgr->fadeDist = HUGE;
        }

        smgr->lodAtomic[0] = (*smgr->lodBucket[0])->OriginalData;
        smgr->lodAtomic[1] = smgr->lodBucket[1] ? (*smgr->lodBucket[1])->OriginalData : NULL;
        smgr->model = entList[i]->model;
        smgr->mat = entList[i]->model->Mat;
        smgr->ent = entList[i];
        smgr->lkit = entList[i]->model->LightKit;

        RwMatrixUpdate(smgr->mat);

        xEntUpdate(entList[i], globals.sceneCur, 0.0f);

        smgr++;
    }

    qsort(sMgrList, sMgrCount, sizeof(zSimpleMgr), CmpSimpleMgr);

    for (i = 0; i < sMgrCount; i++) {
        if (sMgrList[i].ent->smgr && zReactiveIsReactive(*sMgrList[i].ent)) {
            zReactiveAddExtraSimpleMgr(*sMgrList[i].ent, &sMgrList[i]);
        } else {
            sMgrList[i].ent->smgr = &sMgrList[i];
            if (!sMgrList[i].ent->visUpdate)
                sMgrList[i].ent->visUpdate = VisUpdateSimpleMgr;
            VisUpdateSimpleMgr(sMgrList[i].ent);
        }
    }

    RwFree(tempEntList);
}

void zEntSimpleObj_MgrUpdateRender(RpWorld*, F32 dt)
{
    U32 i;
    U32 currPipeFlags = 0;
    U32 pipeMask = eCULL_MASK | eFOGDISABLE;
    RwFogType oldfogtype = xglobals->fog.type;
    if (!oldfogtype) {
        pipeMask &= ~eFOGDISABLE;
    }
    F32 camX = globals.cam->mat.pos.x, camY = globals.cam->mat.pos.y, camZ = globals.cam->mat.pos.z;
    zSimpleMgr* smgr = sMgrList;
    for (i = sMgrCount; i; i--, smgr++) {
        U32 smgrFlags = smgr->flags;
        if (!(smgrFlags & 0x1)) {
            if (smgr->ent->smgr == smgr && zReactiveIsReactive(*smgr->ent))
                zReactiveDeactivate(*smgr->ent);
            continue;
        }

        F32 camdist2 = xsqr(camX - smgr->worldBound.center.x) + xsqr(camY - smgr->worldBound.center.y) +
                       xsqr(camZ - smgr->worldBound.center.z);

        if (camdist2 > smgr->noRenderDist) {
            if (zReactiveIsReactive(*smgr->ent))
                zReactiveDeactivate(*smgr->ent);
            continue;
        }

        if (xModelSphereCull(&smgr->worldBound)) {
            if (zReactiveIsReactive(*smgr->ent))
                zReactiveDeactivate(*smgr->ent);
            continue;
        }

        zEntSimpleObj* ent = smgr->ent;
        if (zReactiveIsReactive(*ent)) {
            if (zReactiveSelectLOD(*ent, camdist2)) {
                continue;
            }
        }

        U32 testPipeFlags = smgrFlags & pipeMask;
        U32 xorFlags = testPipeFlags ^ currPipeFlags;
        if (xorFlags) {
            currPipeFlags = testPipeFlags;
            if (xorFlags & eFOGDISABLE) {
                if (currPipeFlags & eFOGDISABLE) {
                    iCameraSetFog(false);
                } else {
                    iCameraSetFog(true);
                }
            }

            if (xorFlags & eCULL_MASK) {
                if ((currPipeFlags & eCULL_MASK) == ePIPECULL_FRONTONLY) {
                    RwRenderStateSet(rwRENDERSTATECULLMODE, (void*)rwCULLMODECULLBACK);
                } else if ((currPipeFlags & eCULL_MASK) <= ePIPECULL_DOUBLESIDED) {
                    RwRenderStateSet(rwRENDERSTATECULLMODE, (void*)rwCULLMODECULLNONE);
                }
            }
        }

        S32 picklod = camdist2 > smgr->lodDist0;
        if ((smgrFlags & 0x2) || camdist2 >= smgr->fadeDist) {
            xModelInstance* minst = smgr->model;
            minst->Bucket = smgr->lodBucket[picklod];
            minst->Data = smgr->lodAtomic[picklod];
            xModelBucket_Add(minst);
            continue;
        }

        RpAtomic* modelData = smgr->lodAtomic[picklod];
        modelData->worldBoundingSphere = *(RwSphere*)&smgr->worldBound;
        xLightKit_Enable(smgr->lkit, xglobals->currWorld);

        if (smgr->model->Flags & ModelInstance_ExternalColor) {
            xModelMaterialMul(smgr->model, smgr->model->RedMultiplier, smgr->model->GreenMultiplier, smgr->model->BlueMultiplier);
            iModelRender(modelData, smgr->mat);
            xModelResetMaterial(smgr->model);
        } else {
            iModelRender(modelData, smgr->mat);
        }
    }

    if (currPipeFlags & eFOGDISABLE) {
        iCameraSetFog(true);
    }

    if ((currPipeFlags & eCULL_MASK) > ePIPECULL_DOUBLESIDED) {
        RwRenderStateSet(rwRENDERSTATECULLMODE, (void*)rwCULLMODECULLNONE);
    }
}

void zEntSimpleObj_MgrCustomUpdate(zScene* s, F32 dt)
{
    for (U32 i = 0; i < sSimpleCustomCount; i++) {
        if (!(sSimpleCustomList[i]->baseFlags & k_XBASE_IS_UPDATE_CULLED)) {
            sSimpleCustomList[i]->update(sSimpleCustomList[i], s, dt);
        }
    }
}

void zEntSimpleObj_MgrCustomRender()
{
    for (U32 i = 0; i < sSimpleCustomCount; i++) {
        sSimpleCustomList[i]->render(sSimpleCustomList[i]);
    }
}

static void zEntSimpleObj_Render(xEnt* ent)
{
    if (!ent->model || !xEntIsVisible(ent)) {
        return;
    }

    xModelRender(ent->model);
}

void zEntTrackPhysics_Init(void* ent, void* asset)
{
    zEntSimpleObj_Init((zEntSimpleObj*)ent, (xEntAsset*)asset, true, true);
}

void zEntSimpleObj_Init(void* ent, void* asset)
{
    zEntSimpleObj_Init((zEntSimpleObj*)ent, (xEntAsset*)asset, false, true);
}

void zEntSimpleObj_Init(zEntSimpleObj* ent, xEntAsset* asset, bool physparams, bool candestroy)
{
    zEntInit(ent, asset, 'SIMP');

    if (physparams) {
        ent->baseType = eBaseTypeTrackPhysics;
    }

    xSimpleObjAsset* sasset;
    if (physparams) {
        sasset = (xSimpleObjAsset*)(asset + 1);
    } else {
        sasset = (xSimpleObjAsset*)(asset + 1);
    }

    ent->sasset = sasset;
    ent->sflags = 0;
    ent->smgr = NULL;

    if (ent->sasset->flags & 0x8) {
        ent->sflags |= 0x80;
    }
    if (ent->sasset->flags & 0x2) {
        ent->sflags |= 0x20;
    }
    if (ent->sasset->flags & 0x4) {
        ent->sflags |= 0x40;
    }
    if (ent->sasset->flags & 0x10) {
        ent->sflags |= 0x100;
    }

    ent->pflags = 0;
    ent->penby |= k_XENT_COLLTYPE_PC;
    ent->collType = ent->sasset->collType;
    ent->chkby = ent->collType ? (k_XENT_COLLTYPE_DYN | k_XENT_COLLTYPE_NPC | k_XENT_COLLTYPE_PC) : k_XENT_COLLTYPE_NONE;

    ent->move = NULL;
    ent->update = (xEntUpdateCallback)zEntSimpleObj_Update;
    ent->eventFunc = zEntSimpleObjEventCB;
    ent->render = zEntSimpleObj_Render;

    if (ent->linkCount) {
        if (physparams)
            ent->link = (xLinkAsset*)((U8*)((xSimpleObjAsset*)(ent->asset + 1) + 1) + 0x3c);
        else
            ent->link = (xLinkAsset*)((xSimpleObjAsset*)(ent->asset + 1) + 1);
    } else {
        ent->link = NULL;
    }

    ent->eventFunc = zEntSimpleObjEventCB;

    U32 tmpsize;
    RpAtomic* modelData;

    modelData = (RpAtomic*)xSTFindAsset(asset->modelInfoID, &tmpsize);

    void* animData = NULL;
    if (!(ent->miscflags & 0x1) && ent->asset->modelInfoID && ent->model && ent->model->Anim &&
        ent->model->Anim->Table && !strcmp("xEntAutoEventSimple", ent->model->Anim->Table->Name)) {
        xAnimPlaySetState(ent->model->Anim->Single, ent->model->Anim->Table->StateList);
        ent->miscflags |= 0x1;
    }
    else if (asset->animListID && !ent->atbl) {
        animData = xSTFindAsset(asset->animListID, &tmpsize);
        if (animData) {
            U32 animBoneCount = iAnimBoneCount(animData);
            if (!animBoneCount || animBoneCount != iModelNumBones(modelData)) {
                animData = NULL;
            }
        }
    }

    ent->anim = animData;
    ent->animTime = 0.0f;

    zEntReset(ent);

    xEntOpacityInit(&ent->opacity, ent);

    if (candestroy) {
        ent->destructible = NULL;
        U32 size = 0;
        if (ent->model) {
            U32 newid = xStrHashCat(ent->model->modelID, "_destruct");
            xDestructibleAsset* destruct = (xDestructibleAsset*)xSTFindAsset(newid, &size);
            if (destruct) {
                zDestructibleAsset_Init(newid, ent->destructible, ent, ent->asset->modelInfoID);
                ent->moreFlags |= k_MORE_FLAGS_HITTABLE;
            }

            if (ent->destructible) {
                ent->destructible->base_model = ent->model;
                ent->destructible->base_collision = ent->collModel;
                ent->destructible->has_animation = true;

                if (ent->destructible->dstates->animList) {
                    ent->anim = *ent->destructible->dstates->animList->animData;
                }
            }
        }
    }
}

static void zEntSimpleObj_Move(xEnt*, xScene*, F32, xEntFrame*)
{
}

void zEntSimpleObj_CustomMove(xEnt* ent, xScene*, F32, xEntFrame* frame)
{
    xMat4x3Copy(&frame->mat, (xMat4x3*)ent->model->Mat);
}

static void zEntSimple_Orientation(const xMat4x3& mat, RwMatrix* modelmat, bool use_world_up)
{
    F32 right_len = xVec3Length(modelmat->right.x, modelmat->right.y, modelmat->right.z);
    F32 up_len = xVec3Length(modelmat->up.x, modelmat->up.y, modelmat->up.z);
    F32 at_len = xVec3Length(modelmat->at.x, modelmat->at.y, modelmat->at.z);

    modelmat->at.x = mat.pos.x - modelmat->pos.x; modelmat->at.y = mat.pos.y - modelmat->pos.y; modelmat->at.z = mat.pos.z - modelmat->pos.z;

    xVec3 _up_ = { 0.0f, 1.0f, 0.0f }, _at_ = { modelmat->at.x, modelmat->at.y, modelmat->at.z }, _right_; xVec3Cross(&_right_, &_up_, &_at_);
    if (use_world_up) {
        xVec3Cross(&_at_, &_right_, &_up_);
    } else {
        xVec3Cross(&_up_, &_at_, &_right_);
    }

    xVec3Normalize(&_at_, &_at_);
    xVec3Normalize(&_up_, &_up_);
    xVec3Normalize(&_right_, &_right_);

    modelmat->at.x = _at_.x * at_len;
    modelmat->at.y = _at_.y * at_len;
    modelmat->at.z = _at_.z * at_len;
    modelmat->up.x = _up_.x * up_len;
    modelmat->up.y = _up_.y * up_len;
    modelmat->up.z = _up_.z * up_len;
    modelmat->right.x = _right_.x * right_len;
    modelmat->right.y = _right_.y * right_len;
    modelmat->right.z = _right_.z * right_len;
}

void zEntSimpleObj_Update(zEntSimpleObj* ent, xScene* sc, F32 dt)
{
    xEntUpdate(ent, sc, dt);

    bool use_world_up = ent->sflags & 0x100 ? true : false;

    if (ent->sflags & 0x20) {
        zEntSimple_Orientation(zCamGetMatrix(), ent->model->Mat, use_world_up);
    }

    if (ent->sflags & 0x40) {
        zEntSimple_Orientation(ZPLAYER->frame->mat, ent->model->Mat, use_world_up);
    }

    if (ent->destructible) {
        zDestructibleAsset_Update(ent, ent->destructible, sc, dt);
    }

    if (ent->anim && !(ent->sflags & 0x200)) {
        if (ent->model && !(ent->model->Flags & ModelInstance_NoRender)) {
            F32 duration = iAnimDuration(ent->anim);
            ent->animTime += dt;
            if (ent->animTime >= duration) {
                ent->animTime -= duration;
            }

            xQuat* q0 = (xQuat*)g_iAnim_workBuffer;
            xVec3* t0 = (xVec3*)(q0 + IANIM_MAX_BONES + 1);
            iAnimEval(ent->anim, ent->animTime, 0, t0, q0);
            iModelAnimMatrices(ent->model->Data, q0, t0, ent->model->Mat + 1);
        }
    }

    if (ent->model && !(ent->model->Pipe.Flags & eFORCEOPAQUE_MASK)) {
        xEntOpacityUpdate(&ent->opacity, ent, dt);
    }
}

void zEntSimpleObj_Setup(zEntSimpleObj* ent)
{
    if (ent->model) {
        zEntSetup(ent);
    }

#if !IN_JUL19
    if (ent->destructible && !ent->destructible->base_collision && ent->collModel) {
        ent->destructible->base_collision = ent->collModel;
    }
#endif
}

void zEntSimpleObj_Save(zEntSimpleObj* ent, xSerial* s)
{
    zEntSave(ent, s);
}

void zEntSimpleObj_Load(zEntSimpleObj* ent, xSerial* s)
{
    zEntLoad(ent, s);
}

void zEntSimpleObj_ReReset(zEntSimpleObj* ent, xScene*)
{
    U32 size = 0;
    if (ent->destructible && ent->model) {
        zDestructibleAsset_ReReset(ent->destructible, ent);
    }
}

void zEntSimpleObj_Reset(zEntSimpleObj* ent, xScene*)
{
    if (zReactiveIsReactive(*ent)) {
        S32 asdf = 1234;
    }

    U32 size = 0;
    if (ent->destructible && ent->model) {
        RpAtomic* imodel = (RpAtomic*)xSTFindAsset(ent->destructible->base_modelID);
        if (imodel) {
#if !IN_JUL19
            xLightKit* pLightKit = ent->model->LightKit;
#endif
            xSurface* surface;

            if (ent->model) {
                surface = ent->model->Surf;
                xModelInstanceFree(ent->model);
                ent->model = NULL;
            }

            ent->model = xEntLoadModel(NULL, imodel, ent->destructible->base_model);
            ent->model->Surf = surface;

#if !IN_JUL19
            xModelSetLightKit(ent->model, pLightKit);
#endif

            ent->model->Flags &= (U16)~ModelInstance_NoRender;
#if IN_JUL19
            ent->model->Pipe.Flags |= ePIPEFORCEOPAQUE_BLEND;
#endif
            ent->model->modelID = ent->destructible->base_modelID;

#if IN_JUL19
            xBoxForModelLocal(ent->bound.box.box, ent->model, false);
#else
            xBoxForModelLocal(ent->bound.box.box, ent->model, true);
#endif
            ent->bound.mat = (xMat4x3*)ent->model->Mat;
            xQuickCullForBound(&ent->bound.qcd, &ent->bound);
            xBoundUpdate(&ent->bound);
            zGridUpdateEnt(ent);
        }

        if (ent->destructible) {
            zDestructibleAsset_Reset(ent->destructible, ent);
            ent->destructible->base_model = ent->model;
            ent->destructible->base_collision = ent->collModel;
            ent->destructible->has_animation = true;

            if (ent->destructible->dstates->animList) {
                ent->anim = *ent->destructible->dstates->animList->animData;
            }
        }
    }

    if (ent->model)
        ent->bound.mat = (xMat4x3*)ent->model->Mat;
    else
        return;

    ent->pflags = 0;

    zEntReset(ent);

    if (ent->sasset->flags & 0x8) {
        ent->sflags |= 0x80;
    }
    if (ent->sasset->flags & 0x2) {
        ent->sflags |= 0x20;
    }
    if (ent->sasset->flags & 0x4) {
        ent->sflags |= 0x40;
    }
    if (ent->sasset->flags & 0x10) {
        ent->sflags |= 0x100;
    }

    ent->penby |= k_XENT_COLLTYPE_PC;
    ent->collType = ent->sasset->collType;
    ent->chkby = ent->collType ? (k_XENT_COLLTYPE_DYN | k_XENT_COLLTYPE_NPC | k_XENT_COLLTYPE_PC) : k_XENT_COLLTYPE_NONE;

    ent->move = NULL;
    ent->update = (xEntUpdateCallback)zEntSimpleObj_Update;
    ent->eventFunc = zEntSimpleObjEventCB;
    ent->render = zEntSimpleObj_Render;

    if (!zReactiveIsReactive(*ent)) {
        ent->animTime = 0.0f;
    }

    xGridRemove(&ent->gridb);

    if (ent->bupdate) {
        ent->bupdate(ent, (xVec3*)&ent->model->Mat->pos);
    } else {
        xEntDefaultBoundUpdate(ent, (xVec3*)&ent->model->Mat->pos);
    }

    xEntOpacityInit(&ent->opacity, ent);

    if ((ent->driver && !ent->move) || ent->moreFlags & k_MORE_FLAGS_THROWABLE) {
        ent->move = zEntSimpleObj_Move;
        ent->pflags |= k_XENT_IS_MOVING;
        ent->frame->mat = *(xMat4x3*)ent->model->Mat;
    }

    if (ent->smgr) {
        iModelWorldBoundSphere(ent->model->Data, ent->model->Mat, &ent->smgr->worldBound);
    }
}

void zEntSimpleObjEventCB(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget,
                          U32 toParamWidgetID)
{
    zEntSimpleObj* s = (zEntSimpleObj*)to;

    if (s->destructible && from != to) {
        zDestructibleAsset_EventCB(to, from, s->destructible, toEvent, toParam, toParamWidget, toParamWidgetID);
    }

    switch (toEvent) {
    case eEventVisible:
    case eEventFastVisible:
        xEntShow(s);
        break;

    case eEventInvisible:
    case eEventFastInvisible:
        xEntHide(s);
        break;

    case eEventCollision_Visible_On:
        s->collType = k_XENT_COLLTYPE_STAT;
        s->chkby |= k_XENT_COLLTYPE_NPC | k_XENT_COLLTYPE_PC;
        xEntShow(s);
        xGridRemove(&s->gridb);
        if (s->bupdate)
            s->bupdate(s, (xVec3*)&s->model->Mat->pos);
        else
            xEntDefaultBoundUpdate(s, (xVec3*)&s->model->Mat->pos);
        break;

    case eEventCollisionOn:
        s->collType = k_XENT_COLLTYPE_STAT;
        s->chkby = k_XENT_COLLTYPE_NPC | k_XENT_COLLTYPE_PC;
        if (s->bupdate) {
            s->bupdate(s, (xVec3*)&s->model->Mat->pos);
        } else {
            xEntDefaultBoundUpdate(s, (xVec3*)&s->model->Mat->pos);
        }
        break;

    case eEventCollisionReset:
        s->collType = s->sasset->collType;
        s->chkby = s->collType ? (k_XENT_COLLTYPE_DYN | k_XENT_COLLTYPE_NPC | k_XENT_COLLTYPE_PC) : k_XENT_COLLTYPE_NONE;
        if (s->bupdate) {
            s->bupdate(s, (xVec3*)&s->model->Mat->pos);
        } else {
            xEntDefaultBoundUpdate(s, (xVec3*)&s->model->Mat->pos);
        }
        break;

    case eEventCollision_Visible_Off:
        s->collType = k_XENT_COLLTYPE_NONE;
        s->chkby &= (U8)~(k_XENT_COLLTYPE_NPC | k_XENT_COLLTYPE_PC);
        xEntHide(s);
        break;

    case eEventCollisionOff:
        s->collType = k_XENT_COLLTYPE_NONE;
        s->chkby = k_XENT_COLLTYPE_NONE;
        if (s->bupdate) {
            s->bupdate(s, (xVec3*)&s->model->Mat->pos);
        } else {
            xEntDefaultBoundUpdate(s, (xVec3*)&s->model->Mat->pos);
        }
        break;

    case eEventCameraCollideOn:
        zCollGeom_CamEnable(s);
        break;

    case eEventCameraCollideOff:
        zCollGeom_CamDisable(s);
        break;

    case eEventReset:
        zEntSimpleObj_Reset(s, globals.sceneCur);
        break;

    case eEventSceneBegin:
        if (s->model) {
            s->bupdate(s, (xVec3*)&s->model->Mat->pos);
            s->bupdate(s, (xVec3*)&s->model->Mat->pos);
        }
        break;

    case eEventAnimPlay:
    case eEventAnimPlayLoop:
    case eEventAnimStop:
    case eEventAnimPause:
    case eEventAnimResume:
    case eEventAnimTogglePause:
    case eEventAnimPlayRandom:
    case eEventAnimPlayMaybe:
        zEntAnimEvent(s, toEvent, toParam);
        break;

    case eEventSetSkyDome:
        xSkyDome_AddEntity(s, toParam[0], toParam[1], toParam[2] == 0.0f);
        break;

    case eEventLaunchShrapnel: {
        zShrapnelAsset* shrap = (zShrapnelAsset*)toParamWidget;
        if (shrap && shrap->initCB) {
            shrap->initCB(shrap, s->model, NULL, NULL);
        }
        break;
    }

    case eEventDestroy:
        if (s->driver) {
            s->driver->driving_count--;
            s->driver = NULL;
        }
        break;

    case eEventSetOpacity:
#if IN_JUL19
        if (toParam[0] > 0.0f && s->model) {
#else
        if (toParam[0] >= 0.0f && s->model) {
#endif
            s->model->Alpha = toParam[0];
        }

        s->opacity.delta_opacity = toParam[1];
        s->opacity.delta_opacity_2 = toParam[2];
        break;

    case eEventSetLightKit:
        if (s->smgr) {
            s->smgr->lkit = (xLightKit*)toParamWidget;
        }

        xModelSetLightKit(s->model, (xLightKit*)toParamWidget);
        break;

    case eEventSetUpdateDistance:
        if (globals.updateMgr) {
            if (toParam[0] <= 0.0f) {
                xUpdateCull_SetCB(globals.updateMgr, s, xUpdateCull_AlwaysTrueCB, NULL);
            } else {
                FloatAndVoid dist;
                dist.f = xsqr(toParam[0]);
                xUpdateCull_SetCB(globals.updateMgr, s, xUpdateCull_DistanceSquaredCB, dist.v);
            }
        }
        break;

    case eEventThrow:
        if (!z::toss::find(s)) {
            z::toss::add(z::toss(s, (pointer_asset*)toParamWidget, toParam[0], toParam[1], toParam[2], from));
        }
        break;

    case eEventHit:
    case eEventConnectToChild:
        break;

    default:
        break;
    }
}

void zEntSimpleObj_MoveUpdate(zEntSimpleObj* object)
{
    if (object->smgr)
        iModelWorldBoundSphere(object->model->Data, object->model->Mat, &object->smgr->worldBound);
}

#if !IN_JUL19
namespace {
void stay_hidden_dammit(xEnt* ent);

void banish_entity(zEntSimpleObj* ent)
{
    ent->sflags |= 0x10;
    ent->asset->flags &= (U8)~k_XENT_IS_VISIBLE;
    ent->flags &= (U8)~k_XENT_IS_VISIBLE;
    ent->visUpdate = stay_hidden_dammit;
    ent->chkby = k_XENT_COLLTYPE_NONE;
    ent->penby = k_XENT_COLLTYPE_NONE;
    ent->asset->pflags = 0;
    ent->pflags = 0;
    ent->asset->moreFlags = k_MORE_FLAGS_COLL_OFF;
    ent->moreFlags = k_MORE_FLAGS_COLL_OFF;
}

void stay_hidden_dammit(xEnt* ent)
{
    banish_entity((zEntSimpleObj*)ent);
}

void hide_entities(const U32* ids, S32 size)
{
    U32 bytes = size * sizeof(U32);
    U32* hide = (U32*)xMEMPUSHTEMP(bytes);
    memcpy(hide, ids, bytes);

    zScene& scene = *globals.sceneCur;
    zEntSimpleObj* it = (zEntSimpleObj*)scene.baseList[eBaseTypeStatic], *end = it + scene.baseCount[eBaseTypeStatic];

    for (; it != end; it++) {
        U32 id = it->id;
        for (S32 i = 0; i < size; i++) {
            if (id == hide[i]) {
                banish_entity(it);
                size--;
                hide[i] = hide[size];
                break;
            }
        }
    }

    xMEMPOPTEMP(hide);
}

const U32 hs01_hidden_entities[] = {
    HASH_glow_traffic_light_hs01,
    HASH_glow_traffic_light_hs010,
    HASH_glow_traffic_light_hs011,
    HASH_glow_traffic_light_hs012,
    HASH_glow_traffic_light_hs013,
    HASH_glow_traffic_light_hs014,
    HASH_glow_traffic_light_hs015,
    HASH_glow_traffic_light_hs016,
    HASH_glow_traffic_light_hs017,
    HASH_glow_traffic_light_hs018,
    HASH_glow_traffic_light_hs019,
    HASH_glow_traffic_light_hs02,
    HASH_glow_traffic_light_hs020,
    HASH_glow_traffic_light_hs021,
    HASH_glow_traffic_light_hs022,
    HASH_glow_traffic_light_hs023,
    HASH_glow_traffic_light_hs024,
    HASH_glow_traffic_light_hs025,
    HASH_glow_traffic_light_hs026,
    HASH_glow_traffic_light_hs027,
    HASH_glow_traffic_light_hs028,
    HASH_glow_traffic_light_hs029,
    HASH_glow_traffic_light_hs03,
    HASH_glow_traffic_light_hs030,
    HASH_glow_traffic_light_hs031,
    HASH_glow_traffic_light_hs032,
    HASH_glow_traffic_light_hs033,
    HASH_glow_traffic_light_hs034,
    HASH_glow_traffic_light_hs035,
    HASH_glow_traffic_light_hs036,
    HASH_glow_traffic_light_hs037,
    HASH_glow_traffic_light_hs038,
    HASH_glow_traffic_light_hs039,
    HASH_glow_traffic_light_hs04,
    HASH_glow_traffic_light_hs040,
    HASH_glow_traffic_light_hs041,
    HASH_glow_traffic_light_hs042,
    HASH_glow_traffic_light_hs043,
    HASH_glow_traffic_light_hs044,
    HASH_glow_traffic_light_hs045,
    HASH_glow_traffic_light_hs046,
    HASH_glow_traffic_light_hs047,
    HASH_glow_traffic_light_hs048,
    HASH_glow_traffic_light_hs049,
    HASH_glow_traffic_light_hs05,
    HASH_glow_traffic_light_hs050,
    HASH_glow_traffic_light_hs051,
    HASH_glow_traffic_light_hs052,
    HASH_glow_traffic_light_hs053,
    HASH_glow_traffic_light_hs054,
    HASH_glow_traffic_light_hs055,
    HASH_glow_traffic_light_hs056,
    HASH_glow_traffic_light_hs057,
    HASH_glow_traffic_light_hs058,
    HASH_glow_traffic_light_hs059,
    HASH_glow_traffic_light_hs06,
    HASH_glow_traffic_light_hs060,
    HASH_glow_traffic_light_hs061,
    HASH_glow_traffic_light_hs062,
    HASH_glow_traffic_light_hs063,
    HASH_glow_traffic_light_hs064,
    HASH_glow_traffic_light_hs065,
    HASH_glow_traffic_light_hs066,
    HASH_glow_traffic_light_hs067,
    HASH_glow_traffic_light_hs068,
    HASH_glow_traffic_light_hs069,
    HASH_glow_traffic_light_hs07,
    HASH_glow_traffic_light_hs070,
    HASH_glow_traffic_light_hs071,
    HASH_glow_traffic_light_hs072,
    HASH_glow_traffic_light_hs073,
    HASH_glow_traffic_light_hs074,
    HASH_glow_traffic_light_hs075,
    HASH_glow_traffic_light_hs076,
    HASH_glow_traffic_light_hs077,
    HASH_glow_traffic_light_hs078,
    HASH_glow_traffic_light_hs079,
    HASH_glow_traffic_light_hs08,
    HASH_glow_traffic_light_hs080,
    HASH_glow_traffic_light_hs081,
    HASH_glow_traffic_light_hs082,
    HASH_glow_traffic_light_hs083,
    HASH_glow_traffic_light_hs084,
    HASH_glow_traffic_light_hs085,
    HASH_glow_traffic_light_hs09,
    HASH_mailbox_hs014,
    HASH_mailbox_hs015,
    HASH_mailbox_hs016,
    HASH_mailbox_hs017,
    HASH_mailbox_hs018,
    HASH_mailbox_hs019,
    HASH_mailbox_hs020,
    HASH_mailbox_hs021,
    HASH_mailbox_hs022,
    HASH_mailbox_hs023,
    HASH_mailbox_hs04,
    HASH_mailbox_hs05,
    HASH_mailbox_hs06,
    HASH_plant_shrubrectangle_hs017,
    HASH_plant_shrubrectangle_hs018,
    HASH_plant_shrubrectangle_hs019,
    HASH_plant_shrubrectangle_hs033,
    HASH_plant_shrubrectangle_hs034,
    HASH_plant_shrubrectangle_hs035,
    HASH_plant_shrubrectangle_hs036,
    HASH_plant_shrubrectangle_hs037,
    HASH_plant_shrubrectangle_hs038,
    HASH_plant_shrubrectangle_hs039,
    HASH_plant_shrubrectangle_hs040,
    HASH_plant_shrubrectangle_hs041,
    HASH_plant_shrubrectangle_hs042,
    HASH_plant_shrubrectangle_hs043,
    HASH_roadsign_speed35_hs010,
    HASH_roadsign_speed35_hs011,
    HASH_roadsign_speed35_hs09,
    HASH_roadsign_speed35_hs08,
    HASH_shadow_plant_hs08,
    HASH_shadow_plant_hs09,
    HASH_shadow_plant_hs010,
    HASH_shadow_plant_hs011,
    HASH_shadow_plant_hs012,
    HASH_shadow_plant_hs013,
    HASH_shadow_plant_hs014,
    HASH_shadow_plant_hs015,
    HASH_shadow_plant_hs016,
    HASH_shadow_plant_hs017,
    HASH_streetlight_hs025,
    HASH_streetlight_hs026,
    HASH_streetlight_hs027,
    HASH_streetlight_hs028,
    HASH_streetlight_hs029,
    HASH_streetlight_hs030,
    HASH_streetlight_hs031,
    HASH_streetlight_hs032,
    HASH_streetlight_hs033,
    HASH_streetlight_hs034,
    HASH_streetlight_hs035,
    HASH_streetlight_hs036,
    HASH_streetlight_hs037,
    HASH_streetlight_hs038,
    HASH_streetlight_hs039,
    HASH_streetlight_hs040,
    HASH_streetlight_hs041,
    HASH_streetlight_hs042,
    HASH_streetlight_hs043,
    HASH_streetlight_hs044,
    HASH_streetlight_hs045,
    HASH_streetlight_hs046,
    HASH_streetlight_hs047,
    HASH_streetlight_hs048,
    HASH_streetlight_hs049,
    HASH_streetlight_hs050,
    HASH_streetlight_hs051,
    HASH_streetlight_hs052,
    HASH_streetlight_hs053,
    HASH_streetlight_hs056,
    HASH_streetlight_hs057,
    HASH_streetlight_hs058,
    HASH_streetlight_hs059,
    HASH_streetlight_hs060,
    HASH_streetlight_hs061,
    HASH_streetlight_hs062,
    HASH_streetlight_hs063,
    HASH_streetlight_hs064,
    HASH_streetlight_hs065,
    HASH_streetlight_hs066,
    HASH_streetlight_hs067,
    HASH_streetlight_hs068,
    HASH_streetlight_hs069,
    HASH_streetlight_hs07,
    HASH_streetlight_hs070,
    HASH_streetlight_hs071,
    HASH_streetlight_hs072,
    HASH_tree_greencard_hs010,
    HASH_tree_greencard_hs011,
    HASH_tree_greencard_hs012,
    HASH_tree_greencard_hs013,
    HASH_tree_greencard_hs014,
    HASH_tree_greencard_hs015,
    HASH_tree_greencard_hs016,
    HASH_tree_greencard_hs017,
    HASH_tree_greencard_hs02,
    HASH_tree_greencard_hs04,
    HASH_tree_greencard_hs05,
    HASH_tree_greencard_hs06,
    HASH_tree_greencard_hs07,
    HASH_tree_greencard_hs08,
    HASH_tree_greencard_hs09,
    HASH_tree_round_planter_hs011,
    HASH_tree_round_planter_hs012,
    HASH_tree_round_planter_hs013,
    HASH_tree_round_planter_hs014,
    HASH_tree_round_planter_hs015,
    HASH_tree_round_planter_hs016,
    HASH_tree_round_planter_hs026,
    HASH_tree_round_planter_hs027,
    HASH_tree_round_planter_hs028,
    HASH_tree_round_planter_hs029,
    HASH_tree_round_planter_hs030,
    HASH_tree_round_planter_hs031,
    HASH_tree_round_planter_hs032,
    HASH_tree_round_planter_hs033,
    HASH_tree_round_planter_hs034,
    HASH_tree_round_planter_hs035,
    HASH_tree_round_planter_hs036,
    HASH_tree_round_planter_hs037,
    HASH_tree_round_planter_hs038,
    HASH_tree_round_planter_hs039,
    HASH_tree_round_planter_hs040,
    HASH_tree_round_planter_hs041,
    HASH_tree_round_planter_hs042,
    HASH_tree_round_planter_hs043,
    HASH_tree_round_planter_hs044,
    HASH_tree_round_planter_hs045,
    HASH_tree_round_planter_hs046,
    HASH_tree_round_planter_hs047,
    HASH_tree_round_planter_hs048,
    HASH_tree_round_planter_hs049,
    HASH_tree_round_planter_hs08,
    HASH_tree_round_planter_hs09,
    HASH_bus_cover_hs012,
    HASH_bus_cover_hs013,
    HASH_FIREHYD_WATER_SIMP_08,
    HASH_FIREHYD_WATER_SIMP_09,
    HASH_FIREHYD_WATER_SIMP_10,
    HASH_FIREHYD_WATER_SIMP_11,
    HASH_flagpole_hs01,
    HASH_flagpole_hs010,
    HASH_flagpole_hs011,
    HASH_flagpole_hs014,
    HASH_flagpole_hs02,
    HASH_flagpole_hs03,
    HASH_flagpole_hs05,
    HASH_flagpole_hs06,
    HASH_flagpole_hs07,
    HASH_flagpole_hs08,
    HASH_flagpole_hs09,
    HASH_manholecover_hs011,
    HASH_manholecover_hs012,
    HASH_manholecover_hs013,
    HASH_manholecover_hs014,
    HASH_manholecover_hs015,
    HASH_manholecover_hs016,
    HASH_manholecover_hs017,
    HASH_manholecover_hs018,
    HASH_manholecover_hs019,
};

const U32 rs01_hidden_entities[] = {
    HASH_console_curved_glowcard_rs_006,
    HASH_console_curved_glowcard_rs_007,
    HASH_console_straight_a_glowcard_rs_,
    HASH_console_curved_nodest_rs_014,
    HASH_console_curved_nodest_rs_015,
    HASH_console_straight_a_nodest_rs_01,
};

struct hidden_entity_set // GUESSED NAME
{
    S32 scene; // GUESSED NAME
    const U32* ids; // GUESSED NAME
    S32 size; // GUESSED NAME
};

const hidden_entity_set hidden_entities[] = {
    { IDTAG('H','S','0','1'), hs01_hidden_entities, ARRAY_LENGTH(hs01_hidden_entities) },
    { IDTAG('R','S','0','1'), rs01_hidden_entities, ARRAY_LENGTH(rs01_hidden_entities) },
};

void hack_run_at_60()
{
    S32 scene = globals.sceneCur->sceneID;

    for (S32 i = 0; i < ARRAY_LENGTH(hidden_entities); i++) {
        const hidden_entity_set& set = hidden_entities[i];
        if (set.scene == scene) {
            hide_entities(set.ids, set.size);
            return;
        }
    }
}
} // namespace
#endif
