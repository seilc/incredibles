#include "xCommon.h"
#include "zSparkEmitter.h"

#include "containers.h"
#include "xEnt.h"
#include "xFont.h"
#include "xRand.h"
#include "zEvent.h"
#include "zParticleFXCommon.h"
#include "zScene.h"

#include "decomp.h"

void zSparkSceneEnter()
{
}

void zSparkSceneExit()
{
}

void zSparkUpdate(zScene* scene, F32 dt)
{
    S32 num_emitters = scene->baseCount[eBaseTypeSparkEmitter];
    for (S32 i = 0; i < num_emitters; i++)
        // BUG: steps by sizeof(xBase), not sizeof(zSparkEmitter)
        ((zSparkEmitter*)&scene->baseList[eBaseTypeSparkEmitter][i])->Update(dt);
}

void zSparkEmitter::Load(xBase& data, xDynAsset& asset, size_t asset_size)
{
    ((zSparkEmitter&)data).Load((zSparkEmitterAsset*)&asset);
}

void zSparkEmitter::Load(zSparkEmitterAsset* asset)
{
    this->asset = asset;

    xBaseInit(this, asset);

    eventFunc = Event;

    if (linkCount > 0)
        link = (xLinkAsset*)(asset + 1);

    asset->yaw *= M_PI / 180.0f;
    asset->pitch *= M_PI / 180.0f;
    asset->dir_vary *= M_PI / 180.0f;

    F32 cpitch = icos(asset->pitch);
    emit_dir.assign(cpitch * isin(asset->yaw), isin(asset->pitch), cpitch * icos(asset->yaw));

    Reset();
}

#if !IN_JUL19
DECOMP_FORCEFLOAT(0.0f)
#endif

void zSparkEmitter::Update(F32 dt)
{
    if (should_look_for_track == true) {
        track_entity = (xEnt*)zSceneFindObject(asset->attach_obj_id);

        if (track_entity && !track_entity->model)
            track_entity = NULL;

        should_look_for_track = false;
    }

    if (!is_on)
        return;

    time_until_emit -= dt;

    if (time_until_emit < -0.0333f) time_until_emit = -0.0333f;

    if (time_until_emit <= 0.0f) {
        F32 num_sparks = asset->num_sparks;

        if (!track_entity) {
            zParticleFXCommon_EmitSparks(num_sparks, asset->position, emit_dir, asset->velocity_min,
                                         asset->velocity_rand, -4.0f, asset->dir_vary, asset->lifetime_min,
                                         asset->lifetime_rand);
        } else {
            xVec3 cur_pos, cur_dir;

            xMat4x3Toworld(&cur_pos, (xMat4x3*)track_entity->model->Mat, &asset->position);
            xMat3x3RMulVec(&cur_dir, (xMat3x3*)track_entity->model->Mat, &emit_dir);

            zParticleFXCommon_EmitSparks(num_sparks, cur_pos, cur_dir, asset->velocity_min, asset->velocity_rand,
                                         -4.0f, asset->dir_vary, asset->lifetime_min, asset->lifetime_rand);
        }

#if IN_JUL19
        time_until_emit += asset->period * (0.7f + 0.3f * xurand());
#else
        if (is_active) {
            is_on = false;
            is_active = false;
        } else {
            time_until_emit += asset->period * (0.7f + 0.3f * xurand());
        }
#endif
    }
}

void zSparkEmitter::Reset()
{
    if (asset->attach_obj_id) {
        should_look_for_track = true;
        track_entity = NULL;
    } else {
        should_look_for_track = false;
    }

    is_on = asset->initially_on;

    time_until_emit = asset->period * (0.7f + 0.3f * xurand());

    if (time_until_emit < 0.01f) time_until_emit = 0.01f; else if (time_until_emit > 1000.0f) time_until_emit = 1000.0f;
}
void zSparkEmitter::Event(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget,
                          U32 toParamWidgetID)
{
    ((zSparkEmitter*)to)->Event(from, toEvent, toParam, toParamWidget, toParamWidgetID);
}

void zSparkEmitter::Event(xBase*, U32 toEvent, const F32*, xBase*, U32)
{
    switch (toEvent) {
    case eEventOn:
        if (is_on == true)
            break;

        is_on = true;

        time_until_emit = asset->period * (0.7f + 0.3f * xurand());
        break;

    case eEventOff:
        is_on = false;
        break;
    }
}
