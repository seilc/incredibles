#ifndef ZNPCWEAPON_H
#define ZNPCWEAPON_H

#include "zBehavior.h"

struct zShrapnelAsset;

namespace zNPC
{
    struct common;
    struct projectile;

    struct ElectricitySystem
    {
        struct config
        {
            F32 width;
            F32 height;
            F32 size_width_delta_min;
            F32 size_width_delta_max;
            F32 size_height_delta_min;
            F32 size_height_delta_max;
            F32 lifetime;
            F32 emit_rate;
            F32 alpha_start_fade;
            F32 start_offset;
            F32 end_offset;
            U8 color_r;
            U8 color_g;
            U8 color_b;
            F32 glow_emit_rate;
            F32 glow_fade;
            F32 glow_lifetime;
            F32 glow_width;
            F32 glow_height;
            F32 radius;
        };

        static config default_config;

        static void setup();
        static void emit(const xVec3* start_pos, const xVec3* end_pos, F32& emit_remaining, F32 dt, U8 r, U8 g,
                         U8 b, const config* cfg, const xVec3* right);
    };

    struct Weapon : behavior_implementation<common>
    {
        bool isEnabled;
        bool isExclusive;
        bool isWeaponAttached;
        bool hasUpdated;
        S32 numWeapon;
        F32 emit_remaining;
        F32 emit_remaining_glow;
        F32 offset;
        xAnimFile* animCurrent;
        xAnimTable* table;
        bool hasBeenSeen;
        U8 glow_r;
        U8 glow_g;
        U8 glow_b;
        projectile* projectile_state;
        struct
        {
            bool isActive;
            xModelInstance* modelInstance;
            zShrapnelAsset* shrapnelAsset;
            S32 bone;
            xVec3 end;
            xVec3 start;
            xMat4x3 mat;
        } weaponInstance[2];
        bool electricity_enabled;
        F32 time;

        virtual void enable(bool enabled) { isEnabled = enabled; }

        static void initial_scene_setup();
    };
} // namespace zNPC

#endif
