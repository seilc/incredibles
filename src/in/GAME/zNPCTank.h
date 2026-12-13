#ifndef ZNPCTANK_H
#define ZNPCTANK_H

#include "zNPCCommon.h"
#include "zNPCBehaviorFX.h"
#include "zNPCLobber.h"
#include "zNPCRobotBehavior.h"
#include "zNPCSmoke.h"
#include "zNPCBotLeap.h"
#include "zIncrediSlam.h"

namespace zNPC
{
    class wheel_bone : public behavior_implementation<common>
    {
    public:
        F32 emit_remaining;
        S32 bone;
        F32 radius;
        F32 dust_emit;
        xRot rotation;
        xVec3 last_position;
        xQuat tilt;
        F32 emit_angle;
        F32 emit_period;
        F32 tread_width;
        F32 tread_height;
#if !IN_JUL19
        bool had_last_position; // GUESSED NAME
#endif

        static light_dust::config dust_config;

        static void add_wheel_bones(common* owner);

        virtual const char* getName() { return "wheel_bone"; }
        virtual void update(F32 dt);
        virtual void setup();
        virtual void reset();
        virtual bool runnable(F32) { return true; }
        virtual bool exclusive() { return false; }
        virtual void before_anim_matrices(xAnimPlay*, xQuat* pQuat, xVec3*, S32);
    };

    class shockwave_attack : public move
    {
    public:
        F32 knockback_up;
        F32 knockback_away;
        F32 time;
        F32 max_radius;

        static zIncrediSlam::config cfg;

        virtual const char* getName() { return "shockwave_attack"; }
        virtual void enter_state(const behavior_implementation<common>* prev_behavior);
        virtual void add_states(xAnimTable* table);
        virtual void add_transitions(xAnimTable* table);
        virtual void update(F32 dt);
        virtual void setup();
        virtual void reset();
        virtual bool runnable(F32) { return time < cfg.waveParams.life; }

        U32 start_wave(xAnimTransition* tran, xAnimSingle* anim);
        BEHAVIOR_ANIM_CALLBACK(shockwave_attack, common, start_wave)

        void start()
        {
            time = 0.0f;
            owner->reset_behavior(this);
        }
    };

    class light_damage : public behavior_implementation<common>
    {
    public:
        bool run;

        virtual const char* getName() { return "light_damage"; }
        virtual void enter_state(const behavior_implementation<common>* prev_behavior);
        virtual void add_states(xAnimTable* table);
        virtual bool runnable(F32 dt)
        {
            return run || in_state(owner->model->Anim->Single->State->Name, dt, NULL);
        }

        virtual void setup()
        {
            run = false;
        }

        virtual void reset()
        {
            run = false;
        }

        void start()
        {
            run = true;
            owner->reset_behavior(this);
        }
    };

    class tank_sleep : public behavior_implementation<common>
    {
    public:
        bool asleep;
        F32 detect_radius;

        virtual const char* getName() { return "tank_sleep"; }
        virtual bool system_event(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget,
                                  U32 toParamWidgetID);
        virtual void enter_state(const behavior_implementation<common>* prev_behavior);
        virtual void add_states(xAnimTable* table);
        virtual void add_transitions(xAnimTable* table);
        virtual void setup();
        virtual void reset();
        virtual bool runnable(F32 dt);

        U32 is_player_close(xAnimTransition* tran, xAnimSingle* anim);
        U32 wake_up(xAnimTransition* tran, xAnimSingle* anim);
        BEHAVIOR_ANIM_CALLBACK(tank_sleep, common, wake_up)
        BEHAVIOR_ANIM_CALLBACK(tank_sleep, common, is_player_close)
    };

    class tank_attack
    {
    public:
        virtual void start_attack(F32 attack_param) = 0;
    };

#define NUM_LASER_AIM_BONES 4 // GUESSED NAME

    class laser_aim_manager
    {
    public:
        F32 target_angle;
        F32 current_angle;
        F32 speed;
        bone_container<aim_bone>& aim_bones;
        xVec3 aim_point;
        xVec3 target_dir[2];
        F32 y_aim_height;

        laser_aim_manager(bone_container<aim_bone>& aim_bones) : aim_bones(aim_bones)
        {
        }

        void aim(common* owner, F32 angle, F32 dt);
        bool done_aiming_in();
        void aim_in(common* owner, F32 dt);
        bool done_aiming_out();
        void aim_out(common* owner, F32 dt);
        void aim_reset(F32 dt);
        bool done_resetting();
        void auto_reset();
        void init_aim_in(F32 time);
    };

    class tank_flamethrower : public npc_move, public tank_attack
    {
    public:
        S32 bone;
        F32 rot_angle;
        F32 max_angle;
        S32 aim_begin;
        S32 aim_end;
        F32 flame_turn_speed;
        bone_container<flame_bone> flame_bones;
        bone_container<aim_bone>& aim_bones;
        F32 flame_range;
        F32 timer;
        F32 extend_time;
        bool attacking;
        enum
        {
            GET_IN_POSITION,
            EXTEND_FLAME,
            SPIN_ATTACK,
            RESET_AIM,
            DONE
        } state;

        tank_flamethrower(bone_container<aim_bone>& aim_bones) : aim_bones(aim_bones)
        {
        }

        virtual const char* getName() { return "tank_flamethrower"; }
        virtual void enter_state(const behavior_implementation<common>* prev_behavior);
        virtual void add_states(xAnimTable* table);
        virtual void add_transitions(xAnimTable* table);
        virtual void exit_state();
        virtual void update(F32 dt);
        virtual void setup();
        virtual void init();
        virtual void reset();
        virtual bool runnable(F32 dt);
        virtual void start_attack(F32 attack_param);

        U32 reload(xAnimTransition* tran, xAnimSingle* anim);
        BEHAVIOR_ANIM_CALLBACK(tank_flamethrower, common, reload)
        bool aim(F32 dt);
        bool aim_reset(F32 dt);
    };

    class laser_beam : public move
    {
    public:
        xVec3 aim_pos;
        S32 aim_begin;
        S32 aim_end;
        bool start;
        bone_container<uber_laser_bone> uber_bones;
        bone_container<aim_bone>& aim_bones;

        laser_beam(bone_container<aim_bone>& aim_bones) : aim_bones(aim_bones)
        {
        }

        virtual const char* getName() { return "laser_beam"; }
        virtual void exit_state();
        virtual void update(F32 dt);
        virtual void setup();
        virtual void init();
        virtual bool runnable(F32 dt)
        {
            return start || uber_bones[0].runnable(dt);
        }
    };

    class tank_beam : public laser_beam, public tank_attack
    {
    public:
        tank_beam(bone_container<aim_bone>& aim_bones) : laser_beam(aim_bones)
        {
        }

        virtual const char* getName() { return "tank_beam"; }
        virtual void enter_state(const behavior_implementation<common>* prev_behavior);
        virtual void add_states(xAnimTable* table);
        virtual void exit_state();
        virtual void update(F32 dt);
        virtual void start_attack(F32 attack_param);
    };

#define MAX_LOB_BOMBS 4 // GUESSED NAME

    class tank_lob : public lob_generic<npc_move>, public tank_attack
    {
    public:
        S32 lob_count;
        bool is_lobbing;
        F32 bomb_timer;
        F32 max_wait_timer;
        F32 timer;
        U32 bomb_ids[MAX_LOB_BOMBS];

        tank_lob() : lob_generic<npc_move>(NULL)
        {
        }

        virtual const char* getName() { return "tank_lob"; }
        virtual void enter_state(const behavior_implementation<common>* prev_behavior);
        virtual void add_states(xAnimTable* table);
        virtual void add_transitions(xAnimTable* table);
        virtual void exit_state();
        virtual void update(F32 dt);
        virtual void setup();
        virtual void reset();
        virtual bool runnable(F32 dt);
        virtual void start_attack(F32 attack_param);

        U32 done_lobbing(xAnimTransition* tran, xAnimSingle* anim);
        U32 time_up(xAnimTransition* tran, xAnimSingle* anim);
        U32 reload(xAnimTransition* tran, xAnimSingle* anim);
        U32 shoot_player(xAnimTransition* tran, xAnimSingle* anim);
        U32 lob_bomb(xAnimTransition* tran, xAnimSingle* anim);
        BEHAVIOR_ANIM_CALLBACK(tank_lob, common, reload)
        BEHAVIOR_ANIM_CALLBACK(tank_lob, common, done_lobbing)
        BEHAVIOR_ANIM_CALLBACK(tank_lob, common, time_up)
        BEHAVIOR_ANIM_CALLBACK(tank_lob, common, lob_bomb)
        BEHAVIOR_ANIM_CALLBACK(tank_lob, common, shoot_player)

        bool lobbing()
        {
            return lob_count < MAX_LOB_BOMBS;
        }
    };

    class laser_system : public move
    {
    public:
        bone_container<auto_laser_bone> laser_bones;
        bool started;
        bool finished;
        bool firing;
        F32 wind_time;
        F32 timer;
        F32 max_rot_speed;
        F32 fire_cone;
        F32 angle;
        F32 attack_time;
        xRot rot;
        laser_aim_manager aimer;

        laser_system(bone_container<aim_bone>& aim_bones) : aimer(aim_bones)
        {
        }

        virtual void exit_state();
        virtual void update(F32 dt);
        virtual void setup();
        virtual void init();
        virtual void reset()
        {
            init_spin();
        }
        virtual void before_anim_matrices(xAnimPlay*, xQuat* quat, xVec3*, S32);

        void ready_lasers(F32 dt);
        void fire_lasers(F32 dt);
        void stop_lasers(F32 dt);
        void init_spin();

        bool done()
        {
            return finished && timer < -wind_time;
        }
    };

    class tank_laser_system : public laser_system, public tank_attack
    {
    public:
        bool run;
        bool turning;

        tank_laser_system(bone_container<aim_bone>& aim_bones) : laser_system(aim_bones)
        {
        }

        virtual const char* getName() { return "tank_laser_system"; }
        virtual void enter_state(const behavior_implementation<common>* prev_behavior);
        virtual void add_states(xAnimTable* table);
        virtual void add_transitions(xAnimTable* table);
        virtual void exit_state();
        virtual void update(F32 dt);
        virtual bool runnable(F32 dt);
        virtual void start_attack(F32 attack_param);

        U32 firing_done(xAnimTransition* tran, xAnimSingle* anim);
        BEHAVIOR_ANIM_CALLBACK(tank_laser_system, common, firing_done)
    };

// GUESSED NAMES
#define MAX_ATTACKS 4
#define MAX_STAGES 3

    class tank : public common
    {
    public:
        bone_container<aim_bone> aim_bones;
        light_damage damage_state;
        tank_laser_system laser_state;
        tank_lob lob_state;
        tank_flamethrower flamethrower_state;
        tank_beam eye_beam_state;
        explode explode_state;
        tank_sleep sleep_state;
        shockwave_attack shockwave_state;
        NPCSmokeBehavior NPCSmokeBehaviorState;
        tank_attack* attack_list[MAX_ATTACKS];
        F32 laser_wind_up_time;
        F32 attack_param[MAX_ATTACKS][MAX_STAGES];
        S32 stage;
        F32 shockwave_range;
        S32 current_attack;
        bool is_invincible;
#if !IN_JUL19
        bool initialized; // GUESSED NAME
#endif

        tank();

        static void static_scene_setup();

        virtual void update_npc(F32 dt);
        virtual void setup();
        virtual const char* get_type_name() const { return "bot_tank"; }
        virtual void BehaviorUpdate(F32 dt);
        virtual void reset();
        virtual void damage(const zCombatDamageInfo& damageInfo);

        void invincible(bool on)
        {
            is_invincible = on;
        }
    };
} // namespace zNPC

#endif
