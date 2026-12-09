#ifndef ZSHRAPNELEMITTER_H
#define ZSHRAPNELEMITTER_H

#include "xColor.h"
#include "xMath3.h"

struct zFrag;
struct zFragAsset;

class zShrapnelEmitterSphere
{
public:
    struct config_type
    {
        S32 spawn_min;
        S32 spawn_max;
        F32 radius_min;
        F32 radius_max;
        F32 pitch_min;
        F32 pitch_max;
        F32 vel_min;
        F32 vel_max;
        F32 scale_min;
        F32 scale_max;
        F32 rot_vel_min;
        F32 rot_vel_max;
        F32 intensity_min;
        F32 intensity_max;
        xFColor color;
        F32 lifetime;
        F32 gravity;
        F32 bounce;
        F32 friction;
        S32 max_bounces;
        S32 proj_flags;
        U32 child;
        const U32* models;
        S32 models_size;
    };

    struct activity_data;

    void create();
    void reset();
    void activate(const config_type& cfg);
    void set_config(const config_type& cfg);
    void spawn(const xMat4x3& mat, S32 amount);
    void update(F32);
    bool active() const { return act != NULL; }

    activity_data* act;

    activity_data* alloc_activity();
    void init_projectile(zFrag* frag);
    static void cb_init_projectile(zFrag* frag, zFragAsset* asset);
    static void cb_destroy_projectile(zFrag* frag);
};

void zShrapnelEmitterSceneEnter();
void zShrapnelEmitterSceneExit();
void zShrapnelEmitterReset();
void zShrapnelEmitterUpdate(F32 dt);
void zShrapnelEmitterRender();

#endif
