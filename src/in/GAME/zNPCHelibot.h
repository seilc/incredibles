#ifndef ZNPCHELIBOT_H
#define ZNPCHELIBOT_H

#include "zNPCVelocipod.h"
#include "zNPCRobotBehavior.h"

namespace zNPC
{
    struct heli_attack : behavior_implementation<common>
    {
        bool detected;
        bool can_see;
        F32 wait_timer;
        F32 wait_time;
        F32 speed_limit_2;
        F32 detect_radius;
        F32 orient_blend_v;
        F32 orient_blend_speed;
        F32 pause_time;
        F32 timer;
        group_attack attacker;
        bone_container<aim_bone>& aim_bones;
        bone_container<energy_bone>& energy_bones;
        xVec3 target_dir;

        // GUESSED NAMES: args
        heli_attack(bone_container<aim_bone>& aim, bone_container<energy_bone>& energy)
            : aim_bones(aim), energy_bones(energy)
        {
        }

        virtual const char* getName() { return "heli_attack"; }
        virtual void add_states(xAnimTable* table);
        virtual void add_transitions(xAnimTable* table);
        virtual void exit_state();
        virtual void update(F32 dt);
        virtual void setup();
        virtual void reset();
        virtual bool runnable(F32 dt);
        virtual void enter_state(const behavior_implementation<common>* prev_behavior);

        U32 can_attack(xAnimTransition* tran, xAnimSingle* anim);
        U32 attack_started_cb(xAnimTransition* tran, xAnimSingle* anim);
        U32 is_done_attacking(xAnimTransition* tran, xAnimSingle* anim);
        U32 is_done_aiming(xAnimTransition* tran, xAnimSingle* anim);
        U32 attack_finished_cb(xAnimTransition* tran, xAnimSingle* anim);
        void set_aim(const xVec3& direction, F32 dt);

        BEHAVIOR_ANIM_CALLBACK(heli_attack, common, attack_finished_cb)
        BEHAVIOR_ANIM_CALLBACK(heli_attack, common, is_done_attacking)
        BEHAVIOR_ANIM_CALLBACK(heli_attack, common, attack_started_cb)
        BEHAVIOR_ANIM_CALLBACK(heli_attack, common, can_attack)
    };

    struct fall_turn_death : fall_swap_death
    {
        xQuat target_orient;
        xQuat start_orient;
        F32 timer;
        F32 slerp_time;

        fall_turn_death(ball_physics* p) : fall_swap_death(p) {} // GUESSED NAME

        virtual void update(F32 dt);
        virtual void setup();
        virtual void reset();
        virtual void enter_state(const behavior_implementation<common>* prev_behavior);
    };

    class energy_glow_bone : public firing_bone
    {
    public:
        F32 emit_remaining;
        F32 offset;
        F32 min_velocity;
        xVec3 last_position;

        virtual const char* getName() { return "energy_glow_bone"; }
        virtual void update(F32 dt);
        virtual void setup();
        virtual void reset();
        virtual bool exclusive() { return false; }
        virtual bool runnable(F32) { return true; }

        // GUESSED NAMES: args
        static bool is_valid_bone(common* npc, S32 index)
        {
            return bone_behavior::is_valid_bone(npc, index, "EnergyAimBone");
        }
    };

    struct helibot : flying_npc_generic<common>
    {
        collide_detect collide_detect_state;
        exclusive_spline_path spline_path_state;
        bone_spin bone_spin_state;
        explode explode_state;
        fall_turn_death fall_state;
        timebomb_death timebomb_state;
        ball_physics physics_state;
        heli_attack attack_state;
        hover_effect hover;
        NPCSmokeBehavior NPCSmokeBehaviorState;
        bone_container<aim_bone> aim_bones;
        bone_container<energy_bone> energy_bones;
        bone_container<energy_glow_bone> energy_glow_bones;
        bone_container<blade_bone> blade_bones;

        static const xBallPhysicsProperties physics_properties;

        static void static_scene_setup();

        helibot();

        virtual void update_npc(F32 dt);
        virtual void scene_setup();
        virtual const char* get_type_name() const { return "bot|helibot"; }
        virtual bool static_object_carry() { return true; }
        virtual bool player_orient_carry() { return true; }
        virtual bool grabbable(GrabType grabType);
#if !IN_JUL19
        virtual xVec3 get_future_position(F32 time) const;
#endif
    };
} // namespace zNPC

#endif
