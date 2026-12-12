#ifndef ZINCREDIBALLPLAYER_H
#define ZINCREDIBALLPLAYER_H

#include "zPlayer.h"
#include "zBehavior.h"
#include "zIncrediBallCam.h"
#include "xModelBlur.h"
#include "xSnd.h"

struct zParEmitter;
struct zSurfAssetIN;
struct zFootstepsData;

namespace zHud
{
    class TextureFlasher;
}

namespace zIncrediBall
{
    enum strength
    {
        STRONG,
        NORMAL,
        WEAK
    };

    void ball_shift(xAnimPlay* play, xQuat* quat, xVec3* tran, S32 boneCount);

    class player : public zPlayer
    {
    public:
        class StepFX
        {
            friend class player;

            struct zFootstepDetect
            {
                xVec3 last_emit_position;
            };

            struct zParticleSystemProperties
            {
                F32 time;
                xVec3 pos;
                zParEmitter* emitter;
            };

            class zDecalEmitterList;

            zSurfAssetIN* currentSurface;
            zSurfAssetIN* lastSurface;
            F32 lastSurfaceTime;
            zFootstepDetect footsteps[1];
            zDecalEmitterList* decals;
            zParticleSystemProperties particleProperties;

        public:
            struct zDecalEmitterWithID;

            void Init_StepFX();
            void Update_StepFXLeaveCurrentSurface();
            zSurfAssetIN* Update_StepFXGetNewSurface(player* incrediball);
            void Update_StepFXUpdateLastSurface(F32 dt);
            void Update_StepFXSurfaces(F32 dt, player* incrediball);
            void Update_StepFX(F32 dt, player* incrediball);
            bool Update_StepFXDetect(F32 dt, zFootstepDetect& footstep, const xVec3& pos, player* incrediball);
            void Update_StepFXEmit(F32 dt, const xVec3& pos, const xPlane& plane, xSndGroupHandle sound,
                                   zParEmitter* emitter, zDecalEmitterWithID* decal, player* incrediball);
        };

        xModelBlur::config_data blur_config;
        xModelBlur blur;
        F32 blur_lifetime;
        F32 blur_alpha;
        behavior_manager manager;
        xVec3 velocity;
        xVec3 desired_direction;
        camera cam;
        F32 float_health;
        F32 difference_angle;
        F32 speed;
#if !IN_JUL19
        F32 damage_timer;
#endif
        xModelInstance* da_ball_model;
        bool on_floor;
#if !IN_JUL19
        strength last_strength_level;
#endif
        StepFX stepfx;

        virtual void Init(xEntAsset* asset);
        virtual void SceneSetup();
        virtual void BoundUpdate(xVec3* pos);
        virtual void Update(F32 dt);
        virtual void Render();
        virtual void HandleEvent(xBase* from, U32 thisEvent, const F32* toParam, xBase* toParamWidget,
                                 U32 toParamWidgetID);
        virtual void Reset();
#if !IN_JUL19
        virtual bool IsDead() const;
        virtual void Exit();
#endif
        virtual bool Damage(const zCombatDamageInfo& damageInfo);
#if !IN_JUL19
        virtual bool CanTakeDamage() const;
        virtual void GiveHealth(S32 hitpoints, bool);
        virtual bool NeedsHealth() const
        {
            return GetCombat() && GetCombat()->currentHitPoints < GetCombat()->maximumHitPoints;
        }
#endif
        virtual bool CollisionResponse(const xVec3& current_dir, const SphereCollisionResults& scene_collide,
                                       xVec3& response_dpos);
        virtual void RegisterCollision(const SphereCollisionResults& scene_collide);
        virtual void add_states(xAnimTable* table);
        virtual void add_transitions(xAnimTable* table);

        strength get_strength_level();
        void init_combat();
        F32 get_health_percent() const;
        void update_cheat_mode(F32 dt);
        void kill();

        template <class T>
        void add_behavior(behavior_implementation<T>* new_behavior, S8 priority)
        {
            manager.add_behavior(new_behavior, this, priority);
        }

        behavior* get_current_behavior() { return manager.get_current_behavior(); }
#if !IN_JUL19
        strength get_last_strength_level() { return last_strength_level; }
#endif
        const F32& get_speed() const { return speed; }
        const F32& get_difference_angle() const { return difference_angle; }
        const xVec3& get_velocity() const { return velocity; }
        const xVec3& get_desired_direction() const { return desired_direction; }
        const F32& get_health() const { return float_health; }
        camera& get_camera() { return cam; }
        void set_difference_angle(const F32& angle) { difference_angle = angle; }
        void set_velocity(const xVec3& new_velocity) { velocity = new_velocity; }
        void set_desired_direction(const xVec3& new_direction) { desired_direction = new_direction; }
    };

    class incrediball_behavior : public behavior_implementation<player>
    {
    public:
        static void anchoose_strength(xAnimPlay* play, xAnimState* state, void* object)
        {
            if (((player*)object)->get_current_behavior()) {
                ((incrediball_behavior*)((player*)object)->get_current_behavior())->choose_strength(play, state);
            }
        }

        virtual const char* getName() { return "incrediball_behavior"; }
        virtual void set_state(const char* new_state, F32 blend, xModelInstance* model);
        virtual void set_state(const char* new_state, F32 blend, F32 dest_time, xModelInstance* model);

        void choose_strength(xAnimPlay* play, xAnimState* state);
    };

    class idle : public incrediball_behavior
    {
    public:
        F32 time;

        static void anchoose_strength(xAnimPlay* play, xAnimState* state, void* object)
        {
            if (((player*)object)->get_current_behavior()) {
                ((idle*)((player*)object)->get_current_behavior())->choose_strength(play, state);
            }
        }

#if !IN_JUL19
        BEHAVIOR_ANIM_CALLBACK(idle, player, strength_change)
#endif

        virtual const char* getName() { return "idle"; }
        virtual void add_states(xAnimTable* table);
        virtual void add_transitions(xAnimTable* table);
        virtual void update(F32 dt);
        virtual bool runnable(F32 dt);
        virtual void enter_state(const behavior_implementation<player>* prev_behavior);

#if !IN_JUL19
        U32 strength_change(xAnimTransition* tran, xAnimSingle* anim);
#endif
    };

    class movement : public incrediball_behavior
    {
    public:
        F32 dash_lean;
        F32 violet_lean;
        F32 frozen_lean_time;

        static void anchoose_strength(xAnimPlay* play, xAnimState* state, void* object)
        {
            if (((player*)object)->get_current_behavior()) {
                ((movement*)((player*)object)->get_current_behavior())->choose_strength(play, state);
            }
        }

        BEHAVIOR_ANIM_CALLBACK(movement, player, running)
#if !IN_JUL19
        BEHAVIOR_ANIM_CALLBACK(movement, player, strength_change)
#endif
        BEHAVIOR_ANIM_CALLBACK(movement, player, change_anim)
        BEHAVIOR_ANIM_CALLBACK(movement, player, walking)

        virtual const char* getName() { return "movement"; }
        virtual void add_states(xAnimTable* table);
        virtual void add_transitions(xAnimTable* table);
        virtual void update(F32 dt);
        virtual bool runnable(F32 dt);
        virtual void enter_state(const behavior_implementation<player>* prev_behavior);

        U32 running(xAnimTransition* tran, xAnimSingle* anim);
        U32 walking(xAnimTransition* tran, xAnimSingle* anim);
        U32 change_anim(xAnimTransition* tran, xAnimSingle* anim);
#if !IN_JUL19
        U32 strength_change(xAnimTransition* tran, xAnimSingle* anim);
#endif
        F32 get_desired_lean();
    };

    class catch_air : public incrediball_behavior
    {
    public:
        F32 time;
        F32 bounce_blend_v;
        F32 velocity_blend_v;
        F32 velocity;
        F32 blend;
        F32 acceleration;
        F32 y_speed;

        static void anchoose_strength(xAnimPlay* play, xAnimState* state, void* object)
        {
            if (((player*)object)->get_current_behavior()) {
                ((catch_air*)((player*)object)->get_current_behavior())->choose_strength(play, state);
            }
        }

        BEHAVIOR_ANIM_CALLBACK(catch_air, player, fall)

        virtual const char* getName() { return "catch_air"; }
        virtual void add_states(xAnimTable* table);
        virtual void add_transitions(xAnimTable* table);
        virtual void update(F32 dt);
        virtual void setup();
        virtual bool runnable(F32 dt);
        virtual void enter_state(const behavior_implementation<player>* prev_behavior);

        U32 fall(xAnimTransition* tran, xAnimSingle* anim);
    };

    class input : public incrediball_behavior
    {
    public:
        virtual const char* getName() { return "input"; }
        virtual void update(F32 dt);
        virtual bool exclusive() { return false; }
        virtual bool runnable(F32 dt) { return true; }

        void set_new_orientation(F32 dt);
        void set_rotation_delta(xVec3 velocity, F32 dt);
        void calculate_velocity(const xVec3& desired_direction, xVec3& velocity, F32 mag, F32 dt);
        xVec3 get_control(F32& mag, F32 dt);
    };

    class hit : public incrediball_behavior
    {
    public:
        enum
        {
            LIGHT,
            MEDIUM
        } hit_type;
        bool last_runnable;
        F32 time;
        xVec3 hit_direction;
        xVec3 old_velocity;

        static void anchoose_strength(xAnimPlay* play, xAnimState* state, void* object)
        {
            if (((player*)object)->get_current_behavior()) {
                ((hit*)((player*)object)->get_current_behavior())->choose_strength(play, state);
            }
        }

        BEHAVIOR_ANIM_CALLBACK(hit, player, time_done)

        virtual const char* getName() { return "hit"; }
        virtual bool system_event(xBase* from, xBase* to, U32 to_event, const F32* to_param,
                                  xBase* to_param_widget, U32 to_param_widget_id);
        virtual bool damage(zCombatDamageInfo& damageInfo);
        virtual void add_states(xAnimTable* table);
        virtual void add_transitions(xAnimTable* table);
        virtual void update(F32 dt);
        virtual void setup();
        virtual void reset();
        virtual bool runnable(F32 dt);
        virtual void enter_state(const behavior_implementation<player>* prev_behavior);

        U32 time_done(xAnimTransition* tran, xAnimSingle* anim);
    };

    class brake : public incrediball_behavior
    {
    public:
        F32 last_speed;
        F32 brake_time;
        xVec3 last_velocity;

        static void anchoose_strength(xAnimPlay* play, xAnimState* state, void* object)
        {
            if (((player*)object)->get_current_behavior()) {
                ((brake*)((player*)object)->get_current_behavior())->choose_strength(play, state);
            }
        }

        virtual const char* getName() { return "brake"; }
        virtual void add_states(xAnimTable* table);
        virtual void setup();
        virtual void reset();
        virtual bool runnable(F32 dt);
        virtual void enter_state(const behavior_implementation<player>* prev_behavior);
    };

    class ball : public incrediball_behavior
    {
    public:
        xModelInstance* model;
        bool blinking;
        F32 blink_time;
#if !IN_JUL19
        U32 roll_soundgroup_id;
        iSndHandle roll_sound;
#endif
        xMat3x3 effect_mat;

        virtual const char* getName() { return "ball"; }
        virtual void update(F32 dt);
        virtual void setup();
#if !IN_JUL19
        virtual void exit();
#endif
        virtual void init();
        virtual void reset();
        virtual void render();
        virtual bool exclusive() { return false; }
        virtual bool runnable(F32 dt) { return true; }

        void update_blink(F32 dt);
    };

    class physics : public incrediball_behavior
    {
    public:
        F32 BALL_MASS;
        F32 DAMAGE_FORCE_UP;
        F32 DAMAGE_FORCE_FORWARD;
        bool on_floor;
        xVec3 old_velocity;
#if !IN_JUL19
        xSndGroupHandle bounce_soundgroup;
#endif

        virtual const char* getName() { return "physics"; }
        virtual void update(F32 dt);
        virtual void setup();
        virtual bool exclusive() { return false; }
        virtual bool runnable(F32 dt) { return true; }
        virtual bool collision_response(const xVec3& current_dir, const SphereCollisionResults& scene_collide,
                                        xVec3& response_dpos, bool collide_on);
        virtual void register_collision(const SphereCollisionResults& scene_collide);

        bool npc_launch(xVec3& velocity) const;
    };

    class damage_death : public incrediball_behavior
    {
    public:
        virtual void enter_state(const behavior* prev_behavior);
        virtual void add_states(xAnimTable* table);
        virtual bool runnable(F32 dt);
    };

    class sink_death : public incrediball_behavior
    {
    public:
        bool sinking;
#if !IN_JUL19
        S32 death_splash;
#endif

        virtual void enter_state(const behavior* prev_behavior);
        virtual void add_states(xAnimTable* table);
        virtual void setup();
        virtual void reset();
        virtual bool runnable(F32 dt);
        virtual bool collision_response(const xVec3& current_dir, const SphereCollisionResults& scene_collide,
                                        xVec3& response_dpos, bool collide_on);
    };

    class incredimeter_hud : public incrediball_behavior
    {
    public:
        static bool should_flash_static(void* context, zHud::TextureFlasher* pFlasher);

        virtual const char* getName() { return "incredimeter"; }
        virtual void update(F32 dt);
        virtual void setup();
        virtual bool exclusive() { return false; }
        virtual bool runnable(F32 dt) { return true; }

#if IN_JUL19
        bool should_flash();
#else
        bool should_flash(zHud::TextureFlasher* pFlasher);
#endif
    };

    class incrediball : public player
    {
    public:
        idle idle_state;
        movement movement_state;
        brake brake_state;
        catch_air catch_air_state;
        hit hit_state;
        input input_state;
        ball ball_state;
        physics physics_state;
        incredimeter_hud incredimeter_state;
        damage_death damage_death_state;
        sink_death sink_death_state;

        incrediball();

        static void render_inards_callback(void* context);

        virtual void Update(F32 dt);
        virtual void RenderEffects();

        void render_inards();
    };
} // namespace zIncrediBall

#endif
