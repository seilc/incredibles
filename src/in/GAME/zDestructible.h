#ifndef ZDESTRUCTIBLE_H
#define ZDESTRUCTIBLE_H

#include "zShrapnelAsset.h"
#include "xDestructibleAsset.h"
#include "xSnd.h"

struct xBase;
struct xEnt;
struct xScene;

namespace xRumble {
struct sphericalEmitter;
}

struct zDestructibleStateAttachedAnimList
{
    U32 nanimations;
    void** animData;
};

struct zDestructibleState
{
    xModelInstance* model;
    zShrapnelAsset* shrapnel;
    zShrapnelAsset* shrapnelhit;
    U32 percent;
    xSndGroupHandle sg_handle_idle;
    xSndGroupHandle sg_handle_hit;
    xSndGroupHandle sg_handle_hit_switch;
    iSndHandle sh_handle_idle;
    iSndHandle sh_handle_hit;
    iSndHandle sh_handle_hit_switch;
    U32 sg_fx_id;
    U32 sg_fx_id_switch;
    xRumble::sphericalEmitter* rumbleHit;
    xRumble::sphericalEmitter* rumbleSwitch;
    zDestructibleStateAttachedAnimList* animList;
};

struct zDestructible
{
    xDestructibleAsset* asset;
    U32 id;
    U32 cur_hit_pts;
    U32 curstateidx;
    U32 nstates;
    U32 hit_pts;
    U32 hit_filter;
    U32 launch_flag;
    U32 behaviour;
    U32 base_modelID;
    xSndGroupHandle sg_handle_idle;
#if !IN_JUL19
    iSndHandle sh_handle_idle;
#endif
    xModelInstance* base_model;
    xModelInstance* base_collision;
    zDestructibleState* dstates;
    F32 hit_to_destroy_timer;
    F32 timer;
    F32 respawn_time;
    void(*destroy_notify)(zDestructible*, void*);
    void* notify_context;
    xEnt* root_ent;
    U32 flags;
    bool has_animation;
    bool active;
};

void zDestructibleAsset_Reset(zDestructible*& dest, xEnt* ent);
void zDestructibleAsset_ReReset(zDestructible*& dest, xEnt*);
void zDestructibleAsset_Init(U32 assetID, zDestructible*& dest, xEnt* ent, U32);
void zDestructibleAsset_CopyLODDistances(xEnt* ent, zDestructible* destructible);
void zDestructibleAsset_EventCB(xBase* from, xBase* root_base, zDestructible* to, U32 toEvent, const F32* toParam,
                                xBase*, U32);
void zDestructibleAsset_Update(xEnt* ent, zDestructible* dest, xScene* sc, F32 dt);
zDestructible* zDestructibleGetFromEntity(xEnt* ent);

#endif
