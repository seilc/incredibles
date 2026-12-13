#include "xCommon.h"
#include "zEnt.h"

#include "iModel.h"
#include "xEvent.h"
#include "xMath.h"
#include "xModel.h"
#include "xModelAsset.h"
#include "xRand.h"
#include "xString.h"
#include "xstransvc.h"
#include "xutil.h"
#include "zAnimList.h"
#include "zAnimListAsset.h"
#include "zGlobals.h"
#include "zHashes.h"
#include "zMain.h"
#include "zNPC.h"
#include "zNPCTypes.h"
#include "zPlayer.h"
#include "zScene.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum
{
    // GUESSED NAMES, except XENT_ANIM_IDLE, XENT_ANIM_NOMORE
    XENT_ANIM_IDLE,
    XENT_ANIM_ANIM02,
    XENT_ANIM_ANIM03,
    XENT_ANIM_ANIM04,
    XENT_ANIM_ANIM05,
    XENT_ANIM_NOMORE
};

inline void checkpoint_collision_hack(zEnt* ent)
{
    static U32 model_id = HASH_checkpoint_bind;
    if (ent->asset->modelInfoID != model_id) {
        return;
    }

    static xTWEAKABLE F32 xlower = -0.5f, xupper = 0.5f;
    static xTWEAKABLE F32 ylower = 0.0f, yupper = 5.0f;
    xBound& bound = ent->bound;
    bound.type = k_XBOUNDTYPE_BOX;
    xVec3& lower = bound.box.box.lower, &upper = bound.box.box.upper;
    lower = upper = xEntGetFrame(ent)->pos;
    lower.x += xlower; lower.y += ylower; lower.z += xlower;
    upper.x += xupper; upper.y += yupper; upper.z += xupper;
    xEntDefaultBoundUpdate(ent, &xEntGetFrame(ent)->pos);

    ent->miscflags |= (U8)0x8;

    xEntAnimateCollision(*ent, false);
    xModelAnimCollStop(*(ent->collModel ? ent->collModel : ent->model));
    ent->moreFlags &= (U8)~(k_MORE_FLAGS_ANIM_COLL | k_MORE_FLAGS_MODEL_COLL);
    ent->asset->moreFlags &= (U8)~(k_MORE_FLAGS_ANIM_COLL | k_MORE_FLAGS_MODEL_COLL);

    ent->baseFlags &= (U16)~k_XBASE_RECEIVES_SHADOWS;
    ent->asset->baseFlags &= (U16)~k_XBASE_RECEIVES_SHADOWS;
}

void zEntInit(zEnt* ent, xEntAsset* asset, U32 type)
{
    xEntInit(ent, asset);

    ent->update = (xEntUpdateCallback)zEntUpdate;

    if (type == 'PLYR') {
        ent->collType = k_XENT_COLLTYPE_PC;
        ent->collLev = k_XENT_COLLLEV_BOUND;
        ent->bound.type = k_XBOUNDTYPE_SPHERE;
        zEntParseModelInfo(ent, asset->modelInfoID);
    } else if (type == 'VIL ') {
        ent->collType = k_XENT_COLLTYPE_NPC;
        ent->collLev = k_XENT_COLLLEV_BOUND;
        ent->bound.type = k_XBOUNDTYPE_SPHERE;
        ent->moreFlags |= k_MORE_FLAGS_HITTABLE;
        zEntParseModelInfo(ent, asset->modelInfoID);
    } else if (type == 'ITEM') {
        ent->collType = k_XENT_COLLTYPE_STAT;
        ent->collLev = k_XENT_COLLLEV_BOUND;
        ent->bound.type = k_XBOUNDTYPE_SPHERE;
        ent->eventFunc = NULL;
        zEntParseModelInfo(ent, asset->modelInfoID);
    } else if (type == 'PKUP') {
        ent->collType = k_XENT_COLLTYPE_NONE;
        ent->bound.type = k_XBOUNDTYPE_NONE;
    } else if (type == 'ZLIN') {
        ent->collType = k_XENT_COLLTYPE_DYN;
        zEntParseModelInfo(ent, asset->modelInfoID);
        ent->bound.type = k_XBOUNDTYPE_OBB;
        ent->bound.mat = (xMat4x3*)ent->model->Mat;
    } else if (type == 'PLAT') {
        ent->collType = k_XENT_COLLTYPE_DYN;
        if (asset->moreFlags & k_MORE_FLAGS_MODEL_COLL) {
            ent->collLev = k_XENT_COLLLEV_MODEL;
        } else {
            ent->collLev = k_XENT_COLLLEV_BOUND;
        }
        zEntParseModelInfo(ent, asset->modelInfoID);
        ent->bound.type = k_XBOUNDTYPE_OBB;
        ent->bound.mat = (xMat4x3*)ent->model->Mat;
    } else if (type == 'PEND') {
        ent->collType = k_XENT_COLLTYPE_DYN;
        if (asset->moreFlags & k_MORE_FLAGS_MODEL_COLL) {
            ent->collLev = k_XENT_COLLLEV_MODEL;
        } else {
            ent->collLev = k_XENT_COLLLEV_BOUND;
        }
        zEntParseModelInfo(ent, asset->modelInfoID);
        ent->bound.type = k_XBOUNDTYPE_OBB;
        ent->bound.mat = (xMat4x3*)ent->model->Mat;
    } else if (type == 'TRIG') {
        ent->collType = k_XENT_COLLTYPE_TRIG;
        ent->bound.type = k_XBOUNDTYPE_NONE;
    } else if (type == 'HANG') {
        ent->collType = k_XENT_COLLTYPE_DYN;
        ent->collLev = k_XENT_COLLLEV_BOUND;
        ent->bound.type = k_XBOUNDTYPE_SPHERE;
        zEntParseModelInfo(ent, asset->modelInfoID);
    } else if (type == 'SIMP' || type == 'TRCK') {
        ent->collType = k_XENT_COLLTYPE_STAT;
        ent->collType = k_XENT_COLLTYPE_DYN;
        if (asset->moreFlags & k_MORE_FLAGS_MODEL_COLL) {
            ent->collLev = k_XENT_COLLLEV_MODEL;
        } else {
            ent->collLev = k_XENT_COLLLEV_BOUND;
        }
        ent->bound.type = k_XBOUNDTYPE_OBB;
        zEntParseModelInfo(ent, asset->modelInfoID);
        if (!ent->model) {
            return;
        }
        ent->bound.mat = (xMat4x3*)ent->model->Mat;
    } else if (type == 'UI  ') {
    } else if (type == 'BUTN') {
        ent->collType = k_XENT_COLLTYPE_DYN;
        if (asset->moreFlags & k_MORE_FLAGS_MODEL_COLL) {
            ent->collLev = k_XENT_COLLLEV_MODEL;
        } else {
            ent->collLev = k_XENT_COLLLEV_BOUND;
        }
        ent->bound.type = k_XBOUNDTYPE_OBB;
        ent->moreFlags |= k_MORE_FLAGS_HITTABLE;
        zEntParseModelInfo(ent, asset->modelInfoID);
        ent->bound.mat = (xMat4x3*)ent->model->Mat;
    } else if (type == 'DSTR') {
        ent->collType = k_XENT_COLLTYPE_DYN;
        if (asset->moreFlags & k_MORE_FLAGS_MODEL_COLL) {
            ent->collLev = k_XENT_COLLLEV_MODEL;
        } else {
            ent->collLev = k_XENT_COLLLEV_BOUND;
        }
        ent->bound.type = k_XBOUNDTYPE_OBB;
        ent->moreFlags |= k_MORE_FLAGS_HITTABLE;
        zEntParseModelInfo(ent, asset->modelInfoID);
        ent->bound.mat = (xMat4x3*)ent->model->Mat;
    } else if (type == 'EGEN') {
        ent->collType = k_XENT_COLLTYPE_DYN;
        if (asset->moreFlags & k_MORE_FLAGS_MODEL_COLL) {
            ent->collLev = k_XENT_COLLLEV_MODEL;
        } else {
            ent->collLev = k_XENT_COLLLEV_BOUND;
        }
        ent->bound.type = k_XBOUNDTYPE_OBB;
        zEntParseModelInfo(ent, asset->modelInfoID);
        ent->bound.mat = (xMat4x3*)ent->model->Mat;
    } else if (type == 'TBOX') {
        ent->collType = k_XENT_COLLTYPE_STAT;
        ent->collLev = k_XENT_COLLLEV_MODEL;
        ent->bound.type = k_XBOUNDTYPE_OBB;
        zEntParseModelInfo(ent, asset->modelInfoID);
        ent->bound.mat = (xMat4x3*)ent->model->Mat;
    }

    if (asset->animListID) {
        S32 num_used = zAnimListGetNumUsed(asset->animListID);
        if (num_used > 0) {
            ent->atbl = zAnimListGetTable(asset->animListID);
            xAnimPoolAlloc(&globals.sceneCur->mempool, ent, ent->atbl, ent->model);

            xAnimState* ast = xAnimTableGetState(ent->atbl, "idle");
            if (ast) {
                xAnimSingle* single = ent->model->Anim->Single;
                xAnimPlaySetState(single, ast);
                single->CurrentSpeed = 1.0f;
                xModelEval(ent->model);
            }
        } else {
            ent->atbl = NULL;
        }
    } else {
        ent->atbl = NULL;
    }

    xEntInitForType(ent);
}

void zEntSetup(zEnt* ent)
{
    xEntSetup(ent);

    checkpoint_collision_hack(ent);
}

void zEntSave(zEnt* ent, xSerial* s)
{
    xEntSave(ent, s);
}

void zEntLoad(zEnt* ent, xSerial* s)
{
    xEntLoad(ent, s);
}

void zEntReset(zEnt* ent)
{
    xEntReset(ent);

    if (ent->asset->animListID && ent->atbl) {
        xAnimState* ast = xAnimTableGetState(ent->atbl, "idle");
        if (ast) {
#if !IN_JUL19
            if (ent->model->Anim) {
#endif
                xAnimSingle* single = ent->model->Anim->Single;
                single->State = ast;
                single->Time = 0.0f;
                single->CurrentSpeed = 1.0f;
                xModelEval(ent->model);
#if !IN_JUL19
            }
#endif
        }
    }

    if (!(ent->miscflags & 0x1) && ent->asset->modelInfoID && ent->model && ent->model->Anim && ent->model->Anim->Table && strcmp("xEntAutoEventSimple", ent->model->Anim->Table->Name) == 0) {
        xAnimPlaySetState(ent->model->Anim->Single, ent->model->Anim->Table->StateList);
        ent->miscflags |= (U8)0x1;
    }

    checkpoint_collision_hack(ent);
}

void zEntUpdate(zEnt* ent, zScene* scene, F32 elapsedSec)
{
    xEntUpdate(ent, scene, elapsedSec);
}

void zEntEventAll(xBase* from, U32 fromEvent, U32 toEvent, F32* toParam)
{
    zScene* s = globals.sceneCur;

    for (U16 i = 0; i < s->num_base; i++) {
        if (s->base[i] && s->base[i]->baseType != eBaseTypeGroup) {
            zEntEvent(from, fromEvent, s->base[i], toEvent, toParam);
        }
    }
}

void zEntEventAllOfType(xBase* from, U32 fromEvent, U32 toEvent, F32* toParam, U32 type)
{
    zScene* s = globals.sceneCur;
    if (s) {
        for (U16 i = 0; i < s->num_base; i++) {
            if (s->base[i] && type == s->base[i]->baseType) {
                zEntEvent(from, fromEvent, s->base[i], toEvent, toParam);
            }
        }
    }
}

void zEntEventAllOfType(U32 toEvent, U32 type)
{
    zEntEventAllOfType(NULL, 0, toEvent, NULL, type);
}

xModelInstance* zEntRecurseModelInfo(void* info, xEnt* ent)
{
    U32 i, bufsize;
    RpAtomic* imodel;
    xModelInstance* tempInst[64];
    xModelAssetInfo* zinfo = (xModelAssetInfo*)info;
    xModelAssetInst* zinst = (xModelAssetInst*)(zinfo + 1);

    memset(tempInst, 0, sizeof(tempInst));

    for (i = 0; i < zinfo->NumModelInst; i++) {
        imodel = (RpAtomic*)xSTFindAsset(zinst[i].ModelID, &bufsize);

        if (*(U32*)imodel == 'FNIM') {
            tempInst[i] = zEntRecurseModelInfo(imodel, ent);
            if (i != 0) {
                tempInst[i]->Flags |= zinst[i].Flags;
                tempInst[i]->BoneIndex = zinst[i].Bone;
                xModelInstanceAttach(tempInst[i], tempInst[zinst[i].Parent]);
            }
        } else {
            if (i == 0) {
                tempInst[i] = xModelInstanceAlloc(imodel, ent, 0);
                tempInst[i]->modelID = zinst[i].ModelID;

                while ((imodel = iModelFile_RWMultiAtomic(imodel)) != NULL) {
                    xModelInstanceAttach(xModelInstanceAlloc(imodel, ent, ModelInstance_NoMatrices), tempInst[i]);
                }
            } else {
                tempInst[i] = xModelInstanceAlloc(imodel, ent, zinst[i].Flags, zinst[i].Bone);
                xModelInstanceAttach(tempInst[i], tempInst[zinst[i].Parent]);

                while ((imodel = iModelFile_RWMultiAtomic(imodel)) != NULL) {
                    xModelInstanceAttach(xModelInstanceAlloc(imodel, ent, ModelInstance_NoMatrices), tempInst[i]);
                }
            }
        }
    }

    if (zinfo->AnimTableID) {
        xAnimTable* table = (xAnimTable*)xSTFindAsset(zinfo->AnimTableID, &bufsize);
        tempInst[0]->Anim = xAnimPoolAlloc(&globals.sceneCur->mempool, ent, table, tempInst[0]);
    }

    return tempInst[0];
}

void zEntParseModelInfo(xEnt* ent, U32 assetID)
{
    U32 bufsize;
    void* info = xSTFindAsset(assetID, &bufsize);
    const char* cs = NULL;

    if (info) {
        if (*(U32*)info == 'FNIM') {
            ent->model = zEntRecurseModelInfo(info, ent);
        } else {
            xEntLoadModel(ent, (RpAtomic*)info);
            ent->model->modelID = assetID;
        }
    }
}

void zEntAnimEventCore(xModelInstance* model, xAnimTable* atbl, U32 animEvent, const F32* animParam, xEnt*)
{
    xAnimPlay* play = model->Anim;

    if (!play) return;
    xAnimSingle* single = play->Single;
    if (!single) return;

    switch (animEvent) {
    case eEventAnimPlay:
    case eEventAnimPlayLoop:
        if (animParam) {
            S32 anum = (S32)animParam[0] - 1;
            if (anum >= 0 && anum < ZANIMLIST_NUM) {
                if (atbl) {
                    char name[12];
                    if (animEvent == eEventAnimPlayLoop) {
                        sprintf(name, "loop%d", anum);
                    } else {
                        sprintf(name, "stop%d", anum);
                    }

                    xAnimState* ast = xAnimTableGetState(atbl, name);
                    if (ast) {
                        xAnimPlaySetState(single, ast);
                        if (animParam[2] == 0.0f) {
                            ast->Speed = single->CurrentSpeed = 1.0f;
                        } else {
                            ast->Speed = single->CurrentSpeed = animParam[2];
                        }

                        xAnimPlayUpdate(play, 0.0f);
                        xAnimPlayEval(play);
                    }
                }
            }
        }
        break;
    case eEventAnimStop:
    {
        char name[12];
        strcpy(name, single->State->Name);
        name[0] = 's';
        name[1] = 't';
        xAnimState* ast = xAnimTableGetState(atbl, name);
        single->State = ast;
        break;
    }
    case eEventAnimPause:
        single->CurrentSpeed = 0.0f;
        break;
    case eEventAnimResume:
        single->CurrentSpeed = 1.0f;
        break;
    case eEventAnimTogglePause:
        if (single->CurrentSpeed) {
            single->CurrentSpeed = 0.0f;
        } else {
            single->CurrentSpeed = 1.0f;
        }
        break;
    case eEventAnimPlayRandom:
        if (animParam) {
            S32 anum1 = (S32)animParam[0] - 1;
            S32 anum2 = (S32)animParam[1] - 1;
            if (anum1 >= 0 && anum1 <= anum2 && anum2 < ZANIMLIST_NUM) {
                if (atbl) {
                    S32 anum = anum1 + (S32)xrand_RandomInt32() % (anum2 - anum1 + 1);
                    char name[12];
                    sprintf(name, "stop%d", anum);
                    xAnimState* ast = xAnimTableGetState(atbl, name);
                    if (ast) {
                        xAnimPlaySetState(single, ast);
                        single->CurrentSpeed = 1.0f;

                        xAnimPlayUpdate(play, 0.0f);
                        xAnimPlayEval(play);
                    }
                }
            }
        }
        break;
    case eEventAnimPlayMaybe:
        if (animParam) {
            S32 anum = (S32)animParam[0] - 1;
            F32 prob = 0.01f * animParam[1];
            if (anum >= 0 && anum < ZANIMLIST_NUM && xurand() < prob) {
                if (atbl) {
                    char name[12];
                    sprintf(name, "stop%d", anum);
                    xAnimState* ast = xAnimTableGetState(atbl, name);
                    if (ast) {
                        single->CurrentSpeed = 1.0f;
                        xAnimPlaySetState(single, ast);

                        xAnimPlayUpdate(play, 0.0f);
                        xAnimPlayEval(play);
                    }
                }
            }
        }
        break;
    }
}

void zEntAnimEvent(zEnt* ent, U32 animEvent, const F32* animParam)
{
    if (ent->miscflags & 0x1) {
        zEntAnimEvent_AutoAnim(ent, animEvent, animParam);
    } else
        zEntAnimEventCore(ent->model, ent->atbl, animEvent, animParam, ent);
}

U32 g_hash_xentanim[XENT_ANIM_NOMORE] = { 0 };
// UNUSED: needed to match (code from TSSM GC, BFBB GC, BFBB PS2)
char* g_strz_xentanim[XENT_ANIM_NOMORE] = { "Idle01", "Anim02", "Anim03", "Anim04", "Anim05" };

void zEntAnimEvent_AutoAnim(zEnt* ent, U32 animEvent, const F32* animParam)
{
    xAnimPlay* play = ent->model->Anim;
    xAnimSingle* single = play->Single;

    switch (animEvent) {
    case eEventAnimPlay:
    case eEventAnimPlayLoop:
    {
        if (!animParam) break;

        S32 anum = (S32)animParam[0] - 1;

        if (anum < 0 || anum >= XENT_ANIM_NOMORE) break;

        xAnimTable* tab = ent->model->Anim->Table;
        if (!tab) {
            break;
        }

        xAnimState* ast = xAnimTableGetStateID(tab, g_hash_xentanim[anum]);
        if (!ast) {
            break;
        }

        if (anum != 0) {
            if (animEvent == eEventAnimPlayLoop) {
                ast->Flags &= ~AnimState_EndTransition;
                ast->Flags |= AnimState_EndLoop;
            } else {
                ast->Flags |= AnimState_EndTransition;
                ast->Flags &= ~AnimState_EndLoop;
            }
        }

        xAnimPlaySetState(single, ast);
        single->CurrentSpeed = 1.0f;

        xAnimPlayUpdate(play, 0.0f);
        xAnimPlayEval(play);
        break;
    }
    case eEventAnimStop:
    {
        xAnimTable* tab = ent->model->Anim->Table;
        if (!tab) {
            break;
        }
        xAnimState* ast = xAnimTableGetStateID(tab, g_hash_xentanim[XENT_ANIM_IDLE]);
        if (!ast) {
            break;
        }
        xAnimPlaySetState(single, ast);
        single->CurrentSpeed = 0.0f;

        xAnimPlayUpdate(play, 0.0f);
        xAnimPlayEval(play);
        break;
    }
    case eEventAnimPause:
        single->CurrentSpeed = 0.0f;
        break;
    case eEventAnimResume:
        single->CurrentSpeed = 1.0f;
        break;
    case eEventAnimTogglePause:
        if (single->CurrentSpeed > 0.0f) single->CurrentSpeed = 0.0f;
        else single->CurrentSpeed = 1.0f;
        break;
    case eEventAnimPlayRandom:
    {
        if (!animParam) break;

        S32 anum1 = (S32)animParam[0] - 1;
        S32 anum2 = (S32)animParam[1] - 1;

        if (anum1 < 0) break;
        if (anum2 < 0) break;
        if (anum1 > anum2) break;
        if (anum2 >= XENT_ANIM_NOMORE) {
            break;
        }

        S32 anum = anum1 + (S32)xrand_RandomInt32() % (anum2 - anum1 + 1);

        xAnimTable* tab = ent->model->Anim->Table;
        if (!tab) {
            break;
        }
        xAnimState* ast = xAnimTableGetStateID(tab, g_hash_xentanim[anum]);
        if (!ast) break;

        if (anum != 0) {
            ast->Flags |= AnimState_EndTransition;
            ast->Flags &= ~AnimState_EndLoop;
        }

        xAnimPlaySetState(single, ast);
        single->CurrentSpeed = 1.0f;

        xAnimPlayUpdate(play, 0.0f);
        xAnimPlayEval(play);
        break;
    }
    case eEventAnimPlayMaybe:
    {
        F32 prob = 0.01f * animParam[1];
        if (xUtil_yesno(prob)) {
            zEntAnimEvent_AutoAnim(ent, eEventAnimPlay, animParam);
        }
        break;
    }
    }
}

xModelAssetParam* zEntGetModelParams(U32 assetID, U16* size)
{
    U32 bufsize, tempsize = 0;
    void* info = xSTFindAsset(assetID, &bufsize);

    if (*(U32*)info == 'FNIM') {
        xModelAssetInfo* minf = (xModelAssetInfo*)info;
        tempsize = bufsize - (sizeof(xModelAssetInfo) + minf->NumModelInst * sizeof(xModelAssetInst));
        if (tempsize) {
            *size = tempsize;
            return (xModelAssetParam*)((U8*)minf + sizeof(xModelAssetInfo) + minf->NumModelInst * sizeof(xModelAssetInst));
        }
    } else {
        *size = 0;
    }

    return NULL;
}

xModelAssetParam* zParamGetNext(xModelAssetParam* param, U16* size)
{
    if (param && *size) {
        *size -= (U16)(param->WordLength * 4 + 8);
        param = (xModelAssetParam*)((U8*)param + param->WordLength * 4 + 8);
        if (*size) return param;
    }

    return NULL;
}

char* zParamGetString(xModelAssetParam* param, U32 size, const char* tok, const char* def)
{
    return zParamGetString(param, size, (char*)tok, (char*)def);
}

char* zParamGetString(xModelAssetParam* param, U32 size, char* tok, char* def)
{
    U32 testhash = xStrHash(tok);
    while (param && size) {
        if (param->HashID == testhash) {
            return (char*)param->String;
        }

        size -= param->WordLength * 4 + 8;
        param = (xModelAssetParam*)((U8*)param + param->WordLength * 4 + 8);
    }
    return def;
}

S32 zParamGetInt(xModelAssetParam* param, U32 size, const char* tok, S32 def)
{
    return zParamGetInt(param, size, (char*)tok, def);
}

S32 zParamGetInt(xModelAssetParam* param, U32 size, char* tok, S32 def)
{
    char* str = zParamGetString(param, size, tok, NULL);
    if (!str) {
        return def;
    }

    if (strcmp(xStrupr(str), "TRUE") == 0) {
        return 1;
    }

    return atoi(str);
}

F32 zParamGetFloat(xModelAssetParam* param, U32 size, const char* tok, F32 def)
{
    return zParamGetFloat(param, size, (char*)tok, def);
}

F32 zParamGetFloat(xModelAssetParam* param, U32 size, char* tok, F32 def)
{
    char* str = zParamGetString(param, size, tok, NULL);
    return str ? xatof(str) : def;
}

S32 zParamGetVector(xModelAssetParam* param, U32 size, const char* tok, xVec3 def, xVec3* result)
{
    return zParamGetVector(param, size, (char*)tok, def, result);
}

S32 zParamGetVector(xModelAssetParam* param, U32 size, char* tok, xVec3 def, xVec3* result)
{
    char* str = zParamGetString(param, size, tok, NULL);
    S32 act = 0;
    F32 fltbuf[3] = { 0 };

    xVec3Copy(result, &def);

    if (str) {
        act = xStrParseFloatList(fltbuf, str, 3);
        if (act > 0) {
            result->x = fltbuf[0];
        }
        if (act > 1) {
            result->y = fltbuf[1];
        }
        if (act > 2) {
            result->z = fltbuf[2];
        }
    }

    return act;
}

void zEntGetShadowParams(xEnt* ent, xVec3* center, F32* radius, F32* strength, xEntShadow::radius_enum rtype)
{
    if (ent->baseType == eBaseTypeNPC) {
        zNPC::base* npc = (zNPC::base*)ent;
        *strength = npc->shadow_strength;
#if !IN_JUL19
    } else if (ent == ZPLAYER && ZPLAYER->brain_id == PLAYER_TYPE_VIOLET) {
        *strength = 0.3f * ZPLAYER->model->Alpha;
#endif
    } else {
        *strength = 0.3f;
    }

    if (ent->model->BoneCount) {
        xBox* bbox = &ent->model->combinedAnimBound;

        *radius = MAX(0.5f * (bbox->upper.y - bbox->lower.y), 0.5f * xsqrt(xsqr(bbox->upper.x - bbox->lower.x) + xsqr(bbox->upper.z - bbox->lower.z)));

        center->x = 0.5f * (bbox->upper.x + bbox->lower.x);
        center->y = 0.5f * (bbox->upper.y + bbox->lower.y);
        center->z = 0.5f * (bbox->upper.z + bbox->lower.z);

        F32 cacheFudgeFactor = 1.5f;

#if !IN_JUL19
        if (ent->baseType == eBaseTypeNPC) {
            zNPC::base* npc = (zNPC::base*)ent;
            cacheFudgeFactor = npc->shadow_cache_fudge_factor;
        }
#endif

        if (ent->model->modelID == HASH_dash_norm_bind_dff) {
            *radius *= 1.9f;
        }

#if !IN_JUL19
        if (ent->model->modelID == HASH_vi_ball_bind_dff) {
#if IN_OCT05
            if (xglobals->sceneCur->sceneID == IDTAG('F','T','0','3')) {
                *radius *= 2.0f;
            } else {
                *radius *= 1.5f;
            }
#else
            *radius *= 1.5f;
#endif
            *strength *= 0.5f;
        }
#endif

        if (rtype == xEntShadow::RADIUS_CACHE) {
            *radius *= cacheFudgeFactor;
        } else {
            *radius *= 1.016f;
        }
    } else {
        *center = *xBoundCenter(&ent->bound);

        if (ent->entShadow && ent->entShadow->radius[rtype] > 0.0f) {
            *radius = ent->entShadow->radius[rtype];
        } else {
            F32 rad, r;
            if (ent->bound.type == k_XBOUNDTYPE_SPHERE) {
                r = ent->bound.sph.r;
            } else {
                xVec3* lower = &ent->bound.box.box.lower;
                xVec3* upper = &ent->bound.box.box.upper;
                r = 0.167f * (upper->x + upper->y + upper->z - lower->x - lower->y - lower->z);
            }

            rad = (r < 0.01f) ? 2.0f : 2.4f * r;

            *radius = rad;

            if (ent == ZPLAYER)
                *radius *= 2.0f;
        }
    }
}
