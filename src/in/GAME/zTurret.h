#ifndef ZTURRET_H
#define ZTURRET_H

#include "xBase.h"
#include "zTurretAsset.h"

struct xAnimState;
struct xAnimTable;
struct xEnt;
struct pointer_asset;

struct zTurret : xBase
{
    zTurretAsset* asset;
    xEnt* baseEnt;
    xEnt* gunEnt;
    F32 initYaw;
    F32 yaw;
    F32 initPitch;
    F32 pitch;
    F32 animTime;
    F32 heatFraction;
    S16 currentHitPoints;
    U8 nextGunId;
    U8 shootingState;
    pointer_asset* finalPointer;

    static xAnimState* shootingStateAnims[3];

    static xAnimTable* create_anim_table();
};

void zTurret_Damage(zTurret* turret, S32 damage);
void zTurret_SceneEnter();
void zTurret_Init(xBase& data, xDynAsset& asset, size_t);
void zTurret_Init(zTurret* turret, zTurretAsset* asset);
void zTurretEnt_BaseEventCB(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget,
                            U32 toParamWidgetID);
void zTurretEnt_GunEventCB(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget,
                           U32 toParamWidgetID);
void zTurret_EventCB(xBase*, xBase* to, U32 toEvent, const F32*, xBase*, U32);
void zTurret_UpdatePosOrient(zTurret* turret, F32 dt);
void zTurret_UpdateFiring(zTurret* turret, F32 dt);
S32 zTurret_Update(zTurret* turret, F32 dt);
void zTurret_RenderTarget(zTurret* turret);
void zTurret_Mount(zTurret* turret);
void zTurret_Dismount(zTurret* turret);

#endif
