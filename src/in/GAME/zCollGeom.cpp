#include "xCommon.h"
#include "zCollGeom.h"

#include "iModel.h"
#include "xEnt.h"
#include "xModel.h"
#include "xstransvc.h"
#include "xString.h"
#include "zBase.h"

struct zCollGeomTable
{
    RpAtomic* baseModel;
    RpAtomic* colModel[1];
    RpAtomic* camcolModel;
};

struct zCollisionGeomTableEntry
{
    U32 sTableCount;
    zCollGeomTable* sTableList;
};

#define MAX_COLLISION_TABLES 20 // GUESSED NAME

static zCollisionGeomTableEntry sCollisionGeomTable[MAX_COLLISION_TABLES];
static U32 sCollisionGeomTableCount;

U32 zCollGeom_EntSetup(xEnt* ent)
{
    U32 i, j;
#if IN_JUL19
    S32 auto_cam_coll = (ent->baseType == eBaseTypeStatic);
#else
    bool auto_cam_coll = (ent->baseType == eBaseTypeStatic);
#endif

    ent->collModel = NULL;
    ent->camcollModel = NULL;

    if (ent->model) {
        for (j = 0; j < sCollisionGeomTableCount; j++) {
            zCollGeomTable* tableList = sCollisionGeomTable[j].sTableList;

            for (i = 0; i < sCollisionGeomTable[j].sTableCount; i++) {
                if (tableList[i].baseModel != ent->model->Data) {
                    continue;
                }

                RpAtomic* imodel = tableList[i].colModel[0];
                if (imodel) {
                    xModelInstance* model = xModelInstanceAlloc(imodel, ent, ModelInstance_NoMatrices);
                    ent->collModel = model;
                    ent->collModel->Mat = ent->model->Mat;

                    while (imodel = iModelFile_RWMultiAtomic(imodel)) {
                        xModelInstanceAttach(xModelInstanceAlloc(imodel, ent, ModelInstance_NoMatrices), model);
                    }
                } else {
                    imodel = tableList[i].camcolModel;
                    if (imodel) {
                        xModelInstance* model = xModelInstanceAlloc(imodel, ent, ModelInstance_NoMatrices);
                        ent->camcollModel = model;
                        ent->camcollModel->Mat = ent->model->Mat;

                        while (imodel = iModelFile_RWMultiAtomic(imodel)) {
                            xModelInstanceAttach(xModelInstanceAlloc(imodel, ent, ModelInstance_NoMatrices), model);
                        }
                    } else {
                        auto_cam_coll = false;
                    }
                }
            }
        }
    }

    if (auto_cam_coll && !ent->camcollModel) {
        ent->camcollModel = ent->model;
    }

    if (ent->collModel) {
        return 1;
    }

    ent->collModel = ent->model;
    return 0;
}

void zCollGeom_Init()
{
    U32 tmpsize, i, j, k;

    if (!(sCollisionGeomTableCount = xSTAssetCountByType('COLL'))) {
        return;
    }

    if (sCollisionGeomTableCount > MAX_COLLISION_TABLES) {
        sCollisionGeomTableCount = MAX_COLLISION_TABLES;
    }

    for (k = 0; k < sCollisionGeomTableCount; k++) {
        void* data = xSTFindAssetByType('COLL', k, &tmpsize);
        if (!data) {
            continue;
        }

        sCollisionGeomTable[k].sTableCount = *(U32*)data;
        if (sCollisionGeomTable[k].sTableCount == 0) {
            sCollisionGeomTable[k].sTableList = NULL;
            continue;
        }

        sCollisionGeomTable[k].sTableList = (zCollGeomTable*)((U32*)data + 1);

        for (i = 0; i < sCollisionGeomTable[k].sTableCount; i++) {
            if (sCollisionGeomTable[k].sTableList[i].baseModel) {
#if IN_JUL19
                sCollisionGeomTable[k].sTableList[i].baseModel =
                    (RpAtomic*)xSTFindAsset((U32)sCollisionGeomTable[k].sTableList[i].baseModel);
#else
                U32 hash = (U32)sCollisionGeomTable[k].sTableList[i].baseModel;
                sCollisionGeomTable[k].sTableList[i].baseModel = (RpAtomic*)xSTFindAsset(hash);

                if (!sCollisionGeomTable[k].sTableList[i].baseModel) {
                    hash = xStrHashCat(hash, ".dff");
                    sCollisionGeomTable[k].sTableList[i].baseModel = (RpAtomic*)xSTFindAsset(hash);
                }
#endif
            }

            for (j = 0; j < 1; j++) {
                if (sCollisionGeomTable[k].sTableList[i].colModel[j]) {
                    sCollisionGeomTable[k].sTableList[i].colModel[j] =
                        (RpAtomic*)xSTFindAsset((U32)sCollisionGeomTable[k].sTableList[i].colModel[j]);
                }
            }

            if (!sCollisionGeomTable[k].sTableList[i].colModel[0]) {
                if (sCollisionGeomTable[k].sTableList[i].camcolModel) {
                    U32 aid = (U32)sCollisionGeomTable[k].sTableList[i].camcolModel;
                    sCollisionGeomTable[k].sTableList[i].camcolModel = (RpAtomic*)xSTFindAsset(aid);
                }
            }
        }
    }
}

void zCollGeom_CamEnable(xEnt* ent)
{
    if (!ent->camcollModel) {
        ent->camcollModel = ent->model;
    }
}

void zCollGeom_CamDisable(xEnt* ent)
{
    ent->camcollModel = NULL;
}
