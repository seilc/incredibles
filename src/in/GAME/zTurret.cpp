#include "xCommon.h"
#include "zTurret.h"

#include "xAnim.h"
#include "xCam.h"
#include "xDraw.h"
#include "xEnt.h"
#include "xIm3DHelper.h"
#include "xOneLinerManager.h"
#include "xstransvc.h"
#include "zEvent.h"
#if !IN_JUL19
#include "zBulletTime.h"
#endif
#include "zCam.h"
#include "zCombatLaser.h"
#include "zCommonPlayer.h"
#include "zConfiguration.h"
#include "zEntSimpleObj.h"
#include "zGlobals.h"
#include "zHud.h"
#include "zHudIncredimeter.h"
#include "zHudTextureFlasher.h"
#include "zMain.h"
#include "zNPCTypes.h"
#include "zOtherAsset.h"
#include "zScene.h"

namespace
{
    void Set2DVertex(RwIm2DVertex* vert, F32 x, F32 y, F32 z, F32 recipZ, F32 u, F32 v)
    {
        RwIm2DVertexSetScreenX(vert, x);
        RwIm2DVertexSetScreenY(vert, y);
        RwIm2DVertexSetScreenZ(vert, z);
        RwIm2DVertexSetRecipCameraZ(vert, recipZ);
        RwIm2DVertexSetU(vert, u, recipZ);
        RwIm2DVertexSetV(vert, v, recipZ);
        RwIm2DVertexSetIntRGBA(vert, 255, 255, 255, 255);
    }

    bool overheated(void* context, zHud::TextureFlasher* pFlasher)
    {
        if (((zTurret*)context)->heatFraction >= 1.0f) {
            pFlasher->setFlashingParams(0.3f, 0.3f);
            return true;
        }
        return false;
    }

    bool lowHealth(void* context, zHud::TextureFlasher* pFlasher)
    {
        zTurret* turret = (zTurret*)context;
        F32 healthFraction = (F32)turret->currentHitPoints / (F32)turret->asset->hitPoints;
        if (healthFraction <= 0.3f) {
            pFlasher->setFlashingParams(0.9f - 0.89f * ((0.3f - healthFraction) / 0.3f), 0.1f);
            return true;
        }
        return false;
    }
} // namespace

class zTurretCamera : public xCam
{
public:
    void update(xScene&, F32) { refresh_mat(); }
};

static zTurretCamera turretCamera;
static xBaseEventCallback baseFunc;
static xBaseEventCallback gunFunc;
static xVec3 oldPlayerPos;
static zHud::TextureFlasher::Callback oldInnerTexFlashCB;
static void* oldInnerCallbackData;
static zHud::TextureFlasher::Callback oldOuterTexFlashCB;
static void* oldOuterCallbackData;

xAnimState* zTurret::shootingStateAnims[3];

static void zTurret_Reset(zTurret* turret);

void zTurret_Damage(zTurret* turret, S32 damage)
{
#if !IN_JUL19
    if (globals.player.g.TakeDamage) {
#endif
        turret->currentHitPoints -= damage;
        if (turret->currentHitPoints <= 0) {
            zTurret_Dismount(turret);
            zEntEvent(ZPLAYER, eEventTurretDestroyed);
            turret->currentHitPoints = turret->asset->hitPoints;
        }
#if !IN_JUL19
    }
#endif
}

void zTurret_SceneEnter()
{
    new (&turretCamera) zTurretCamera;
    turretCamera.create();
}

void zTurret_Init(xBase& data, xDynAsset& asset, size_t)
{
    zTurret_Init((zTurret*)&data, (zTurretAsset*)&asset);
}

void zTurret_Init(zTurret* turret, zTurretAsset* asset)
{
    xBaseInit(turret, asset);
    turret->eventFunc = zTurret_EventCB;
    turret->asset = asset;
    if (turret->linkCount) {
        turret->link = (xLinkAsset*)(asset + 1);
    }

    asset->laserSoundGroup = xSndMgrGetSoundGroup(asset->laserSoundGroupId);

    if (asset->baseObject) {
        turret->baseEnt = (xEnt*)zSceneFindObject(asset->baseObject);
        if (turret->baseEnt && turret->baseEnt->baseType == eBaseTypeStatic) {
            ((zEntSimpleObj*)turret->baseEnt)->sflags |= 0x4;
        }
    } else {
        turret->baseEnt = NULL;
    }

    if (asset->gunObject) {
        turret->gunEnt = (xEnt*)zSceneFindObject(asset->gunObject);
        if (turret->gunEnt && turret->gunEnt->baseType == eBaseTypeStatic) {
            ((zEntSimpleObj*)turret->gunEnt)->sflags |= 0x4;
        }
    } else {
        turret->gunEnt = NULL;
    }

    if (asset->targetTextureId) {
        RwTexture* texture = (RwTexture*)xSTFindAsset(asset->targetTextureId);
        asset->targetTextureRaster = RwTextureGetRaster(texture);
    }

    turret->finalPointer = NULL;
    if (asset->finalPointer) {
        turret->finalPointer = (pointer_asset*)xSTFindAsset(asset->finalPointer);
    }

    zTurret_Reset(turret);
}

static void zTurret_Reset(zTurret* turret)
{
    turret->shootingState = 2;
    turret->animTime = 0.0f;
    turret->heatFraction = 0.0f;
    turret->currentHitPoints = turret->asset->hitPoints;
}

void zTurretEnt_BaseEventCB(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget,
                            U32 toParamWidgetID)
{
    switch (toEvent) {
    case eEventHit:
        if (from != ZPLAYER && ((zCommonPlayer*)ZPLAYER)->turret) {
            zTurret_Damage(((zCommonPlayer*)ZPLAYER)->turret, toParam[0]);
        }
        break;
    default:
        if (baseFunc) {
            baseFunc(from, to, toEvent, toParam, toParamWidget, toParamWidgetID);
        }
        break;
    }
}

void zTurretEnt_GunEventCB(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget,
                           U32 toParamWidgetID)
{
    switch (toEvent) {
    case eEventHit:
        if (from != ZPLAYER && ((zCommonPlayer*)ZPLAYER)->turret) {
            zTurret_Damage(((zCommonPlayer*)ZPLAYER)->turret, toParam[0]);
        }
        break;
    default:
        if (gunFunc) {
            gunFunc(from, to, toEvent, toParam, toParamWidget, toParamWidgetID);
        }
        break;
    }
}

void zTurret_EventCB(xBase*, xBase* to, U32 toEvent, const F32*, xBase*, U32)
{
    zTurret* turret = (zTurret*)to;

    switch (toEvent) {
    case eEventMount:
        zTurret_Mount(turret);
        break;
    case eEventDismount:
        zTurret_Dismount(turret);
        break;
    case eEventReset:
        zTurret_Reset(turret);
        break;
    }
}

static void getPadDefl(PadAnalog* stick, xVec2* v)
{
    v->x = 0.0f;
    v->y = 0.0f;

    if (stick->x > 45.0f || stick->x < -45.0f) {
        if (stick->x > 0.0f) {
            v->x = 1.0f;
        } else {
            v->x = -1.0f;
        }
        if (stick->x < 127.0f && stick->x > 0) {
            v->x = (stick->x - 45.0f) / 82.0f;
        } else if (stick->x > -127.0f && stick->x < 0) {
            v->x = (stick->x + 45.0f) / 82.0f;
        }
    }

    if (stick->y > 45.0f || stick->y < -45.0f) {
        if (stick->y > 0.0f) {
            v->y = 1.0f;
        } else {
            v->y = -1.0f;
        }
        if (stick->y < 127.0f && stick->y > 0) {
            v->y = (stick->y - 45.0f) / 82.0f;
        } else if (stick->y > -127.0f && stick->y < 0) {
            v->y = (stick->y + 45.0f) / 82.0f;
        }
    }
}

void zTurret_UpdatePosOrient(zTurret* turret, F32 dt)
{
    xVec2 inputDefl;
    getPadDefl(&globals.pad0->analog1, &inputDefl);

    turret->yaw -= dt * (DEG2RAD(turret->asset->yawSpeed) * inputDefl.x);
    if (globals.invertJoystick) {
        turret->pitch += dt * (DEG2RAD(turret->asset->pitchSpeed) * inputDefl.y);
    } else {
        turret->pitch -= dt * (DEG2RAD(turret->asset->pitchSpeed) * inputDefl.y);
    }

    F32 cYaw;
    if (turret->asset->yawRange >= 180.0f) {
        cYaw = turret->yaw;
    } else {
        F32 maxYaw = turret->initYaw + DEG2RAD(turret->asset->yawRange);
        if (turret->yaw > maxYaw) {
            turret->yaw = maxYaw;
        }
        F32 minYaw = turret->initYaw - DEG2RAD(turret->asset->yawRange);
        if (turret->yaw < minYaw) {
            turret->yaw = minYaw;
        }
        cYaw = turret->yaw;
    }
    while (cYaw < 0.0f) {
        cYaw += 2.0f * M_PI;
    }
    while (cYaw > 2.0f * M_PI) {
        cYaw -= 2.0f * M_PI;
    }
    if (turret->asset->yawRange >= 180.0f) {
        turret->yaw = cYaw;
    }

    F32 maxPitch = turret->initPitch + DEG2RAD(turret->asset->pitchRange);
    if (turret->pitch > maxPitch) {
        turret->pitch = maxPitch;
    }
    F32 minPitch = turret->initPitch - DEG2RAD(turret->asset->pitchRange);
    if (turret->pitch < minPitch) {
        turret->pitch = minPitch;
    }
    F32 cPitch = turret->pitch;
    while (cPitch < -M_PI) {
        cPitch += 2.0f * M_PI;
    }
    while (cPitch > M_PI) {
        cPitch -= 2.0f * M_PI;
    }

    xVec3 euler;
    xVec3Init(&euler, cYaw, 0.0f, 0.0f);
    xMat3x3Euler((xMat3x3*)turret->baseEnt->model->Mat, &euler);
    euler.y = cPitch;
    xMat3x3Euler((xMat3x3*)turret->gunEnt->model->Mat, &euler);

    turretCamera.orient.euler.yaw = cYaw;
    turretCamera.orient.euler.pitch = cPitch;
    turretCamera.orient.euler.roll = 0.0f;
    xMat3x3RMulVec(&turretCamera.coord.cart, (xMat3x3*)turret->gunEnt->model->Mat, &turret->asset->cameraOffset);
    xVec3AddTo(&turretCamera.coord.cart, (xVec3*)&turret->gunEnt->model->Mat->pos);

    xVec3 arrowStart;
    xVec3Sub(&arrowStart, &turretCamera.coord.cart, (xVec3*)&turret->gunEnt->model->Mat->at);
    xDrawSetColor(g_RED);
    xDrawArrow(&arrowStart, &turretCamera.coord.cart, (xVec3*)&turret->gunEnt->model->Mat->up, false, 1.0f);
}

void zTurret_UpdateFiring(zTurret* turret, F32 dt)
{
    bool isShooting = (globals.pad0->on & (k_XPAD_A | k_XPAD_D)) && turret->heatFraction < 1.0f;
    if (zConfig_getPlayerEnum(globals.sceneCur->sceneID, 0) == ELASTI_GIRL_OLD) {
        isShooting = false;
    }

    if (turret->animTime < turret->asset->recoveryTime) {
        turret->animTime += dt;
    } else if (isShooting) {
        turret->heatFraction += turret->asset->overheatFraction;
        turret->shootingState = turret->nextGunId;
        turret->nextGunId++;
        if (turret->nextGunId >= MAX_TURRET_GUNS) {
            turret->nextGunId = 0;
        }

        xVec3 direction, start;
        xMat4x3Toworld(&start, (xMat4x3*)turret->gunEnt->model->Mat, &turret->asset->offsets[turret->nextGunId]);
        direction.m_RwV3d = turret->gunEnt->model->Mat->at;

        z::laser new_laser(ZPLAYER, start, direction, turret->asset->laserSpeed, turret->asset->laserLength,
                           turret->asset->laserThickness, turret->asset->damage, 0.0f, 150.0f, 5.0f, 0, true,
                           turret->asset->laserColor);
        z::laser::add(new_laser);

        xSndMgrPlay(turret->asset->laserSoundGroup, 0, NULL);
        turret->animTime = 0.0f;
    }
}

S32 zTurret_Update(zTurret* turret, F32 dt)
{
    if (turret->heatFraction >= 0.0f && turret->heatFraction < 1.0f) {
        turret->heatFraction -= dt * turret->asset->coolingSpeed;
#if IN_JUL19
    } else {
#else
    } else if (turret->asset->overheatTime > 0.0f) {
#endif
        turret->heatFraction += dt;
        if (turret->heatFraction >= 1.0f + turret->asset->overheatTime) {
            turret->heatFraction = 0.0f;
        }
    }

    zTurret_UpdateFiring(turret, dt);
    zTurret_UpdatePosOrient(turret, dt);

#if !IN_JUL19
    if (ZPLAYER->brain_id != PLAYER_TYPE_ELASTI_GIRL_OLD) {
#endif
        if (turret->heatFraction < 1.0f) {
            ZPLAYER->pIncredimeter->set((F32)ZPLAYER->GetCurrentHitPoints() / ZPLAYER->GetMaximumHitPoints(),
                                        (F32)turret->currentHitPoints / (F32)turret->asset->hitPoints,
                                        turret->heatFraction, false);
#if IN_JUL19
        } else {
#else
        } else if (turret->asset->overheatTime != 0.0f) {
#endif
            ZPLAYER->pIncredimeter->set((F32)ZPLAYER->GetCurrentHitPoints() / ZPLAYER->GetMaximumHitPoints(),
                                        (F32)turret->currentHitPoints / (F32)turret->asset->hitPoints,
                                        1.0f - (turret->heatFraction - 1.0f) / turret->asset->overheatTime, false);
#if !IN_JUL19
        } else {
            ZPLAYER->pIncredimeter->set((F32)ZPLAYER->GetCurrentHitPoints() / ZPLAYER->GetMaximumHitPoints(),
                                        (F32)turret->currentHitPoints / (F32)turret->asset->hitPoints, 1.0f, false);
#endif
        }
#if !IN_JUL19
    }
#endif

    xVec3Copy((xVec3*)&ZPLAYER->model->Mat->pos, &turretCamera.coord.cart);
    ZPLAYER->frame->mat.pos = turretCamera.coord.cart;
    ZPLAYER->frame->setDpos().assign(0.0f);
    ZPLAYER->pOneLinerSys->Inform(eOL_ON_TURRET, true, -1.0f);

    return TRUE;
}

void zTurret_RenderTarget(zTurret* turret)
{
    if (turret->asset->targetTextureRaster) {
        U32 old_cull = xIm3DHelperSetRenderState(rwRENDERSTATECULLMODE, rwCULLMODECULLNONE);
        U32 old_src = xIm3DHelperSetRenderState(rwRENDERSTATESRCBLEND, rwBLENDSRCALPHA);
        U32 old_dst = xIm3DHelperSetRenderState(rwRENDERSTATEDESTBLEND, rwBLENDONE);
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, turret->asset->targetTextureRaster);

        RwIm2DVertex vertex[4];
        RwReal z = RwIm2DGetNearScreenZ();
#if IN_JUL19
        F32 cooz = 1.0f / z;
#else
        F32 cooz = 1.0f / MAX(EPSILON, z);
#endif
        F32 shiftX = turret->asset->targetTextureSizeX / 2.0f * FB_XRES * (1.0f / SCREEN_WIDTH);
        F32 shiftY = turret->asset->targetTextureSizeY / 2.0f * FB_YRES * (1.0f / SCREEN_HEIGHT);
        F32 centerX = FB_XRES / 2.0f, centerY = FB_YRES / 2.0f;

        Set2DVertex(&vertex[0], centerX - shiftX, centerY - shiftY, z, cooz, 0.0f, 0.0f);
        Set2DVertex(&vertex[1], centerX - shiftX, centerY + shiftY, z, cooz, 0.0f, 1.0f);
        Set2DVertex(&vertex[2], centerX + shiftX, centerY - shiftY, z, cooz, 1.0f, 0.0f);
        Set2DVertex(&vertex[3], centerX + shiftX, centerY + shiftY, z, cooz, 1.0f, 1.0f);
        RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, vertex, 4);

        xIm3DHelperRestoreRenderState(old_cull, rwRENDERSTATECULLMODE, rwCULLMODECULLNONE);
        xIm3DHelperRestoreRenderState(old_src, rwRENDERSTATESRCBLEND, rwBLENDSRCALPHA);
        xIm3DHelperRestoreRenderState(old_dst, rwRENDERSTATEDESTBLEND, rwBLENDONE);
    }
}

void zTurret_Mount(zTurret* turret)
{
#if !IN_JUL19
    zBulletTime_Stop();
#endif
    if (globals.player.bCheatMode) {
        return;
    }

    zCommonPlayer* player = (zCommonPlayer*)ZPLAYER;
    player->turret = turret;
#if IN_JUL19
    player->Set_turretTime(true);
    player->SetTakeDamage(false);
#else
    player->Set_turretTime();
#endif

    zCamAdd(turretCamera, false);
    turretCamera.cfg_common.blend_time = 0.0f;
    turretCamera.cfg_common.priority = 100;
    turretCamera.coord_type = XCAM_COORD_CART;
    turretCamera.orient_type = XCAM_ORIENT_EULER;

    turret->initYaw = turret->gunEnt->asset->ang.x;
    turret->initPitch = turret->gunEnt->asset->ang.y;

    xVec3 euler;
    xMat3x3GetEuler((xMat3x3*)turret->gunEnt->model->Mat, &euler);
    turretCamera.orient.euler.yaw = turret->yaw = euler.x;
    turretCamera.orient.euler.pitch = turret->pitch = euler.y;
    xMat3x3RMulVec(&turretCamera.coord.cart, (xMat3x3*)turret->gunEnt->model->Mat, &turret->asset->cameraOffset);
    xVec3AddTo(&turretCamera.coord.cart, (xVec3*)&turret->gunEnt->model->Mat->pos);

    xEntHide(ZPLAYER);

    if (turret->baseEnt) {
        if (turret->baseEnt->eventFunc != zTurretEnt_BaseEventCB) {
            baseFunc = turret->baseEnt->eventFunc;
        }
        turret->baseEnt->eventFunc = zTurretEnt_BaseEventCB;
    }
    if (turret->gunEnt) {
        if (turret->gunEnt->eventFunc != zTurretEnt_GunEventCB) {
            gunFunc = turret->gunEnt->eventFunc;
        }
        turret->gunEnt->eventFunc = zTurretEnt_GunEventCB;
    }

#if !IN_JUL19
    if (ZPLAYER->brain_id != PLAYER_TYPE_ELASTI_GIRL_OLD) {
#endif
        oldInnerTexFlashCB = ZPLAYER->pIncredimeter->m_DotFlasher.getCallback();
        oldInnerCallbackData = ZPLAYER->pIncredimeter->m_DotFlasher.getContext();
        oldOuterTexFlashCB = ZPLAYER->pIncredimeter->m_HealthFlasher.getCallback();
        oldOuterCallbackData = ZPLAYER->pIncredimeter->m_HealthFlasher.getContext();
        ZPLAYER->pIncredimeter->blueIncredipower(false);
        ZPLAYER->pIncredimeter->m_DotFlasher.setCallback(overheated, turret);
        ZPLAYER->pIncredimeter->m_HealthFlasher.setCallback(lowHealth, turret);
#if !IN_JUL19
    } else {
        zHud::hud_system::instance().hide();
    }
#endif

    oldPlayerPos.m_RwV3d = ZPLAYER->model->Mat->pos;
    ZPLAYER->model->Mat->pos = turretCamera.coord.cart.m_RwV3d;
    ZPLAYER->frame->mat.pos = turretCamera.coord.cart;
    ZPLAYER->frame->oldmat.pos = turretCamera.coord.cart;
    ZPLAYER->pOneLinerSys->Inform(eOL_TURRET_MOUNT, (void*)NULL, -1.0f);
}

void zTurret_Dismount(zTurret* turret)
{
    ZPLAYER->pOneLinerSys->Inform(eOL_ON_TURRET, false, -1.0f);

    zCommonPlayer* player = (zCommonPlayer*)ZPLAYER;
    if (player->turret) {
        player->turret = NULL;
#if IN_JUL19
        player->SetTakeDamage(true);
#endif
        zCamRemove(turretCamera, false);
        xEntShow(ZPLAYER);

        ZPLAYER->model->Mat->pos = oldPlayerPos.m_RwV3d;
        ZPLAYER->frame->mat.pos = oldPlayerPos;
        ZPLAYER->frame->oldmat.pos = oldPlayerPos;

        if (turret->baseEnt) {
            turret->baseEnt->eventFunc = baseFunc;
        }
        if (turret->gunEnt) {
            turret->gunEnt->eventFunc = gunFunc;

#if IN_JUL19
            ZPLAYER->model->Mat->at = turret->gunEnt->model->Mat->at;
            xVec3Cross((xVec3*)&ZPLAYER->model->Mat->right, (xVec3*)&ZPLAYER->model->Mat->at,
                       (xVec3*)&ZPLAYER->model->Mat->up);
#else
            xVec3* at = (xVec3*)&ZPLAYER->model->Mat->at;
            xVec3Copy(at, (xVec3*)&turret->gunEnt->model->Mat->at);
            at->y = 0.0f;
            at->safe_normalize(xVec3::m_UnitAxisZ);
            xVec3Cross((xVec3*)&ZPLAYER->model->Mat->right, (xVec3*)&ZPLAYER->model->Mat->up, at);
#endif
        }

#if !IN_JUL19
        if (ZPLAYER->brain_id != PLAYER_TYPE_ELASTI_GIRL_OLD) {
#endif
            ZPLAYER->pIncredimeter->m_DotFlasher.setCallback(oldInnerTexFlashCB, oldInnerCallbackData);
            ZPLAYER->pIncredimeter->m_HealthFlasher.setCallback(oldOuterTexFlashCB, oldOuterCallbackData);
            ZPLAYER->pIncredimeter->blueIncredipower(true);
#if IN_JUL19
        player->Set_turretTime(false);
#else
        } else {
            zHud::hud_system::instance().show();
        }

        player->Clear_turretTime();
#endif

        if (turret->finalPointer && turret->finalPointer->valid()) {
            xMat3x3Euler((xMat3x3*)ZPLAYER->model->Mat, DEG2RAD(turret->finalPointer->yaw),
                         DEG2RAD(turret->finalPointer->pitch), DEG2RAD(turret->finalPointer->roll));
            xVec3Copy((xVec3*)&ZPLAYER->model->Mat->pos, &turret->finalPointer->loc);
        }
    }
}

static U32 AnimGunShoot1Check(xAnimTransition*, xAnimSingle*, void* object)
{
    zTurret* turret = ((zCommonPlayer*)ZPLAYER)->turret;
    return turret && turret->gunEnt == object && turret->shootingState == 0;
}

static U32 AnimGunShoot2Check(xAnimTransition*, xAnimSingle*, void* object)
{
    zTurret* turret = ((zCommonPlayer*)ZPLAYER)->turret;
    return turret && turret->gunEnt == object && turret->shootingState == 1;
}

static U32 AnimGunIdleCB(xAnimTransition*, xAnimSingle*, void* object)
{
    zTurret* turret = ((zCommonPlayer*)ZPLAYER)->turret;
    if (turret && turret->gunEnt == object) {
        turret->shootingState = 2;
    }
    return 0;
}

xAnimTable* zTurret::create_anim_table()
{
    xAnimTable* table = xAnimTableNew("Turret");

    shootingStateAnims[0] = xAnimTableNewState(table, "Shoot01", AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f,
                                               NULL, NULL, xAnimDefaultBeforeEnter);
    shootingStateAnims[1] = xAnimTableNewState(table, "Shoot02", AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f,
                                               NULL, NULL, xAnimDefaultBeforeEnter);
    shootingStateAnims[2] = xAnimTableNewState(table, "Idle01", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL,
                                               NULL, xAnimDefaultBeforeEnter);

    xAnimTableNewTransition(table, "Shoot02 Idle01", "Shoot01", AnimGunShoot1Check, NULL, 0, 0, 0.0f, 0.0f, 0, 0,
                            0.03f);
    xAnimTableNewTransition(table, "Shoot01 Idle01", "Shoot02", AnimGunShoot2Check, NULL, 0, 0, 0.0f, 0.0f, 0, 0,
                            0.03f);
    xAnimTableNewTransition(table, "Shoot*", "Idle01", NULL, AnimGunIdleCB, AnimTransition_Default, 0, 0.0f, 0.0f, 0,
                            0, 0.15f);

    return table;
}
