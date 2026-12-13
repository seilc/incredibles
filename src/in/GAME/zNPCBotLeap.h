#ifndef ZNPCBOTLEAP_H
#define ZNPCBOTLEAP_H

#include "xMath3.h"
#include "zNPCLobber.h"
#include "zNPCMelee.h"
#include "zNPCRobotBehavior.h"
#include "zNPCSmoke.h"
#include "zRocket.h"

struct ptank_pool;

namespace zNPC
{
    class light_dust
    {
    public:
        struct config
        {
            F32 min_life;
            F32 max_life;
            F32 min_size;
            F32 max_size;
            F32 velocity_min;
            F32 velocity_max;
            F32 emit_rate;
            F32 slow;
            F32 fade_start;
            F32 gravity;
            U8 r;
            U8 g;
            U8 b;
#if !IN_JUL19
            U8 cinematic_only;
#endif
            F32 system_emit_time;
            F32 glow;
            F32 min_rot;
            F32 max_rot;
            F32 size_delta;
            xVec3 start_velocity;
        };

        struct particle
        {
            xVec3 pos;
            F32 size;
            xVec3 vel;
            F32 life;
            F32 rot;
            F32 rot_delta;
            S32 texture_index;
            config* cfg;
        };

        static void setup();
        static void scene_setup();
        static void emit(const xVec3& position, const xVec3& normal, F32& emit_remaining, const xVec3& velocity, F32 dt,
                         config* cfg);
        static S32 update(U8* mem, S32 count, ptank_pool& pool_, F32 dt, void*);

        static config default_config;
        static S32 system_id;
        static bool need_setup;
    };

    struct movepoint_jump : bot_jump
    {
        xMovePoint* current;
        F32 too_close_radius;
        explode& explode_state;
        F32 time;
        F32 exhaust_time;
        xVec3 exhaust_point;
        S32 exhaust_bone;
        F32 exhaust_offset;
        F32 exhaust_smoke_offset;
        F32 jet_emit_remaining;
        F32 smoke_emit_remaining;
        F32 start_height;
        F32 landing_thrust_height;
        bool force_jump;
        xVec3 dpos;
        z::JetParticleSystem::config jet_config;
        z::smoke_trail::smoke_config smoke_config;

        movepoint_jump(explode& e) : explode_state(e) {}

        virtual bool system_event(xBase* from, xBase* to, U32 toEvent, const F32* toParam,
                                  xBase* toParamWidget, U32 toParamWidgetID);
        virtual void exit_state();
        virtual void update(F32 dt);
        virtual void setup();
        virtual void reset();
        virtual bool runnable(F32 dt);
        virtual void enter_state(const behavior_implementation<common>* prev_behavior);

        xMovePoint* get_movepoint() { return current; }
    };

    struct door_close : behavior_implementation<common>
    {
        virtual const char* getName() { return "door_close"; }
        virtual void add_states(xAnimTable* table);
        virtual bool runnable(F32 dt);
        virtual void enter_state(const behavior_implementation<common>* prev_behavior);
    };

    struct bot_idle : behavior_implementation<common>
    {
        virtual void add_states(xAnimTable* table);
        virtual bool runnable(F32 dt) { return true; }
        virtual void enter_state(const behavior_implementation<common>* prev_behavior);
    };

    struct icbm_missile : behavior_implementation<common>
    {
        F32 timer;
        F32 lifetime;
        xVec3 target;
        xVec3 impact_pos;
        F32 damage_radius;
        S32 damage;
        F32 away_knockback;
        F32 up_knockback;
        xVec3 pos_blend_v;
        F32 pos_blend_speed;
        zShrapnelAsset* shrapnel;
        xModelInstance* model;
        F32 missile_speed;
        F32 smoke_emit;
        F32 target_circle_radius;
        F32 target_rotation;
        S32 num_target_lasers;
        F32 thickness;
        F32 jet_emit;
        F32 jet_offset;
        F32 smoke_offset;
        z::JetParticleSystem::config jet_config;
        xColor color;
        RwRaster* laser_raster;

        virtual const char* getName() { return "icbm_missile"; }
        virtual bool system_event(xBase* from, xBase* to, U32 toEvent, const F32* toParam,
                                  xBase* toParamWidget, U32 toParamWidgetID);
        virtual void update(F32 dt);
        virtual void setup();
        virtual void reset();
        virtual void render();
        virtual void render_extra();
        virtual bool exclusive() { return false; }
        virtual bool runnable(F32 dt) { return timer > 0.0f; }
        virtual void launch(const xVec3& initial_pos);
    };

#define MAX_GUNS 2 // GUESSED NAME

    struct icbm_attack : firing_attack_generic<move>
    {
        F32 light_dust_emit_time;
        F32 light_dust_delay_time;
        F32 emit_dust_time;
        F32 dust_wait_time;
        F32 dust_emit_remaining;
        F32* fire_timings;
        S32 num_to_fire;
        S32 num_fired;
        F32 emit_remaining;
        F32 max_fire_radius;
        F32 timer;
        F32 reload_time;
        movepoint_jump& jump_state;
        icbm_missile& missile_state;
        bool reloading;
        bool sleeping;
        xModelTag gun_pos[MAX_GUNS];
        xSndGroupHandle cool_noise_group;

        icbm_attack(movepoint_jump& jump, icbm_missile& missile) : jump_state(jump), missile_state(missile) {}

        virtual const char* getName() { return "icbm_attack"; }
        virtual bool system_event(xBase* from, xBase* to, U32 toEvent, const F32* toParam,
                                  xBase* toParamWidget, U32 toParamWidgetID);
        virtual void add_states(xAnimTable* table);
        virtual void add_transitions(xAnimTable* table);
        virtual void exit_state();
        virtual void update(F32 dt);
        virtual void setup();
        virtual void reset();
        virtual bool runnable(F32 dt);
        virtual void enter_state(const behavior_implementation<common>* prev_behavior);

        U32 calc_turn_speed(xAnimTransition* tran, xAnimSingle* anim);
        U32 start_attack(xAnimTransition* tran, xAnimSingle* anim);
        U32 done_reloading(xAnimTransition* tran, xAnimSingle* anim);
        U32 start_reloading(xAnimTransition* tran, xAnimSingle* anim);
        U32 attack1(xAnimTransition* tran, xAnimSingle* anim);
        void attack(S32 gun);
        U32 attack2(xAnimTransition* tran, xAnimSingle* anim);
        U32 reload_timer_up(xAnimTransition* tran, xAnimSingle* anim);
        U32 next_attack(xAnimTransition* tran, xAnimSingle* anim);
        U32 cooldown(xAnimTransition* tran, xAnimSingle* anim);
        U32 can_shoot_player(xAnimTransition* tran, xAnimSingle* anim);
        U32 finished_launching(xAnimTransition* tran, xAnimSingle* anim);
        void set_turn_speed(xAnimState* state);

        BEHAVIOR_ANIM_CALLBACK(icbm_attack, common, calc_turn_speed)
        BEHAVIOR_ANIM_CALLBACK(icbm_attack, common, start_attack)
        BEHAVIOR_ANIM_CALLBACK(icbm_attack, common, done_reloading)
        BEHAVIOR_ANIM_CALLBACK(icbm_attack, common, start_reloading)
        BEHAVIOR_ANIM_CALLBACK(icbm_attack, common, attack1)
        BEHAVIOR_ANIM_CALLBACK(icbm_attack, common, attack2)
        BEHAVIOR_ANIM_CALLBACK(icbm_attack, common, reload_timer_up)
        BEHAVIOR_ANIM_CALLBACK(icbm_attack, common, next_attack)
        BEHAVIOR_ANIM_CALLBACK(icbm_attack, common, cooldown)
        BEHAVIOR_ANIM_CALLBACK(icbm_attack, common, can_shoot_player)
        BEHAVIOR_ANIM_CALLBACK(icbm_attack, common, finished_launching)
        BEHAVIOR_ANIM_CALLBACK(icbm_attack, common, not_facing_player)
        BEHAVIOR_ANIM_CALLBACK(icbm_attack, common, is_facing_player)
    };

#define MAX_CHARGE_STREAMS 3 // GUESSED NAME

    struct charge_energy : behavior_implementation<common>
    {
        struct parameter
        {
            F32 angle;
            F32 angle_delta;
            F32 time;
        };

        U32 energy_stream_handle[MAX_CHARGE_STREAMS];
        bool streams_on;
        parameter stream_parameters[MAX_CHARGE_STREAMS];
        xVec3 stream_start[MAX_CHARGE_STREAMS];
        xVec3 stream_end;
        xVec3 source;
        F32 radius;
        F32 min_time;
        F32 max_time;
        F32 min_angle_delta;
        F32 max_angle_delta;
        F32 min_distance_2;
        F32 energy_offset;
        S32 energy_bone;
        movepoint_jump& jump_state;

        charge_energy(movepoint_jump& jump) : jump_state(jump) {}

        virtual const char* getName() { return "charge_energy"; }
        virtual void exit_state();
        virtual void update(F32 dt);
        virtual void setup();
        virtual void reset();
        virtual bool runnable(F32 dt) { return true; }
        virtual bool exclusive() { return false; }
        virtual void add_tweaks(const char* prefix);

        void stop_streams();
        void start_streams();
        void set_source(const xVec3& pos);
        void calc_stream_start(S32 i);
    };

    struct bot_leap : common
    {
        movepoint_jump jump_state;
        door_close door_close_state;
        explode explode_state;
        bot_idle idle_state;
        icbm_attack icbm_state;
        icbm_missile missile_state;
        charge_energy energy;
        NPCSmokeBehavior NPCSmokeBehaviorState;
        iSndHandle hFalling;

        static xSndGroupHandle hFallingGroup;

        bot_leap();
        static void static_scene_setup();
        virtual void update_npc(F32 dt);
        virtual void setup();
        virtual const char* get_type_name() const { return "bot|leap"; }
        virtual void reset();
    };
} // namespace zNPC

#endif
