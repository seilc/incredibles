#ifndef ZNPCWEAPON_H
#define ZNPCWEAPON_H

#include "zBehavior.h"

struct zShrapnelAsset;
struct ptank_pool;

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

        struct Particle;

        static config default_config;
#if !IN_JUL19
        static bool need_setup;
#endif
        static S32 system_id;
#if IN_JUL19
        static S32 glow_system_id;
        static RwTexture* glow_texture;
#endif
        static RwTexture* texture;

#if !IN_JUL19
        static void setup();
#endif
        static void scene_setup();
        static void add_tweaks(const char* prefix, config* cfg);
#if IN_JUL19
        static void emit(const xVec3* start_pos, const xVec3* end_pos, F32& emit_remaining, F32 dt, const config* cfg,
                         const xVec3* right);
#else
        static void emit(const xVec3* start_pos, const xVec3* end_pos, F32& emit_remaining, F32 dt, U8 r, U8 g,
                         U8 b, const config* cfg, const xVec3* right);
#endif
        static S32 update(U8* mem, S32 count, ptank_pool& pool_, F32 dt, void*);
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
#if !IN_JUL19
        projectile* projectile_state;
#endif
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

        static xAnimFile* animExpanding;
        static xAnimFile* animContracting;

        void enable_electricity() { electricity_enabled = true; }
        void disable_electricity() { electricity_enabled = false; }

        static void initial_scene_setup();
#if IN_JUL19
        static Weapon* AddWeapon(common* owner);
#else
        static Weapon* AddWeapon(common* owner, projectile& projectile_state);
#endif

        virtual const char* getName() { return "Weapon"; }
        virtual void add_states(xAnimTable* table);
        virtual void add_transitions(xAnimTable* table);
        virtual void setup();
        virtual void exit();
        virtual void init();
        virtual void reset();
        virtual void exit_state();
        virtual void before_anim_matrices(xAnimPlay* play, xQuat* quat, xVec3* tran, S32 boneCount);
        virtual void update(F32 dt);
        virtual void render();
        virtual void render_extra();
        virtual bool exclusive() { return isExclusive; }
        virtual bool runnable(F32 dt);
        virtual void enable(bool enabled) { isEnabled = enabled; }

        void SetAnim(xAnimFile* anim);
        void Animate(F32 dt);
    };
} // namespace zNPC

#endif
