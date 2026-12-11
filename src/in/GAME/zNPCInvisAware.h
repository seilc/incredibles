#ifndef ZNPCINVISAWARE_H
#define ZNPCINVISAWARE_H

#include "zNPCMelee.h"
#include "zNPCFriendly.h"
#include "zNPCBehaviorFX.h"

namespace zNPC
{
    enum eVioletEnemyState
    {
        eVioletEnemyState_NONE,
        eVioletEnemyState_SURPRISED,
        eVioletEnemyState_PUZZLED
    };

    struct violet_enemy : common
    {
        eVioletEnemyState state;

        virtual void setup()
        {
#if IN_JUL19
            state = eVioletEnemyState_NONE;
#endif
            common::setup();
#if !IN_JUL19
            state = eVioletEnemyState_NONE;
#endif
        }

        virtual void render_extra();

        virtual void reset()
        {
#if IN_JUL19
            state = eVioletEnemyState_NONE;
#endif
            common::reset();
#if !IN_JUL19
            state = eVioletEnemyState_NONE;
#endif
        }

#if IN_JUL19
        void set_state(eVioletEnemyState new_state) { state = new_state; }
#else
        void set_state(eVioletEnemyState new_state);
#endif
    };

    struct violet_patrol : patrol_movepoints
    {
        virtual void exit_state() {}
    };

    struct search : behavior_implementation<common>
    {
        F32 alert_timer;
        F32 max_alert_time;

        virtual const char* getName() { return "search"; }
        virtual void add_states(xAnimTable* table);
        virtual void enter_state(const behavior_implementation<common>* prev_behavior);
        virtual void setup();
        virtual bool runnable(F32 dt);
        virtual void reset();
        virtual void exit_state();
        virtual void start_search() { alert_timer = max_alert_time; }

        bool searching() { return alert_timer > 0.0f; }
    };

    struct violet_shoot : move
    {
        search& search_state;
        bool facing_player;
        bool shooting;
        xVec3 old_violet_pos;
        F32 max_angle_diff_seen;
        F32 max_angle_diff_unseen;
        F32 shoot_first_radius;
        F32 shot_timer;
        F32 shot_delay;
        F32 angle_diff_coeff;
        F32 accuracy_adjuster;
        bone_container<laser_bone> laser_bones;

        violet_shoot(search& s) : search_state(s) {}

        virtual const char* getName() { return "violet_shoot"; }
        virtual void add_states(xAnimTable* table);
        virtual void add_transitions(xAnimTable* table);
        virtual void update(F32 dt);
        virtual void enter_state(const behavior_implementation<common>* prev_behavior);
        virtual bool runnable(F32 dt);
        virtual void setup();
        virtual void init();
        virtual void exit_state();
        virtual void reset();

        U32 confuse(xAnimTransition* tran, xAnimSingle* anim);
        U32 is_facing_player(xAnimTransition* tran, xAnimSingle* anim);
        U32 should_fire(xAnimTransition* tran, xAnimSingle* anim);
        U32 wait(xAnimTransition* tran, xAnimSingle* anim);
        U32 is_visible(xAnimTransition* tran, xAnimSingle* anim);
        U32 is_invisible(xAnimTransition* tran, xAnimSingle* anim);
        U32 is_timer_up(xAnimTransition* tran, xAnimSingle* anim);
        U32 fire(xAnimTransition* tran, xAnimSingle* anim);

        BEHAVIOR_ANIM_CALLBACK(violet_shoot, common, should_fire)
        BEHAVIOR_ANIM_CALLBACK(violet_shoot, common, fire)
        BEHAVIOR_ANIM_CALLBACK(violet_shoot, common, is_facing_player)
        BEHAVIOR_ANIM_CALLBACK(violet_shoot, common, confuse)
        BEHAVIOR_ANIM_CALLBACK(violet_shoot, common, is_visible)
        BEHAVIOR_ANIM_CALLBACK(violet_shoot, common, wait)
        BEHAVIOR_ANIM_CALLBACK(violet_shoot, common, is_invisible)
        BEHAVIOR_ANIM_CALLBACK(violet_shoot, common, is_timer_up)
    };

    struct violet_attack : run_attack
    {
        search& search_state;

        violet_attack(search& s) : search_state(s) {}

        virtual void enter_state(const behavior_implementation<common>* prev_behavior);
        virtual void exit_state();
    };

    struct violet_gun : violet_enemy
    {
        defend defend_state;
        violet_patrol patrol_state;
        violet_shoot shoot_state;
        violet_attack attack_state;
        search search_state;
#if !IN_JUL19
        take_damage damage_state;
#endif

        violet_gun();
#if !IN_JUL19
        virtual void setup();
#endif
        virtual const char* get_type_name() const { return "violet|shooter"; }
#if !IN_JUL19
        virtual void reset();
#endif

        static void static_scene_setup();
    };

    struct activating : move
    {
        F32 activationTimer;
        bool prevCanSeeTarget;
        F32 activationDelay;

        virtual const char* getName() { return "activating"; }
        virtual void setup();
        virtual void reset();
        virtual void add_states(xAnimTable* table);
        virtual bool runnable(F32 dt);
        virtual void enter_state(const behavior_implementation<common>* prev_behavior);
        virtual void update(F32 dt);
    };

    struct alarm : move
    {
        virtual const char* getName() { return "alarm"; }
        virtual void add_states(xAnimTable* table);
        virtual void enter_state(const behavior_implementation<common>* prev_behavior);
        virtual void update(F32 dt);
        virtual bool runnable(F32) { return true; }
    };

    struct security_bird : common
    {
        iSndHandle hAlarm;
        idle idle_state;
        activating reaction_state;
        alarm alarm_state;
        F32 behaviorTimer;
        F32 reactionTime;

        static xSndGroupHandle hAlarmGroup;

        security_bird();
        virtual void update_npc(F32 dt);
        virtual void setup();
        virtual bool system_event(xBase* from, xBase* to, U32 to_event, const F32* to_param, xBase* to_param_widget,
                                  U32 to_param_widget_id);
        virtual const char* get_type_name() const { return "violet|security_bird"; }
        virtual void BehaviorUpdate(F32 dt);
    };
} // namespace zNPC

#endif
