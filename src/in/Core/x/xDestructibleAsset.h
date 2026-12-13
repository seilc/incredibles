#ifndef XDESTRUCTIBLEASSET_H
#define XDESTRUCTIBLEASSET_H

#include "types.h"

struct xDestructibleAssetAttachedAnimList
{
    U32 nanimations;
    U32* animationIDs;
};

struct xDestructibleAssetState
{
    U32 percent;
    U32 modelID;
    U32 shrapnelID;
    U32 shrapnelhitID;
    U32 soundgroupidleID;
    U32 soundgroupfxID;
    U32 soundgrouphitID;
    U32 soundgroupfxIDswitch;
    U32 soundgrouphitIDswitch;
    U32 rumbleIDhit;
    U32 rumbleIDswitch;
    U32 fx_flags;
    xDestructibleAssetAttachedAnimList* animlist;
};

struct xDestructibleAsset
{
    U32 id;
    U32 nstates;
    U32 hit_points;
    U32 hit_filter;
    U32 launch_flag;
    U32 behaviour;
    U32 flags;
    U32 soundgroupidleID;
    F32 respawn;
    U8 target_priority;
    xDestructibleAssetState* states;
};

// GUESSED NAME
#define xDestructibleAssetNextState(d_states, anim_list)                                          \
{                                                                                                 \
    (d_states)++;                                                                                 \
    void* tmp_ptr = (d_states);                                                                   \
    tmp_ptr = (U32*)tmp_ptr + (anim_list)->nanimations;                                           \
    (d_states) = (xDestructibleAssetState*)tmp_ptr;                                               \
}

#endif
