#ifndef ZDUST_H
#define ZDUST_H

#include "types.h"

struct xVec3;

class zDustRingEmitter
{
public:
    enum { MAX_ACTIVE = 8 };

    struct config_type
    {
        F32 radius_inner;
        F32 radius_outer;
#if IN_JUL19
        F32 unk8;
        F32 unkC;
        F32 intensity;
#else
        F32 intensity;
        F32 alpha;
        F32 rate_scale;
#endif
    };

    static void scene_enter();
    static void reset_all();
    static void update_all(F32 dt);
    static void load_default_config(config_type& cfg);

    void create();
    void reset();
    void set_config(const config_type* cfg);
    bool activate();
    void deactivate();

    bool active() const
    {
        return data != NULL;
    }

    void kickup(const xVec3& center, F32 force, F32 dt);
#if !IN_JUL19
    void refresh_activity();
#endif

private:
    struct activity_data;

    static activity_data* start_activity();
    static void stop_activity(activity_data* activity);

    static activity_data* activities;
    static S32 activities_used;

    const config_type* cfg;
    activity_data* data;
};

void zDustSceneEnter();
void zDustReset();
void zDustUpdate(F32 dt);
void zDustRender();

#endif
