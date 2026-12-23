#include "xCommon.h"
#include "zPickup.h"

#include "xOneLinerManager.h"
#include "zGlobals.h"
#include "zMain.h"
#include "zPlayer.h"
#include "zMrIncrediblePlayer.h"
#include "zDashPlayer.h"
#include "zNPCTypes.h"
#include "zGame.h"
#include "zCam.h"
#include "zRenderState.h"
#include "zBase.h"
#include "zScene.h"
#include "zUIIncredibles.h"
#include "xModelBucket.h"
#include "xSndMgr.h"
#include "xEvent.h"
#include "xutil.h"
#include "iModel.h"

xTWEAKABLE F32 kFlyToInterfaceTime = 0.4f;
xTWEAKABLE F32 kFlyToInterfaceX = 0.53f;
xTWEAKABLE F32 kFlyToInterfaceY = -0.17f;
xTWEAKABLE F32 kFlyToInterfaceZ = 1.0f;
xTWEAKABLE F32 kFlyToInterfaceScale = 0.19f;

static xMat3x3 sPickupOrientation = {
    { 1.0f, 0.0f, 0.0f }, 0,
    { 0.0f, 1.0f, 0.0f }, 0,
    { 0.0f, 0.0f, 1.0f }, 0
};

xTWEAKABLE F32 PICKUP_FADE_DIST = 20.0f;
xTWEAKABLE F32 PICKUP_CULL_DIST = 100.0f;
F32 PICKUP_FADE_DIST_SQR;
F32 PICKUP_CULL_DIST_SQR;

zPickup::Table* zPickup::table;
#if !IN_JUL19
zPickup* zPickup::extras;
zPickup::InstanceAsset* zPickup::extra_assets;
S32 zPickup::extras_used;
S32 zPickup::extras_max;
#endif

#if IN_JUL19
bool gSavedState[256];
#endif

inline zPickup* zPickup::PickupsBegin()
{
    return (zPickup*)globals.sceneCur->baseList[eBaseTypeInPickup];
}

inline zPickup* zPickup::PickupsEnd()
{
    return PickupsBegin() + globals.sceneCur->baseCount[eBaseTypeInPickup];
}

void zPickup::SceneSetup()
{
    U32 size;
    table = (Table*)xSTFindAsset(xStrHash("PICKUPTYPES"), &size);
    if (table) {
        PICKUP_FADE_DIST_SQR = xsqr(PICKUP_FADE_DIST);
        PICKUP_CULL_DIST_SQR = xsqr(PICKUP_CULL_DIST);

#if !IN_JUL19
        SetupExtras();
#endif
    }
}

#if !IN_JUL19
void zPickup::ResetAll()
{
    ResetExtras();
}
#endif

void zPickup::InitDynamic(xBase& obj, xDynAsset& asset, size_t asset_size)
{
    ((zPickup&)obj).Init((InstanceAsset&)asset);
}

void zPickup::Init(InstanceAsset& asset_)
{
    U32 tmpSize;

    this->asset = &asset_;
    xBaseInit(this, asset);
    link = linkCount ? (xLinkAsset*)(asset + 1) : NULL;

    tableEntry = FindTableEntry(asset->typeHash);
#if !IN_JUL19
    if (!tableEntry) {
        return;
    }
#endif

    if (!tableEntry->bInitialized) {
        tableEntry->flyingSoundGroupHandle = xSndMgrGetSoundGroup(tableEntry->flyingSoundGroupID);
        tableEntry->usedSoundGroupHandle = xSndMgrGetSoundGroup(tableEntry->usedSoundGroupID);
        tableEntry->cantUseSoundGroupHandle = xSndMgrGetSoundGroup(tableEntry->cantUseSoundGroupID);
        tableEntry->bInitialized = 1;
    }

    eventFunc = zPickupEventCB;

    RpAtomic* modelData = (RpAtomic*)xSTFindAsset(tableEntry->modelID, &tmpSize);

    model = xModelInstanceAlloc(modelData, this, 0);
    model->Flags &= (U16)~ModelInstance_Eval;
    model->Flags |= (U16)ModelInstance_ExternalColor;
    model->modelID = tableEntry->modelID;

#if !IN_JUL19
    if (tableEntry->pulseModelID) {
        modelData = (RpAtomic*)xSTFindAsset(tableEntry->pulseModelID, &tmpSize);
    }

    effect_model = xModelInstanceAlloc(modelData, this, 0);
    effect_model->Flags &= (U16)~ModelInstance_Eval;
    effect_model->Flags |= (U16)ModelInstance_ExternalColor;
    effect_model->modelID = tableEntry->modelID;
#endif

    Reset();
    fx = NULL;
}

void zPickup::Reset()
{
    state = eResting;
    Pos() = asset->pos;
    model->Scale = 0.0f;
#if !IN_JUL19
    glow_time = tableEntry->pulseTime;
#endif
}

void zPickupEventCB(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID)
{
    ((zPickup*)to)->EventCB(from, toEvent, toParam, toParamWidget, toParamWidgetID);
}

void zPickup::EventCB(xBase*, U32 toEvent, const F32*, xBase*, U32)
{
    switch (toEvent) {
    case eEventVisible:
    case eEventCollision_Visible_On:
    case eEventFastVisible:
        state = eResting;
        break;
    case eEventInvisible:
    case eEventCollision_Visible_Off:
    case eEventFastInvisible:
        state = eOff;
        break;
    case eEventReset:
        Reset();
        break;
    case eEventPickup:
        if (state == eResting)
            BeUsed();
        break;
    }
}

void zPickup::TryBeGrabbedAll()
{
#if IN_JUL19
    for (zPickup* it = PickupsBegin(); it != PickupsEnd(); it++) {
#else
    zPickup* it = PickupsBegin(), *end = PickupsEnd();
    for (S32 i = 0; i < 2; i++) {
        for (; it != end; it++) {
#endif
            if (it->IsNearPlayer(2.0f)) {
                if (it->CanBeUsed()) {
                    it->BeGrabbed();
                }
            }
#if !IN_JUL19
        }
        it = extras;
        end = it + extras_used;
#endif
    }
}

inline bool zPickup::IsNearPlayer(F32 range) const
{
    F32 playerDist2 = (ZPLAYER->bound.sph.center - Pos()).length2();
    return playerDist2 <= xsqr(range);
}

bool zPickup::CanBeUsed() const
{
    if (state != eResting) {
        return false;
    }
    if (ZPLAYER->IsDead()) {
        return false;
    }
    if (tableEntry->healthGain && ZPLAYER->NeedsHealth()) {
        return true;
    }
    if (tableEntry->powerGain && ZPLAYER->NeedsIncrediPower()) {
        return true;
    }
#if IN_JUL19
    if (tableEntry->saveFlag && !gSavedState[tableEntry->saveFlag]) {
#else
    if (tableEntry->saveFlag) {
#endif
        return true;
    }
    return false;
}

void zPickup::BeUsed()
{
#if IN_JUL19
    ZPLAYER->GiveHealth(tableEntry->healthGain);
#else
    ZPLAYER->GiveHealth(tableEntry->healthGain, true);
#endif
#if IN_JUL19
    stats::add("Health", MIN(tableEntry->healthGain, ZPLAYER->GetCombat()->maximumHitPoints - tableEntry->healthGain));
#else
    if (ZPLAYER->GetCombat()) {
        stats::add("Health", MIN(tableEntry->healthGain, ZPLAYER->GetCombat()->maximumHitPoints - tableEntry->healthGain));
    }
#endif

    ZPLAYER->GiveIncrediPower(tableEntry->powerGain, true);

#if IN_JUL19
    if (tableEntry->saveFlag) {
        gSavedState[tableEntry->saveFlag] = true;
    }
#endif

    state = eOff;
    zEntEvent(this, eEventPickup);

    if (tableEntry->usedSoundGroupHandle != ISND_INVALID_SND_GROUP_HANDLE) {
        xSndMgrPlay(tableEntry->usedSoundGroupHandle, 0, NULL);
    }
}

void zPickup::BeGrabbed()
{
    grabPos = Pos();
    state = eFlyingToPlayer;
    timer = 0.0f;

    if (tableEntry->flyingSoundGroupHandle != ISND_INVALID_SND_GROUP_HANDLE) {
        xSndMgrPlay(tableEntry->flyingSoundGroupHandle, 0, NULL);
    }

    ZPLAYER->pOneLinerSys->Inform(eOL_PICKUP, (void*)NULL, -1.0f);
}

void zPickup::Update(F32 dt)
{
    if (zGameIsPaused()) {
        return;
    }
    if (state == eOff) {
        return;
    }

    switch (state) {
    case eResting:
        UpdateFX(dt);
        break;
    case eFlyingToPlayer:
#if !IN_JUL19
        if (ZPLAYER->brain_id == PLAYER_TYPE_DASH_COSTUMED || ZPLAYER->brain_id == PLAYER_TYPE_DASH_REGULAR ||
            (globals.sceneCur->sceneID == IDTAG('O','M','0','4') && ((zMrIncrediblePlayer*)ZPLAYER)->zip.buddy)) {
            timer += dt;
            if (timer < 0.5f) {
                Pos() = ZPLAYER->frame->mat.pos;
            } else {
                state = eFlyingToInterface;
                timer = kFlyToInterfaceTime;
            }
        } else {
#endif
            timer += dt;
            F32 grabDist = ZPLAYER->bound.sph.r;
            xVec3 playerPos = ZPLAYER->bound.sph.center;
            xVec3 toPlayer = playerPos - Pos();
            F32 distToPlayer = toPlayer.normalize();
            if (distToPlayer > grabDist) {
                F32 timeToPlayer = 0.5f - timer;
#if IN_JUL19
                F32 speed = timeToPlayer > 0.0f ? distToPlayer / timeToPlayer : 20.0f;
#else
                F32 speed = timeToPlayer > 0.0f ? distToPlayer / timeToPlayer : 60.0f;
#endif
                if (speed < 2.4f) {
                    speed = 2.4f;
                }
                Pos() += toPlayer * speed * dt;
            } else {
                state = eFlyingToInterface;
                timer = 0.0f;
            }
#if !IN_JUL19
        }
#endif
        break;
    }
}

void zPickup::UpdateFX(F32)
{
}

void zPickup::RenderAll()
{
#if IN_JUL19
    zPickup* end = PickupsEnd();
    for (zPickup* it = PickupsBegin(); it < end; it++) it->Render();
#else
    zRenderState(SDRS_Default);

    zPickup* it = PickupsBegin(), *end = PickupsEnd();
    for (S32 i = 0; i < 2; i++) {
        for (; it != end; it++) it->Render();
        it = extras;
        end = it + extras_used;
    }
#endif
}

void zPickup::Render()
{
    if (state == eOff) {
        return;
    }

    F32 distanceFadeAlpha;
    if (DistanceCull((xVec3&)model->Mat->pos, distanceFadeAlpha))
        return;

#if !IN_JUL19
    xMat4x3Copy((xMat4x3*)effect_model->Mat, (xMat4x3*)model->Mat);
#endif

    *(xMat3x3*)model->Mat = sPickupOrientation;
    if (xModelSphereCull(iModelWorldBoundSphere(model->Data, model->Mat))) {
        return;
    }

#if IN_JUL19
    model->Alpha = distanceFadeAlpha;
    iModelRender(model->Data, model->Mat);
#else
    model->Scale.assign(0.0f);

    if ((state == eFlyingToPlayer &&
         (ZPLAYER->brain_id == PLAYER_TYPE_DASH_COSTUMED || ZPLAYER->brain_id == PLAYER_TYPE_DASH_REGULAR)) ||
        (globals.sceneCur->sceneID == IDTAG('O','M','0','4') && ((zMrIncrediblePlayer*)ZPLAYER)->zip.buddy)) {
        if (ZPLAYER->brain_id == PLAYER_TYPE_DASH_COSTUMED || ZPLAYER->brain_id == PLAYER_TYPE_DASH_REGULAR) {
            (xVec3&)model->Mat->pos += ((zDash::player*)ZPLAYER)->get_velocity() * globals.update_dt;
        }

        F32 u = timer / 0.5f;
        u *= u;
        model->Scale = 11.0f * u + 1.0f;
        model->Alpha = 1.0f - u;
        if (model->Scale.y) {
            model->Mat->pos.y -= model->Scale.y - 1.0f;
        }
        effect_model->Mat->pos = model->Mat->pos;
    } else {
        model->Alpha = distanceFadeAlpha;
    }

    xModelBucket_Add(model);

    glow_time -= globals.update_dt;
    while (glow_time < 0.0f) {
        glow_time += tableEntry->pulseTime;
    }

    F32 u = 1.0f - glow_time / tableEntry->pulseTime;
    if (model->Scale.y) {
        effect_model->Mat->pos.y -= model->Scale.y * (u * tableEntry->pulseMoveDown);
    } else {
        effect_model->Mat->pos.y -= u * tableEntry->pulseMoveDown;
    }

    F32 old_alpha = model->Alpha;
    xVec3 scale;
    scale.assign(u * tableEntry->pulseAddScale + 1.0f);
    effect_model->Alpha = 1.0f - u;

    xVec3 delta = (xVec3&)effect_model->Mat->pos - globals.cam->mat.pos;
    delta.y = 0.0f;
    F32 ds2 = xsqr(delta.x) + xsqr(delta.z);
    if (ds2 < 0.1f)
        return;
    ds2 = 1.0f / xsqrt(ds2);
    delta.x *= ds2;
    delta.z *= ds2;

    xMat4x3* frame = xModelGetFrame(effect_model);
    frame->up = g_Y3;
    frame->at = delta;
    xVec3Cross(&frame->right, &g_Y3, &frame->at);

    if (model->Scale.y) {
        xVec3ScaleC(scale, model->Scale.y);
    }

    xMat3x3 scale_mat;
    xMat3x3Scale(&scale_mat, &scale);
    xMat3x3Mul((xMat3x3*)effect_model->Mat, &scale_mat, (xMat3x3*)effect_model->Mat);

    effect_model->RedMultiplier = tableEntry->red;
    effect_model->BlueMultiplier = tableEntry->blue;
    effect_model->GreenMultiplier = tableEntry->green;
    xModelBucket_Add(effect_model);
#endif
}

bool zPickup::DistanceCull(xVec3& pos, F32& distanceFadeAlpha)
{
    xMat4x3 mat = zCamGetMatrix();
    F32 distSqr = xVec3Dist2(&pos, &mat.pos);
    if (distSqr > PICKUP_CULL_DIST_SQR) {
        return true;
    }

    if (distSqr > PICKUP_FADE_DIST_SQR) {
        distanceFadeAlpha = 1.0f - (distSqr - PICKUP_FADE_DIST_SQR) / (PICKUP_CULL_DIST_SQR - PICKUP_FADE_DIST_SQR);
    } else {
        distanceFadeAlpha = 1.0f;
    }
    return false;
}

void zPickup::UpdateFlyToInterfaceAll(F32 dt)
{
#if IN_JUL19
    for (zPickup* it = PickupsBegin(); it < PickupsEnd(); it++) {
#else
    zPickup* it = PickupsBegin(), *end = PickupsEnd();
    for (S32 i = 0; i < 2; i++) {
        for (; it != end; it++) {
#endif
            if (it->state == eFlyingToInterface) {
                it->FlyToInterface(dt);
            }
#if !IN_JUL19
        }
        it = extras;
        end = it + extras_used;
#endif
    }
}

void zPickup::FlyToInterface(F32 dt)
{
    timer += dt;
    F32 timeToDest = kFlyToInterfaceTime - timer;
    if (timeToDest <= 0.0f) {
        BeUsed();
        return;
    }

    xVec3 destPos;
    xVec3 screenPos = { kFlyToInterfaceX, kFlyToInterfaceY, kFlyToInterfaceZ };

    xMat4x3Toworld(&destPos, &globals.cam->mat, &screenPos);

    xVec3 vec = destPos - Pos();
    F32 distToDest = vec.normalize();

    F32 speed = distToDest / timeToDest;
    Pos() += vec * dt * speed;

    F32 percent = timer / kFlyToInterfaceTime;
    model->Scale.assign(percent * (kFlyToInterfaceScale - 1.0f) + 1.0f);
}

void zPickup::UpdateAll(F32 dt)
{
    xMat3x3RMulRotY(&sPickupOrientation, &sPickupOrientation, M_PI * dt);
    sPickupOrientation.flags = 3;

#if IN_JUL19
    for (zPickup* it = PickupsBegin(); it < PickupsEnd(); it++) it->Update(dt);
#else
    zPickup* it = PickupsBegin(), *end = PickupsEnd();
    for (S32 i = 0; i < 2; i++) {
        for (; it != end; it++) it->Update(dt);
        it = extras;
        end = it + extras_used;
    }

    UpdateExtras(dt);
#endif
}

zPickup::TableEntry* zPickup::FindTableEntry(U32 typeHash)
{
    for (U32 i = 0; i < table->numRows; i++) {
        TableEntry* entry = &table->entries[i];
        if (entry->typeHash == typeHash) {
            return entry;
        }
    }
    return NULL;
}

#if !IN_JUL19
bool zPickup::SpawnExtra(U32 type, const xVec3& loc)
{
    if (extras_used >= extras_max) {
        return false;
    }
    if (!xModelInstanceAvailable(0, 2)) {
        return false;
    }

    zPickup& pickup = extras[extras_used];
    InstanceAsset& asset = extra_assets[extras_used];
    extras_used++;

    memset(&asset, 0, sizeof(InstanceAsset));
    asset.baseType = eBaseTypeInPickup;
    asset.baseFlags = k_XBASE_IS_ENABLED | k_XBASE_IS_VALID | k_XBASE_IS_VISIBLE_IN_CUTSCENES | k_XBASE_NO_UPDATE_CULL;
    asset.type = xStrHash(InstanceAsset::type_name());
    asset.version = InstanceAsset::VERSION;
    asset.typeHash = type;
    asset.pos = loc;
    pickup.Init(asset);
    return true;
}

void zPickup::DestroyExtra()
{
    xModelInstanceFree(model);
    xModelInstanceFree(effect_model);
}

void zPickup::SetupExtras()
{
    switch (globals.sceneCur->sceneID) {
    case IDTAG('H','S','0','1'):
    case IDTAG('N','I','0','3'):
    case IDTAG('N','J','0','3'):
        extras_max = 16;
        break;
    default:
        extras_max = 0;
        break;
    }

    if (extras_max > 0) {
        extras = new (eMemStaticType_0, 0) zPickup[extras_max];
        extra_assets = new (eMemStaticType_0, 0) InstanceAsset[extras_max];
    }
    extras_used = 0;
}

void zPickup::ResetExtras()
{
    zPickup* it = extras, *end = it + extras_used;
    for (; it != end; it++) {
        it->DestroyExtra();
    }

    extras_used = 0;
}

void zPickup::UpdateExtras(F32)
{
    for (S32 i = 0; i < extras_used;) {
        if (extras[i].state == eOff) {
            extras[i].DestroyExtra();
            extras_used--;
            if (i != extras_used) {
                extras[i] = extras[extras_used];
                extra_assets[i] = extra_assets[extras_used];
                extras[i].asset = &extra_assets[i];
            }
        } else {
            i++;
        }
    }
}
#endif
