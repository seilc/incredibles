#ifndef ZENTSIMPLEOBJ_H
#define ZENTSIMPLEOBJ_H

#include "xSimpleObjAsset.h"
#include "zEnt.h"

struct xLightKit;
struct xModelBucket;
struct zDestructible;
struct zEntSimpleObj;
struct zReactiveAnimationData;
struct zReactiveGenre;
struct zScene;

struct zSimpleMgr
{
    xSphere worldBound;
    F32 noRenderDist;
    F32 lodDist0;
    F32 fadeDist;
    U32 flags;
    xModelBucket** lodBucket[2];
    RpAtomic* lodAtomic[2];
    RwMatrix* mat;
    xModelInstance* model;
    zEntSimpleObj* ent;
    xLightKit* lkit;
};

struct zEntSimpleObj : zEnt
{
    xSimpleObjAsset* sasset;
    U32 sflags;
    union
    {
        struct
        {
            zReactiveAnimationData* reactiveAnimationData;
            zReactiveGenre* reactGenre;
            zSimpleMgr* smgrExtra;
        };
        struct
        {
            void* anim;
            F32 animTime;
            RwMatrix* fastMatList;
        };
    };
    zDestructible* destructible;
    zSimpleMgr* smgr;
    xEntOpacity opacity;
};

void zEntSimpleObj_MgrInit(zEntSimpleObj** entList, U32 entCount);
void zEntSimpleObj_MgrUpdateRender(RpWorld*, F32 dt);
void zEntSimpleObj_MgrCustomUpdate(zScene* s, F32 dt);
void zEntSimpleObj_MgrCustomRender();
void zEntTrackPhysics_Init(void* ent, void* asset);
void zEntSimpleObj_Init(void* ent, void* asset);
void zEntSimpleObj_Init(zEntSimpleObj* ent, xEntAsset* asset, bool physparams, bool candestroy);
void zEntSimpleObj_CustomMove(xEnt* ent, xScene*, F32, xEntFrame* frame);
void zEntSimpleObj_Update(zEntSimpleObj* ent, xScene* sc, F32 dt);
void zEntSimpleObj_Setup(zEntSimpleObj* ent);
void zEntSimpleObj_Save(zEntSimpleObj* ent, xSerial* s);
void zEntSimpleObj_Load(zEntSimpleObj* ent, xSerial* s);
void zEntSimpleObj_ReReset(zEntSimpleObj* ent, xScene*);
void zEntSimpleObj_Reset(zEntSimpleObj* ent, xScene*);
void zEntSimpleObjEventCB(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget,
                          U32 toParamWidgetID);
void zEntSimpleObj_MoveUpdate(zEntSimpleObj* object);

#endif
