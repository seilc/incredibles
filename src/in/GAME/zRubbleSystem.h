#ifndef ZRUBBLESYSTEM_H
#define ZRUBBLESYSTEM_H

#include "xBallPhysics.h"
#include "xDecal.h"
#include "xEnt.h"
#include "xModelBlur.h"
#include "xShadowSimple.h"
#include "xSnd.h"
#include "containers.h"
#include "zHitParameters.h"
#include "zLightWeight.h"
#include "zShrapnelEmitter.h"
#include "zSmashRing.h"

struct xLightKit;

#define MAX_RUBBLE_BOMBS 8 // GUESSED NAME
#if IN_JUL19
#define MAX_RUBBLE_CHUNKS 256 // GUESSED NAME
#else
#define MAX_RUBBLE_CHUNKS 128 // GUESSED NAME
#endif

namespace z
{
    class rubble_system;

#if !IN_JUL19
    struct rubble_dust_config
    {
        S32 spawn_min;
        S32 spawn_max;
        F32 vel_min;
        F32 vel_max;
        F32 radius;
        F32 alpha;
        F32 life_min;
        F32 life_max;
        F32 size_min;
        F32 size_max;
        F32 time_span;
    };
#endif

    struct rubble_chunk_config
    {
        U32 model;
        F32 scale;
        F32 radius;
#if !IN_JUL19
        U32 throwFlags;
        xVec3 prefer_offset;
        xVec3 prefer_up;
        rubble_dust_config dust;
#endif
        xBallPhysicsProperties physics;
    };

    struct rubble_system_config
    {
#if !IN_JUL19
        typedef bool (*allow_spawn_callback)(const xVec3&); // GUESSED NAME
#endif

        U32 bomb_model_id;
        F32 bomb_scale;
        const rubble_chunk_config* chunk_types;
        S32 chunk_type_count;
#if !IN_JUL19
        S32 emit_min;
        S32 emit_max;
        F32 yaw_variance;
        F32 pitch_min;
        F32 pitch_max;
        F32 radius_min;
        F32 radius_max;
        F32 vel_min;
        F32 vel_max;
        F32 rot_vel_min;
        F32 rot_vel_max;
        F32 gravity; // GUESSED NAME
#endif
        xEnt* owner;
        F32 ymin;
#if !IN_JUL19
        bool collide_dynamic; // GUESSED NAME

        // GUESSED NAMES
        struct
        {
            U32 smash;
            U32 burn;
            U32 bounce;
        } sound;

        struct
        {
            S32 max_active;
            F32 ground_y;
            F32 spawn_delay;
            F32 probability;
            F32 health_ratio;

            struct
            {
                F32 threshold;
                F32 spawn_delay;
                F32 probability;
                F32 health_ratio;
            } er;

            const U32* health_types;
            S32 health_types_size;
            const U32* power_types;
            S32 power_types_size;
            allow_spawn_callback allow_spawn;
        } pickup;
#endif
    };

    class rubble_bomb
    {
    public:
        enum motion_state_enum
        {
            MOTION_NONE,
            MOTION_BIND,
            MOTION_PARABOLA,
            MAX_MOTION
        };

#if !IN_JUL19
        struct config_type
        {
            F32 explode_radius;
            F32 explode_time;
            S32 damage;

            struct
            {
                // GUESSED NAMES
                U32 explode;
                U32 ground_explode;
                U32 loop;
            } sound; // GUESSED NAME

            // GUESSED NAMES
            struct
            {
                F32 time;
                F32 mag;
                F32 cycle;
                F32 rot_mag;
                F32 radius;
                bool player;
                bool y;
            } shake;

            rubble_dust_config dust;
        };

        typedef void (*explode_notify_callback)(rubble_bomb&, F32, void*); // GUESSED NAME
#endif

        xMat4x3 mat;
        xMat4x3 prev_mat;
#if !IN_JUL19
        xMat4x3 shadow_mat;
#endif
        F32 scale;
        S32 flags;
        motion_state_enum motion_state;
        xModelInstance* model;
        F32 prev_dt;

        struct
        {
            union
            {
                struct
                {
                    S32 bone;
                    xVec3 offset;
                } bind;

                struct
                {
                    F32 age;
                    xMat4x3 start_mat;
                    xVec3 start_vel;
                    xVec3 rot_axis;
                    F32 rot_vel;
                } parabola;
            };
        } motion;

#if IN_JUL19
        S32 _track_bone;
#endif
        xVec3 track_offset;
        xModelBlur blur;
#if !IN_JUL19
        config_type cfg;
        const zSmashRingEmitter::config_type* smash_ring_cfg;
        const xDecal::emit_context* explode_decal;
        F32 ground_y;
        F32 smash_ring_yoffset;
        F32 splode_time;
        iSndHandle loop_sound; // GUESSED NAME
        zSmashRingEmitter smash_ring;
        xShadowSimpleCache shadow_cache;
        explode_notify_callback explode_notify;
        void* explode_notify_context;
        rubble_system* rubsys;

        static void set_default_config(config_type& cfg);
#endif

#if IN_JUL19
        void setup(U32 model_id, F32 scale);
#else
        void setup(rubble_system* rubsys, U32 model_id, F32 scale);
#endif
        void post_reset(xLightKit* kit);
        void reset();
#if IN_JUL19
        void activate();
#else
        void activate(const config_type* cfg, const zSmashRingEmitter::config_type* smash_ring_cfg,
                      const xDecal::emit_context* explode_decal, explode_notify_callback explode_notify,
                      void* explode_notify_context);
        void set_smash_ring_config(const zSmashRingEmitter::config_type* cfg)
        {
            smash_ring_cfg = cfg;
        }
#endif

        void deactivate();
#if IN_JUL19
        void update(rubble_system* rubsys, F32 dt);
#else
        void update(F32 dt);
#endif
        void render();
        void track_bone(S32 bone, const xVec3& offset);
#if IN_JUL19
        void show() { flags |= 0x1; }
#else
        void show();
#endif
        void damage_enable(bool knockback_from_boss);
#if IN_JUL19
        void damage_disable();
#endif
        void blur_begin();
        void blur_end();
        void launch(const xVec3& vel, const xVec3& rot_axis, F32 rot_vel);
        void launch_at(const xVec3& target, F32 xzvel);
#if IN_JUL19
        void launch_at_player(F32 xzvel);
        void explode(rubble_system* rubsys);
#else
        void explode(F32 ground_y);
#endif
        void update_motion_bind(xEnt* owner, F32 dt);
#if IN_JUL19
        void update_motion_parabola(rubble_system* rubsys, F32 dt);
        void spawn_chunks(rubble_system* rubsys);
#else
        void update_motion_parabola(F32 dt);
        void spawn_chunks();
        void refresh_shadow();
        void render_shadow();
#endif
        xModelInstance* get_model() { return model; }
        const xMat4x3& get_matrix() const { return mat; }
    };

    class rubble_chunk
    {
    public:
        class ball_physics : public xBallPhysics
        {
        public:
            ball_physics() {}

            bool collided(const xSweptSphere& sws);
        };

#if !IN_JUL19
        xMat4x3 mat;
#endif
        xEnt ent;
        const rubble_chunk_config* cfg;
        ball_physics* physics;
        S32 flags;
#if !IN_JUL19
        F32 bounce_time; // GUESSED NAME
#endif
        xVec3 settle_loc;
        F32 settle_time;
#if !IN_JUL19
        S32 spawn_index;
        rubble_system* rubsys;
#endif

        static rubble_chunk* get_chunk(xBase* b)
        {
            return (rubble_chunk*)((U8*)b - offsetof(rubble_chunk, ent));
        }

        static void bound_update_callback(xEnt* ent, xVec3* pos);
#if IN_JUL19
        static U32 throw_destroy_callback(xEnt* ent, void* context);
#else
        static U32 throw_destroy_callback(xEnt* ent, void* context, bool impact);
#endif
        static void event_handler_callback(xBase* from, xBase* to, U32 event, const F32* param, xBase* param_widget,
                                           U32 param_widget_id);

        void setup(rubble_system* rubsys);
        void reset();
#if IN_JUL19
        void update(rubble_system* rubsys, F32 dt);
#else
        void update(F32 dt);
#endif
        void render();
#if !IN_JUL19
        void post_render();
#endif
        void activate(xLightKit* kit, const rubble_chunk_config& cfg, xEntAsset& asset);
        void deactivate();
        void launch(const xVec3& loc, const xVec3& vel, const xVec3& rot_axis, F32 rot_vel);
#if IN_JUL19
        void remove(rubble_system* rubsys);
        void smash();
#else
        void remove();
        void vanish();
        void hitby(const xBase* from);
        void smash(bool reward);
        void motivate();
        F32 time_to_target() const;
        void motivate_above();
        bool check_surface_damage();
#endif

#if IN_JUL19
        bool locked() const { return flags & 0x1; }
#else
        bool throw_locked() const { return flags & 0x1; }
        F32 get_radius() const { return cfg->radius; }
        const xEnt& get_entity() const { return ent; }
        rubble_system* get_rubble_sys() { return rubsys; }
#endif
        const xVec3& get_center() const { return *xEntGetCenter(&ent); }
        bool moving() const { return physics->live; }
        bool deaths_door() const { return flags & 0x2; }
    };

    class rubble_system : public lightweight_system_base
    {
    public:
        // GUESSED NAMES
        typedef pool_list<rubble_bomb> bomb_list;
        typedef pool_list<rubble_chunk> chunk_list;

#if !IN_JUL19
        rubble_system_config config;
#endif
        bomb_list rubble_bombs;
        chunk_list rubble_chunks;
        xEntAsset* rubble_chunk_assets;
#if IN_JUL19
        rubble_system_config config;
#endif
        bool need_post_reset;
#if !IN_JUL19
        zShrapnelEmitterSphere bomb_shrap_emitter;
        zShrapnelEmitterSphere chunk_shrap_emitter;
        const zShrapnelEmitterSphere::config_type* bomb_shrap_cfg;
        const zShrapnelEmitterSphere::config_type* chunk_shrap_cfg;
        S32 spawn_index;
        F32 pickup_time;
        // GUESSED NAMES
        xSndGroupHandle smash_sound;
        xSndGroupHandle burn_sound;
        xSndGroupHandle bounce_sound;
        bool visible;

        static void set_default_dust_config(rubble_dust_config& dust);
#endif

#if IN_JUL19
        void setup(const rubble_system_config& config);
#else
        void setup(const rubble_system_config& config, const zShrapnelEmitterSphere::config_type* bomb_shrap_cfg,
                   const zShrapnelEmitterSphere::config_type* chunk_shrap_cfg);
        void set_config(const rubble_system_config& config);
#endif
        void post_reset();
#if !IN_JUL19
        void hurt_player(S32 damage, F32 knockback, F32 dx, F32 dz);
        bool damage_all(const xSphere& sphere, S32 damage, F32 knockback, F32 dx, F32 dz, zHitSource source);
        bool damage_all(const xSphere& sphere, S32 damage, F32 knockback, const xVec3& from, zHitSource source);
        void damage_scene(const xSphere& sphere, S32 damage, zHitSource source);
        bool collide_with(const xEnt& ent);
        void spawn_chunks(const xVec3& center);
#endif
        chunk_list::node_type* find_stale_chunk() const;
        void spawn_rubble_chunk(const xVec3& loc, const xVec3& vel, const xVec3& rot_axis, F32 rot_vel);
#if !IN_JUL19
        void count_pickups(S32& health_pickups, S32& power_pickups) const;
        void try_spawn_pickup(const xVec3& center, F32 radius);
        bool isachunk(const xEnt& ent) const
        {
            const chunk_list::node_type* buffer = rubble_chunks.get_buffer();
            const chunk_list::node_type* end = buffer + rubble_chunks.max_size();
            return (const void*)&ent >= buffer && (const void*)&ent < end;
        }
        void set_visible(bool visible) { this->visible = visible; }
#endif

        virtual void scene_setup();
        virtual void reset();
        virtual void update(F32 dt);
        virtual void render() const;
        virtual void post_render_2d() const {}
#if IN_JUL19
        virtual void post_render_3d() const {}
#else
        virtual void post_render_3d() const;
#endif
        virtual void exit() {}
        virtual xLightKit* get_light_kit();
#if IN_JUL19
        virtual void damage(const xVec3& loc, S32 flags);
        virtual bool collide_with(const xEnt& ent);
#endif
    };
} // namespace z

#endif
