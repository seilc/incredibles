#ifndef ZTURRET_H
#define ZTURRET_H

#include "xBase.h"

struct xDynAsset;
struct xEnt;
struct zTurretAsset;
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
};

void zTurret_SceneEnter();
void zTurret_Init(xBase& data, xDynAsset& asset, size_t);
S32 zTurret_Update(zTurret* turret, F32 dt);
void zTurret_RenderTarget(zTurret* turret);
void zTurret_Dismount(zTurret* turret);

#endif
