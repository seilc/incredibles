#include "xCommon.h"
#include "zNPCStreamer.h"

#if !IN_JUL19
#include "zHashes.h"
#endif

namespace zNPC
{
#if IN_JUL19
    static const F32 COS_MIN_ANGLE = icos(DEG2RAD(25.0f));
#endif
    xSndGroupHandle run_stream::hChargeAttackGroup = ISND_INVALID_SND_GROUP_HANDLE;

    U32 run_stream::attack(xAnimTransition*, xAnimSingle*)
    {
#if !IN_JUL19
        attacking = true;
#endif
        turn_on();
        current_attack_time = attack_time;
        attacker.attack(owner);
        return 0;
    }

    U32 run_stream::attack_finished(xAnimTransition*, xAnimSingle*)
    {
        current_attack_time = 0.0f;
        turn_off();
        attacker.finished_attack(owner);
        move_speed = default_move_speed;
        xSndMgrStop(hChargeAttack);
        return 0;
    }

#if !IN_JUL19
    U32 run_stream::turn_start(xAnimTransition*, xAnimSingle*)
    {
        attacking = false;
        return 0;
    }
#endif

    U32 run_stream::move_attack(xAnimTransition* tran, xAnimSingle* anim)
    {
        move_speed = move_attack_speed;
        return attack(tran, anim);
    }

    U32 run_stream::attack_timer_done(xAnimTransition*, xAnimSingle*)
    {
        return current_attack_time < 0.0f;
    }

    U32 run_stream::can_move_attack(xAnimTransition*, xAnimSingle*)
    {
        if (xfeq0(owner->get_target_dist()) && owner->can_attack()) {
            return TRUE;
        }
#if IN_JUL19
        return owner->get_target_dist() < flame_radius && cos_to_player > COS_MIN_ANGLE &&
               !is_stuck(owner->get_target_pos(), false) && owner->can_attack();
#else
        return owner->get_target_dist() < flame_radius && cos_to_player > 0.9f &&
               !is_stuck(owner->get_target_pos(), false) && owner->can_attack();
#endif
    }

    U32 run_stream::can_attack(xAnimTransition*, xAnimSingle*)
    {
#if IN_JUL19
        bool result = cos_to_player > COS_MIN_ANGLE && owner->get_target_dist() < attack_radius && owner->can_attack();
#else
        bool result = cos_to_player > 0.9f && owner->get_target_dist() < attack_radius && owner->can_attack();
#endif
        if (result) {
            hChargeAttack = xSndMgrPlay(hChargeAttackGroup, xSnd_FOLLOW, NULL, NULL, owner);
        }
        return result;
    }

    bool run_stream::grabbable(GrabType grabType)
    {
        return grabType != eGrabTypeMrIGroundToss;
    }

#if !IN_JUL19
    void run_stream::turn_before_enter(xAnimPlay*, xAnimState* state)
    {
        xVec3 cross = owner->get_target_dir().cross(owner->frame->mat.at);
        U32 ID;
        if (cross.y <= 0.0f) {
            ID = HASH_LEFT;
        } else {
            ID = HASH_RIGHT;
        }
        for (U32 i = 0; i < state->MultiFile->Count; i++) {
            if (state->MultiFile->Files[i].ID == ID) {
                state->Data = state->MultiFile->Files[i].File;
                return;
            }
        }
    }
#endif

    void run_stream::add_states(xAnimTable* table)
    {
        xAnimTableNewState(table, "RS_L_Attack01", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
        xAnimTableNewState(table, "RS_L_AttackMove01", AnimState_EndLoop, 0x4, 1.0f, NULL, NULL, 0.0f, NULL, NULL,
                           NULL);
#if IN_JUL19
        xAnimTableNewState(table, "RS_T_Recover01", AnimState_EndTransition, 0x8, 1.0f, NULL, NULL, 0.0f, NULL, NULL,
                           NULL);
#else
        xAnimTableNewState(table, "RS_T_Recover01", AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL,
                           NULL);
        xAnimTableNewState(table, "RS_L_Turn01", AnimState_EndLoop, 0x8, 1.0f, NULL, NULL, 0.0f, NULL, NULL,
                           anturn_before_enter);
#endif
    }

    void run_stream::add_transitions(xAnimTable* table)
    {
        xAnimTableNewTransition(table, "RS_L_AttackMove01", "RS_L_Attack01", ancan_attack, NULL, 0, 0, 0.0f, 0.0f, 1,
                                0, 0.1f);
        xAnimTableNewTransition(table, "RS_L_Attack*", "RS_T_Recover01", anattack_timer_done, anattack_finished, 0, 0,
                                0.0f, 0.0f, 1, 0, 0.1f);
        xAnimTableNewTransition(table, "RS_T_Recover01", "RS_L_AttackMove01", ancan_move_attack, anmove_attack,
                                AnimTransition_Default, 0, 0.0f, 0.0f, 1, 0, 0.1f);
        xAnimTableNewTransition(table, "RS_T_Recover01", "RS_L_Attack01", ancan_attack, anattack,
                                AnimTransition_Default, 0, 0.0f, 0.0f, 2, 0, 0.1f);
#if !IN_JUL19
        xAnimTableNewTransition(table, "RS_T_Recover01", "RS_L_Turn01", NULL, anturn_start, AnimTransition_Default, 0,
                                0.0f, 0.0f, 1, 0, 0.1f);
        xAnimTableNewTransition(table, "RS_L_Turn01", "RS_L_AttackMove01", ancan_move_attack, anmove_attack, 0, 0,
                                0.0f, 0.0f, 1, 0, 0.1f);
        xAnimTableNewTransition(table, "RS_L_Turn01", "RS_L_Attack01", ancan_attack, anattack, 0, 0, 0.0f, 0.0f, 2, 0,
                                0.1f);
#endif
    }

    void run_stream::setup()
    {
        npc_move::setup();
        owner->get_parameter("MaxFlameAttackTime", &attack_time, 3.0f);
        owner->get_parameter("FlameRadius", &flame_radius, 10.0f);
        owner->get_parameter("AttackRadius", &attack_radius, 1.5f);
        owner->get_parameter("MoveAttackSpeed", &move_attack_speed, 1.0f);
        default_move_speed = move_speed;
#if !IN_JUL19
        attacking = false;
#endif
        current_attack_time = 0.0f;
        hChargeAttackGroup = xSndMgrGetSoundGroup(xStrHash("ChargeAttack"));
        hChargeAttack = XSNDMGR_INVALID_SND_HANDLE;
    }

    void run_stream::update_player_info()
    {
#if IN_JUL19
        cos_to_player = xabs(owner->get_target_dir().dot(owner->frame->mat.at));
#else
        xVec3 dir = { 0.0f, 0.0f, 0.0f };
        dir.x = owner->get_target_dir_2d().x;
        dir.z = owner->get_target_dir_2d().y;
        cos_to_player = dir.dot(owner->frame->mat.at);
#endif
    }

    void run_stream::enter_state(const behavior_implementation<common>*)
    {
#if !IN_JUL19
        update_player_info();
#endif
        if (can_move_attack(NULL, NULL)) {
            set_state("RS_L_AttackMove01", 0.15f, NULL);
            move_attack(NULL, NULL);
        } else if (can_attack(NULL, NULL)) {
            set_state("RS_L_Attack01", 0.15f, NULL);
            attack(NULL, NULL);
        } else {
#if IN_JUL19
            xVec3 cross = owner->get_target_dir().cross(owner->frame->mat.at);
            if (cross.y <= 0.0f) {
                set_state("RS_L_TurnLeft01", 0.15f, NULL);
            } else {
                set_state("RS_L_TurnRight01", 0.15f, NULL);
            }
#else
            set_state("RS_L_Turn01", 0.15f, NULL);
#endif
        }
    }

    bool run_stream::runnable(F32)
    {
#if IN_JUL19
        update_player_info();
        return can_move_attack(NULL, NULL) || can_attack(NULL, NULL);
#else
        return attacking ||
               (owner->can_attack() &&
                ((owner->get_target_dist() < flame_radius && !is_stuck(owner->get_target_pos(), false)) ||
                 owner->get_target_dist() < attack_radius)) ||
               in_state("RS_T_Recover01", 0.0f, NULL);
#endif
    }

    void run_stream::exit_state()
    {
#if !IN_JUL19
        attacking = false;
#endif
        attacker.exit_state(owner);
        turn_off();
    }

    void run_stream::update(F32 dt)
    {
#if !IN_JUL19
        update_player_info();
#endif
        current_attack_time -= dt;
        if (xEntGetAnimFlags(owner) & 0x4) {
            move_to(owner->get_target_pos(), dt, false, true, true);
        } else if (xEntGetAnimFlags(owner) & 0x8) {
            xVec3 dir = owner->get_target_dir();
            turn_to_face(&dir, dt);
        }
    }
} // namespace zNPC
