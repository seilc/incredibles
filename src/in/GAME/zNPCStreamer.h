#ifndef ZNPCSTREAMER_H
#define ZNPCSTREAMER_H

#include "xSndMgr.h"
#include "zNPCArmor.h"
#include "zNPCBehaviorFX.h"
#include "zNPCCommon.h"
#include "zNPCMelee.h"

namespace zNPC
{
    struct run_stream : npc_move
    {
#if !IN_JUL19
        bool attacking;
#endif
        F32 current_attack_time;
        F32 attack_time;
        F32 flame_radius;
        F32 default_move_speed;
        F32 move_attack_speed;
        F32 attack_radius;
        F32 cos_to_player;
        group_attack attacker;
        iSndHandle hChargeAttack;

        static xSndGroupHandle hChargeAttackGroup;

        virtual const char* getName() { return "run_stream"; }
        virtual void add_states(xAnimTable* table);
        virtual void add_transitions(xAnimTable* table);
        virtual void exit_state();
        virtual void update(F32 dt);
        virtual void setup();
#if !IN_JUL19
        virtual void reset()
        {
            attacking = false;
            move::reset();
        }
#endif
        virtual bool runnable(F32 dt);
        virtual bool grabbable(GrabType grabType);
        virtual F32 delay() { return 0.6f; }
        virtual void enter_state(const behavior_implementation<common>* prev_behavior);
        virtual void turn_on() = 0;
        virtual void turn_off() = 0;

        U32 attack(xAnimTransition* tran, xAnimSingle* anim);
        U32 attack_finished(xAnimTransition* tran, xAnimSingle* anim);
#if !IN_JUL19
        U32 turn_start(xAnimTransition* tran, xAnimSingle* anim);
#endif
        U32 move_attack(xAnimTransition* tran, xAnimSingle* anim);
        U32 attack_timer_done(xAnimTransition* tran, xAnimSingle* anim);
        U32 can_move_attack(xAnimTransition* tran, xAnimSingle* anim);
        U32 can_attack(xAnimTransition* tran, xAnimSingle* anim);
#if !IN_JUL19
        void turn_before_enter(xAnimPlay* play, xAnimState* state);
#endif
        void update_player_info();

#if !IN_JUL19
        static void anturn_before_enter(xAnimPlay* play, xAnimState* state, void* object)
        {
            if (((common*)object)->get_current_behavior()) {
                ((run_stream*)((common*)object)->get_current_behavior())->turn_before_enter(play, state);
            }
        }

        BEHAVIOR_ANIM_CALLBACK(run_stream, common, turn_start)
#endif
        BEHAVIOR_ANIM_CALLBACK(run_stream, common, attack)
        BEHAVIOR_ANIM_CALLBACK(run_stream, common, move_attack)
        BEHAVIOR_ANIM_CALLBACK(run_stream, common, can_move_attack)
        BEHAVIOR_ANIM_CALLBACK(run_stream, common, attack_finished)
        BEHAVIOR_ANIM_CALLBACK(run_stream, common, attack_timer_done)
        BEHAVIOR_ANIM_CALLBACK(run_stream, common, can_attack)
    };

    template <class T>
    struct stream : run_stream
    {
        bone_container<T> bones;

        virtual void turn_on()
        {
            for (S32 i = 0; i < bones.size(); i++) {
                bones[i].turn_on();
            }
        }

        virtual void turn_off()
        {
            for (S32 i = 0; i < bones.size(); i++) {
                bones[i].turn_off();
            }
        }

        virtual void init()
        {
            owner->add_behavior(&bones, -1);
            bones.init();
            behavior::init();
        }
    };

    template <class T>
    struct streamer : human_throwable
    {
        patrol_movepoints patrol_movepoints_state;
        busy busy_state;
        scramble scramble_state;
        defend defend_state;
        carry carry_state;
        take_damage take_damage_state;
        projectile projectile_state;
#if IN_JUL19
        ledge_thrown ledge_thrown_state; // GUESSED NAME
#endif
        npc_jump npc_jump_state;
        taunt taunt_state;
        on_edge on_edge_state;
        stuck stuck_state;
        chase chase_state;
        home home_state;
        stream<T> run_stream_state;

        streamer()
        {
            add_behavior(&defend_state, -1);
            add_behavior(&stuck_state, -1);
            add_behavior(&on_edge_state, -1);
            add_behavior(&chase_state, -1);
            add_behavior(&run_stream_state, -1);
            add_behavior(&home_state, -1);
            add_behavior(&patrol_movepoints_state, -1);
            add_behavior(&taunt_state, -1);
            add_behavior(&scramble_state, -1);
            add_behavior(&busy_state, -1);
            add_behavior(&take_damage_state, -1);
            add_behavior(&npc_jump_state, -1);
            add_behavior(&carry_state, -1);
            add_behavior(&projectile_state, -1);
#if IN_JUL19
            add_behavior(&ledge_thrown_state, -1);
#endif
        }

        virtual void setup()
        {
            common::setup();
            Armor::AddArmor(this);
        }
    };
} // namespace zNPC

#endif
