#include "xCommon.h"
#include "zNPCMelee.h"

#include "xEvent.h"
#include "xFX.h"
#include "xMarkerAsset.h"
#include "zOtherAsset.h"
#include "xstransvc.h"
#include "zNPCBotLeap.h"
#include "zShrapnel.h"
#include "xRand.h"
#include "zMain.h"
#include "zCheat.h"
#include "zCombo.h"
#include "zFXRibbonPool.h"
#include "xScene.h"
#include "zGlobals.h"
#include "xModelPipe.h"
#include "zCommonPlayer.h"
#include "zMrIncrediblePlayer.h"
#include "zThrowableSystem.h"
#include "zParticleFXCommon.h"
#include "zNPCArmor.h"
#include "zNPCWeapon.h"
#include "xCollideSweptSphere.h"
#include "xDraw.h"
#include "zSurface.h"
#include "zSplash.h"
#include "zBomb.h"
#include "zNPCTypes.h"
#include "zQuaternion.h"
#include "zHashes.h"
#if IN_JUL19
#include "zBulletTime.h"
#endif

#include <string.h>

F32 sProjBoundShift = 1.5f;

namespace {

void zNPC_ForceEffect(xAnimPlay* play, const char* stateName)
{
    xAnimState* state = xAnimTableGetState(play->Table, stateName);
    if (state) {
        xAnimSingle* single = &play->Single[state->Flags & AnimState_IndexMask];
        xAnimEffect* effect = state->Effects;
        if (effect) {
            effect->Flags |= 0x1;
            effect->Flags |= 0x4;
            EffectSingleStart_ForceEffect(single, effect);
            effect->Flags &= (U16)~0x1;
            effect->Flags &= (U16)~0x4;
        }
    }
}

const xFXRibbon::curve_node ribbon_curve[2] = {
    { 0.0f, { 0xC8, 0xC8, 0xFF, 0x80 }, 1.0f },
    { 1.0f, { 0xFF, 0xFF, 0xFF, 0x00 }, 0.0f }
};

xFXRibbon* initRibbon(xFXRibbon* ribbon)
{
    if (!ribbon) {
        return NULL;
    }

    static xFXRibbon::config_type cfg;
    cfg.flags = 1;
    cfg.blend_src = rwBLENDSRCALPHA;
    cfg.blend_dst = rwBLENDONE;
    cfg.life_time = 0.3f;
    cfg.pivot = 0.5f;
    cfg.curve = ribbon_curve;
    cfg.curve_size = ARRAY_LENGTH(ribbon_curve);
    cfg.raster = xFXRibbon::get_raster("fx_streak1");
    ribbon->set_config(&cfg);
    return ribbon;
}

} // namespace

namespace zNPC
{
#if IN_JUL19
    // GUESSED NAMES: locals
    U32 defend::move_to_defend(xAnimTransition*, xAnimSingle*)
    {
        F32 dist2 = (*xEntGetPos(owner) - position).length2();
        return dist2 > xsqr(0.4f) && owner->get_target_dist() > detect_radius;
    }

    // GUESSED NAMES: args, locals
    U32 defend::has_arrived(xAnimTransition* tran, xAnimSingle* anim)
    {
        F32 dot = owner->frame->mat.at.dot(owner->get_target_dir());
        if (dot > icos(DEG2RAD(30.0f))) {
            return !move_to_defend(tran, anim);
        }
        return false;
    }

    U32 defend::set_anim_speed(xAnimTransition*, xAnimSingle* anim)
    {
        anim->CurrentSpeed = xrand_RandomFloatRange(0.7f, 1.3f);
        return 0;
    }
#endif

    void defend::add_states(xAnimTable* table)
    {
#if IN_JUL19
        xAnimTableNewState(table, "DF_L_Patrol01", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
#endif
        xAnimTableNewState(table, "DF_L_Wait01", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    }

#if IN_JUL19
    void defend::add_transitions(xAnimTable* table)
    {
        xAnimTableNewTransition(table, "DF*", "DF_L_Patrol01", anmove_to_defend, NULL, 0, 0, 0.0f, 0.0f, 1, 0, 0.1f);
        xAnimTableNewTransition(table, "DF_L_Patrol01", "DF_L_Wait01", anhas_arrived, anset_anim_speed, 0, 0, 0.0f,
                                0.0f, 1, 0, 0.1f);
    }

    void defend::setup()
    {
        npc_move::setup();
        position = owner->asset->pos;
        owner->get_parameter("DetectRadius", &detect_radius, 10.0f);
    }
#endif

    void defend::enter_state(const behavior_implementation<common>*)
    {
#if IN_JUL19
        move_to_set = false;
        if (owner->get_target_dist() <= detect_radius) {
            set_state("DF_L_Wait01", 0.15f, NULL);
        } else if ((*xEntGetPos(owner) - position).length2() > 0.01f) {
            set_state("DF_L_Patrol01", 0.15f, NULL);
        } else {
            set_state("DF_L_Wait01", 0.15f, NULL);
        }
#else
        set_state("DF_L_Wait01", 0.15f, NULL);
        owner->model->Anim->Single->CurrentSpeed = xrand_RandomFloatRange(0.7f, 1.3f);
#endif
    }

    void defend::update(F32 dt)
    {
#if IN_JUL19
        if (in_state("DF_L_Patrol01", 0.0f, NULL) && (!has_arrived(NULL, NULL) || !move_to_set)) {
            move_to_set = true;
            move_to(position, dt, false, true, true);
        } else {
            face_player(dt, -1.0f);
        }
#else
        check_movement(dt);
#endif
    }

    bool defend::runnable(F32)
    {
        return true;
    }

    bool defend::grabbable(GrabType grabType)
    {
        return grabType != eGrabTypeMrIGroundToss;
    }

    void home::add_states(xAnimTable* table)
    {
        xAnimTableNewState(table, "HM_L_Run", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
        xAnimTableNewState(table, "HM_L_Wait", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    }

    void home::setup()
    {
        npc_move::setup();
        owner->get_parameter("HomeRadius", &inner_radius_2, 1000.0f);
        owner->get_parameter("HomeOuterRadius", &outer_radius_2, 2.0f * inner_radius_2);
        inner_radius_2 = xsqr(inner_radius_2);
        outer_radius_2 = xsqr(outer_radius_2);
        ran = false;
    }

    void home::reset()
    {
        ran = false;
    }

    void home::enter_state(const behavior_implementation<common>*)
    {
        set_state("HM_L_Run", 0.15f, NULL);
    }

    void home::update(F32 dt)
    {
        if (in_state("HM_L_Run", 0.0f, NULL)) {
            move_to(owner->asset->pos, dt, false, true, true);
        } else {
            face_player(dt, -1.0f);
        }
    }

    bool home::runnable(F32)
    {
        F32 dist2 = (owner->frame->mat.pos - owner->asset->pos).length2();
        F32 player_dist2 = (ZPLAYER->frame->mat.pos - owner->asset->pos).length2();
        if (ran) {
            ran = dist2 > inner_radius_2;
        } else {
            ran = dist2 > outer_radius_2;
        }
        if (!ran && player_dist2 > outer_radius_2) {
            if (in_state("HM_L_Run", 0.0f, NULL)) {
                set_state("HM_L_Wait", 0.15f, NULL);
            }
            ran = true;
        }
        return ran;
    }

    bool patrol_movepoints::system_event(xBase* from, xBase* to, U32 toEvent, const F32* toParam,
                                         xBase* toParamWidget, U32 toParamWidgetID)
    {
        switch (toEvent) {
        case eEventNPCPatrolDelay:
            if (owner->get_current_behavior() == this) {
                delay = toParam[0];
                S32 anim_index = (U8)toParam[1];
                marker = (xMarkerAsset*)toParamWidget;
                char state[30];
                sprintf(state, "PT_L_Delay%02d", anim_index);
                set_state(state, 0.15f, NULL);
            }
            break;
        case eEventNPCNotice:
            alert = true;
            break;
        }
        return npc_move::system_event(from, to, toEvent, toParam, toParamWidget, toParamWidgetID);
    }

    void patrol_movepoints::add_states(xAnimTable* table)
    {
        xAnimTableNewState(table, "PT_L_Patrol01", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
#if !IN_JUL19
        xAnimTableNewState(table, "PT_L_Stuck01", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
#endif
        xAnimTableNewStateMany(table, "PT_L_Delay01", 4, AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL,
                               NULL);
    }

    void patrol_movepoints::exit_state()
    {
        if (!alert && owner->senses.HasTarget()) {
            zEntEvent(owner, owner, eEventNPCAlert);
        }
#if IN_JUL19
        move_to(owner->frame->mat.pos, SECS_PER_VBLANK, false, true, true);
        movepoint = NULL;
#else
        movepoint = NULL;
        move_to(owner->frame->mat.pos, SECS_PER_VBLANK, false, true, true);
#endif
    }

    void patrol_movepoints::update(F32 dt)
    {
        if (delay > 0.0f) {
            delay -= dt;
            if (marker) {
                xVec3 direction = marker->pos - *xEntGetPos(owner);
                turn_to_face(&direction, dt);
            }
            return;
        }

#if IN_JUL19
        if (!in_state("PT_L_Patrol01", 0.0f, NULL)) {
            set_state("PT_L_Patrol01", 0.15f, NULL);
        }

        if (movepoint) {
            if (have_arrived()) {
                zEntEvent(movepoint, eEventArrive);
                S32 index = movepoint->asset->numPoints * xurand();
                if (movepoint->asset->numPoints == 0) {
                    movepoint = NULL;
                } else {
                    movepoint = movepoint->nodes[index];
                    move_to(*movepoint->pos, dt, false, true, true);
                }
            } else {
                move_to(*movepoint->pos, dt, false, true, true);
            }
        }
#else
        bool stuck = is_stuck(*movepoint->pos, false);
        if (stuck) {
            if (!in_state("PT_L_Stuck01", 0.0f, NULL)) {
                set_state("PT_L_Stuck01", 0.15f, NULL);
            }
        } else {
            if (!in_state("PT_L_Patrol01", 0.0f, NULL)) {
                set_state("PT_L_Patrol01", 0.15f, NULL);
            }
        }

        if (entered) {
            entered = false;
            move_to(*movepoint->pos, dt, false, true, true);
        } else if (movepoint) {
            if (have_arrived()) {
                zEntEvent(movepoint, eEventArrive);
                if (!movepoint || movepoint->asset->numPoints == 0) {
                    movepoint = NULL;
                } else {
                    S32 index = movepoint->asset->numPoints * xurand();
                    if (movepoint == movepoint->nodes[index]) {
                        movepoint = NULL;
                    } else {
                        movepoint = movepoint->nodes[index];
                        move_to(*movepoint->pos, dt, false, true, true);
                    }
                }
            } else if (stuck) {
                check_movement(dt);
            } else {
                move_to(*movepoint->pos, dt, false, true, true);
            }
        }
#endif
    }

    void patrol_movepoints::enter_state(const behavior_implementation<common>*)
    {
        if (movepoint) {
            set_state("PT_L_Patrol01", 0.15f, NULL);
#if !IN_JUL19
            entered = true;
#endif
        }
        delay = 0.0f;
    }

    void patrol_movepoints::reset()
    {
        move::reset();
        can_patrol = true;
        alert = false;
        movepoint = owner->movepoint;
    }

    void patrol_movepoints::setup()
    {
        npc_move::setup();
        owner->get_parameter("PatrolStopOnDetect", &stop_on_detect, true);
        movepoint = owner->movepoint;
        can_patrol = true;
        alert = false;
    }

    bool patrol_movepoints::runnable(F32)
    {
        bool result = false;
#if IN_JUL19
        if (can_patrol && movepoint && (!owner->senses.HasTarget() || !stop_on_detect) && !alert &&
            !is_stuck(*movepoint->pos, false)) {
#else
        if (can_patrol && movepoint && (!owner->senses.HasTarget() || !stop_on_detect) && !alert) {
#endif
            result = true;
        }
        return result;
    }

    bool patrol_movepoints::grabbable(GrabType grabType)
    {
        return grabType != eGrabTypeMrIGroundToss;
    }

    U32 busy::set_anim_speed(xAnimTransition*, xAnimSingle* anim)
    {
        anim->CurrentSpeed = xrand_RandomFloatRange(0.7f, 1.3f);
        return 0;
    }

    U32 busy::is_player_detected(xAnimTransition*, xAnimSingle*)
    {
        return owner->senses.HasTarget() || alert;
    }

    void busy::add_states(xAnimTable* table)
    {
        xAnimTableNewStateMany(table, "BU_L_Wait01", 4, AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL,
                               NULL);
        xAnimTableNewStateMany(table, "BU_T_Alert01", 4, AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL,
                               NULL, NULL);
    }

    void busy::add_transitions(xAnimTable* table)
    {
        xAnimTableNewTransition(table, "BU_L_Wait{#}", "BU_T_Alert@", anis_player_detected, anset_anim_speed, 0, 0,
                                0.0f, 0.0f, 1, 0, 0.1f);
    }

    void busy::exit_state()
    {
        if (!alert) {
            zEntEvent(owner, owner, eEventNPCAlert);
        }
    }

    void busy::update(F32 dt)
    {
        char state[30];
        sprintf(state, "BU_T_Alert%02d", play_wait);
        if (in_state(state, dt, NULL)) {
            xVec3 direction_to_player = ZPLAYER->frame->mat.pos - owner->frame->mat.pos;
            turn_to_face(&direction_to_player, dt);
        }
    }

    void busy::enter_state(const behavior_implementation<common>*)
    {
#if !IN_JUL19
        if (owner->senses.HasTarget() || alert) {
            char state[30];
            sprintf(state, "BU_T_Alert%02d", play_wait);
            set_state(state, 0.15f, NULL);
        } else {
#endif
            char state[30];
            sprintf(state, "BU_L_Wait%02d", play_wait);
            set_state(state, 0.15f, NULL);
            F32 speed = xrand_RandomFloatRange(0.7f, 1.3f);
            owner->model->Anim->Single->CurrentSpeed = speed;
            owner->model->Anim->Single->State->Speed = speed;
#if !IN_JUL19
        }
#endif
    }

    void busy::setup()
    {
        move::setup();
        can_be_busy = true;
        owner->get_parameter("BusyAnimIndex", &play_wait, 0);
        alert = false;
        if (play_wait == 0) {
            enabled = false;
        } else {
            enabled = true;
        }
    }

    void busy::reset()
    {
        alert = false;
        can_be_busy = true;
    }

    bool busy::runnable(F32 dt)
    {
        if (!enabled || !can_be_busy) {
            return false;
        }
#if IN_JUL19
        if (owner->senses.HasTarget() || alert) {
#else
        if (owner->get_current_behavior() == this && (owner->senses.HasTarget() || alert)) {
#endif
            char state[30];
            sprintf(state, "BU_L_Wait%02d", play_wait);
            if (!in_state(state, 0.0f, NULL)) {
                sprintf(state, "BU_T_Alert%02d", play_wait);
                if (!in_state(state, dt, NULL)) {
                    can_be_busy = false;
                    return false;
                }
            }
        }
        return true;
    }

    bool busy::grabbable(GrabType grabType)
    {
        return grabType != eGrabTypeMrIGroundToss;
    }

    bool busy::system_event(xBase*, xBase*, U32 toEvent, const F32*, xBase*, U32)
    {
        switch (toEvent) {
        case eEventNPCNotice:
            alert = true;
            break;
        }
        return false;
    }

    void scramble::add_states(xAnimTable* table)
    {
        xAnimTableNewStateMany(table, "SC_T_Action01", 4, AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL,
                               NULL, NULL);
        xAnimTableNewState(table, "SC_L_Move01", AnimState_EndLoop, 1, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
        xAnimTableNewState(table, "SC_L_Turn", AnimState_EndLoop, 1, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    }

    void scramble::enter_state(const behavior_implementation<common>*)
    {
        zEntEvent(owner, eEventNPCScrambleAlert);
        set_state("SC_L_Move01", 0.15f, NULL);
    }

    void scramble::exit_state()
    {
        owner->get_combat();
        if (performed_action) {
            zEntEvent(owner, eEventNPCScrambleActionEnd);
        }
    }

    void scramble::update(F32 dt)
    {
        move_to(pointer->loc, dt, false, true, true);
        if (have_arrived()) {
            char state[30];
            sprintf(state, "SC_T_Action%02d", play_anim);
            if (!been_done && !in_state(state, 0.0f, NULL) && !in_state("SC_L_Turn", 0.0f, NULL)) {
                set_state("SC_L_Turn", 0.15f, NULL);
            }
            xVec3 direction = { isin(DEG2RAD(pointer->yaw)), 0.0f, icos(DEG2RAD(pointer->yaw)) };
            turn_to_face(&direction, dt);
            if (direction.dot(owner->frame->mat.at) > icos(DEG2RAD(1.0f)) && !performed_action) {
                zEntEvent(owner, eEventNPCScrambleActionBegin);
                performed_action = true;
                set_state(state, 0.15f, NULL);
            }
        }
    }

    void scramble::setup()
    {
        npc_move::setup();
        pointer = NULL;
        been_done = false;
        performed_action = false;
        owner->get_parameter("ScrambleAnimIndex", &play_anim, 0);
        const char* pointer_name;
        owner->get_parameter("ScramblePointer", &pointer_name, "");
        U32 pointer_id = xStrHash(pointer_name);
        if (pointer_id) {
            pointer = (pointer_asset*)xSTFindAsset(pointer_id);
        }
        enabled = pointer && play_anim;
    }

    void scramble::reset()
    {
        been_done = false;
        performed_action = false;
    }

    bool scramble::runnable(F32 dt)
    {
        char state[30];
        sprintf(state, "SC_T_Action%02d", play_anim);
        if (in_state(state, 0.0f, NULL) && !in_state(state, dt, NULL)) {
            been_done = true;
        }
        return enabled && owner->senses.HasTarget() && !been_done && !is_stuck(pointer->loc, false);
    }

    bool scramble::grabbable(GrabType grabType)
    {
        return grabType != eGrabTypeMrIGroundToss;
    }

    static light_dust::config dust_config;

    void npc_jump::add_states(xAnimTable* table)
    {
        xAnimTableNewState(table, "JP_T_JumpStart01", AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL,
                           NULL);
        xAnimTableNewState(table, "JP_L_JumpCycle01", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
        xAnimTableNewState(table, "JP_L_JumpFall01", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
        xAnimTableNewState(table, "JP_T_JumpLand01", AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL,
                           NULL);
    }

    void npc_jump::add_transitions(xAnimTable* table)
    {
        xAnimTableNewTransition(table, "JP_T_JumpStart01", "JP_L_JumpCycle01", NULL, NULL, AnimTransition_Default, 0,
                                0.0f, 0.0f, 6, 0, 0.0f);
        xAnimTableNewTransition(table, "JP_L_JumpCycle01", "JP_L_JumpFall01", anpast_jump_apex, NULL, 0, 0, 0.0f,
                                0.0f, 6, 0, 0.1f);
        xAnimTableNewTransition(table, "JP*", "JP_T_JumpLand01", annot_in_jump, anland_cb, 0, 0, 0.0f, 0.0f, 6, 0,
                                0.0f);
    }

    void npc_jump::setup()
    {
        dust_config = light_dust::default_config;
        dust_config.emit_rate = 400.0f;
        dust_config.emit_rate = 400.0f;
        dust_config.fade_start = 0.2f;
        dust_config.glow = 0.3f;
        dust_config.max_life = 0.4f;
        dust_config.min_life = 0.4f;
        dust_config.size_delta = 2.0f;
        dust_config.slow = 40.0f;
        dust_config.slow = 40.0f;
        dust_config.velocity_min = 10.0f;
        dust_config.velocity_max = 10.0f;
        owner->get_parameter("FaceJumpDirection", &face_dir, true);
        npc_move::setup();
        dust_emit_remaining = 0.0f;
        dust_time = 0.0f;
    }

    bool npc_jump::runnable(F32 dt)
    {
        return get_jump() || in_state("JP_T_JumpLand01", dt, NULL);
    }

    void npc_jump::update(F32 dt)
    {
        jump_update(dt, face_dir);
        dust_time -= dt;
        if (dust_time > 0.0f) {
            light_dust::emit(owner->frame->mat.pos, owner->frame->mat.up, dust_emit_remaining, g_O3, dt,
                             &dust_config);
        }
    }

    void npc_jump::enter_state(const behavior_implementation<common>*)
    {
        set_state("JP_T_JumpStart01", 0.15f, NULL);
    }

    U32 npc_jump::land_cb(xAnimTransition*, xAnimSingle*)
    {
        dust_time = 0.1f;
        return 0;
    }

    U32 npc_jump::not_in_jump(xAnimTransition*, xAnimSingle*)
    {
        return get_jump() == NULL;
    }

    U32 npc_jump::past_jump_apex(xAnimTransition*, xAnimSingle*)
    {
        jump* j = get_jump();
        return j && j->past_apex();
    }

    bool npc_jump::grabbable(GrabType grabType)
    {
        if (grabType == eGrabTypeElastigirl) {
            return true;
        }
        return false;
    }

    void bot_jump::add_states(xAnimTable* table)
    {
        xAnimTableNewState(table, "BJ_L_Start01", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
        xAnimTableNewState(table, "BJ_L_Fall01", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
        xAnimTableNewState(table, "BJ_T_Land01", AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL,
                           NULL);
    }

    void bot_jump::add_transitions(xAnimTable* table)
    {
        xAnimTableNewTransition(table, "BJ_L_Start01", "BJ_L_Fall01", anpast_jump_apex, NULL, 0, 0, 0.0f, 0.0f, 6, 0,
                                0.5f);
        xAnimTableNewTransition(table, "BJ_L_Fall01", "BJ_T_Land01", annot_in_jump, anland_cb, 0, 0, 0.0f, 0.0f, 6, 0,
                                0.1f);
    }

    U32 bot_jump::land_cb(xAnimTransition*, xAnimSingle*)
    {
        if (land_shrapnel) {
            land_shrapnel->initCB(land_shrapnel, owner->model, NULL, NULL);
        }
        return 0;
    }

    bool bot_jump::runnable(F32 dt)
    {
        return get_jump() || in_state("BJ_T_Land01", dt, NULL);
    }

    void bot_jump::update(F32 dt)
    {
        jump_update(dt, false);
    }

    void bot_jump::enter_state(const behavior_implementation<common>*)
    {
        set_state("BJ_L_Start01", 0.15f, NULL);
    }

    void bot_jump::setup()
    {
        const char* name;
        owner->get_parameter("LandShrapnel", &name, NULL);
        if (name) {
            land_shrapnel = (zShrapnelAsset*)xSTFindAsset(xStrHash(name));
        } else {
            land_shrapnel = NULL;
        }
        npc_move::setup();
    }

    U32 bot_jump::past_jump_apex(xAnimTransition*, xAnimSingle*)
    {
        jump* j = get_jump();
        return j && j->past_apex();
    }

    U32 bot_jump::not_in_jump(xAnimTransition*, xAnimSingle*)
    {
        return get_jump() == NULL;
    }

    bool bot_jump::grabbable(GrabType grabType)
    {
        if (grabType == eGrabTypeElastigirl) {
            return true;
        }
        return false;
    }

    U32 run_attack::wait_cb(xAnimTransition*, xAnimSingle*)
    {
        current_wait_time = wait_time;
        return 0;
    }

    void run_attack::random_chooser(xAnimPlay*, xAnimState* state)
    {
        if (!state->MultiFile || !state->MultiFile->Count) {
            return;
        }

        F32 total = 0.0f;
        for (U32 i = 0; i < state->MultiFile->Count; i++) {
            total += state->MultiFile->Files[i].ID;
        }

        F32 value = total * xurand();
        total = 0.0f;
        for (U32 i = 0; i < state->MultiFile->Count; i++) {
            total += state->MultiFile->Files[i].ID;
            if (value <= total) {
                state->Data = state->MultiFile->Files[i].File;
                return;
            }
        }
    }

    U32 run_attack::is_player_attackable(xAnimTransition*, xAnimSingle*)
    {
        return (!has_attacked || player_attackable) && current_wait_time <= 0.0f;
    }

    U32 run_attack::player_hit(xAnimTransition*, xAnimSingle*)
    {
        zCombat* combat = owner->get_combat();
        for (S32 i = 0; i < combat->hitObjectCount; i++) {
            if (combat->hitObjects[i] == ZPLAYER) {
                return TRUE;
            }
        }
        return FALSE;
    }

    U32 run_attack::player_attackable_above(xAnimTransition*, xAnimSingle*)
    {
        return player_above && player_attackable;
    }

    U32 run_attack::set_dance(xAnimTransition*, xAnimSingle*)
    {
        dancing = true;
        return 0;
    }

    U32 run_attack::done_dance(xAnimTransition*, xAnimSingle*)
    {
        dancing = false;
        return 0;
    }

    void run_attack::add_states(xAnimTable* table)
    {
        xAnimTableNewState(table, "RA_T_Attack", AnimState_EndTransition, 0x4000000, 1.0f, NULL, NULL, 0.0f, NULL,
                           NULL, NULL);
        xAnimTableNewState(table, "RA_L_AttackWait", AnimState_EndLoop, 0x18, 1.0f, NULL, NULL, 0.0f, NULL, NULL,
                           anrandom_chooser);
        xAnimTableNewState(table, "RA_T_AttackUp", AnimState_EndTransition, 0x4000000, 1.0f, NULL, NULL, 0.0f, NULL,
                           NULL, anrandom_chooser);
        xAnimTableNewState(table, "RA_T_StopAttack", AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL,
                           NULL);
        xAnimTableNewState(table, "RA_T_VictoryDance", AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL,
                           NULL, NULL);
    }

    void run_attack::add_transitions(xAnimTable* table)
    {
        xAnimTableNewTransition(table, "RA_T_VictoryDance", "RA_T_Attack", anis_player_attackable, andone_dance,
                                AnimTransition_Default, 0, 0.0f, 0.0f, 2, 0, 0.1f);
        xAnimTableNewTransition(table, "RA_T_VictoryDance", "RA_L_AttackWait", NULL, andone_dance,
                                AnimTransition_Default, 0, 0.0f, 0.0f, 1, 0, 0.1f);
        xAnimTableNewTransition(table, "RA_L_AttackWait", "RA_T_Attack", anis_player_attackable, NULL, 0, 0, 0.0f,
                                0.0f, 1, 0, 0.1f);
        xAnimTableNewTransition(table, "RA_T_Attack*", "RA_L_AttackWait", NULL, anwait_cb, AnimTransition_Default, 0,
                                0.0f, 0.0f, 0, 0, 0.1f);
        xAnimTableNewTransition(table, "RA_T_Attack", "RA_T_AttackUp", anplayer_attackable_above, NULL,
                                AnimTransition_Default, 0, 0.0f, 0.0f, 4, 0, 0.1f);
        xAnimTableNewTransition(table, "RA_T_Attack*", "RA_T_StopAttack", anplayer_hit, anset_dance, 0, 0, 0.0f, 0.0f,
                                7, 0, 0.1f);
        xAnimTableNewTransition(table, "RA_T_StopAttack", "RA_T_VictoryDance", NULL, NULL, AnimTransition_Default, 0,
                                0.0f, 0.0f, 8, 0, 0.1f);
        xAnimTableNewTransition(table, "RA_L_AttackWait", "RA_T_AttackUp", anplayer_attackable_above, NULL, 0, 0,
                                0.0f, 0.0f, 2, 0, 0.1f);
        xAnimTableNewTransition(table, "RA_L_AttackWait", "RA_T_AttackUp", anplayer_attackable_above, NULL, 0, 0,
                                0.0f, 0.0f, 7, 0, 0.1f);
        xAnimTableNewTransition(table, "RA_T_*", "RA_T_AttackUp", anplayer_attackable_above, NULL,
                                AnimTransition_Default, 0, 0.0f, 0.0f, 9, 0, 0.1f);
    }

    void run_attack::enter_state(const behavior_implementation<common>*)
    {
        set_state("RA_L_AttackWait", 0.15f, NULL);
        owner->attack();
        entered = true;
        current_wait_time = start_attack_delay;
        has_attacked = false;
    }

    void run_attack::exit_state()
    {
        entered = false;
        dancing = false;
        owner->finished_attack();
    }

    void run_attack::update(F32 dt)
    {
        current_wait_time -= dt;
        if (!has_attacked && (xEntGetAnimFlags(owner) & 0x4000000)) {
            has_attacked = true;
        }
        if (xEntGetAnimFlags(owner) & 0x8) {
            face_player(dt, -1.0f);
        }
    }

    void run_attack::setup()
    {
        dancing = false;
        move::setup();
        owner->get_parameter("AttackStartDelay", &start_attack_delay, 0.25f);
        owner->get_parameter("AttackWaitTime", &wait_time, 1.0f);
        owner->get_parameter("AttackRadius", &attack_radius, 1.5f);
        owner->get_parameter("AboveAttackRadius", &above_attack_radius, 4.0f);
        min_speed = move_speed;
    }

    void run_attack::reset()
    {
        dancing = false;
        move::reset();
    }

    bool run_attack::runnable(F32 dt)
    {
        if (owner->get_target_dir().y > 1.8f) {
            player_above = true;
        } else {
            player_above = false;
        }
        if (player_above && owner->get_target_dist() < above_attack_radius) {
            player_attackable = true;
#if IN_JUL19
        } else if (!player_above && owner->get_target_dist() < attack_radius) {
#else
        } else if (!player_above && owner->get_target_dist_2d() < attack_radius) {
#endif
            player_attackable = true;
        } else {
            player_attackable = false;
        }
#if IN_JUL19
        bool attack = owner->get_target_dist() < attack_radius && (owner->can_attack() || entered);
#else
        bool attack = player_attackable && (owner->can_attack() || entered);
#endif
        return attack || in_state("RA_T_Attack", dt, NULL) || in_state("RA_T_AttackUp", dt, NULL) ||
               in_state("RA_T_StopAttack", dt, NULL) || in_state("RA_T_VictoryDance", dt, NULL) || dancing ||
               (!has_attacked && in_state("RA_L_AttackWait", 0.0f, NULL));
    }

    bool run_attack::grabbable(GrabType grabType)
    {
        return grabType != eGrabTypeMrIGroundToss;
    }

    void stuck::add_states(xAnimTable* table)
    {
        xAnimTableNewState(table, "ST_L_Wait01", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    }

    void stuck::enter_state(const behavior_implementation<common>*)
    {
        set_state("ST_L_Wait01", 0.15f, NULL);
        F32 speed = xrand_RandomFloatRange(0.7f, 1.3f);
        owner->model->Anim->Single->CurrentSpeed = speed;
        owner->model->Anim->Single->State->Speed = speed;
    }

    bool stuck::runnable(F32)
    {
#if IN_JUL19
        if (((zMrIncrediblePlayer*)ZPLAYER)->GetGrabbedObject() == owner) {
#else
        if (ZPLAYER->GetCarriedEntity() == owner) {
#endif
            return false;
        }
        return is_stuck();
    }

    bool stuck::grabbable(GrabType grabType)
    {
        return grabType != eGrabTypeMrIGroundToss;
    }

    void stuck::update(F32 dt)
    {
        check_movement(dt);
        face_player(dt, -1.0f);
    }

    void on_edge::add_states(xAnimTable* table)
    {
        xAnimTableNewState(table, "OE_L_Wait01", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    }

    void on_edge::enter_state(const behavior_implementation<common>*)
    {
        set_state("OE_L_Wait01", 0.15f, NULL);
    }

    bool on_edge::runnable(F32)
    {
        return stopped_on_edge();
    }

    bool on_edge::grabbable(GrabType grabType)
    {
        return grabType != eGrabTypeMrIGroundToss;
    }

    void on_edge::update(F32 dt)
    {
        check_movement(dt);
        face_player(dt, -1.0f);
    }

    void taunt::setup()
    {
        player_hit = false;
    }

    void taunt::reset()
    {
        player_hit = false;
    }

    bool taunt::system_event(xBase*, xBase*, U32 toEvent, const F32*, xBase*, U32)
    {
        switch (toEvent) {
        case eEventPlayerHit:
            player_hit = true;
            break;
        }
        return false;
    }

    void taunt::add_states(xAnimTable* table)
    {
        xAnimTableNewState(table, "TA_T_Taunt01", AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL,
                           NULL);
    }

    void taunt::exit_state()
    {
        player_hit = false;
    }

    void taunt::enter_state(const behavior_implementation<common>*)
    {
        set_state("TA_T_Taunt01", 0.15f, NULL);
    }

    bool taunt::runnable(F32 dt)
    {
        if (in_state("TA_T_Taunt01", 0.0f, NULL)) {
            return in_state("TA_T_Taunt01", dt, NULL);
        }
        return player_hit;
    }

    bool taunt::grabbable(GrabType grabType)
    {
        return grabType != eGrabTypeMrIGroundToss;
    }

    void back_away::add_states(xAnimTable* table)
    {
        xAnimTableNewState(table, "BA_L_WalkBackwards01", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL,
                           NULL);
    }

    void back_away::reset()
    {
        ran = false;
    }

    void back_away::setup()
    {
        npc_move::setup();
        ran = false;
        owner->get_parameter("BackAwaySpeed", &move_speed, 1.0f);
        owner->get_parameter("ChaseRadius", &too_close_radius, 6.0f);
        owner->get_parameter("TooCloseRadius", &too_close_radius, too_close_radius);
        owner->get_parameter("BackAwayRadius", &too_far_radius, 100.0f);
    }

    void back_away::enter_state(const behavior_implementation<common>*)
    {
        set_state("BA_L_WalkBackwards01", 0.15f, NULL);
    }

    bool back_away::runnable(F32)
    {
        F32 use_too_close_radius = too_close_radius;
        F32 use_too_far_radius = too_far_radius;
        if (ran) {
            use_too_close_radius -= 0.5f;
            use_too_far_radius += 0.5f;
        }
        ran = owner->get_target_dist() > use_too_close_radius && owner->get_target_dist() < use_too_far_radius &&
              !is_stuck(owner->get_target_pos(), true);
        return ran;
    }

    bool back_away::grabbable(GrabType grabType)
    {
        return grabType != eGrabTypeMrIGroundToss;
    }

    void back_away::update(F32 dt)
    {
        move_away_from(owner->get_target_pos(), dt);
    }

    void chase_base::setup()
    {
        npc_move::setup();
        owner->get_parameter("ChaseRadius", &detect_radius, 10.0f);
        owner->get_parameter("AttackRadius", &chase_radius, 1.5f);
    }

    bool chase_base::runnable(F32)
    {
        return owner->get_target_dist() < detect_radius && owner->get_target_dist() > chase_radius &&
               !is_stuck(owner->get_target_pos(), false);
    }

    void chase::add_states(xAnimTable* table)
    {
        xAnimTableNewState(table, "CS_L_Run01", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    }

    void chase::enter_state(const behavior_implementation<common>*)
    {
        set_state("CS_L_Run01", 0.15f, NULL);
    }

    void chase::update(F32 dt)
    {
        move_to(owner->get_target_pos(), dt, false, true, true);
    }

    bool chase::grabbable(GrabType grabType)
    {
        return grabType != eGrabTypeMrIGroundToss;
    }

    void double_chase::setup()
    {
        chase::setup();
        owner->get_parameter("DetectRadius", &detect_radius2, 25.0f);
        owner->get_parameter("ShootAttackRadius", &chase_radius2, 20.0f);
    }

    bool double_chase::runnable(F32 dt)
    {
        return chase::runnable(dt) || (owner->senses.HasTarget() && owner->get_target_dist() > chase_radius2 &&
                                       !is_stuck(owner->get_target_pos(), false));
    }

    // UNUSED: needed to match (speculative code)
    void anim_chase::add_states(xAnimTable* table)
    {
        xAnimTableNewState(table, "AC_T_Start01", AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL,
                           NULL);
        xAnimTableNewState(table, "AC_L_Run01", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    }

    void slow_approach::add_states(xAnimTable* table)
    {
        xAnimTableNewState(table, "SA_L_Walk01", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    }

    void slow_approach::enter_state(const behavior_implementation<common>*)
    {
        set_state("SA_L_Walk01", 0.15f, NULL);
    }

    void slow_approach::setup()
    {
        npc_move::setup();
        owner->get_parameter("AproachSpeed", &move_speed, 2.0f);
        owner->get_parameter("ApproachRadius", &approach_radius, 6.0f);
        owner->get_parameter("AttackRadius", &too_close_radius, 2.0f);
    }

    void slow_approach::update(F32 dt)
    {
        move_to(owner->get_target_pos(), dt, false, true, true);
    }

    bool slow_approach::runnable(F32 dt)
    {
        xVec3 player_velocity = (ZPLAYER->frame->mat.pos - ZPLAYER->frame->oldmat.pos) / dt;
        F32 use_away_speed = 1.0f;
        F32 use_approach_radius = approach_radius;
        if (owner->get_current_behavior() == this) {
            use_approach_radius += 0.5f;
            use_away_speed = 1.5f;
        }
        return owner->get_target_dist() < use_approach_radius && owner->get_target_dist() > too_close_radius &&
               player_velocity.dot(owner->frame->mat.at) < use_away_speed &&
               !is_stuck(owner->get_target_pos(), false);
    }

    bool slow_approach::grabbable(GrabType grabType)
    {
        return grabType != eGrabTypeMrIGroundToss;
    }

    static bool sProjDrawCenter;
    static bool sProjDrawBounds;
    static bool sProjDrawVel;
    static bool sProjDrawRotation;
    static F32 sProjBlendTime = 0.15f;
    static F32 sProjBlendSpeed = 1.0f / sProjBlendTime;
    static F32 sProjBounceBouncy = 0.65f;
    static F32 sProjBounceTransBouncy = 0.15f;
    static F32 sProjFrictionBouncy = 75.0f;
    static F32 sProjVelMultiplierBouncy = 1.35f;
    static F32 sProjAirResist = 0.02f;
    static F32 sProjBounce = 0.25f;
    static F32 sProjBounceTrans = 0.3f;
    static F32 sProjFriction = 100.0f;
    static F32 sProjLimbGrav = 7.5f;
    static F32 sProjMaxAngAccel = 10000015.0f;
    static F32 sProjMaxAngVel = 15.0f;
    static F32 sProjLerpSpeed = 1.0f;
    static F32 sProjMinVel2 = xsqr(7.0f);
    static F32 sProjMinVelY = 5.0f;
    static F32 sProjNPCGravity = 35.0f;
    static F32 sProjNPCHeight = 2.0f;
    static F32 sProjNPCRadius = 0.45f;
    static F32 sProjThrowVelAngle = 0.254f;
    static F32 sProjDropVelMag = 5.6f;
    static F32 sProjDropVelAngle = 0.464f;
#if IN_JUL19
    static F32 sProjVelMultiplier = 1.0f;
#endif
    static F32 sProjBoundResetSpeed = 1.0f;
    static F32 sProjNPCFallThru = 1.0f;

    S32 projectile::staticFlags;
    xVec3 projectile::rootOffset[2][2];
    xQuat projectile::rootQuat[2][2];

    void projectile::localToWaist(xVec3* local, xVec3* world)
    {
        xVec3 offset;
        xVec3Copy(&offset, world);
        xVec3SubFrom(&offset, &((xMat4x3*)owner->model->Mat)[3].pos);
        local->x = xVec3Dot(&offset, &((xMat4x3*)owner->model->Mat)[3].right);
        local->y = xVec3Dot(&offset, &((xMat4x3*)owner->model->Mat)[3].up);
        local->z = xVec3Dot(&offset, &((xMat4x3*)owner->model->Mat)[3].at);
    }

    void projectile::reset_position(bool checkRay)
    {
        xVec3 local, sum;
        xVec3Init(&sum, 0.28f, 1.56f, -0.97f);
        localToWaist(&local, &((xMat4x3*)owner->model->Mat)[7].pos);
        xVec3AddTo(&sum, &local);
        localToWaist(&local, &((xMat4x3*)owner->model->Mat)[12].pos);
        xVec3AddTo(&sum, &local);
        localToWaist(&local, &((xMat4x3*)owner->model->Mat)[18].pos);
        xVec3AddTo(&sum, &local);
        localToWaist(&local, &((xMat4x3*)owner->model->Mat)[30].pos);
        xVec3AddTo(&sum, &local);

        if (sum.x > 0.0f) {
            if (sum.z > sum.x) {
                reset_position(1, 1, checkRay);
            } else if (sum.z < -sum.x) {
                reset_position(0, 0, checkRay);
            } else {
                reset_position(1, 0, checkRay);
            }
        } else if (sum.z > -sum.x) {
            reset_position(1, 1, checkRay);
        } else if (sum.z < sum.x) {
            reset_position(0, 0, checkRay);
        } else {
            reset_position(0, 1, checkRay);
        }
    }

    void projectile::reset_position(S32 b1, S32 b2, bool checkRay)
    {
        xMat4x3Mul((xMat4x3*)owner->model->Mat, (xMat4x3*)owner->model->Mat + 2, (xMat4x3*)owner->model->Mat);

        xMat3x3 ori;
        xQuatToMat(&rootQuat[b1][b2], &ori);
        xMat3x3Mul((xMat3x3*)owner->model->Mat, &ori, (xMat3x3*)owner->model->Mat);

        xVec3 offset;
        xVec3Copy(&offset, &rootOffset[b1][b2]);
        xMat3x3RMulVec(&offset, (xMat3x3*)owner->model->Mat, &offset);
        xVec3AddTo(&((xMat4x3*)owner->model->Mat)->pos, &offset);
        xMat4x3Copy(&owner->frame->mat, (xMat4x3*)owner->model->Mat);

        if (checkRay) {
            ray_check_from_player();
        }

        xVec3Init(&centerVel, 0.0f, 0.0f, 0.0f);
        xVec3Copy(&centerPos, &owner->frame->mat.pos);
        xVec3AddScaled(&centerPos, &owner->frame->mat.up, 0.5f * sProjNPCHeight);

        bilinear[0] = b1;
        bilinear[1] = b2;
        owner->model->Anim->Single->BilinearLerp[0] = bilinear[0];
        owner->model->Anim->Single->BilinearLerp[1] = bilinear[1];
        owner->model->Anim->Single->Blend->BilinearLerp[0] = bilinear[0];
        owner->model->Anim->Single->Blend->BilinearLerp[1] = bilinear[1];

        if (b1 == 0 && b2 == 0) {
            xVec3AddScaled(&centerPos, &owner->frame->mat.at, -1.0f);
        } else if (b1 == 1 && b2 == 1) {
            xVec3AddScaled(&centerPos, &owner->frame->mat.at, 1.0f);
        } else if (b1 == 0 && b2 == 1) {
            xVec3AddScaled(&centerPos, &owner->frame->mat.right, -1.0f);
        } else {
            xVec3AddScaled(&centerPos, &owner->frame->mat.right, 1.0f);
        }

        flags |= 0x100;
    }

    void projectile::ray_check_from_player()
    {
        xVec3 dir;
        xVec3Sub(&dir, &owner->frame->mat.pos, xBoundCenter(&ZPLAYER->bound));
        xVec3AddScaled(&dir, &owner->frame->mat.up, 0.5f * sProjNPCHeight);

        F32 len = xVec3Length(&dir);
        if (len < EPSILON) {
            return;
        }

        xVec3SMulBy(&dir, 1.0f / len);

        xRay3 ray;
        xCollis rayCollis;
        rayCollis.flags = k_HIT_CALC_DIST;
        xVec3Copy(&ray.origin, xBoundCenter(&ZPLAYER->bound));
        xVec3Copy(&ray.dir, &dir);
        ray.max_t = len + sProjNPCRadius;
        ray.min_t = 0.0f;
        ray.flags = XRAY3_USE_MIN | XRAY3_USE_MAX;
        xRayHitsSceneFlags(globals.sceneCur, &ray, &rayCollis, k_XENT_COLLTYPE_PC,
                           k_XENT_COLLTYPE_STAT | k_XENT_COLLTYPE_DYN | k_XENT_COLLTYPE_ENV);
        if (rayCollis.flags & k_HIT_IT) {
            xVec3AddScaled(&owner->frame->mat.pos, &ray.dir, -sProjNPCRadius - (ray.max_t - rayCollis.dist));
        }
        xVec3Copy(&((xMat4x3*)owner->model->Mat)->pos, &owner->frame->mat.pos);
    }

    void projectile::enter_state(const behavior_implementation<common>*)
    {
        if (!(flags & 0x100)) {
            xVec3Init(&centerVel, 0.0f, 0.0f, 0.0f);
            xVec3Copy(&centerPos, &owner->frame->mat.pos);
            xVec3AddScaled(&centerPos, &owner->frame->mat.up, 0.5f * sProjNPCHeight);
        }
        flags &= ~0x100;

        xVec3Init(&owner->frame->vel, 0.0f, 0.0f, 0.0f);
        angVel = 0.0f;
        xVec3Init(&rotVec, 0.0f, 0.0f, 0.0f);

        if (!in_state("PR_L_Flying01", 0.0f, NULL)) {
            set_state("PR_L_Flying01", 0.15f, NULL);
        }
    }

    void projectile::exit_state()
    {
        flags &= ~0xc00;
        owner->chkby |= k_XENT_COLLTYPE_NPC;
        owner->bound_offset.y = default_bound_offset;
        owner->commonFlags.hurtByPlayer = false;

#if !IN_JUL19
        if (ribbon) {
            zFXRibbonPoolDelete(ribbon);
            ribbon = NULL;
        }
#endif
    }

    void projectile::reset()
    {
        flags &= ~0x61;
        for (xModelInstance* it = owner->model; it; it = it->Next) {
            it->Pipe.Flags &= ~eBRIGHT;
        }
        initial_damage();
    }

    void projectile::add_states(xAnimTable* table)
    {
        xAnimTableNewState(table, "PR_L_Flying01", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
        xAnimTableNewState(table, "PR_T_LandBack01", 0, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
        xAnimTableNewState(table, "PR_T_LandLeft01", 0, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
        xAnimTableNewState(table, "PR_T_LandRight01", 0, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
        xAnimTableNewState(table, "PR_T_LandFront01", 0, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
        xAnimTableNewState(table, "PR_T_Getup01", AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL,
                           NULL);
        xAnimTableNewState(table, "PR_T_Getup02", AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL,
                           NULL);
        xAnimTableNewState(table, "PR_T_Getup03", AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL,
                           NULL);
    }

    void projectile::add_transitions(xAnimTable*)
    {
    }

    void projectile::setHurtAndRewardFlags(zCombatDamageInfo& damageInfo)
    {
        if (ZPLAYER == damageInfo.from) {
            owner->commonFlags.hurtByPlayer = true;
            owner->commonFlags.shouldGivePower = true;
            return;
        }

        xBase* source = damageInfo.from;
        if (source && source->baseType == eBaseTypeNPC) {
            if (((common*)source)->commonFlags.hurtByPlayer) {
                owner->commonFlags.hurtByPlayer = true;
                owner->commonFlags.shouldGivePower = true;
            } else {
                owner->commonFlags.hurtByPlayer = false;
                owner->commonFlags.shouldGivePower = false;
            }
        } else {
            owner->commonFlags.hurtByPlayer = false;
            owner->commonFlags.shouldGivePower = false;
        }
    }

    bool projectile::damage(zCombatDamageInfo& damageInfo)
    {
#if IN_JUL19
        zCombat* combat = owner->get_combat();
        if (damageInfo.source != zHS_MELEE_UP && damageInfo.source != zHS_MELEE_BACK &&
            damageInfo.source != zHS_THROW && combat->currentHitPoints - damageInfo.damage > 0) {
            return false;
        }
#else
        if (gCheatExtraShrapnel && deathFrag && deathFrag->initCB) {
            deathFrag->initCB(deathFrag, owner->model, &damageInfo.knockback, NULL);
        }

        behavior* current = owner->get_current_behavior();
        zCombat* combat = owner->get_combat();
        if (damageInfo.source != zHS_MELEE_UP && damageInfo.source != zHS_MELEE_BACK &&
            damageInfo.source != zHS_THROW && this != current && combat->currentHitPoints - damageInfo.damage > 0) {
            return false;
        }

        if (this == current && damageInfo.from == ZPLAYER) {
            zCombo_Add(0.0f, eComboType_NonDecreasing);
        }
#endif

        carry* bhvr = (carry*)owner->get_behavior(xStrHash("carry"));
        if (bhvr && bhvr->entered && damageInfo.from != ZPLAYER) {
            return false;
        }

        if (combat->currentHitPoints <= 0) {
            if (!(flags & 0x20)) {
                if (!(flags & 0x1) || (flags & 0x18) != 0x8) {
#if !IN_JUL19
                    zNPC_ForceEffect(owner->model->Anim, "TD_T_HitMelee01");
#endif
                    set_state("PR_L_Flying01", 0.15f, NULL);
                }
                flags &= ~0x18;
                flags |= 0x29;
#if IN_JUL19
                owner->chkby &= (U8)~k_XENT_COLLTYPE_PC;
#endif
                setHurtAndRewardFlags(damageInfo);
                if (owner->navigation_behavior) {
                    owner->navigation_behavior->remove();
                }
            }
        } else {
            if (!(flags & 0x1) || !(flags & 0x8)) {
#if !IN_JUL19
                zNPC_ForceEffect(owner->model->Anim, "TD_T_HitMelee01");
#endif
                set_state("PR_L_Flying01", 0.15f, NULL);
            }
            setHurtAndRewardFlags(damageInfo);
            if (owner->navigation_behavior) {
                owner->navigation_behavior->remove();
            }
            flags &= ~0x18;
            flags |= 0x9;
        }

        owner->chkby &= (U8)~k_XENT_COLLTYPE_NPC;
        xVec3Copy(&vel, &damageInfo.knockback);

        if (flags & 0x20) {
            F32 speedAwaySquared = xsqr(vel.x) + xsqr(vel.z);
            if (deathType == eDeathType_Fade) {
                if (damageInfo.source == zHS_THROW) {
                    flags |= 0x200;
#if IN_JUL19
                } else if (speedAwaySquared >= xsqr(7.0f) && deathFrag && deathFrag->initCB) {
#else
                } else if ((speedAwaySquared >= xsqr(7.0f) || gCheatExtraShrapnel) && deathFrag &&
                           deathFrag->initCB) {
#endif
                    deathFrag->initCB(deathFrag, owner->model, &vel, NULL);
                }
            }
        }

        if (damageInfo.source != zHS_THROW && hitFrag && hitFrag->initCB) {
            hitFrag->initCB(hitFrag, owner->model, &vel, NULL);
        }

#if IN_JUL19
        xVec3SMulBy(&vel, sProjVelMultiplier);
#else
        if (gCheatBouncyHenchmen) {
            xVec3SMulBy(&vel, sProjVelMultiplierBouncy);
        }
#endif

        if (!ribbon) {
            ribbon = initRibbon(zFXRibbonPoolNew());
        }

        return false;
    }

    bool projectile::system_event(xBase*, xBase*, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32)
    {
        switch (toEvent) {
        case eEventControlOff:
#if !IN_JUL19
            if (owner == toParamWidget) {
#endif
                flags |= 0x40;
                xVec3Copy(&rotVec, &((xMat4x3*)owner->model->Mat)->pos);
                owner->chkby &= (U8)~k_XENT_COLLTYPE_PC;
#if !IN_JUL19
            }
#endif
            break;
        case eEventControlOn:
#if !IN_JUL19
            if (owner == toParamWidget) {
#endif
                flags &= ~0x40;
                angVel = 0.0f;
                xVec3Init(&rotVec, 0.0f, 0.0f, 0.0f);
                owner->chkby |= k_XENT_COLLTYPE_PC;
                if (toParam) {
                    xVec3Init(&vel, toParam[0], toParam[1], toParam[2]);
                } else {
                    xVec3Init(&vel, 0.0f, 0.0f, 0.0f);
                }
#if !IN_JUL19
            }
#endif
            break;
        case eEventLaunchNPC: {
            pointer_asset* pointer = (pointer_asset*)toParamWidget;
            if (pointer && pointer->valid()) {
                xMat3x3 mat;
                xMat3x3Euler(&mat, DEG2RAD(pointer->yaw), DEG2RAD(pointer->pitch), DEG2RAD(pointer->roll));
                initial_velocity = mat.at * toParam[0];
                zCombatDamage(owner, zCombatDamageInfo(ZPLAYER, 1, zHS_THROW, zHT_GENERAL, initial_velocity,
                                                       xVec3::m_Null, xVec3::m_Null));
            }
            break;
        }
        }
        return false;
    }

    void projectile::set_state_landing(const xVec3& world_contact_pos)
    {
        flags &= ~0x18;
        flags |= 0x10;
        owner->bound_offset.y = default_bound_offset - sProjBoundShift;
        flags |= 0x800;

        if (!(flags & 0x20)) {
            if (zCombatGetFrom(owner)->currentHitPoints <= 0) {
                flags |= 0x20;
            }

#if IN_JUL19
            if (!owner->navigation_behavior || !owner->navigation_behavior->add()) {
                flags |= 0x20;
            }
#else
            if (!owner->navigation_behavior) {
                flags |= 0x20;
            } else {
                S32 submesh, triangle = NO_TRIANGLE;
                navigation_mesh* mesh =
                    owner->navigation_behavior->find_mesh_for_position(owner->frame->mat.pos, triangle, submesh);
                if (!mesh) {
                    flags |= 0x20;
                } else if (xabs(mesh->get_height(submesh, triangle, owner->frame->mat.pos) -
                                owner->frame->mat.pos.y) > 0.5f ||
                           !owner->navigation_behavior->add()) {
                    flags |= 0x20;
                }
            }
#endif

            if (flags & 0x20) {
                owner->chkby &= (U8)~k_XENT_COLLTYPE_PC;
                if (owner->navigation_behavior) {
                    owner->navigation_behavior->remove();
                }
            }
        }

        if ((flags & 0x20) && deathType == eDeathType_Explode) {
            koTimer = 0.0f;
        } else {
            koTimer = koTime;
        }

        zFXRibbonPoolDelete(ribbon);
        ribbon = NULL;

        bool flipYaw = false;
        F32 atY = owner->frame->mat.at.y;
        F32 rightY = owner->frame->mat.right.y;
        if (atY > 0.0f) {
            if (rightY > 0.0f) {
                if (atY < rightY) {
                    set_state("PR_T_LandLeft01", sProjBlendTime, NULL);
                } else {
                    set_state("PR_T_LandFront01", sProjBlendTime, NULL);
                }
            } else if (atY < -rightY) {
                set_state("PR_T_LandRight01", sProjBlendTime, NULL);
            } else {
                set_state("PR_T_LandFront01", sProjBlendTime, NULL);
            }
        } else if (rightY > 0.0f) {
            if (-atY < rightY) {
                set_state("PR_T_LandLeft01", sProjBlendTime, NULL);
            } else {
                set_state("PR_T_LandBack01", sProjBlendTime, NULL);
                flipYaw = true;
            }
        } else if (atY > rightY) {
            set_state("PR_T_LandRight01", sProjBlendTime, NULL);
        } else {
            set_state("PR_T_LandBack01", sProjBlendTime, NULL);
            flipYaw = true;
        }

        xMat3x3 newMat;
        xVec3Init(&newMat.up, 0.0f, 1.0f, 0.0f);
        xVec3Init(&newMat.at, -owner->frame->mat.up.x, 0.0f, -owner->frame->mat.up.z);
        F32 len = xVec3Length(&newMat.at);
        if (len < EPSILON) {
            xVec3Copy(&newMat.at, &owner->frame->mat.at);
        } else {
            xVec3SMulBy(&newMat.at, 1.0f / len);
        }
        xVec3Cross(&newMat.right, &newMat.up, &newMat.at);
        if (flipYaw) {
            xVec3Inv(&newMat.right, &newMat.right);
            xVec3Inv(&newMat.at, &newMat.at);
        }

        xQuatFromMat(&blendFromOri, &owner->frame->mat);
        xVec3Copy(&blendFromPos, &owner->frame->mat.pos);
        xQuatFromMat(&blendToOri, &newMat);
        xVec3Copy(&blendToPos, &world_contact_pos);

        if (sProjBlendTime < EPSILON) {
            sProjBlendSpeed = 1.0f;
            blendFactor = 1.0f;
        } else {
            sProjBlendSpeed = 1.0f / sProjBlendTime;
            blendFactor = 0.0f;
        }
    }

    bool projectile::runnable(F32 dt)
    {
        if ((in_state("PR_T_Getup03", 0.0f, NULL) && !in_state("PR_T_Getup03", dt, NULL)) ||
            (in_state("PR_T_Getup02", 0.0f, NULL) && !in_state("PR_T_Getup02", dt, NULL)) ||
            (in_state("PR_T_Getup01", 0.0f, NULL) && !in_state("PR_T_Getup01", dt, NULL))) {
            flags &= ~0x1;
        }
        return flags & 0x1;
    }

    bool projectile::grabbable(GrabType grabType)
    {
        if (flags & 0x20) {
            return false;
        }
        if (grabType == eGrabTypeElastigirl) {
            return true;
        }
        if (grabType == eGrabTypeMrIStanding) {
            return false;
        }
        if ((flags & 0x18) == 0x10 && (flags & 0x80)) {
            return true;
        }
        return false;
    }

    void projectile::update(F32 dt)
    {
        if (!(flags & 0x20) && zCombatGetFrom(owner)->currentHitPoints <= 0) {
            flags |= 0x220;
#if IN_JUL19
            owner->chkby &= (U8)~k_XENT_COLLTYPE_PC;
#endif
            if (owner->navigation_behavior) {
                owner->navigation_behavior->remove();
            }
        }

        xSweptSphere sws;

        if (flags & 0x400) {
            F32 diff = default_bound_offset - owner->bound_offset.y;
            owner->bound_offset.y += CLAMP(diff, -sProjBoundResetSpeed * dt, sProjBoundResetSpeed * dt);
            if (default_bound_offset == owner->bound_offset.y ||
                (default_bound_offset != owner->bound_offset.y &&
                 xeq(default_bound_offset / owner->bound_offset.y, 1.0f, EPSILON))) {
                owner->bound_offset.y = default_bound_offset;
                flags &= ~0xc00;
            }
        }

        owner->frame->mode &= ~(k_XENT_SET_DPOS | k_XENT_SET_VEL);
        owner->frame->mode |= k_XENT_SET_POS;

        if ((flags & 0x18) == 0x10) {
            if (!(flags & 0x80)) {
                if (owner->model->Anim->Single->CurrentSpeed < EPSILON) {
                    flags |= 0x80;
                }
            } else {
                koTimer -= dt;
                if (koTimer <= 0.0f) {
                    if (flags & 0x20) {
                        if (deathType == eDeathType_Explode && deathFrag) {
                            deathFrag->initCB(deathFrag, owner->model, &vel, NULL);
                        }
                        owner->kill();
                    } else if (in_state("PR_T_LandBack01", 0.0f, NULL)) {
                        flags |= 0x400;
                        set_state("PR_T_Getup03", 0.15f, NULL);
                    } else if (xrand_RandomInt32() & 1) {
                        flags |= 0x400;
                        set_state("PR_T_Getup01", 0.15f, NULL);
                    } else {
                        flags |= 0x400;
                        set_state("PR_T_Getup02", 0.15f, NULL);
                    }
                    flags &= ~0x80;
                } else if (flags & 0x20) {
                    F32 percent = koTimer / koTime;
                    owner->set_shadow_strength(percent);
                    for (xModelInstance* it = owner->model; it; it = it->Next) {
                        it->Alpha = percent;
                        it->BlueMultiplier = percent;
                        it->RedMultiplier = percent;
                        it->GreenMultiplier = percent;
                        it->Scale.x = 1.0f;
                        it->Scale.y = percent;
                        it->Scale.z = 1.0f;
                        it->Flags |= ModelInstance_ExternalColor;
                        it->Pipe.Flags |= ePIPEZBUFFER_ZFIRST | eBRIGHT;
                    }
                }
            }

            if (blendFactor >= 1.0f) {
                return;
            }

            blendFactor += sProjBlendSpeed * dt;
            if (blendFactor >= 1.0f) {
                xQuatToMat(&blendToOri, &owner->frame->mat);
                xVec3Copy(&owner->frame->mat.pos, &blendToPos);
            } else {
                xQuat ori;
                xQuatSlerp(&ori, &blendFromOri, &blendToOri, blendFactor);
                xQuatToMat(&ori, &owner->frame->mat);
                xVec3SMul(&owner->frame->mat.pos, &blendFromPos, 1.0f - blendFactor);
                xVec3AddScaled(&owner->frame->mat.pos, &blendToPos, blendFactor);
            }
            return;
        }

        if (ribbon) {
            xMat4x3 boneInWorld;
            xMat4x3Mul(&boneInWorld, (xMat4x3*)owner->model->Mat + (waistBone + 1), (xMat4x3*)owner->model->Mat);
            ribbon->insert(boneInWorld.pos, boneInWorld.right, 1.0f, 1.0f, 0);
        }

        if (flags & 0x40) {
            xVec3Copy(&vel, &owner->frame->mat.pos);
            xVec3AddScaled(&vel, &owner->frame->mat.up, 0.5f * sProjNPCHeight);
            xVec3SubFrom(&vel, &rotVec);
            xVec3SMulBy(&vel, 1.0f / dt);
            xVec3Copy(&rotVec, &owner->frame->mat.pos);
            xVec3AddScaled(&rotVec, &owner->frame->mat.up, 0.5f * sProjNPCHeight);
        } else {
            vel.y -= sProjNPCGravity * dt;

            F32 timeLeft = dt;
            S32 numIter = 0, rc;

            xVec3 pos[2];
            xVec3Copy(&pos[0], &owner->frame->mat.pos);
            xVec3AddScaled(&pos[0], &owner->frame->mat.up, 0.5f * sProjNPCHeight);
            xVec3Copy(&pos[1], &pos[0]);
            xVec3AddScaled(&pos[1], &vel, dt);

            while (timeLeft > 0.0f && numIter < 3) {
                memset(&sws, 0, sizeof(sws));
                xSweptSpherePrepare(&sws, &pos[0], &pos[1], sProjNPCRadius);

#if IN_JUL19
                U32 previousFlags = xClumpColl_SetFilterFlags(0, 12, 12);
#else
                U32 previousFlags;
                bool npcInvisibleCollisionHack = xglobals->sceneCur->sceneID == IDTAG('F','T','0','3');
                if (npcInvisibleCollisionHack) {
                    previousFlags = xClumpColl_SetFilterFlags(0, 12, 12);
                }
#endif

                rc = xSweptSphereToNPC(&sws, xglobals->sceneCur, owner, k_XENT_COLLTYPE_NPC) |
                     (xSweptSphereToStatDyn(&sws, xglobals->sceneCur, owner, k_XENT_COLLTYPE_NPC, 0) |
                      xSweptSphereToEnv(&sws, xglobals->sceneCur->env));

#if IN_JUL19
                xClumpColl_RestoreFilterFlags(previousFlags);
#else
                if (npcInvisibleCollisionHack) {
                    xClumpColl_RestoreFilterFlags(previousFlags);
                }
#endif

                if (!rc) {
                    timeLeft = -1.0f;
                } else {
                    xSweptSphereGetResults(&sws);

                    F32 normComp, transferComp;
#if !IN_JUL19
                    xBase* basePtr = (xBase*)sws.optr;
#endif
                    S32 isNPC;

#if !IN_JUL19
                    if (basePtr && ((xEnt*)basePtr)->model && ((xEnt*)basePtr)->model->Surf) {
                        zSurfAssetIN* asset = ((zSurfaceProps*)((xEnt*)basePtr)->model->Surf->moprops)->asset;
                        if (asset->damage_amount > 0 && asset->damage_type == zHS_FIRE) {
                            owner->kill();
                            return;
                        }
                        if (asset->swimmable_surface) {
                            owner->kill();
                            zSplashEmit(0, sws.worldContact);
                            return;
                        }
                    }
#endif

                    normComp = xVec3Dot(&sws.worldNormal, &vel);
                    xVec3AddScaled(&vel, &sws.worldNormal, -normComp);
                    F32 len = xVec3Length(&vel);
                    transferComp = 0.0f;
                    isNPC = 0;

#if IN_JUL19
                    if (sws.optr) {
                        xBase* basePtr = (xBase*)sws.optr;
#else
                    if (basePtr) {
#endif
                        xVec3 hitVel;
                        xVec3SMul(&hitVel, &sws.worldNormal, normComp);

                        S32 damage = 15;
                        if (damageToDo > 0) {
                            damage = damageToDo;
                            damageToDo = 0;
                        }

#if IN_JUL19
                        zCombatDamage((xEnt*)basePtr, zCombatDamageInfo(owner, damage, zHS_THROW, zHT_GENERAL, hitVel,
                                                                        sws.worldSpaceContact, xVec3::m_Null));
#else
                        zCombatDamage((xEnt*)basePtr, zCombatDamageInfo(owner, damage, zHS_THROW, zHT_GENERAL, hitVel,
                                                                        sws.worldContact, xVec3::m_Null));
#endif

                        if (owner->commonFlags.hurtByPlayer) {
                            zCombo_Add(1.5f, eComboType_Throw);
                            S32 powerMult = zCombo_GetPowerMult();
                            ZPLAYER->GiveIncrediPower(2 * powerMult, false);
                        }

                        if (basePtr->baseType == eBaseTypeNPC && ((base*)basePtr)->get_type() != NPC_TYPE_TANK) {
                            isNPC = 1;
                            normComp *= -sProjNPCFallThru;
                        }
                    }

#if !IN_JUL19
                    sphere_damage(owner, sws.worldContact, 0.5f, 0, 5, 0, 0.0f, 0.0f);
#endif

                    if (len > EPSILON) {
#if IN_JUL19
                        F32 newParComp = len - sProjFriction * dt;
                        if (newParComp < 0.0f) {
                            newParComp = 0.0f;
                        }
                        transferComp = newParComp * sProjBounceTrans;
#else
                        F32 newParComp;
                        if (gCheatBouncyHenchmen) {
                            newParComp = len - sProjFrictionBouncy * dt;
                        } else {
                            newParComp = len - sProjFriction * dt;
                        }
                        if (newParComp < 0.0f) {
                            newParComp = 0.0f;
                        }
                        if (gCheatBouncyHenchmen) {
                            transferComp = newParComp * sProjBounceTransBouncy;
                        } else {
                            transferComp = newParComp * sProjBounceTrans;
                        }
#endif
                        newParComp -= transferComp;
                        xVec3SMulBy(&vel, newParComp / len);
                    }

#if IN_JUL19
                    xVec3AddScaled(&vel, &sws.worldNormal, -normComp * sProjBounce + transferComp);
#else
                    if (gCheatBouncyHenchmen) {
                        xVec3AddScaled(&vel, &sws.worldNormal, -normComp * sProjBounceBouncy + transferComp);
                    } else {
                        xVec3AddScaled(&vel, &sws.worldNormal, -normComp * sProjBounce + transferComp);
                    }

                    if (gCheatExtraShrapnel && deathFrag && deathFrag->initCB) {
                        deathFrag->initCB(deathFrag, owner->model, &vel, NULL);
                    }
#endif

                    if (sws.curdist > sws.dist - EPSILON) {
                        timeLeft = -1.0f;
                        xVec3Copy(&pos[1], &sws.worldPos);
                    } else {
                        if (flags & 0x200) {
                            owner->imminent_death();
                        }

                        if (!isNPC && sws.worldNormal.y > M_SQRT1_2 &&
                            (xVec3Length2(&vel) < sProjMinVel2 || vel.y < sProjMinVelY)) {
                            set_state_landing(sws.worldContact);
                            return;
                        }

                        timeLeft *= 1.0f - sws.curdist / sws.dist;
                        xVec3Copy(&pos[0], &sws.worldPos);
                        xVec3Copy(&pos[1], &pos[0]);
                        xVec3AddScaled(&pos[1], &vel, timeLeft);

                        F32 speedAwaySquared = xsqr(vel.x) + xsqr(vel.z);
                        if ((flags & 0x200) && speedAwaySquared >= 0.0f && deathFrag && deathFrag->initCB) {
                            deathFrag->initCB(deathFrag, owner->model, &vel, NULL);
                        }
                        flags &= ~0x200;
                    }
#if !IN_JUL19
                    numIter++;
#endif
                }
#if IN_JUL19
                numIter++;
#endif
            }

            if (numIter == 3) {
                if (deathFrag && deathFrag->initCB) {
                    deathFrag->initCB(deathFrag, owner->model, &vel, NULL);
                }
                set_state_landing(sws.worldContact);
            }

            xVec3Copy(&owner->frame->mat.pos, &pos[1]);
            xVec3AddScaled(&owner->frame->mat.pos, &owner->frame->mat.up, 0.5f * -sProjNPCHeight);

            xMat3x3 rot;
            F32 len = xVec3Length(&vel);
            xVec3 velDir;
            xVec3Copy(&velDir, &vel);
            if (len > EPSILON) {
                xVec3SMulBy(&velDir, 1.0f / len);
            }

            xVec3 velFlat;
            xVec3Copy(&velFlat, &vel);
            xVec3AddScaled(&velFlat, &owner->frame->mat.up, -xVec3Dot(&owner->frame->mat.up, &velFlat));

            xVec3 cross;
            F32 ang;
            F32 flatLen = xVec3Length(&velFlat);
            if (flatLen < EPSILON) {
                xVec3Copy(&cross, &owner->frame->mat.right);
                ang = M_PI_2;
            } else {
                xVec3SMulBy(&velFlat, 1.0f / flatLen);
                xVec3Cross(&cross, &velFlat, &velDir);
                ang = xasin(xVec3Normalize(&cross, &cross));
            }

            if (xVec3Dot(&cross, &rotVec) < 0.0f) {
                xVec3Inv(&cross, &cross);
                ang = -ang;
            }

            F32 maxAngVel = dt * (angVel + sProjMaxAngAccel * dt);
            F32 minAngVel = dt * (angVel - sProjMaxAngAccel * dt);
            if (ang > maxAngVel) {
                ang = maxAngVel;
            }
            if (ang < minAngVel) {
                ang = minAngVel;
            }

            F32 maxAng = sProjMaxAngVel * dt;
            if (ang > maxAng) {
                ang = maxAng;
            }
            if (ang < -maxAng) {
                ang = -maxAng;
            }

            xMat3x3Rot(&rot, &cross, ang);
            angVel = ang / dt;
            if (angVel < 0.0f) {
                angVel = -angVel;
            }
            xVec3Copy(&rotVec, &cross);

            xVec3 center;
            xVec3Copy(&center, &owner->frame->mat.pos);
            xVec3AddScaled(&center, &owner->frame->mat.up, 0.5f * sProjNPCHeight);

            if (sProjDrawBounds) {
                xDrawSetColor(g_RED);
                xDrawSphere(&center, sProjNPCRadius);
            }
            if (sProjDrawVel) {
                xDrawSetColor(g_BLUE);
                xDrawArrow(&center, &vel, false, 1.0f);
            }
            if (sProjDrawRotation) {
                xDrawSetColor(g_BLUE);
                xDrawArrow(&center, &rotVec, false, angVel);
            }

            xMat3x3Mul(&owner->frame->mat, &owner->frame->mat, &rot);
            xVec3AddScaled(&center, &owner->frame->mat.up, 0.5f * -sProjNPCHeight);
            xVec3Copy(&owner->frame->mat.pos, &center);
        }

        if (!(flags & 0x2)) {
            xVec3 axis[2];
            xVec3SMul(&axis[0], &owner->frame->mat.at, -M_SQRT1_2);
            xVec3AddScaled(&axis[0], &owner->frame->mat.right, -M_SQRT1_2);
            xVec3SMul(&axis[1], &owner->frame->mat.at, -M_SQRT1_2);
            xVec3AddScaled(&axis[1], &owner->frame->mat.right, M_SQRT1_2);

            xVec3 oldCenter;
            xVec3Copy(&oldCenter, &centerPos);
            centerVel.y -= sProjLimbGrav * dt;
            xVec3AddScaled(&centerPos, &centerVel, dt * (1.0f - sProjAirResist));

            xVec3 offset;
            xVec3Sub(&offset, &centerPos, &owner->frame->mat.pos);
            xVec3AddScaled(&offset, &owner->frame->mat.up, 0.5f * -sProjNPCHeight);

            F32 offsetLen = xVec3Length(&offset);
            if (offsetLen > 1.0f) {
                xVec3SMulBy(&offset, 1.0f / offsetLen);
                xVec3Add(&centerPos, &offset, &owner->frame->mat.pos);
                xVec3AddScaled(&centerPos, &owner->frame->mat.up, 0.5f * sProjNPCHeight);
            }

            xVec3Sub(&centerVel, &centerPos, &oldCenter);
            xVec3SMulBy(&centerVel, 1.0f / dt);

            if (sProjDrawCenter) {
                xDrawSetColor(g_BLUE);
                xDrawSphere(&centerPos, sProjNPCRadius);
            }

            bilinear[0] = -0.5f * xVec3Dot(&offset, &axis[0]) + 0.5f;
            bilinear[1] = -0.5f * xVec3Dot(&offset, &axis[1]) + 0.5f;
        }

        F32 lerpDiff = bilinear[0] - owner->model->Anim->Single->BilinearLerp[0];
        if (lerpDiff < -sProjLerpSpeed) {
            lerpDiff = -sProjLerpSpeed;
        }
        if (lerpDiff > sProjLerpSpeed) {
            lerpDiff = sProjLerpSpeed;
        }
        owner->model->Anim->Single->BilinearLerp[0] += lerpDiff;
        owner->model->Anim->Single->Blend->BilinearLerp[0] = owner->model->Anim->Single->BilinearLerp[0];

        lerpDiff = bilinear[1] - owner->model->Anim->Single->BilinearLerp[1];
        if (lerpDiff < -sProjLerpSpeed) {
            lerpDiff = -sProjLerpSpeed;
        }
        if (lerpDiff > sProjLerpSpeed) {
            lerpDiff = sProjLerpSpeed;
        }
        owner->model->Anim->Single->BilinearLerp[1] += lerpDiff;
        owner->model->Anim->Single->Blend->BilinearLerp[1] = owner->model->Anim->Single->BilinearLerp[1];
    }

    void projectile::setup()
    {
        move::setup();
        flags = 0;

        const char* shrapnelName;
        owner->get_parameter("DeathShrapnel", &shrapnelName, "");
        if (strcmp(shrapnelName, "") != 0) {
            deathFrag = (zShrapnelAsset*)xSTFindAsset(xStrHash(shrapnelName));
        } else {
            deathFrag = NULL;
        }

        owner->get_parameter("ProjectileHitShrapnel", &shrapnelName, "");
        if (strcmp(shrapnelName, "") != 0) {
            hitFrag = (zShrapnelAsset*)xSTFindAsset(xStrHash(shrapnelName));
        } else {
            hitFrag = NULL;
        }

        owner->get_parameter("KOTime", &koTime, 1.0f);

        bool explode;
        owner->get_parameter("Explode", &explode, false);
        if (explode) {
            deathType = eDeathType_Explode;
        } else {
            deathType = eDeathType_Fade;
        }

        waistBone = 2;

        if (!(staticFlags & 0x1)) {
            xAnimState* astate = xAnimTableGetState(owner->model->Anim->Table, "PR_L_Flying01");
            for (S32 i = 0; i < 2; i++) {
                for (S32 j = 0; j < 2; j++) {
                    F32 lerps[2];
                    lerps[0] = i;
                    lerps[1] = j;
                    xVec3 tranArray[64];
                    xQuat quatArray[64];
                    xAnimFileEval(astate->Data, 0.0f, lerps, 0, tranArray, quatArray);
                    xQuatCopy(&rootQuat[i][j], &quatArray[1]);
                    xVec3Inv(&rootOffset[i][j], &tranArray[1]);
                }
            }
            staticFlags |= 0x1;
        }

        default_bound_offset = owner->bound_offset.y;

        const char* pointer_name;
        owner->get_parameter("InitialDirection", &pointer_name, "");
        U32 pointer_id = xStrHash(pointer_name);
        pointer_asset* pointer = pointer_id ? (pointer_asset*)xSTFindAsset(pointer_id) : NULL;
        if (pointer && pointer->valid()) {
            xMat3x3 mat;
            xMat3x3Euler(&mat, DEG2RAD(pointer->yaw), DEG2RAD(pointer->pitch), DEG2RAD(pointer->roll));
            F32 speed;
            owner->get_parameter("InitialSpeed", &speed, 20.0f);
            initial_velocity = mat.at * speed;
            flags |= 0x1000;
        } else {
            flags &= ~0x1000;
        }

        initial_damage();
    }

    void projectile::initial_damage()
    {
        if (flags & 0x1000) {
            zCombatDamage(owner, zCombatDamageInfo(ZPLAYER, 1, zHS_THROW, zHT_GENERAL, initial_velocity,
                                                   xVec3::m_Null, xVec3::m_Null));
        }
    }

    U32 is_throw_beginning(xAnimTransition*, xAnimSingle*, void*)
    {
        zCommonPlayer* player = (zCommonPlayer*)ZPLAYER;
        return xStrHash("CarryThrowBegin02") == player->model->Anim->Single->State->ID;
    }

    U32 is_throw_ending(xAnimTransition*, xAnimSingle*, void*)
    {
        zCommonPlayer* player = (zCommonPlayer*)ZPLAYER;
        return xStrHash("CarryThrow02") == player->model->Anim->Single->State->ID;
    }

    U32 is_player_walking(xAnimTransition*, xAnimSingle*, void*)
    {
        return ((zCommonPlayer*)ZPLAYER)->GetSpeed() != 0;
    }

    U32 is_player_stopped(xAnimTransition*, xAnimSingle*, void*)
    {
        return ((zCommonPlayer*)ZPLAYER)->GetSpeed() == 0;
    }

    U32 throw_done(xAnimTransition*, xAnimSingle*, void* object)
    {
        zMrIncrediblePlayer* player = (zMrIncrediblePlayer*)ZPLAYER;
        common* npc = (common*)object;
        projectile* proj = (projectile*)npc->get_behavior(xStrHash("projectile"));
        carry* bhvr = (carry*)npc->get_behavior(xStrHash("carry"));
        F32 angle;
        xVec3 hitVel;
        if (bhvr->throwTarget) {
            angle = zThrowableSystemGetLaunchPointAngle(ZPLAYER, npc, bhvr->throwTarget,
                                                        xBoundCenter(&bhvr->throwTarget->bound), &g_O3);
#if IN_JUL19
            xVec3Sub(&hitVel, xBoundCenter(&bhvr->throwTarget->bound), xBoundCenter(&npc->bound));
#else
            xVec3Sub(&hitVel, xBoundCenter(&bhvr->throwTarget->bound), &((xMat4x3*)npc->model->Mat)->pos);
#endif
            hitVel.y = 0.0f;
            xVec3Normalize(&hitVel, &hitVel);
            bhvr->throwTarget = NULL;
        } else {
            angle = sProjThrowVelAngle;
            xVec3Copy(&hitVel, &((xMat4x3*)player->model->Mat)->at);
        }

        F32 throwVelMag = zThrowableSystemGetLaunchVelocity(npc);
        F32 atVel = throwVelMag * icos(angle);
        F32 upVel = throwVelMag * isin(angle);
        xVec3SMulBy(&hitVel, atVel);
        hitVel.y += upVel;
        zCombatDamage(npc, zCombatDamageInfo(player, zCombatGetFrom(npc)->currentHitPoints, zHS_THROW, zHT_GENERAL,
                                             hitVel, xVec3::m_Null, xVec3::m_Null));
        zCombo_Add(1.5f, eComboType_Throw);
        S32 powerMult = zCombo_GetPowerMult();
        ZPLAYER->GiveIncrediPower(powerMult * 2, false);
        proj->reset_position(1, 1, true);
        npc->chkby |= k_XENT_COLLTYPE_PC;
        return 0;
    }

    U32 throw_fierce_done(xAnimTransition*, xAnimSingle*, void* object)
    {
        zMrIncrediblePlayer* player = (zMrIncrediblePlayer*)ZPLAYER;
        common* npc = (common*)object;
        projectile* proj = (projectile*)npc->get_behavior(xStrHash("projectile"));
        carry* bhvr = (carry*)npc->get_behavior(xStrHash("carry"));
        F32 angle;
        xVec3 hitVel;
        if (bhvr->throwTarget) {
            angle = zThrowableSystemGetLaunchPointAngle(ZPLAYER, npc, bhvr->throwTarget,
                                                        xBoundCenter(&bhvr->throwTarget->bound), &g_O3);
            xVec3Sub(&hitVel, xBoundCenter(&bhvr->throwTarget->bound), xBoundCenter(&npc->bound));
            hitVel.y = 0.0f;
            xVec3Normalize(&hitVel, &hitVel);
            bhvr->throwTarget = NULL;
        } else {
            angle = sProjThrowVelAngle;
            xVec3Copy(&hitVel, &((xMat4x3*)player->model->Mat)->at);
        }

        F32 throwVelMag = zThrowableSystemGetLaunchVelocity(npc);
        F32 atVel = throwVelMag * icos(angle);
        F32 upVel = throwVelMag * isin(angle);
        xVec3SMulBy(&hitVel, atVel);
        hitVel.y += upVel;
        zCombatDamage(npc, zCombatDamageInfo(player, zCombatGetFrom(npc)->currentHitPoints, zHS_THROW, zHT_GENERAL,
                                             hitVel, xVec3::m_Null, xVec3::m_Null));
        zCombo_Add(1.5f, eComboType_Throw);
        proj->reset_position(1, 0, true);
        npc->chkby |= k_XENT_COLLTYPE_PC;

        const zAttackTableState* attack = ZPLAYER->GetCombat()->runningAttack;
        if (attack) {
            proj->damageToDo = attack->damage;
        }
        return 0;
    }

#if IN_JUL19
    // GUESSED NAMES: locals
    U32 should_drop_me(xAnimTransition*, xAnimSingle*, void*)
    {
        U32 id = ZPLAYER->model->Anim->Single->State->ID;
        return id == xStrHash("CarryHit01") || id == xStrHash("CarryHit02") || id == xStrHash("Turret01") ||
               id == xStrHash("Cheat01");
    }

    // GUESSED NAMES: args, locals
    U32 throw_drop_me(xAnimTransition*, xAnimSingle*, void* object)
    {
        zMrIncrediblePlayer* player = (zMrIncrediblePlayer*)ZPLAYER;
        common* npc = (common*)object;
        xVec3 hitVel;
        carry* bhvr = (carry*)npc->get_behavior(xStrHash("carry"));
        xVec3Sub(&hitVel, &bhvr->prevCenter, &((xMat4x3*)player->model->Mat)->pos);
        hitVel.y = 0.0f;
        F32 len = xVec3Length(&hitVel);
        F32 atVel = sProjDropVelMag * icos(sProjDropVelAngle);
        F32 upVel = sProjDropVelMag * isin(sProjDropVelAngle);
        xVec3SMulBy(&hitVel, atVel / len);
        hitVel.y += upVel;
        zCombatDamage(npc, zCombatDamageInfo(player, 0, zHS_THROW, zHT_GENERAL, hitVel, xVec3::m_Null, xVec3::m_Null));
        ((projectile*)npc->get_behavior(xStrHash("projectile")))->reset_position(true);
        npc->chkby |= k_XENT_COLLTYPE_PC;
        return 0;
    }
#endif

    void carry::add_states(xAnimTable* table)
    {
        xAnimTableNewState(table, "CA_T_CarryPickup01", AnimState_EndTransition, 0x20, 1.0f, NULL, NULL, 0.0f, NULL,
                           NULL, NULL);
        xAnimTableNewState(table, "CA_L_CarryIdle01", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL,
                           NULL);
        xAnimTableNewState(table, "CA_L_CarryWalk01", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL,
                           NULL);
        xAnimTableNewState(table, "CA_T_CarryThrow01", AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL,
                           NULL, NULL);
        xAnimTableNewState(table, "CA_T_CarryThrowBegin02", AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f,
                           NULL, NULL, NULL);
        xAnimTableNewState(table, "CA_L_CarryThrowLoop02", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL,
                           NULL);
        xAnimTableNewState(table, "CA_T_CarryThrow02", AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL,
                           NULL, NULL);
    }

    void carry::add_transitions(xAnimTable* table)
    {
        xAnimTableNewTransition(table, "CA_T_CarryPickup01", "CA_L_CarryIdle01", NULL, NULL,
                                AnimTransition_Default, 0, 0.0f, 0.0f, 1, 0, 0.1f);
        xAnimTableNewTransition(table, "CA_T_CarryThrow01", "PR_L_Flying01", NULL, throw_done,
                                AnimTransition_Default, 0, 0.0f, 0.0f, 1, 0, 0.0f);
        xAnimTableNewTransition(table, "CA_T_CarryThrowBegin02", "CA_L_CarryThrowLoop02", NULL, NULL,
                                AnimTransition_Default, 0, 0.0f, 0.0f, 1, 0, 0.0f);
        xAnimTableNewTransition(table, "CA_L_CarryThrowLoop02", "CA_T_CarryThrow02", is_throw_ending, NULL, 0, 0,
                                0.0f, 0.0f, 1, 0, 0.0f);
        xAnimTableNewTransition(table, "CA_T_CarryThrow02", "PR_L_Flying01", NULL, throw_fierce_done,
                                AnimTransition_Default, 0, 0.0f, 0.0f, 1, 0, 0.0f);
        xAnimTableNewTransition(table, "CA_L_CarryIdle01", "CA_L_CarryWalk01", is_player_walking, NULL, 0, 0, 0.0f,
                                0.0f, 1, 0, 0.1f);
        xAnimTableNewTransition(table, "CA_L_CarryWalk01", "CA_L_CarryIdle01", is_player_stopped, NULL, 0, 0, 0.0f,
                                0.0f, 1, 0, 0.1f);
        xAnimTableNewTransition(table, "CA_L_CarryIdle01", "CA_T_CarryThrowBegin02", is_throw_beginning, NULL, 0, 0,
                                0.0f, 0.0f, 1, 0, 0.1f);
        xAnimTableNewTransition(table, "CA_L_CarryWalk01", "CA_T_CarryThrowBegin02", is_throw_beginning, NULL, 0, 0,
                                0.0f, 0.0f, 1, 0, 0.1f);
#if IN_JUL19
        xAnimTableNewTransition(table, "CA_*", "PR_L_Flying01", should_drop_me, throw_drop_me, 0, 0, 0.0f, 0.0f, 1, 0,
                                0.0f);
#endif
    }

    bool carry::runnable(F32)
    {
#if IN_JUL19
        return ((zMrIncrediblePlayer*)ZPLAYER)->GetGrabbedObject() == owner || entered;
#else
        zPlayer* player = ZPLAYER;
        if (player->brain_id != PLAYER_TYPE_MR_INCREDIBLE_DISGUISED &&
            player->brain_id != PLAYER_TYPE_MR_INCREDIBLE_OLD_FAT_BLUE &&
            player->brain_id != PLAYER_TYPE_MR_INCREDIBLE_YOUNG &&
            player->brain_id != PLAYER_TYPE_MR_INCREDIBLE_OLD_FAT_RED &&
            player->brain_id != PLAYER_TYPE_MR_INCREDIBLE_OLD_FIT) {
            return false;
        }
        return player->GetCarriedEntity() == owner || entered;
#endif
    }

    void carry::enter_state(const behavior_implementation<common>*)
    {
        entered = true;
        set_state("CA_T_CarryPickup01", 0.15f, NULL);
        xMat3x3RMulVec(&prevCenter, (xMat3x3*)owner->model->Mat, &((xMat4x3*)owner->model->Mat)[4].pos);
        xVec3AddTo(&prevCenter, &((xMat4x3*)owner->model->Mat)->pos);
        if (owner->navigation_behavior) {
            owner->navigation_behavior->remove();
        }
        throwTarget = NULL;
    }

    void carry::exit_state()
    {
        entered = false;
        ((zCommonPlayer*)ZPLAYER)->BreakGrab();
    }

    void carry::update(F32)
    {
        zCombat* combat = ZPLAYER->GetCombat();
        const zAttackTableState* attack = combat->runningAttack;
        xVec3 currCenter;
        if (attack) {
            S32 bone = attack->hitBone[0].bone + 1;
            xMat3x3RMulVec(&currCenter, (xMat3x3*)&((xMat4x3*)owner->model->Mat)[bone],
                           &attack->hitBone[0].boneOffset);
            xVec3AddTo(&currCenter, &((xMat4x3*)owner->model->Mat)[bone].pos);
            xMat3x3RMulVec(&currCenter, (xMat3x3*)owner->model->Mat, &currCenter);
            xVec3AddTo(&currCenter, &((xMat4x3*)owner->model->Mat)->pos);

            xSweptSphere sws;
            memset(&sws, 0, sizeof(sws));
            xSweptSpherePrepare(&sws, &prevCenter, &currCenter, attack->attackRadius);
            S32 rc = xSweptSphereToNPC(&sws, xglobals->sceneCur, owner, k_XENT_COLLTYPE_NPC);
            if (rc) {
                xSweptSphereGetResults(&sws);
                xEnt* hit = (xEnt*)sws.optr;
                xVec3 hitVel;
                xVec3Sub(&hitVel, &currCenter, &((xMat4x3*)ZPLAYER->model->Mat)->pos);
                hitVel.y = 0.0f;
                xVec3SMulBy(&hitVel, attack->velocityAway / xVec3Length(&hitVel));
                hitVel.y = attack->velocityUp;
#if IN_JUL19
                zCombatDamage(hit, zCombatDamageInfo(ZPLAYER, attack->damage, zHS_THROW, zHT_GENERAL, hitVel,
                                                     sws.worldSpaceContact, xVec3::m_Null));
#else
                zCombatDamage(hit, zCombatDamageInfo(ZPLAYER, attack->damage, zHS_THROW, zHT_GENERAL, hitVel,
                                                     sws.worldContact, xVec3::m_Null));
#endif
                zCombo_Add(1.5f, eComboType_Throw);
                S32 powerMult = zCombo_GetPowerMult();
                ZPLAYER->GiveIncrediPower(powerMult * 2, false);
            }
#if IN_JUL19
            xDrawSetColor(g_RED);
            xDrawCapsule(&prevCenter, &currCenter, attack->attackRadius, 12);
#endif
        } else {
#if IN_JUL19
            xVec3 currCenter; // BUG: shadows currCenter
#endif
            xMat3x3RMulVec(&currCenter, (xMat3x3*)owner->model->Mat, &((xMat4x3*)owner->model->Mat)[4].pos);
            xVec3AddTo(&currCenter, &((xMat4x3*)owner->model->Mat)->pos);
        }
        xVec3Copy(&prevCenter, &currCenter);
    }

    bool carry::system_event(xBase*, xBase*, U32 toEvent, const F32*, xBase* toParamWidget, U32)
    {
        switch (toEvent) {
        case eEventThrown:
            if (entered) {
                bool use_bullet_time = false, use_bullet_cam = false;
                owner->get_parameter("BulletTime", &use_bullet_time, false);
                owner->get_parameter("BulletTimeCam", &use_bullet_cam, false);
#if IN_JUL19
                if (use_bullet_time) {
                    zBulletTime_Activate(use_bullet_cam);
                }
#endif
                if (strcmp(ZPLAYER->model->Anim->Single->State->Name, "CarryThrow01") == 0) {
                    set_state("CA_T_CarryThrow01", 0.15f, NULL);
                } else {
                    set_state("CA_T_CarryThrow02", 0.15f, NULL);
                }
                if (toParamWidget) {
                    throwTarget = (xEnt*)toParamWidget;
                } else {
                    throwTarget = NULL;
                }
            }
            break;
#if !IN_JUL19
        case eEventDrop:
            if (entered) {
                zMrIncrediblePlayer* player = (zMrIncrediblePlayer*)ZPLAYER;
                xVec3 hitVel;
                common* npc = owner;
                carry* bhvr = (carry*)npc->get_behavior(xStrHash("carry"));
                xVec3Sub(&hitVel, &bhvr->prevCenter, &((xMat4x3*)player->model->Mat)->pos);
                hitVel.y = 0.0f;
                F32 len = xVec3Length(&hitVel);
                F32 atVel = sProjDropVelMag * icos(sProjDropVelAngle);
                F32 upVel = sProjDropVelMag * isin(sProjDropVelAngle);
                xVec3SMulBy(&hitVel, atVel / len);
                hitVel.y += upVel;
                zCombatDamage(npc, zCombatDamageInfo(player, 0, zHS_THROW, zHT_GENERAL, hitVel, xVec3::m_Null,
                                                     xVec3::m_Null));
                ((projectile*)npc->get_behavior(xStrHash("projectile")))->reset_position(true);
                npc->chkby |= k_XENT_COLLTYPE_PC;
                return false;
            }
            break;
#endif
        }
        return false;
    }

#if IN_JUL19
    ledge_thrown::ledge_thrown()
    {
    }

    void ledge_thrown::add_states(xAnimTable* table)
    {
        xAnimTableNewState(table, "CA_L_LedgeThrow01", AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL,
                           NULL);
    }

    bool ledge_thrown::runnable(F32 dt)
    {
        if (in_state("CA_L_LedgeThrow01", dt, NULL) == true) {
            return falling != true;
        }
        if (owner == ((zCommonPlayer*)ZPLAYER)->GetLedgeThrownNPC()) {
            return true;
        }
        return false;
    }

    void ledge_thrown::enter_state(const behavior_implementation<common>*)
    {
        ((zCommonPlayer*)ZPLAYER)->NPCLedgeThrown();
        set_state("CA_L_LedgeThrow01", 0.1f, 0.2f, NULL);
        falling = false;
        below_hand = false;
        start_position = owner->frame->mat.pos;
        xVec3SubXZ(direction, ZPLAYER->frame->mat.pos, owner->frame->mat.pos);
        F32 len2 = direction.length2(); // GUESSED NAME
        if (len2 < xsqr(0.01f)) {
            direction = owner->frame->mat.at;
        } else {
            xVec3SMulBy(&direction, 1.0f / xsqrt(len2));
        }
    }

    void ledge_thrown::update(F32 dt)
    {
        if (owner->get_current_behavior() == this) {
            UpdateRotation(dt);
            UpdatePosition(dt);
        }
    }

    void ledge_thrown::UpdatePosition(F32 dt)
    {
        if (!falling) {
            xVec3 hand; // GUESSED NAME
            ((zCommonPlayer*)ZPLAYER)->LedgeThrowHandPos(hand);
            if (hand.y < owner->frame->mat.pos.y) {
                if (!below_hand) {
                    below_hand = true;
                }
            } else if (below_hand == true) {
                falling = true;
                UpdatePositionFalling(dt);
            }
            owner->frame->mat.pos = hand;
        } else {
            UpdatePositionFalling(dt);
        }
    }

    void ledge_thrown::UpdatePositionFalling(F32 dt)
    {
        xVec3 vel; // GUESSED NAME
        xVec3Init(vel, direction.x, 0.1f, direction.z);
        xVec3ScaleC(vel, 10.0f);
        owner->damage(zCombatDamageInfo(ZPLAYER, 1000, zHS_MELEE_MID, zHT_BACK, vel, xVec3::m_Null, xVec3::m_Null));
    }

    void ledge_thrown::UpdateRotation(F32 dt)
    {
        // GUESSED NAMES: locals
        F32 dot = direction.dot(owner->frame->mat.at);
        F32 angle;
        if (-direction.z * owner->frame->mat.at.x + direction.x * owner->frame->mat.at.z > 0.0f) {
            angle = xacos(dot);
            F32 max_angle = 6.28f * dt;
            angle = angle <= max_angle ? angle : max_angle;
        } else {
            angle = -xacos(dot);
            F32 min_angle = -6.28f * dt;
            angle = angle >= min_angle ? angle : min_angle;
        }
        owner->frame->drot.angle = angle;
        owner->frame->drot.axis = xVec3::m_UnitAxisY;
        owner->frame->mode |= k_XENT_SET_DROT;
    }

    void ledge_thrown::before_anim_matrices(xAnimPlay*, xQuat*, xVec3* tran, S32)
    {
        if (owner->get_current_behavior() == this) {
            // GUESSED NAMES: locals
            xVec3 hand;
            ((zCommonPlayer*)ZPLAYER)->LedgeThrowHandPos(hand);
            xVec3 offset;
            xVec3Sub(offset, hand, owner->frame->mat.pos);
            xVec3 local;
            xMat3x3LMulVec(&local, &owner->frame->mat, &offset);
            *tran = local;
        }
    }
#endif

    melee::melee()
    {
        add_behavior(&defend_state, -1);
        add_behavior(&stuck_state, -1);
        add_behavior(&on_edge_state, -1);
        add_behavior(&chase_state, -1);
        add_behavior(&slow_approach_state, -1);
        add_behavior(&run_attack_state, -1);
        add_behavior(&home_state, -1);
        add_behavior(&patrol_state, -1);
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

    void melee::update_npc(F32 dt)
    {
        if (get_current_behavior() == &defend_state || get_current_behavior() == &busy_state ||
            get_current_behavior() == &projectile_state ||
#if IN_JUL19
            get_current_behavior() == &ledge_thrown_state ||
#endif
            get_current_behavior() == &carry_state) {
            weapon->disable_electricity();
        } else {
            weapon->enable_electricity();
        }
        common::update_npc(dt);
    }

    bool melee::system_event(xBase* from, xBase* to, U32 to_event, const F32* to_param, xBase* to_param_widget,
                             U32 to_param_widget_id)
    {
        switch (to_event) {
        case eEventPlayerHit: {
            zCombatDamageInfo* info = zCombatGetActiveDamageInfo();
            if (!info) {
                return true;
            }
#if IN_JUL19
            zParticleFXCommon_EmitEnergyPulse(50.0f, info->hitLocation, info->direction, 1.5f, 0.5f, 0.15f);
            zParticleFXCommon_EmitEnergyPulse(20.0f, info->hitLocation, info->direction, 1.05f, 0.5f, 1.05f);
            zParticleFXCommon_EmitEnergyPulse(10.0f, info->hitLocation, info->direction, 0.15f, 0.5f, 1.5f);
#else
            zParticleFXCommon_EmitEnergyPulse(50.0f, info->hitLocation, info->direction, 1.5f, 0.5f, 0.15f, 0.4f);
            zParticleFXCommon_EmitEnergyPulse(20.0f, info->hitLocation, info->direction, 1.05f, 0.5f, 1.05f, 0.4f);
            zParticleFXCommon_EmitEnergyPulse(10.0f, info->hitLocation, info->direction, 0.15f, 0.5f, 1.5f, 0.4f);
#endif
            return true;
        }
        }
        return common::system_event(from, to, to_event, to_param, to_param_widget, to_param_widget_id);
    }

    void melee::setup()
    {
        common::setup();
        Armor::AddArmor(this);
#if IN_JUL19
        weapon = Weapon::AddWeapon(this);
#else
        weapon = Weapon::AddWeapon(this, projectile_state);
#endif
    }

    void human_throwable::scene_setup()
    {
        moreFlags |= k_MORE_FLAGS_THROWABLE;
        asset->moreFlags |= k_MORE_FLAGS_THROWABLE;
        if (!zThrowableSystemModelAdded(asset->modelInfoID)) {
#if IN_JUL19
            zThrowableSystemRegister(asset->modelInfoID, get_throw_anim_code(), 28.0f, 14.58f, 0.0f, 0.0f,
                                     sProjNPCGravity, NULL, NULL, NULL, NULL, NULL, NULL);
#else
            zThrowableSystemRegister(asset->modelInfoID, get_throw_anim_code(), 35.0f, 25.0f, 0.0f, 0.0f,
                                     sProjNPCGravity, NULL, NULL, NULL, NULL, NULL, NULL, 0, NULL, NULL);
#endif
        }
        common::scene_setup();
    }

    U32 human_throwable::get_throw_anim_code()
    {
        return HASH_NPC;
    }

#if !IN_JUL19
    void human_throwable::culling_changed()
    {
        if (baseFlags & k_XBASE_IS_UPDATE_CULLED) {
            U32 type = xStrHash("projectile");
            behavior* current = get_current_behavior();
            if (current && current->type == type) {
                kill();
            }
        }
    }
#endif
} // namespace zNPC
