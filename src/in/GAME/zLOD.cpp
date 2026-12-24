#include "xCommon.h"
#include "zLOD.h"

#include "containers.h"
#include "xCam.h"
#include "xEnt.h"
#include "xstransvc.h"
#include "zDestructible.h"
#include "zGlobals.h"
#include "zScene.h"

struct zLODManager
{
    S32 numextra;
    zLODTable* lod;
    xModelInstance* model;
    F32 adjustNoRenderDist;
};

#if IN_JUL19 || IN_AUG05 || IN_AUG10
#define MAX_MANAGED_LODS 2048
#else
#define MAX_MANAGED_LODS 2900
#endif

static U32 sLODTableCount;
static zLODTable* sLODTableList;
static U32 sManagerIndex;
static U32 sManagerCount;
#if !IN_JUL19
static F32 sLODFadeDistance = 4.0f;
#endif
static zLODManager sManagerList[MAX_MANAGED_LODS];

#if IN_JUL19 || IN_AUG05 || IN_AUG10
static void AddToLODList(xModelInstance* model)
{
    for (U32 i = 0; i < sLODTableCount; i++) {
        if (sLODTableList[i].baseBucket && (*sLODTableList[i].baseBucket)->OriginalData == model->Data) {
            xModelInstance* minst;
            U32 numextra = 0;
            minst = model->Next;
            while (minst) {
                numextra++;
                minst = minst->Next;
            }

            if (sManagerCount < MAX_MANAGED_LODS) {
                minst = model;
                F32 distscale = xsqr(minst->Mat->right.x) + xsqr(minst->Mat->right.y) + xsqr(minst->Mat->right.z);
                if (distscale < 0.0001f) distscale = 1.0f;
                while (minst) {
                    minst->FadeEnd = xsqrt(distscale * sLODTableList[i].noRenderDist);
#if IN_JUL19
                    minst->FadeStart = minst->FadeEnd - 4.0f;
#else
                    minst->FadeStart = minst->FadeEnd - sLODFadeDistance;
#endif
                    minst = minst->Next;
                }

                sManagerList[sManagerCount].numextra = numextra;
                sManagerList[sManagerCount].lod = &sLODTableList[i];
                sManagerList[sManagerCount].model = model;
                sManagerList[sManagerCount].adjustNoRenderDist = xsqr(10.0f + xsqrt(sLODTableList[i].noRenderDist));
                sManagerCount++;
            }
        }
    }
}
#else
static void AddToLODList(xEnt* ent)
{
    for (U32 i = 0; i < sLODTableCount; i++) {
        if (sLODTableList[i].baseBucket && (*sLODTableList[i].baseBucket)->OriginalData == ent->model->Data) {
            if (sManagerCount >= MAX_MANAGED_LODS) {
                return;
            }

            xModelInstance* minst = ent->model;
            F32 distscale;
            if (sLODTableList[i].flags & k_ZLODTABLE_IGNORE_SCALE)
                distscale = 1.0f;
            else {
                distscale = xsqr(minst->Mat->right.x) + xsqr(minst->Mat->right.y) + xsqr(minst->Mat->right.z);
                if (distscale < 0.0001f) {
                    distscale = 1.0f;
                }
            }
            while (minst) {
                minst->FadeEnd = xsqrt(distscale * sLODTableList[i].noRenderDist);
                minst->FadeStart = minst->FadeEnd - sLODFadeDistance;
                minst = minst->Next;
            }

            sManagerList[sManagerCount].numextra = 0;
            for (xModelInstance* extra = ent->model->Next; extra; extra = extra->Next) {
                sManagerList[sManagerCount].numextra++;
            }
            sManagerList[sManagerCount].lod = &sLODTableList[i];
            sManagerList[sManagerCount].model = ent->model;
            sManagerList[sManagerCount].adjustNoRenderDist = xsqr(10.0f + xsqrt(sLODTableList[i].noRenderDist));

            zDestructible* destructible = zDestructibleGetFromEntity(ent);
            if (destructible) {
                zDestructibleAsset_CopyLODDistances(ent, destructible);
            }

            sManagerCount++;
        }
    }
}
#endif

static xEnt* AddToLODList(xEnt* ent, xScene*, void*)
{
    if (!ent->model) {
        return ent;
    }

#if IN_JUL19 || IN_AUG05 || IN_AUG10
    AddToLODList(ent->model);
#else
    AddToLODList(ent);
#endif

    return ent;
}

#if IN_JUL19
void zLOD_Setup()
#else
void zLOD_Setup(F32 fadeDistance)
#endif
{
    U32 tmpsize, i, j;
    void* data = NULL;

#if !IN_JUL19
    sLODFadeDistance = fadeDistance;
#endif
    sLODTableCount = 0;
    sLODTableList = NULL;
    sManagerCount = 0;

    U32 count = xSTAssetCountByType('LODT');
    if (!count) {
        return;
    }
    for (i = 0; i < count; i++) {
        data = xSTFindAssetByType('LODT', i, &tmpsize);
        sLODTableCount += *(U32*)data;
    }
    if (!sLODTableCount) {
        return;
    }

    sLODTableList = (zLODTable*)xMEMALLOC(sLODTableCount * sizeof(zLODTable), 0);
    zLODTable* tableCurr = sLODTableList;
    for (i = 0; i < count; i++) {
        data = xSTFindAssetByType('LODT', i, &tmpsize);
        memcpy(tableCurr, (U32*)data + 1, *(U32*)data * sizeof(zLODTable));
        tableCurr += *(U32*)data;
    }

    for (i = 0; i < sLODTableCount; i++) {
        sLODTableList[i].noRenderDist *= sLODTableList[i].noRenderDist;
        if (sLODTableList[i].baseBucket) {
            RpAtomic* model = (RpAtomic*)xSTFindAsset((U32)sLODTableList[i].baseBucket);
            if (model) {
                sLODTableList[i].baseBucket = xModelBucket_GetBuckets(model);
            } else {
                sLODTableList[i].baseBucket = NULL;
            }
        }
        for (j = 0; j < MAX_LOD_LEVELS; j++) {
            if (sLODTableList[i].lodBucket[j]) {
                RpAtomic* model = (RpAtomic*)xSTFindAsset((U32)sLODTableList[i].lodBucket[j]);
                if (model) {
                    sLODTableList[i].lodBucket[j] = xModelBucket_GetBuckets(model);
                } else {
                    sLODTableList[i].lodBucket[j] = NULL;
                }
            }
            sLODTableList[i].lodDist[j] *= sLODTableList[i].lodDist[j];
        }
    }

    sManagerCount = 0;
    xSceneForAllEnts(globals.sceneCur, AddToLODList, NULL);
}

void zLOD_Update(U32 percent_update)
{
    xVec3* campos = &globals.cam->mat.pos;

    if (!sManagerCount) {
        return;
    }
    U32 numUpdates = sManagerCount * percent_update / 100;
    if (!numUpdates) {
        numUpdates++;
    }
    while (numUpdates--) {
        sManagerIndex++;
        if (sManagerIndex >= sManagerCount) {
            sManagerIndex = 0;
        }

#if IN_JUL19 || IN_AUG05 || IN_AUG10
        zLODTable* lod = sManagerList[sManagerIndex].lod;
        xModelInstance* model = sManagerList[sManagerIndex].model;
#else
        zLODManager& lodManager = sManagerList[sManagerIndex];

        zLODTable* lod = lodManager.lod;
        xModelInstance* model = lodManager.model;
#endif

        if (!lod) {
            continue;
        }

        F32 camdist2 = 0.0f, distscale;
        if (lod->flags & k_ZLODTABLE_IGNORE_SCALE)
            distscale = 1.0f;
        else {
            distscale = xsqr(model->Mat->right.x) + xsqr(model->Mat->right.y) + xsqr(model->Mat->right.z);
            if (distscale < 0.0001f) {
                distscale = 1.0f;
            }
        }

        if (model->Mat) {
            camdist2 = (xsqr(campos->x - model->Mat->pos.x) + xsqr(campos->y - model->Mat->pos.y) +
                        xsqr(campos->z - model->Mat->pos.z)) / distscale;
        }

#if IN_JUL19 || IN_AUG05 || IN_AUG10
        if (camdist2 >= sManagerList[sManagerIndex].adjustNoRenderDist) {
#else
        if (camdist2 >= lodManager.adjustNoRenderDist) {
#endif
            model->Flags |= ModelInstance_NoRender;

#if IN_JUL19 || IN_AUG05 || IN_AUG10
            if (sManagerList[sManagerIndex].numextra) {
#else
            if (lodManager.numextra) {
#endif
                model = model->Next;
                while (model) {
                    model->Flags |= ModelInstance_NoRender;
                    model = model->Next;
                }
            }
        } else {
            S32 i = 0;

            model->Flags &= (U16)~ModelInstance_NoRender;

            if (lod->baseBucket && lod->lodBucket[0]) {
                model->Bucket = lod->baseBucket;
                model->Data = model->Bucket[0]->OriginalData;
            }

            while (i < MAX_LOD_LEVELS && lod->lodBucket[i] && camdist2 > lod->lodDist[i]) {
                model->Bucket = lod->lodBucket[i];
                model->Data = model->Bucket[0]->OriginalData;
                i++;
            }

#if IN_JUL19 || IN_AUG05 || IN_AUG10
            if (sManagerList[sManagerIndex].numextra) {
#else
            if (lodManager.numextra) {
#endif
                if (i == 0) {
                    model = model->Next;
                    while (model) {
                        model->Flags &= (U16)~ModelInstance_NoRender;
                        model = model->Next;
                    }
                } else {
                    model = model->Next;
                    while (model) {
                        model->Flags |= ModelInstance_NoRender;
                        model = model->Next;
                    }
                }
            }
        }
    }
}

zLODTable* zLOD_Get(xEnt* ent)
{
    if (!ent->model) {
        return NULL;
    }

    for (U32 i = 0; i < sLODTableCount; i++) {
        if (sLODTableList[i].baseBucket && (*sLODTableList[i].baseBucket)->OriginalData == ent->model->Data) {
            return &sLODTableList[i];
        }
    }

    return NULL;
}
