#include "xCommon.h"
#include "zGrapple.h"

#include "xEnt.h"
#include "xGroup.h"
#include "zBase.h"
#include "zEvent.h"
#include "zScene.h"

void zGrapple_Init(xBase& data, xDynAsset& asset, size_t asset_size)
{
    zGrapple_Init((zGrapple*)&data, (zGrappleAsset*)&asset);
}

void zGrapple_Init(zGrapple* grapple, zGrappleAsset* asset)
{
    xBaseInit(grapple, asset);
    grapple->grappleAsset = asset;
    grapple->eventFunc = zGrapple_EventCB;

    if (grapple->linkCount)
        grapple->link = (xLinkAsset*)(asset + 1);
    else
        grapple->link = NULL;
}

static zGrapplePoint* sGrapplePoints;
static S32 sNumGrapplePoints;

S32 zGrapple_Recurse(U32 id, zGrapplePoint* gpList, zGrapple* grapple)
{
    U32 i;
    S32 result = 0;
    xBase* base = zSceneFindObject(id);
    if (base) {
        if (base->baseType == eBaseTypeGroup) {
            xGroup* group = (xGroup*)base;
            U32 count = xGroupGetCount(group);
            for (i = 0; i < count; i++) {
                U32 memberID = xGroupGetItem(group, i);
                S32 incr;
                if (gpList) {
                    incr = zGrapple_Recurse(memberID, &gpList[result], grapple);
                } else {
                    incr = zGrapple_Recurse(memberID, NULL, NULL);
                }
                result += incr;
            }
        }
        else if (base->baseFlags & k_XBASE_IS_ENTITY) {
            if (gpList) {
                gpList[result].pos = (xVec3*)&((xEnt*)base)->model->Mat->pos;
                gpList[result].local = (xMat3x3*)((xEnt*)base)->model->Mat;
                gpList[result].offset = &grapple->grappleAsset->offset;
                gpList[result].optr = base;
                gpList[result].grap = grapple;
            }
            result++;
        }
    } else {
        U32 size;
        base = (xBase*)xSTFindAsset(id, &size);
        if (size == sizeof(xVec3)) {
            if (gpList) {
                gpList[result].pos = (xVec3*)base;
                gpList[result].local = NULL;
                gpList[result].offset = NULL;
                gpList[result].optr = base;
                gpList[result].grap = grapple;
            }
            result++;
        }
    }

    return result;
}

void zGrapple_SceneInit(zScene* zsc)
{
    S32 i, count, numGrapples = 0;
    zGrapple* grapple;
    zGrappleAsset* asset;

    count = zsc->baseCount[eBaseTypeGrapple];
    for (i = 0; i < count; i++) {
        grapple = &((zGrapple*)zsc->baseList[eBaseTypeGrapple])[i];
        numGrapples += zGrapple_Recurse(grapple->grappleAsset->object, NULL, NULL);
    }

    sGrapplePoints = (zGrapplePoint*)xMEMALLOC(numGrapples * sizeof(zGrapplePoint), 0);
    sNumGrapplePoints = numGrapples;

    numGrapples = 0;
    for (i = 0; i < count; i++) {
        grapple = &((zGrapple*)zsc->baseList[eBaseTypeGrapple])[i];
        numGrapples += zGrapple_Recurse(grapple->grappleAsset->object, &sGrapplePoints[numGrapples], grapple);
    }

    for (i = 0; i < sNumGrapplePoints; i++) {
        grapple = sGrapplePoints[i].grap;
        asset = grapple->grappleAsset;
        grapple->flags = asset->grapFlags;
    }
}

void zGrapple_Reset()
{
    for (S32 i = 0; i < sNumGrapplePoints; i++) {
        zGrapple* grapple = sGrapplePoints[i].grap;
        zGrappleAsset* asset = grapple->grappleAsset;
        grapple->flags = asset->grapFlags;
    }
}

void zGrapple_EventCB(xBase*, xBase* to, U32 toEvent, const F32*, xBase*, U32)
{
    zGrapple* grap = (zGrapple*)to;

    switch (toEvent) {
    case eEventOn:
        grap->flags |= 1;
        break;
    case eEventOff:
        grap->flags &= ~1;
        break;
    }
}

S32 zGrapple_NumGrapplePoints()
{
    return sNumGrapplePoints;
}

zGrapplePoint* zGrapple_GetGrapplePoint(S32 i)
{
    return &sGrapplePoints[i];
}

void zGrapple_GetPosition(zGrapplePoint* point, xVec3* pos)
{
    xVec3Copy(pos, point->pos);

    if (point->offset && point->local) {
        xVec3AddScaled(pos, &point->local->right, point->offset->x);
        xVec3AddScaled(pos, &point->local->up, point->offset->y);
        xVec3AddScaled(pos, &point->local->at, point->offset->z);
    }
}
