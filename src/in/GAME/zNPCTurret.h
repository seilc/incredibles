#ifndef ZNPCTURRET_H
#define ZNPCTURRET_H

#include "zNPCCommon.h"
#include "zNPCBehavior.h"
#include "zNPCBehaviorFX.h"
#include "zFXEnergySystem.h"
#include "zRocket.h"

namespace zNPC
{
    class up_down : public behavior_implementation<common>
    {
    public:
        bool target_visible;
        const char* last_state;
        F32 default_alert_radius;
        F32 alert_radius;

        virtual const char* getName() { return "up_down"; }
        virtual void add_states(xAnimTable* table);
        virtual void add_transitions(xAnimTable* table);
        virtual bool runnable(F32 dt);
        virtual void enter_state(const behavior_implementation<common>* prev_behavior);
        virtual void exit_state();
        virtual void setup();
        virtual void reset();
        virtual bool system_event(xBase* from, xBase* to, U32 toEvent, const F32* toParam,
                                  xBase* toParamWidget, U32 toParamWidgetID);
        virtual bool grabbable(GrabType grabType);

        U32 in_range(xAnimTransition* tran, xAnimSingle* anim);
        U32 not_in_range(xAnimTransition* tran, xAnimSingle* anim);

        BEHAVIOR_ANIM_CALLBACK(up_down, common, in_range)
        BEHAVIOR_ANIM_CALLBACK(up_down, common, not_in_range)
    };

    class up_down_spin : public behavior_implementation<common>
    {
    public:
        bool seen_player;
        F32 spin_speed;
        F32 spin_max;
        F32 spin_min;
        F32 alert_radius;
        F32 default_alert_radius;
        F32 current_rotation;
        bone_container<aim_bone>& aim_bones;
        const char* last_state;
        bool rotate_right;

        up_down_spin(bone_container<aim_bone>& aim_bones) : aim_bones(aim_bones)
        {
        }

        virtual const char* getName() { return "up_down_spin"; }
        virtual void add_states(xAnimTable* table);
        virtual void add_transitions(xAnimTable* table);
        virtual bool system_event(xBase* from, xBase* to, U32 toEvent, const F32* toParam,
                                  xBase* toParamWidget, U32 toParamWidgetID);
        virtual bool runnable(F32 dt);
        virtual void enter_state(const behavior* prev_behavior);
        virtual void exit_state();
        virtual void setup();
        virtual void reset();
        virtual void update(F32 dt);

        U32 noticed(xAnimTransition* tran, xAnimSingle* anim);
        U32 not_in_range(xAnimTransition* tran, xAnimSingle* anim);

        BEHAVIOR_ANIM_CALLBACK(up_down_spin, common, noticed)
        BEHAVIOR_ANIM_CALLBACK(up_down_spin, common, not_in_range)
    };

    class glow_bone;
    class smoke_bone;

    class turret_alert : public behavior_implementation<common>
    {
    public:
        F32 shot_delay;
        F32 time;
        F32 aim_time;
        F32 pause_time;
        F32 glow_start_time;
        F32 glow_end_time;
        F32 cooldown_time;
        S32 shots_left;
        S32 shots_in_group;
        group_attack attacker;
        bone_container<laser_bone>& laser_bones;
        bone_container<aim_bone>& aim_bones;
        bone_container<glow_bone>& glow_bones;
        bone_container<smoke_bone>& smoke_bones;
        iSndHandle glow_sound;
        enum
        {
            SHOOTING,
            OVERHEAT,
            AIM,
            START_ATTACK
        } state;

        static xSndGroupHandle glow_sound_group;

        turret_alert(bone_container<aim_bone>& aim_bones, bone_container<laser_bone>& laser_bones,
                     bone_container<glow_bone>& glow_bones, bone_container<smoke_bone>& smoke_bones)
            : laser_bones(laser_bones), aim_bones(aim_bones), glow_bones(glow_bones), smoke_bones(smoke_bones)
        {
            glow_sound = XSNDMGR_INVALID_SND_HANDLE;
            glow_sound_group = xSndMgrGetSoundGroup("CHARGE_UP_SGRP");
        }

        virtual const char* getName() { return "turret_alert"; }
        virtual void add_states(xAnimTable* table);
        virtual void add_transitions(xAnimTable* table);
        virtual void update(F32 dt);
        virtual void enter_state(const behavior_implementation<common>* prev_behavior);
        virtual void exit_state();
        virtual void setup();
        virtual bool runnable(F32) { return true; }

        U32 overheated(xAnimTransition* tran, xAnimSingle* anim);
        void glow_enable();
        void glow_disable();
        void glow_hide();
        void smoke();
        void aim(F32 dt);
        void fire();

        BEHAVIOR_ANIM_CALLBACK(turret_alert, common, overheated)
    };

    class shoot_along_movepoints : public behavior_implementation<common>
    {
    public:
        F32 shot_delay;
        F32 time;
        F32 shot_speed;
        xVec3 target;
        xMovePoint* start_movepoint;
        xMovePoint* movepoint;
        bone_container<laser_bone>& laser_bones;
        bone_container<aim_bone>& aim_bones;

        shoot_along_movepoints(bone_container<aim_bone>& aim_bones, bone_container<laser_bone>& laser_bones)
            : laser_bones(laser_bones), aim_bones(aim_bones)
        {
        }

        virtual const char* getName() { return "shoot_along_movepoints"; }
        virtual void add_states(xAnimTable* table);
        virtual void add_transitions(xAnimTable* table);
        virtual void enter_state(const behavior_implementation<common>* prev_behavior);
        virtual void setup();
        virtual void reset();
        virtual void update(F32 dt);
        virtual bool runnable(F32) { return movepoint != NULL; }

        void get_next_movepoint();
        void aim_at(const xVec3& target, F32 dt);
        void fire();
    };

    class glow_bone : public bone_behavior
    {
    public:
        bool enabled;
        S32 direction_bone;
        S32 position_bone;
        S32 glare_id;
        xVec3 offset;
        xModelTag tag;
        energy_system energy;

        virtual const char* getName() { return "glow_bone"; }
        virtual void exit_state();
        virtual void update(F32 dt);
        virtual void reset();
        virtual void setup();
        virtual bool exclusive() { return false; }
        virtual bool runnable(F32) { return true; }

        xVec3 get_position();
        void enable();
        void disable();
        void hide();

        static bool is_valid_bone(common* npc, S32 index)
        {
            return bone_behavior::is_valid_bone(npc, index, "FireAimBone");
        }
    };

    class smoke_bone : public firing_bone
    {
    public:
        F32 time;
        F32 total_time;
        F32 emit_remaining;
        F32 offset;

        static z::smoke_trail::smoke_config config;

        virtual const char* getName() { return "smoke_bone"; }
        virtual void enter_state(const behavior* prev_behavior);
        virtual void update(F32 dt);
        virtual void reset();
        virtual void setup();
        virtual bool exclusive() { return false; }
        virtual bool runnable(F32)
        {
            return time > 0.0f && (!owner->get_combat() || owner->get_combat()->currentHitPoints > 0);
        }

        void start();

        static bool is_valid_bone(common* npc, S32 index)
        {
            return bone_behavior::is_valid_bone(npc, index, "FireAimBone");
        }
    };

    class turret_follow_movepoints : public follow_movepoints
    {
    public:
        xMovePoint* turret_movepoint;

        virtual void setup();
        virtual void set_start_movepoint();
    };

    class turret : public common
    {
    public:
        up_down turret_idle_state;
        shoot_along_movepoints shoot_along_movepoints_state;
        turret_alert turret_alert_state;
        take_damage take_damage_state;
        shrapnel_death shrapnel_death_state;
        bone_container<aim_bone> aim_bones;
        bone_container<laser_bone> laser_bones;
        bone_container<glow_bone> glow_bones;
        bone_container<smoke_bone> smoke_bones;
        turret_follow_movepoints follow_movepoints_state;

        turret();

        virtual void setup();
        virtual const char* get_type_name() const { return "bot|turret"; }

        static void static_scene_setup();
    };

    class spin_turret : public common
    {
    public:
        up_down_spin turret_idle_state;
        turret_alert turret_alert_state;
        take_damage take_damage_state;
        shrapnel_death shrapnel_death_state;
        bone_container<aim_bone> aim_bones;
        bone_container<laser_bone> laser_bones;
        bone_container<glow_bone> glow_bones;
        bone_container<smoke_bone> smoke_bones;
        turret_follow_movepoints follow_movepoints_state;

        spin_turret();

        virtual const char* get_type_name() const { return "bot|spin_turret"; }

        static void static_scene_setup();
    };
} // namespace zNPC

#endif
