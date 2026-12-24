#include "xCommon.h"
#include "zReactiveAnimation.h"

#include "xCollideFast.h"
#include "xGrid.h"
#include "xSndMgr.h"
#include "xstransvc.h"
#include "xTableAsset.h"
#include "zEvent.h"
#include "zFire.h"
#include "zGlobals.h"
#include "zGrid.h"
#include "zHashes.h"
#include "zMain.h"
#include "zPlayer.h"
#include "zScene.h"

#define MAX_ACTIVITIES 64 // GUESSED NAME

struct zReactiveGenre
{
    RpAtomic* model_static;
    RpAtomic* model_bound;
    RpAtomic* model_burnt;
    xSndGroupHandle sound_idle;
    xSndGroupHandle sound_move_through;
    xSndGroupHandle sound_hit;
    xAnimTable* table;
    xAnimState* anim_idle;
    xAnimState* anim_move_through;
    xAnimState* anim_hit;
    xAnimState* anim_burn;
    F32 lod_dist2;
    F32 burn_fuel;
    F32 burn_flame_size;
    F32 burn_emit_scale;
    F32 move_through_radius2;
};

struct zReactiveAnimationData
{
    S32 kill_flags;
    zEntSimpleObj* owner;
    zReactiveGenre* genre;
    iSndHandle sound_idle_handle;
};

namespace {

namespace tweak {

xTWEAKABLE F32 anim_blend_time = 0.25f;

namespace fire {

xTWEAKABLE F32 heat = 0.0f;
xTWEAKABLE F32 damage = 0.0f;
xTWEAKABLE F32 knockback = 0.0f;
xTWEAKABLE F32 burnt_color = 0.4f;

} // namespace fire

} // namespace tweak

struct asset_entry
{
    U32 model_static;
    U32 model_bound;
    F32 lod_dist;
    U32 anim_idle;
    U32 anim_move_through;
    U32 anim_hit;
    U32 sound_idle;
    U32 sound_move_through;
    U32 sound_hit;
    U32 model_burnt;
    U32 anim_burn;
    F32 burn_fuel;
    F32 burn_flame_size;
    F32 burn_emit_scale;
    F32 move_through_radius;
};

struct asset_type : xTableAsset
{
    enum { VERSION = 5 };

    asset_entry entries[];
};

S32 total_reactives;
zReactiveGenre* genres;
S32 genres_size;
zReactiveAnimationData* activities;
S32 activities_size;
S32 activities_used;
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
zFire::property_set fire_props;
#endif

U32 AlwaysConditional(xAnimTransition*, xAnimSingle*, void*)
{
    return 1;
}

xAnimState* add_anim_state(xAnimTable* table, U32 id, const char* name, xAnimState* transitionTo, bool loop)
{
    if (!id)
        return NULL;
    id = xStrHashCat(id, ".anm");
    void* anim_data = xSTFindAsset(id);
    if (!anim_data)
        return NULL;
    xAnimFile* afile = xAnimFileNew(anim_data, "");

    U32 end;
    if (loop) end = AnimState_EndLoop;
    else if (transitionTo) end = AnimState_EndTransition;
    else end = AnimState_EndStop;

    xAnimState* state = xAnimTableNewState(table, name, end, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, xAnimDefaultBeforeEnter);
    xAnimTableAddFile(table, afile, name);

    if (transitionTo)
        xAnimTableNewTransition(table, name, transitionTo->Name, AlwaysConditional, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 0, 0, 0.0f);

    return state;
}

#if !IN_JUL19
inline bool check_flammable(zReactiveGenre& genre)
{
    return genre.model_burnt != 0;
}
#endif

void load_genre(zReactiveGenre& genre, const asset_entry& entry)
{
#if IN_JUL19
    genre.model_static = xModelFindAtomic(entry.model_static);
#else
    U32 model_static_id;

    genre.model_static = xModelFindAtomic(entry.model_static, &model_static_id);
#endif
    genre.model_bound = xModelFindAtomic(entry.model_bound);
    genre.model_burnt = xModelFindAtomic(entry.model_burnt);
    genre.sound_idle = xSndMgrGetSoundGroup(entry.sound_idle);
    genre.sound_move_through = xSndMgrGetSoundGroup(entry.sound_move_through);
    genre.sound_hit = xSndMgrGetSoundGroup(entry.sound_hit);

    genre.table = xAnimTableNew("");
    genre.anim_idle = add_anim_state(genre.table, entry.anim_idle, "ReactiveIdle", NULL, true);
    genre.anim_move_through = add_anim_state(genre.table, entry.anim_move_through, "MoveThrough", genre.anim_idle, false);
    genre.anim_hit = add_anim_state(genre.table, entry.anim_hit, "Hit", genre.anim_idle, false);
#if IN_JUL19
    if (!genre.model_burnt) {
        genre.anim_burn = NULL;
    } else {
        genre.anim_burn = add_anim_state(genre.table, entry.anim_burn, "Burn", NULL, false);
        if (!genre.anim_burn)
            genre.model_burnt = NULL;
    }
#else
    genre.anim_burn = add_anim_state(genre.table, entry.anim_burn, "Burn", NULL, false);
    check_flammable(genre);
#endif

    genre.lod_dist2 = xsqr(entry.lod_dist);
    genre.burn_fuel = entry.burn_fuel;
    genre.burn_flame_size = entry.burn_flame_size;
    genre.burn_emit_scale = entry.burn_emit_scale;
    genre.move_through_radius2 = xsqr(entry.move_through_radius);

    if (genre.anim_burn)
        genre.anim_burn->Speed = genre.anim_burn->Data->Duration / genre.burn_fuel;
}

void load_genres()
{
    S32 tables = xSTAssetCountByType('RANM');

    genres_size = 0;
    for (S32 i = 0; i < tables; i++) {
        U32 asset_size;
        const asset_type* asset = (const asset_type*)xSTFindAssetByType('RANM', 0, &asset_size);
        genres_size += asset->numRows;
    }

    if (genres_size <= 0)
        return;
    genres = new (eMemStaticType_0, 0) zReactiveGenre[genres_size];

    zReactiveGenre* genre = genres;
    for (S32 i = 0; i < tables; i++) {
        U32 asset_size;
        const asset_type* asset = (const asset_type*)xSTFindAssetByType('RANM', 0, &asset_size);
        for (S32 j = 0; j < (S32)asset->numRows; j++) {
            load_genre(*genre, asset->entries[j]);
            genre++;
        }
    }
}

zReactiveGenre* find_genre(zEntSimpleObj& ent)
{
    if (!ent.model)
        return NULL;

    RpAtomic* model = ent.model->Data; zReactiveGenre* genre = genres, *end_genre = genre + genres_size;
    for (; genre != end_genre; genre++) {
        if (model == genre->model_static)
            return genre;
    }
    return NULL;
}

inline zReactiveGenre* get_genre(zEntSimpleObj& ent)
{
    return ent.reactGenre;
}

void setup_entity(zEntSimpleObj& ent, zReactiveGenre* genre)
{
    ent.atbl = genre->table;
    ent.sflags |= 0x200;
#if !IN_JUL19
    ent.moreFlags |= k_MORE_FLAGS_HITTABLE;
#endif
    ent.collType = k_XENT_COLLTYPE_UNK_0x80;
    ent.chkby = k_XENT_COLLTYPE_NPC;
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
    ent.penby = k_XENT_COLLTYPE_NONE;
#endif
    ent.collLev = k_XENT_COLLLEV_BOUND;
    ent.reactiveAnimationData = NULL;
    ent.reactGenre = genre;
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
    ent.baseFlags &= (U16)~k_XBASE_RECEIVES_SHADOWS;
    ent.asset->baseFlags &= (U16)~k_XBASE_RECEIVES_SHADOWS;
#endif
}

void setup_entities()
{
    S32 total = 0;
    zScene& scene = *globals.sceneCur;
    zEntSimpleObj* it = (zEntSimpleObj*)scene.baseList[eBaseTypeStatic], *end = it + scene.baseCount[eBaseTypeStatic];

    for (; it != end; it++) {
        zEntSimpleObj& ent = *it;
        zReactiveGenre* genre = find_genre(ent);
        if (!genre)
            continue;

        setup_entity(ent, genre);
        total++;
    }
    total_reactives = total;
    activities_size = total;
    if (activities_size <= 0)
        return;
    if (activities_size > MAX_ACTIVITIES)
        activities_size = MAX_ACTIVITIES;
    activities = new (eMemStaticType_0, 0) zReactiveAnimationData[activities_size];
}

zReactiveAnimationData* alloc_activity()
{
    zReactiveAnimationData* act = &activities[activities_used];
    activities_used++;
    return act;
}

void free_activity(zReactiveAnimationData* act)
{
    activities_used--;
    zReactiveAnimationData* tail_act = activities + activities_used;
    if (tail_act != act) {
        *act = *tail_act;
        act->owner->reactiveAnimationData = act;
    }
}

void swap_model(zEntSimpleObj& ent, RpAtomic* atomic)
{
    if (ent.model->Data == atomic)
        return;

    xModelInstance* model = ent.model;
    model->Data = atomic;
    model->Bucket = xModelBucket_GetBuckets(atomic);
    if (model->Bucket)
        model->Pipe = model->Bucket[0]->Pipe;
    else
        model->Pipe = xModelGetPipe(atomic);
    if (!model->Pipe.Layer)
        model->Pipe.Layer = 19;
}

bool activate_entity(zEntSimpleObj& ent, zReactiveGenre& genre)
{
    if (ent.reactiveAnimationData)
        return true;
    if (activities_used >= activities_size)
        return false;

    xModelInstance* model = xModelInstanceAlloc(genre.model_bound, &ent, 0);
    if (!model)
        return false;
    xAnimPlay* play = xAnimPoolAlloc(&globals.sceneCur->mempool, &ent, ent.atbl, model);
    if (!play) {
        xModelInstanceFree(model);
        return false;
    }

    ent.model = model;
    ent.model->LightKit = ent.smgr->model->LightKit;
    xMat4x3Copy((xMat4x3*)ent.model->Mat, (xMat4x3*)ent.smgr->model->Mat);
    xModelUpdate(ent.model, 0.0f);
    xModelEval(ent.model);

    zReactiveAnimationData& react = *alloc_activity();
    react.kill_flags = 0;
    react.owner = &ent;
    react.genre = &genre;
    react.sound_idle_handle = XSNDMGR_INVALID_SND_HANDLE;

    if (!genre.anim_idle)
        react.kill_flags |= k_ZREACTIVE_KILL_NO_IDLE;

    ent.reactiveAnimationData = &react;
    return true;
}

#if IN_JUL19
void set_static_model(zEntSimpleObj& ent)
{
    zReactiveGenre& genre = *get_genre(ent);
#else
void set_static_model(zEntSimpleObj& ent, zReactiveGenre& genre)
{
#endif
    if (ent.model->Data == genre.model_static)
        return;

    swap_model(ent, genre.model_static);
    ent.model->RedMultiplier = ent.model->GreenMultiplier = ent.model->BlueMultiplier = 1.0f;
    ent.model->Flags &= (U16)~ModelInstance_ExternalColor;

    zSimpleMgr* temp = ent.smgr; U32 visible = ent.smgr->flags & 0x1;
    ent.smgr = ent.smgrExtra;
    ent.smgrExtra = temp;
    ent.smgr->flags |= visible;
    ent.smgrExtra->flags &= ~0x1;
}

void set_burnt_model(zEntSimpleObj& ent)
{
    zReactiveGenre& genre = *get_genre(ent);
#if IN_JUL19
    if (ent.model->Data == genre.model_burnt)
        return;
#else
    if (!check_flammable(genre))
        return;
#endif

    swap_model(ent, genre.model_burnt);
    ent.model->RedMultiplier = ent.model->GreenMultiplier = ent.model->BlueMultiplier = tweak::fire::burnt_color;
    ent.model->Flags |= (U16)ModelInstance_ExternalColor;

    zSimpleMgr* temp = ent.smgr; U32 visible = ent.smgr->flags & 0x1;
    ent.smgr = ent.smgrExtra;
    ent.smgrExtra = temp;
    ent.smgr->flags |= visible;
    ent.smgrExtra->flags &= ~0x1;
}

void deactivate_entity(zEntSimpleObj& ent)
{
    if (!ent.reactiveAnimationData)
        return;

    zReactiveGenre& genre = *get_genre(ent);
    zReactiveAnimationData& react = *ent.reactiveAnimationData;
    bool burning = ent.model->Anim->Single->State == genre.anim_burn;

    xModelInstanceFree(ent.model);
    ent.model = ent.smgr->model;

    if (react.sound_idle_handle != XSNDMGR_INVALID_SND_HANDLE)
        xSndMgrStop(react.sound_idle_handle);

    free_activity(&react);
    ent.reactiveAnimationData = NULL;

    if (burning)
        set_burnt_model(ent);
}

bool update_activity(zReactiveAnimationData& react, F32 dt)
{
    zReactiveGenre& genre = *react.genre;
    zEntSimpleObj& ent = *react.owner;

    xModelInstance* model = ent.model;

    xAnimSingle* single = model->Anim->Single;
    xAnimState* state = single->State;
    F32 time = single->Time;
    F32 duration = state->Data->Duration;
    F32 time_left = duration - time;
    if (react.kill_flags && dt >= time_left) {
        deactivate_entity(ent);
        return false;
    }
    if (state == genre.anim_burn) {
        F32 t = time / duration;
        F32 color = 1.0f - t * (1.0f - tweak::fire::burnt_color);
        model->RedMultiplier = model->GreenMultiplier = model->BlueMultiplier = color;
    }
    else if (state == genre.anim_idle) {
        if (genre.sound_idle != ISND_INVALID_SND_GROUP_HANDLE && react.sound_idle_handle == XSNDMGR_INVALID_SND_HANDLE)
            react.sound_idle_handle = xSndMgrPlay(genre.sound_idle, 0, &ent.frame->mat.pos);
    }

    xModelUpdate(ent.model, dt);
    xModelEval(ent.model);
    return true;
}

struct check_bound
{
    zEntSimpleObj** hit;
    zEntSimpleObj** end_hit;
    const xBound& bound;

    check_bound(zEntSimpleObj** hits, S32 max_hits, const xBound& bound) : hit(hits), end_hit(hits + max_hits), bound(bound) {}
    bool operator()(xEnt& ent)
    {
        if (hit == end_hit)
            return false;
        zEntSimpleObj& simp = (zEntSimpleObj&)ent;
        if (ent.baseType == eBaseTypeStatic && (simp.sflags & 0x200) && xBoundHitsBound(bound, ent.bound)) {
            *hit = &simp;
            hit++;
        }
        return true;
    }
};

void grid_check_bound(xGrid& grid, const xBound& bound, const xQCData& qcd, check_bound& cb)
{
    xGridCheckBound(grid, bound, qcd, cb);
}

struct check_ray
{
    zEntSimpleObj** hit;
    zEntSimpleObj** end_hit;
    const xRay3& ray;

    check_ray(zEntSimpleObj** hits, S32 max_hits, const xRay3& ray) : hit(hits), end_hit(hits + max_hits), ray(ray) {}

    bool operator()(xEnt& ent)
    {
        if (hit == end_hit)
            return false;

        zEntSimpleObj& simp = (zEntSimpleObj&)ent;
        if (ent.baseType == eBaseTypeStatic && (simp.sflags & 0x200) && xRayHitsBoundFast(&ray, &ent.bound)) {
            *hit = &simp;
            hit++;
        }

        return true;
    }
};

void grid_check_ray(xGrid& grid, const xBound& bound, const xQCData& qcd, check_ray& cb)
{
    xGridCheckBound(grid, bound, qcd, cb);
}

void play_anim(zEntSimpleObj& ent, xAnimState* state, F32 speed, bool force_restart)
{
    xModelInstance* model = ent.model;
    xAnimPlay* play = model->Anim;
    if (!play)
        return;
    xAnimSingle* single = play->Single;
    if (single->State == state)
        return;

    xAnimState* from = single->State;
    if (from == state && !force_restart)
        return;
    xAnimTransition* tran = xAnimTempTransitionAlloc();
    if (!tran)
        return;
    tran->Dest = state;
    tran->Callback = NULL;
    tran->SrcTime = 0.0f;
    tran->DestTime = 0.0f;
    tran->BlendRecip = tweak::anim_blend_time <= 0.0f ? 0.0f : 1.0f / tweak::anim_blend_time;
    tran->BlendOffset = NULL;
    xAnimPlayStartTransition(model->Anim, tran);
    single->CurrentSpeed *= speed;

    F32 params[4] = {};
    zEntEvent(NULL, &ent, eEventAnimPlay, params);
}

bool activate_if_possible(zEntSimpleObj& ent, zReactiveGenre& genre)
{
    if (!ent.reactiveAnimationData) {
        if (ent.model->Data == genre.model_burnt)
            return false;
        if (!activate_entity(ent, genre))
            return false;
    }
    else if (ent.model->Anim->Single->State == genre.anim_burn) {
        return false;
    }

    return true;
}

void apply_fire_damage(zEntSimpleObj& ent, F32)
{
    zReactiveGenre& genre = *get_genre(ent);
#if IN_JUL19
    if (!genre.model_burnt)
        return;
#else
    if (!check_flammable(genre))
        return;
#endif
    if (!activate_if_possible(ent, genre))
        return;

    zReactiveAnimationData& react = *ent.reactiveAnimationData;
    react.kill_flags |= k_ZREACTIVE_KILL_BURNT;
    ent.model->Flags |= ModelInstance_ExternalColor;
    ent.model->RedMultiplier = ent.model->GreenMultiplier = ent.model->BlueMultiplier = 1.0f;
    play_anim(ent, genre.anim_burn, 1.0f, false);

    zFire::spawn_data fire_spawn;
#if IN_JUL19 || IN_AUG05 || IN_AUG10
    static zFire::property_set fire_props;
    fire_props.damage = tweak::fire::damage;
    fire_props.knockback = tweak::fire::knockback;
    fire_spawn.flags = k_ZFIRE_GROUND | k_ZFIRE_SPAWN_BLAST;
#else
    fire_spawn.flags = k_ZFIRE_GROUND | k_ZFIRE_SPAWN_BLAST | k_ZFIRE_PLAY_SOUND;
#endif
    fire_spawn.up.assign(0.0f, 1.0f, 0.0f);
    fire_spawn.radius = genre.burn_flame_size;
    fire_spawn.fuel = genre.burn_fuel;
    fire_spawn.heat = tweak::fire::heat;
    fire_spawn.heat_absorb = 0.0f;
    fire_spawn.props = &fire_props;
    F32 emit_radius = ent.model->Scale.x == 0.0f ? genre.burn_emit_scale : ent.model->Scale.x * genre.burn_emit_scale;
    zFire::emit_sphere(fire_spawn, *xEntGetCenter(&ent), emit_radius);
}

void animate_hit(zEntSimpleObj& ent)
{
    zReactiveGenre& genre = *get_genre(ent);
    if (!genre.anim_hit)
        return;
    if (!activate_if_possible(ent, genre))
        return;

    zReactiveAnimationData& react = *ent.reactiveAnimationData;
    xAnimSingle* single = ent.model->Anim->Single;
    xAnimState* state = single->State;
    play_anim(ent, genre.anim_hit, 1.0f, true);
    xSndMgrPlay(genre.sound_hit, 0, NULL);
}

} // namespace

void zReactiveSceneEnter()
{
    activities_size = activities_used = 0;
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
    fire_props.damage = tweak::fire::damage;
    fire_props.knockback = tweak::fire::knockback;
    fire_props.sound_group = xSndMgrGetSoundGroup(HASH_FIRE_SGRP);
#endif

    load_genres();
    if (genres_size <= 0)
        return;

    setup_entities();
    if (activities_size <= 0)
        return;
}

void zReactiveReset()
{
    zReactiveAnimationData* act = activities;
    zReactiveAnimationData* end_act = act + activities_used;
    for (; act != end_act; act++) {
        deactivate_entity(*act->owner);
    }
    activities_used = 0;
    zScene& scene = *globals.sceneCur;
    zEntSimpleObj* it = (zEntSimpleObj*)scene.baseList[eBaseTypeStatic], *end = it + scene.baseCount[eBaseTypeStatic];
    for (; it != end; it++) {
        zEntSimpleObj& ent = *it;
        zReactiveGenre* genre = get_genre(ent);
        if (!genre)
            continue;
        setup_entity(ent, genre);
#if IN_JUL19
        set_static_model(ent);
#else
        set_static_model(ent, *genre);
#endif
    }
}

void zReactiveUpdate(F32 dt)
{
    zReactiveAnimationData* act = activities, *end_act = act + activities_used;
    while (act != end_act) {
        if (update_activity(*act, dt))
            act++;
        else
            end_act--;
    }
}

void zReactiveRender()
{
    zReactiveAnimationData* act = activities, *end_act = act + activities_used;
    for (; act != end_act; act++)
        xModelRender((*act).owner->model);
}

S32 zReactiveHitTestBound(zEntSimpleObj** hits, S32 max_hits, const xBound& bound)
{
    check_bound cb(hits, max_hits, bound);
    grid_check_bound(colls_grid, bound, bound.qcd, cb);
    grid_check_bound(colls_oso_grid, bound, bound.qcd, cb);
    return cb.hit - hits;
}

S32 zReactiveHitTestSphere(zEntSimpleObj** hits, S32 max_hits, const xSphere& sphere)
{
    xBound bound;
    xBoundFromSphere(bound, sphere);
    return zReactiveHitTestBound(hits, max_hits, bound);
}

S32 zReactiveHitTestRay(zEntSimpleObj** hits, S32 max_hits, const xRay3& ray)
{
    check_ray cb(hits, max_hits, ray);
    xBox box;
    xBoxFromRay(box, ray);
    xBound bound;
    xBoundFromBox(bound, box);
    grid_check_ray(colls_grid, bound, bound.qcd, cb);
    grid_check_ray(colls_oso_grid, bound, bound.qcd, cb);
    return cb.hit - hits;
}

bool zReactiveMoveThrough(zEntSimpleObj& ent, F32 speed)
{
    zReactiveGenre& genre = *get_genre(ent);
    if (!genre.anim_move_through)
        return false;

    xVec3 diff = ent.frame->mat.pos - ZPLAYER->frame->mat.pos;
    diff.y -= 0.5f;
    if (diff.length2() > genre.move_through_radius2)
        return false;

    if (!activate_if_possible(ent, genre))
        return false;

    zReactiveAnimationData& react = *ent.reactiveAnimationData;
    xAnimSingle* single = ent.model->Anim->Single;
    xAnimState* state = single->State;
    if ((state != genre.anim_move_through && state != genre.anim_hit) || single->Time >= state->Data->Duration) {
        play_anim(ent, genre.anim_move_through, speed, false);
        if (react.sound_idle_handle != XSNDMGR_INVALID_SND_HANDLE)
            xSndMgrStop(react.sound_idle_handle);
        xSndMgrPlay(genre.sound_move_through, xSnd_UNIQUE, NULL);
    }
    return true;
}

void zReactiveDamage(zEntSimpleObj& ent, zHitSource hs, F32 damage)
{
    switch (hs) {
    case zHS_PROJECTILE:
    case zHS_EXPLOSION:
    case zHS_LASER:
    case zHS_ENERGY:
    case zHS_FIRE:
#if !IN_JUL19
    case zHS_LASERBEAM:
#endif
        if (damage > 0.0f)
            apply_fire_damage(ent, damage);
        break;
    default:
        animate_hit(ent);
        break;
    }
}

void zReactiveAffectArea(const xSphere& sphere, F32 max_dist)
{
    zEntSimpleObj* hits[16];
    S32 hits_size = zReactiveHitTestSphere(hits, 16, sphere);
    F32 cx = sphere.center.x, cy = sphere.center.y, cz = sphere.center.z;
    F32 max_dist2 = xsqr(max_dist);
    F32 imax_dist = 1.0f / max_dist;
    for (S32 i = 0; i < hits_size; i++) {
        const xVec3& loc = *xEntGetCenter(hits[i]);
        F32 dx = cx - loc.x, dy = cy - loc.y, dz = cz - loc.z;
        F32 dist2 = xsqr(dx) + xsqr(dy) + xsqr(dz);
        if (dist2 > max_dist2)
            continue;
        F32 dist = xsqrt(dist2);
        F32 speed = 0.25f + 0.75f * (1.0f - dist * imax_dist);
        zReactiveMoveThrough(*hits[i], speed);
    }
}

void zReactiveDeactivate(zEntSimpleObj& ent, bool immediate)
{
    if (!ent.reactiveAnimationData)
        return;
    zReactiveGenre& genre = *ent.reactGenre;
    zReactiveAnimationData& react = *ent.reactiveAnimationData;
    xAnimState* state = ent.model->Anim->Single->State;
    if (immediate && state != genre.anim_burn)
        deactivate_entity(ent);
    else
        react.kill_flags |= k_ZREACTIVE_KILL_DEACTIVATED;
}

bool zReactiveSelectLOD(zEntSimpleObj& ent, F32 dist2)
{
    zReactiveGenre& genre = *get_genre(ent);

    bool was_active = ent.reactiveAnimationData != NULL;
    bool active = dist2 <= genre.lod_dist2;
    if (!was_active && !active)
        return false;

    if (!active) {
        ent.reactiveAnimationData->kill_flags |= k_ZREACTIVE_KILL_LOD;
        return true;
    }

    if (!was_active) {
        if (!activate_if_possible(ent, genre))
            return false;
    }

    zReactiveAnimationData& react = *ent.reactiveAnimationData;
    react.kill_flags &= ~(k_ZREACTIVE_KILL_LOD | k_ZREACTIVE_KILL_DEACTIVATED);
    return true;
}

S32 zReactiveCountExtraModels(zEntSimpleObj** ents, U32 size)
{
    S32 total = 0;
    zEntSimpleObj** it = ents, **end = it + size;
    for (; it != end; it++) {
        zEntSimpleObj& ent = **it;
        if (!zReactiveIsReactive(ent))
            continue;
        zReactiveGenre& genre = *get_genre(ent);
        if (genre.model_burnt)
            total++;
    }
    return total;
}

bool zReactiveNeedExtraModel(zEntSimpleObj& ent)
{
    zReactiveGenre& genre = *get_genre(ent);
    return genre.model_burnt != NULL;
}

void zReactivePreBucket(zEntSimpleObj& ent)
{
    zReactiveGenre& genre = *get_genre(ent);
#if IN_JUL19
    if (genre.model_burnt) {
#else
    if (check_flammable(genre)) {
#endif
        if (ent.model->Data == genre.model_static) {
            swap_model(ent, genre.model_burnt);
            return;
        }

        swap_model(ent, genre.model_static);
    }
}

void zReactiveAddExtraSimpleMgr(zEntSimpleObj& ent, zSimpleMgr* smgr)
{
    zReactiveGenre& genre = *get_genre(ent);

    zSimpleMgr* smgr_static, *smgr_burnt;
    if (smgr->lodAtomic[0] == genre.model_static) {
        smgr_static = smgr;
        smgr_burnt = ent.smgr;
    } else {
        smgr_static = ent.smgr;
        smgr_burnt = smgr;
    }

    U32 visible = ent.smgr->flags & 0x1;

    ent.smgr = smgr_static;
    ent.smgrExtra = smgr_burnt;
    ent.smgr->flags = (ent.smgr->flags & ~0x1) | visible;
    ent.smgrExtra->flags &= ~0x1;
    ent.smgr->model = ent.smgrExtra->model = ent.model;
    ent.smgr->mat = ent.smgrExtra->mat = (RwMatrix*)ent.model->Mat;
}
