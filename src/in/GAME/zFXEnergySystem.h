#ifndef ZFXENERGYSYSTEM_H
#define ZFXENERGYSYSTEM_H

#include "xDebug.h"
#include "xMath3.h"

struct ptank_pool;

class energy_system
{
public:
    struct config
    {
        U8 master_color_r;
        U8 master_color_g;
        U8 master_color_b;
        U8 color_r;
        U8 color_g;
        U8 color_b;
        F32 glow;
        F32 min_normal_offset;
        F32 max_normal_offset;
        F32 master_size_grow;
        F32 start_distance_min;
        F32 start_distance_max;
        F32 min_distance;
        F32 alpha_delta;
        F32 master_lifetime;
        F32 master_flash_size;
        F32 master_flash_speed;

        struct
        {
            F32 max_size;
            F32 min_size;
            F32 approach_speed;
            F32 speed_slow;
            F32 min_speed;
            F32 point_emit_rate;
            F32 rotation_multiplier_min;
            F32 rotation_multiplier_max;
            F32 min_length_divide;
            F32 min_rotation_mag;
            F32 rot_slow;
        } points;

        struct
        {
            F32 streak_length;
            F32 streak_width;
            F32 streak_emit_rate;
            F32 streak_speed;
            F32 speed_delta;
        } streaks;
    };

    struct particle
    {
        xVec3 position;
        F32 size;
        F32 speed;
        union
        {
            F32 rot_multiplier;
            F32 master_lifetime;
        };
        F32 a;
        energy_system* system;
    };

    static void scene_setup();
#if IN_JUL19
    void setup(xTWEAKABLE config* new_config);
#else
    void setup(xTWEAKABLE config* new_config, bool additive);
#endif
    void add_tweaks(const char* prefix);
    static void add_tweaks(const char* prefix, xTWEAKABLE config* energy);
    void emit(const xVec3& pos, const xMat3x3& mat, F32 dt, xVec3* new_target);
    void emit_points(const xMat3x3& mat, F32 dt);
    void emit_streaks(const xMat3x3& mat, F32 dt);
    static S32 point_update(U8* mem, S32 count, ptank_pool& pool_, F32 dt, void*);
    static S32 streak_update(U8* mem, S32 count, ptank_pool& pool_, F32 dt, void*);
    void start();
    void end();
    void hide();
    void set_master_size(F32 new_master_size) { master_size = new_master_size; }
    void set_master_alpha(F32 new_master_alpha) { master_alpha = new_master_alpha; }
    void set_config(config* new_config) { use_config = new_config; }

private:
    xTWEAKABLE config* use_config;
    bool enabled;
    bool kill;
    F32 emit_remaining_points;
    F32 emit_remaining_streaks;
    F32 master_alpha;
    F32 master_size;
    xVec3 target;
    xVec3 position;
    xVec3 normal;

    static S32 point_system_id;
    static S32 streak_system_id;
    static bool need_setup;
};

#endif
