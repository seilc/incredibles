#ifndef ZNPCSHOOTER_H
#define ZNPCSHOOTER_H

#include "zNPCMelee.h"
#include "zNPCBehaviorFX.h"

namespace zNPC
{
    struct strafe;

    xVec3 estimate_fire_dir(const xVec3& player_pos, const xVec3& player_dir, const xVec3& laser_position, F32 aim_y,
                            F32 target_dist_2d);

    struct shoot : move
    {
        bool has_fired;
        bool running;
        xVec3 aim_dir;
        strafe* strafe_state;
        group_attack attacker;
        S32 shots_in_group;
        S32 shots_left;
        F32 current_wait_time;
        F32 wait_time;
        F32 attack_radius;
        F32 too_close_radius;
        bone_container<laser_bone>& laser_bones;
        F32 first_shot_timer;
        F32 max_first_shot_timer;
        F32 target_aim;
        F32 aim_speed;
        const stuck* stuck_state;
        const on_edge* edge_state;

        shoot(bone_container<laser_bone>& bones, const stuck* stuck_behavior, const on_edge* edge_behavior)
            : laser_bones(bones), stuck_state(stuck_behavior), edge_state(edge_behavior)
        {
        }

        virtual const char* getName() { return "shoot"; }
        virtual bool system_event(xBase* from, xBase* to, U32 toEvent, const F32* toParam,
                                  xBase* toParamWidget, U32 toParamWidgetID);
        virtual void add_states(xAnimTable* table);
        virtual void add_transitions(xAnimTable* table);
        virtual void exit_state();
        virtual void update(F32 dt);
        virtual void setup();
        virtual void reset();
        virtual bool runnable(F32 dt);
        virtual bool grabbable(GrabType grabType);
        virtual void enter_state(const behavior_implementation<common>* prev_behavior);
        virtual void done_attack() {}

        U32 aimed(xAnimTransition* tran, xAnimSingle* anim);
        U32 begin_aiming(xAnimTransition* tran, xAnimSingle* anim);
        U32 set_lerp(xAnimTransition* tran, xAnimSingle* anim);
        U32 send_first_fire_event(xAnimTransition* tran, xAnimSingle* anim);
        U32 send_fire_event(xAnimTransition* tran, xAnimSingle* anim);
        U32 can_shoot(xAnimTransition* tran, xAnimSingle* anim);
        U32 fail_attack(xAnimTransition* tran, xAnimSingle* anim);
        U32 can_first_shoot(xAnimTransition* tran, xAnimSingle* anim);
        U32 finished_attack(xAnimTransition* tran, xAnimSingle* anim);
        U32 done_reloading(xAnimTransition* tran, xAnimSingle* anim);
        U32 set_shots(xAnimTransition* tran, xAnimSingle* anim);
        U32 no_shots(xAnimTransition* tran, xAnimSingle* anim);
        bool clear_first_shot();
        bool clear_shot();

        BEHAVIOR_ANIM_CALLBACK(shoot, common, aimed)
        BEHAVIOR_ANIM_CALLBACK(shoot, common, send_first_fire_event)
        BEHAVIOR_ANIM_CALLBACK(shoot, common, can_shoot)
        BEHAVIOR_ANIM_CALLBACK(shoot, common, send_fire_event)
        BEHAVIOR_ANIM_CALLBACK(shoot, common, no_shots)
        BEHAVIOR_ANIM_CALLBACK(shoot, common, finished_attack)
        BEHAVIOR_ANIM_CALLBACK(shoot, common, set_lerp)
        BEHAVIOR_ANIM_CALLBACK(shoot, common, fail_attack)
        BEHAVIOR_ANIM_CALLBACK(shoot, common, done_reloading)
        BEHAVIOR_ANIM_CALLBACK(shoot, common, can_first_shoot)
        BEHAVIOR_ANIM_CALLBACK(shoot, common, set_shots)
        BEHAVIOR_ANIM_CALLBACK(shoot, common, begin_aiming)
    };

    struct wait_shoot : shoot
    {
        F32 volley_timer;
        F32 time_between_volleys;

        wait_shoot(bone_container<laser_bone>& bones, const stuck* stuck_behavior, const on_edge* edge_behavior)
            : shoot(bones, stuck_behavior, edge_behavior)
        {
        }

        virtual void setup();
        virtual void reset();
        virtual bool runnable(F32 dt);
        virtual void done_attack();
    };

    struct strafe : npc_move
    {
        F32 distance;
        F32 max_distance;
        F32 min_distance;
        bool left;
        bool started;
        bool running;
        shoot* shoot_state;

        strafe(shoot* shoot_behavior) : shoot_state(shoot_behavior) {}

        virtual const char* getName() { return "strafe"; }
        virtual bool runnable(F32 dt);
#if !IN_JUL19
        virtual bool grabbable(GrabType grabType);
#endif
        virtual void add_states(xAnimTable* table);
        virtual void add_transitions(xAnimTable* table);
        virtual void setup();
        virtual void reset() { distance = 0.0f; }
        virtual void update(F32 dt);
        virtual void enter_state(const behavior_implementation<common>* prev_behavior);
        virtual void exit_state();

        U32 start_strafe_left(xAnimTransition* tran, xAnimSingle* anim);
        U32 start_strafe_right(xAnimTransition* tran, xAnimSingle* anim);
        void start();
        void go();

        BEHAVIOR_ANIM_CALLBACK(strafe, common, start_strafe_left)
        BEHAVIOR_ANIM_CALLBACK(strafe, common, start_strafe_right)
    };

    struct strafe_shoot : shoot
    {
        strafe& strafe_state;

        strafe_shoot(bone_container<laser_bone>& bones, strafe& strafe_behavior, const stuck* stuck_behavior,
                     const on_edge* edge_behavior)
            : shoot(bones, stuck_behavior, edge_behavior), strafe_state(strafe_behavior)
        {
        }

        virtual bool runnable(F32 dt);
        virtual void done_attack() { strafe_state.go(); }
    };

    struct shooter : human_throwable
    {
        patrol_movepoints patrol_movepoints_state;
        home home_state;
        busy busy_state;
        scramble scramble_state;
        run_attack run_attack_state;
        strafe strafe_state;
        defend defend_state;
        carry carry_state;
        strafe_shoot shoot_state;
        take_damage take_damage_state;
        projectile projectile_state;
#if IN_JUL19
        ledge_thrown ledge_thrown_state; // GUESSED NAME
#endif
        npc_jump npc_jump_state;
        on_edge on_edge_state;
        stuck stuck_state;
        double_chase chase_state;
        bone_container<laser_bone> laser_bones;

        shooter();
        static void static_scene_setup();
        virtual void setup();
        virtual void update_npc(F32 dt);
        virtual const char* get_type_name() const { return "human|shooter"; }
    };
} // namespace zNPC

#endif
