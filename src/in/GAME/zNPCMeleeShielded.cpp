#include "xCommon.h"
#include "zNPCMeleeShielded.h"

#include "xEvent.h"
#include "xGrid.h"
#include "xMovePoint.h"
#include "xString.h"
#include "xstransvc.h"
#include "zGrid.h"
#include "xGlobals.h"
#include "zMain.h"
#include "zNPCWeapon.h"
#include "zParticleFXCommon.h"
#include "zPlayer.h"
#include "zShrapnelAsset.h"

#include <string.h>

namespace
{
    void shield_event_wrapper(xBase* from, xBase* to, U32 toEvent, const F32* toParam,
                              xBase* toParamWidget, U32 toParamWidgetID)
    {
        ((zNPC::shield*)to)->ent_system_event(from, to, toEvent, toParam, toParamWidget, toParamWidgetID);
    }

    void set_model_flags(xModelInstance* m, S32 which_piece_min, S32 which_piece_max, U16 flags,
                         bool and_flags)
    {
        S32 i;
        for (i = 0; i < which_piece_min && m != NULL; i++) {
            m = m->Next;
        }

        for (; i <= which_piece_max && m != NULL; i++) {
            if (and_flags == true) {
                m->Flags &= flags;
            } else {
                m->Flags |= flags;
            }
            m = m->Next;
        }
    }
} // namespace

namespace zNPC
{
    static ElectricitySystem::config electricity_config;

    void shield::destroy()
    {
        shielded = false;
        set_model_flags(owner->model, 1, 1, (U16)~(ModelInstance_Render | ModelInstance_Eval), true);
        if (shrapnel != NULL) {
            shrapnel->initCB(shrapnel, owner->model, NULL, NULL);
        }
        xGridRemove(&gridb);
        if (((melee*)owner)->weapon != NULL) {
            ((melee*)owner)->weapon->enable(true);
        }
    }

    bool shield::damage(zCombatDamageInfo& damageInfo)
    {
        if (shielded) {
            if (damageInfo.source != zHS_THROW) {
                damageInfo.damage = 0;
                return true;
            }
            destroy();
            return false;
        }
        return false;
    }

    void shield::setup()
    {
        memset(this, 0, sizeof(xEnt));
        baseType = eBaseTypeNPCShield;
        eventFunc = shield_event_wrapper;
        collType = k_XENT_COLLTYPE_NPC;
        flags = k_XENT_IS_VISIBLE | k_XENT_NO_SHADOW;
        chkby = k_XENT_COLLTYPE_PC;
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
        penby = k_XENT_COLLTYPE_PC;
#endif
        baseFlags = k_XBASE_IS_ENABLED | k_XBASE_IS_ENTITY;
        frame = NULL;
        model = owner->model;
        bound.type = k_XBOUNDTYPE_OBB;

        xVec3 default_lower = { -0.5f, 0.0f, -0.1f };
        xVec3 default_upper = { 0.5f, 1.65f, 0.2f };
        owner->get_parameter("ShieldBoxLower", &bound.box.box.lower, default_lower);
        owner->get_parameter("ShieldBoxUpper", &bound.box.box.upper, default_upper);
        owner->get_parameter("ShieldDamage", &shield_damage, 5);
        bound.mat = &mat;
        xGridBoundInit(&gridb, this);

        const char* name;
        owner->get_parameter("ShieldShrapnel", &name, "ShieldShrapnelFile");
        shrapnel = (zShrapnelAsset*)xSTFindAsset(xStrHash(name));
        shielded = true;
        emit_remaining = 0.0f;
        offset = 1.2f;
        shift = -0.17f;

        electricity_config = ElectricitySystem::default_config;
        electricity_config.emit_rate = 150.0f;
        electricity_config.glow_lifetime = 0.0f;
        electricity_config.lifetime = 0.2f;
        electricity_config.radius = 0.3f;
        electricity_config.size_width_delta_min = electricity_config.size_width_delta_max =
            electricity_config.size_height_delta_min = electricity_config.size_height_delta_max = 3.0f;
    }

    void shield::reset()
    {
        xGridRemove(&gridb);
        shielded = true;
        set_model_flags(owner->model, 1, 1, ModelInstance_Render | ModelInstance_Eval, false);
        emit_remaining = 0.0f;
    }

#if !IN_JUL19
    void shield::kill()
    {
        xGridRemove(&gridb);
    }
#endif

    void shield::get_hit_position(xVec3& pos, xVec3& dir)
    {
        pos = mat.pos;
        dir = mat.at;
        xVec3AddScaled(pos, mat.up, 0.9f);
        xVec3AddScaled(pos, mat.at, -0.2f);
    }

    void shield::player_collide()
    {
        ZPLAYER->Damage(zCombatDamageInfo(this, shield_damage, zHS_MELEE_MID, zHT_GENERAL, xVec3::m_Null,
                                          xVec3::m_Null, xVec3::m_Null));

        xVec3 damage_pos, damage_dir;
        get_hit_position(damage_pos, damage_dir);
#if IN_JUL19
        zParticleFXCommon_EmitEnergyPulse(200.0f, damage_pos, damage_dir, 2.0f, 0.4f, 0.2f);
#else
        zParticleFXCommon_EmitEnergyPulse(200.0f, damage_pos, damage_dir, 2.0f, 0.4f, 0.2f, 0.4f);
#endif
    }

    void shield::ent_system_event(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget,
                                  U32 toParamWidgetID)
    {
        switch (toEvent) {
        case eEventHit:
            if (from == ZPLAYER && (S32)toParam[1] != zHS_THROW) {
                player_collide();
            } else {
                destroy();
            }
            break;
        }
    }

    void shield::update(F32 dt)
    {
        xMat4x3Mul(&mat, (xMat4x3*)&owner->model->Mat[9], (xMat4x3*)owner->model->Mat);
        bound.box.center = mat.pos;
        xQuickCullForBound(&bound.qcd, &bound);
        zGridUpdateEnt(this);

        start = mat.pos + mat.at * shift;
        end = mat.pos + mat.up * offset + mat.at * shift;
        right = mat.right;
#if IN_JUL19
        ElectricitySystem::emit(&start, &end, emit_remaining, dt, &electricity_config, &right);
#else
        ElectricitySystem::emit(&start, &end, emit_remaining, dt, 0x74, 0xFF, 0xFF, &electricity_config, &right);
#endif
    }

    void shield_protect::add_states(xAnimTable* table)
    {
        xAnimTableNewState(table, "SP_L_Run01", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
        xAnimTableNewStateMany(table, "SP_T_BlockStart01", 2, AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f,
                               NULL, NULL, NULL);
        xAnimTableNewStateMany(table, "SP_L_BlockLoop01", 2, AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL,
                               NULL, NULL);
        xAnimTableNewState(table, "SP_T_BlockEnd02", AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL,
                           NULL);
    }

    void shield_protect::add_transitions(xAnimTable* table)
    {
        xAnimTableNewTransition(table, "SP_L_Run01", "SP_T_BlockStart01", anarrived, NULL, 0, 0, 0.0f, 0.0f, 1, 0,
                                0.1f);
        xAnimTableNewTransition(table, "SP_T_BlockStart{#}", "SP_L_BlockLoop@", NULL, NULL, AnimTransition_Default,
                                0, 0.0f, 0.0f, 1, 0, 0.1f);
        xAnimTableNewTransition(table, "SP_T_BlockStart01 SP_L_BlockLoop01", "SP_T_BlockStart02", anhigh_block, NULL,
                                0, 0, 0.0f, 0.0f, 2, 0, 0.1f);
        xAnimTableNewTransition(table, "SP_L_BlockLoop02", "SP_T_BlockEnd02", andont_high_block, NULL, 0, 0, 0.0f,
                                0.0f, 1, 0, 0.1f);
        xAnimTableNewTransition(table, "SP_T_BlockEnd02", "SP_L_BlockLoop01", NULL, NULL, AnimTransition_Default, 0,
                                0.0f, 0.0f, 1, 0, 0.1f);
    }

    void shield_protect::enter_state(const behavior_implementation<common>* prev_behavior)
    {
        set_state("SP_L_Run01", 0.15f, NULL);
    }

    U32 shield_protect::high_block(xAnimTransition* tran, xAnimSingle* anim)
    {
        if (owner->get_target_dist() > high_block_radius) {
            return FALSE;
        }

        ::jump* j = ZPLAYER->GetJump();
        if (j == NULL) {
            return FALSE;
        }

        if (j->State() == FALL_START || j->State() == FALL) {
            return owner->get_target_pos().y - owner->frame->mat.pos.y > high_block_height;
        }
        return TRUE;
    }

    U32 shield_protect::dont_high_block(xAnimTransition* tran, xAnimSingle* anim)
    {
        return !high_block(tran, anim);
    }

    U32 shield_protect::arrived(xAnimTransition* tran, xAnimSingle* anim)
    {
        return have_arrived();
    }

    void shield_protect::update(F32 dt)
    {
        if (!have_arrived()) {
            if (owner->movepoint != NULL) {
                move_to(*owner->movepoint->pos, dt, false, true, true);
            }
        } else {
            face_player(dt, -1.0f);
        }
    }

    void shield_protect::setup()
    {
        owner->get_parameter("HighBlockRadius", &high_block_radius, 10.0f);
        owner->get_parameter("HighBlockHeight", &high_block_height, 6.0f);
        npc_move::setup();
    }

    melee_shielded::melee_shielded() : protect_state(shield_state)
    {
        add_behavior(&protect_state);
        add_behavior(&shield_state);
    }

    void melee_shielded::reset()
    {
        melee::reset();
        if (weapon != NULL) {
            weapon->enable(false);
        }
    }

    void melee_shielded::setup()
    {
        melee::setup();
        if (weapon != NULL) {
            weapon->enable(false);
        }
    }
} // namespace zNPC
