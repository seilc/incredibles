#ifndef ZNPCSTREAMER_H
#define ZNPCSTREAMER_H

#include "xSndMgr.h"
#include "zNPCCommon.h"

namespace zNPC
{
    struct run_stream : npc_move
    {
        bool attacking;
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
        virtual void reset()
        {
            attacking = false;
            move::reset();
        }
        virtual bool runnable(F32 dt);
        virtual bool grabbable(GrabType grabType);
        virtual F32 delay() { return 0.6f; }
        virtual void enter_state(const behavior_implementation<common>* prev_behavior);
        virtual void turn_on() = 0;
        virtual void turn_off() = 0;

        U32 attack(xAnimTransition* tran, xAnimSingle* anim);
        U32 attack_finished(xAnimTransition* tran, xAnimSingle* anim);
        U32 turn_start(xAnimTransition* tran, xAnimSingle* anim);
        U32 move_attack(xAnimTransition* tran, xAnimSingle* anim);
        U32 attack_timer_done(xAnimTransition* tran, xAnimSingle* anim);
        U32 can_move_attack(xAnimTransition* tran, xAnimSingle* anim);
        U32 can_attack(xAnimTransition* tran, xAnimSingle* anim);
        void turn_before_enter(xAnimPlay* play, xAnimState* state);
        void update_player_info();

        static void anturn_before_enter(xAnimPlay* play, xAnimState* state, void* object)
        {
            if (((common*)object)->get_current_behavior()) {
                ((run_stream*)((common*)object)->get_current_behavior())->turn_before_enter(play, state);
            }
        }

        BEHAVIOR_ANIM_CALLBACK(run_stream, common, turn_start)
        BEHAVIOR_ANIM_CALLBACK(run_stream, common, attack)
        BEHAVIOR_ANIM_CALLBACK(run_stream, common, move_attack)
        BEHAVIOR_ANIM_CALLBACK(run_stream, common, can_move_attack)
        BEHAVIOR_ANIM_CALLBACK(run_stream, common, attack_finished)
        BEHAVIOR_ANIM_CALLBACK(run_stream, common, attack_timer_done)
        BEHAVIOR_ANIM_CALLBACK(run_stream, common, can_attack)
    };
} // namespace zNPC

#endif
