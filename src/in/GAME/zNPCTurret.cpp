#include "xCommon.h"
#include "zNPCTurret.h"

#include "xEvent.h"
#include "xSpacePartitionTree.h"
#include "zGlobals.h"
#include "zScene.h"

#include <string.h>

namespace zNPC
{
    xSndGroupHandle turret_alert::glow_sound_group;
    z::smoke_trail::smoke_config smoke_bone::config;

    U32 up_down::in_range(xAnimTransition*, xAnimSingle*)
    {
        return target_visible;
    }

    U32 up_down::not_in_range(xAnimTransition* tran, xAnimSingle* anim)
    {
        return !in_range(tran, anim);
    }

    void up_down::add_states(xAnimTable* table)
    {
        xAnimTableNewState(table, "UD_L_DownIdle01", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
        xAnimTableNewState(table, "UD_T_GoingDown01", AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL,
                           NULL);
        xAnimTableNewState(table, "UD_T_GoingUp01", AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL,
                           NULL);
        xAnimTableNewState(table, "UD_L_UpIdle01", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    }

    void up_down::add_transitions(xAnimTable* table)
    {
        xAnimTableNewTransition(table, "(UD_L_UpIdle01|UD_T_GoingUp01)", "UD_T_GoingDown01", annot_in_range, NULL, 0,
                                0, 0.0f, 0.0f, 0, 0, 0.1f);
        xAnimTableNewTransition(table, "(UD_L_DownIdle01|UD_T_GoingDown01)", "UD_T_GoingUp01", anin_range, NULL, 0, 0,
                                0.0f, 0.0f, 0, 0, 0.1f);
        xAnimTableNewTransition(table, "UD_T_GoingUp01", "UD_L_UpIdle01", NULL, NULL, AnimTransition_Default, 0, 0.0f,
                                0.0f, 0, 0, 0.1f);
        xAnimTableNewTransition(table, "UD_T_GoingDown01", "UD_L_DownIdle01", NULL, NULL, AnimTransition_Default, 0,
                                0.0f, 0.0f, 0, 0, 0.1f);
    }

    bool up_down::runnable(F32)
    {
        if (owner->get_target_dist() < alert_radius) {
            target_visible = true;
        } else {
            target_visible = false;
        }
        return in_state("UD_T_GoingUp01", 0.0f, NULL) || in_state("UD_T_GoingDown01", 0.0f, NULL) ||
               in_state("UD_L_DownIdle01", 0.0f, NULL) || !target_visible;
    }

    void up_down::enter_state(const behavior_implementation<common>*)
    {
        set_state(last_state, 0.15f, NULL);
    }

    void up_down::exit_state()
    {
        last_state = owner->model->Anim->Single->State->Name;
    }

    void up_down::setup()
    {
        owner->get_parameter("AlertRadius", &default_alert_radius, 0.0f);
        if (default_alert_radius == 0.0f) {
            owner->get_parameter("AttackRadius", &default_alert_radius, 20.0f);
        }
        reset();
    }

    void up_down::reset()
    {
        alert_radius = default_alert_radius;
        last_state = "UD_L_DownIdle01";
    }

    bool up_down::system_event(xBase*, xBase*, U32 toEvent, const F32* toParam, xBase*, U32)
    {
        switch (toEvent) {
        case eEventNPCTurretSetAttackRadius:
            alert_radius = toParam[0];
            break;
        }
        return false;
    }

    bool up_down::grabbable(GrabType grabType)
    {
        return grabType != eGrabTypeMrIGroundToss;
    }

    U32 up_down_spin::noticed(xAnimTransition*, xAnimSingle*)
    {
        return seen_player;
    }

    U32 up_down_spin::not_in_range(xAnimTransition*, xAnimSingle*)
    {
        return owner->get_target_dist() > alert_radius;
    }

    void up_down_spin::add_states(xAnimTable* table)
    {
        xAnimTableNewState(table, "SP_L_DownIdle", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
        xAnimTableNewState(table, "SP_T_GoingDown", AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL,
                           NULL);
        xAnimTableNewState(table, "SP_T_GoingUp", AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
        xAnimTableNewState(table, "SP_L_UpIdle", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    }

    void up_down_spin::add_transitions(xAnimTable* table)
    {
        xAnimTableNewTransition(table, "(SP_L_UpIdle|SP_T_GoingUp)", "SP_T_GoingDown", annot_in_range, NULL, 0, 0,
                                0.0f, 0.0f, 0, 0, 0.1f);
        xAnimTableNewTransition(table, "(SP_L_DownIdle|SP_T_GoingDown)", "SP_T_GoingUp", annoticed, NULL, 0, 0, 0.0f,
                                0.0f, 0, 0, 0.1f);
        xAnimTableNewTransition(table, "SP_T_GoingUp", "SP_L_UpIdle", NULL, NULL, AnimTransition_Default, 0, 0.0f,
                                0.0f, 0, 0, 0.1f);
        xAnimTableNewTransition(table, "SP_T_GoingDown", "SP_L_DownIdle", NULL, NULL, AnimTransition_Default, 0, 0.0f,
                                0.0f, 0, 0, 0.1f);
    }

    bool up_down_spin::system_event(xBase*, xBase*, U32 toEvent, const F32* toParam, xBase*, U32)
    {
        switch (toEvent) {
        case eEventNPCTurretSetAttackRadius:
            alert_radius = toParam[0];
            break;
        }
        return false;
    }

    bool up_down_spin::runnable(F32)
    {
        return in_state("SP_T_GoingUp", 0.0f, NULL) || in_state("SP_T_GoingDown", 0.0f, NULL) ||
               in_state("SP_L_DownIdle", 0.0f, NULL) || not_in_range(NULL, NULL) || !seen_player;
    }

    void up_down_spin::enter_state(const behavior*)
    {
        set_state(last_state, 0.15f, NULL);
        seen_player = false;
    }

    void up_down_spin::exit_state()
    {
        last_state = owner->model->Anim->Single->State->Name;
    }

    void up_down_spin::setup()
    {
        owner->get_parameter("AlertRadius", &default_alert_radius, 0.0f);
        if (default_alert_radius == 0.0f) {
            owner->get_parameter("AttackRadius", &default_alert_radius, 20.0f);
        }
        owner->get_parameter("SpinSpeed", &spin_speed, 45.0f);
        owner->get_parameter("SpinMaxRotation", &spin_max, 1000.0f);
        owner->get_parameter("SpinMinRotation", &spin_min, -1000.0f);
        reset();
    }

    void up_down_spin::reset()
    {
        alert_radius = default_alert_radius;
        current_rotation = 0.0f;
        seen_player = false;
        last_state = "SP_L_DownIdle";
        rotate_right = true;
    }

    void up_down_spin::update(F32 dt)
    {
        if (!owner) {
            return;
        }

        if (!seen_player) {
            seen_player = owner->senses.CanSeeTarget();
        }

        if (rotate_right) {
            current_rotation += DEG2RAD(spin_speed) * dt;
        } else {
            current_rotation -= DEG2RAD(spin_speed) * dt;
        }

        current_rotation = xfmod(M_PI + current_rotation, 2.0f * M_PI) - M_PI;

        if (current_rotation > DEG2RAD(spin_max)) {
            rotate_right = !rotate_right;
            current_rotation = DEG2RAD(spin_max);
        } else if (current_rotation < DEG2RAD(spin_min)) {
            rotate_right = !rotate_right;
            current_rotation = DEG2RAD(spin_min);
        }

        if (in_state("SP_T_GoingUp", 0.0f, NULL) || in_state("SP_T_GoingDown", 0.0f, NULL)) {
            return;
        }

        xVec3 aim_direction = { 0.0f, 0.0f, 0.0f };
        aim_direction.x = isin(current_rotation);
        aim_direction.z = icos(current_rotation);
        xMat3x3RMulVec(&aim_direction, &owner->frame->mat, &aim_direction);
        for (S32 i = 0; i < aim_bones.size(); i++) {
            aim_bones[i].aim(aim_direction, dt);
        }
    }

    void turret_alert::add_states(xAnimTable* table)
    {
        xAnimTableNewState(table, "TA_T_Shooting", AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL,
                           NULL);
        xAnimTableNewState(table, "TA_L_Overheat", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
        xAnimTableNewState(table, "TA_L_Idle", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    }

    void turret_alert::add_transitions(xAnimTable* table)
    {
        xAnimTableNewTransition(table, "TA_T_Shooting", "TA_L_Idle", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f,
                                1, 0, 0.1f);
        xAnimTableNewTransition(table, "TA_T_Shooting", "TA_L_Overheat", anoverheated, NULL, AnimTransition_Default,
                                0, 0.0f, 0.0f, 2, 0, 0.1f);
    }

    U32 turret_alert::overheated(xAnimTransition*, xAnimSingle*)
    {
        return state == OVERHEAT;
    }

    void turret_alert::update(F32 dt)
    {
        time -= dt;

        if (state == START_ATTACK) {
            if (owner->can_attack() && !globals.player.ControlOff) {
                shots_left = shots_in_group;
                time = aim_time;
                state = AIM;
                attacker.attack(owner);
            }
        } else if (state == AIM) {
            if (time < glow_start_time && time + dt >= glow_start_time) {
                glow_enable();
            } else if (time < glow_end_time && time + dt >= glow_end_time) {
                glow_disable();
            }
        }

        if (state == START_ATTACK || (state == AIM && time > pause_time)) {
            aim(dt);
        }

        if (time < 0.0f) {
            switch (state) {
            case AIM:
                state = SHOOTING;
                glow_hide();
                break;
            case OVERHEAT:
                smoke();
                state = START_ATTACK;
                set_state("TA_L_Idle", 0.15f, NULL);
                break;
            case SHOOTING:
                if (!in_state("TA_T_Shooting", 0.0f, NULL)) {
                    time = shot_delay;
                    shots_left--;
                    fire();
                    if (shots_left <= 0) {
                        state = OVERHEAT;
                        time = cooldown_time;
                        attacker.finished_attack(owner);
                    }
                    set_state("TA_T_Shooting", 0.15f, NULL);
                }
                break;
            }
        }
    }

    void turret_alert::glow_enable()
    {
        for (S32 i = 0; i < glow_bones.size(); i++) {
            glow_bones[i].enable();
        }
        glow_sound = xSndMgrPlay(glow_sound_group, xSnd_FOLLOW, NULL, NULL, owner);
    }

    void turret_alert::glow_disable()
    {
        for (S32 i = 0; i < glow_bones.size(); i++) {
            glow_bones[i].disable();
        }
    }

    void turret_alert::glow_hide()
    {
        for (S32 i = 0; i < glow_bones.size(); i++) {
            glow_bones[i].hide();
        }
        xSndMgrStop(glow_sound);
    }

    void turret_alert::smoke()
    {
        for (S32 i = 0; i < smoke_bones.size(); i++) {
            smoke_bones[i].start();
        }
    }

    void turret_alert::aim(F32 dt)
    {
        for (S32 i = 0; i < aim_bones.size(); i++) {
            aim_bones[i].aim_at(owner->get_aim_pos(), dt);
        }
    }

    void turret_alert::fire()
    {
        for (S32 i = 0; i < laser_bones.size(); i++) {
            laser_bones[i].fire(0.0f);
        }
    }

    void turret_alert::enter_state(const behavior_implementation<common>*)
    {
        set_state("TA_L_Idle", 0.15f, NULL);
        state = START_ATTACK;
        reset();
    }

    void turret_alert::exit_state()
    {
#if !IN_JUL19
        glow_hide();
#endif
        attacker.exit_state(owner);
    }

    void turret_alert::setup()
    {
        cooldown_time = 0.0f;
        owner->get_parameter("AimTime", &aim_time, 4.0f);
        owner->get_parameter("PauseTime", &pause_time, 0.0f);
        owner->get_parameter("GlowStartTime", &glow_start_time, 1.0f);
        owner->get_parameter("GlowEndTime", &glow_end_time, 0.5f);
        owner->get_parameter("FireDelay", &shot_delay, 0.5f);
        owner->get_parameter("ShotsToOverheat", &shots_in_group, 6);
        aim_time += pause_time;

        xAnimState* state = owner->model->Anim->Table->StateList;
        while (!strstr(state->Name, "TA_T_Shooting") && state) {
            state = state->Next;
        }
        state->Speed = MAX(1.0f, state->Data->Duration / shot_delay);
    }

    void shoot_along_movepoints::add_states(xAnimTable* table)
    {
        xAnimTableNewState(table, "SM_T_Shooting", AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL,
                           NULL);
        xAnimTableNewState(table, "SM_L_Idle", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    }

    void shoot_along_movepoints::add_transitions(xAnimTable* table)
    {
        xAnimTableNewTransition(table, "SM_T_Shooting", "SM_L_Idle", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f,
                                1, 0, 0.1f);
    }

    void shoot_along_movepoints::get_next_movepoint()
    {
        if (movepoint->asset->numPoints == 0) {
            movepoint = NULL;
        } else {
            xMovePoint* next;
            xMovePointGetNext(movepoint, movepoint, &next, NULL);
            movepoint = next;
        }
    }

    void shoot_along_movepoints::enter_state(const behavior_implementation<common>*)
    {
        set_state("SM_L_Idle", 0.15f, NULL);
        target = *movepoint->pos;
        get_next_movepoint();
        time = shot_delay;
    }

    void shoot_along_movepoints::setup()
    {
        owner->get_parameter("FireDelay", &shot_delay, 0.15f);
        owner->get_parameter("ShotSpeed", &shot_speed, 10.0f);
        start_movepoint = owner->movepoint;
        reset();
    }

    void shoot_along_movepoints::reset()
    {
        movepoint = start_movepoint;
    }

    void shoot_along_movepoints::aim_at(const xVec3& target, F32 dt)
    {
        for (S32 i = 0; i < aim_bones.size(); i++) {
            aim_bones[i].aim_at(target, dt);
        }
    }

    void shoot_along_movepoints::fire()
    {
        for (S32 i = 0; i < laser_bones.size(); i++) {
            laser_bones[i].fire(0.0f);
        }
    }

    void shoot_along_movepoints::update(F32 dt)
    {
        if (!movepoint) {
            return;
        }

        xVec3 direction = *movepoint->pos - target;
        F32 move_dt = dt;
        F32 direction_length = direction.length();
        while (direction_length - shot_speed * dt < 0.0f) {
            move_dt = (direction_length - shot_speed * dt) / shot_speed;
            target = *movepoint->pos;
            get_next_movepoint();
            if (!movepoint) {
                return;
            }
            direction = *movepoint->pos - target;
            direction_length = direction.length();
        }

        direction.normalize();
        target += direction * shot_speed * move_dt;
        aim_at(target, dt);

        time -= dt;
        while (time < 0.0f) {
            set_state("SM_T_Shooting", 0.15f, NULL);
            fire();
            time += shot_delay;
        }
    }

    void glow_bone::exit_state()
    {
        energy.hide();
    }

    xVec3 glow_bone::get_position()
    {
        xVec3 pos;
        if (position_bone != -1) {
            pos = owner->get_bone_world_position(position_bone);
        } else {
            iModelTagEval(owner->model->Data, &tag, owner->model->Mat, &pos);
        }

        xMat3x3 mat;
        xMat3x3Mul(&mat, (xMat3x3*)&owner->model->Mat[direction_bone + 1], (xMat3x3*)owner->model->Mat);

        xVec3 world_offset;
        xMat3x3RMulVec(&world_offset, (xMat3x3*)&owner->model->Mat[direction_bone + 1], &offset);
        xMat3x3RMulVec(&world_offset, (xMat3x3*)owner->model->Mat, &world_offset);
        return pos + world_offset;
    }

    void glow_bone::enable()
    {
        energy.start();
        enabled = true;
    }

    void glow_bone::disable()
    {
        energy.end();
        enabled = false;
    }

    void glow_bone::hide()
    {
        enabled = false;
        energy.hide();
    }

    void glow_bone::update(F32 dt)
    {
        if (enabled) {
            if (!owner->model->BoneCount) {
                enabled = false;
            } else {
                xMat3x3 mat;
                xMat3x3Mul(&mat, (xMat3x3*)&owner->model->Mat[direction_bone + 1], (xMat3x3*)owner->model->Mat);
                energy.emit(get_position(), mat, dt, NULL);
            }
        }
    }

    void glow_bone::reset()
    {
        enabled = false;
    }

    void glow_bone::setup()
    {
        owner->get_parameter("FireBone", index, &position_bone, -1);
        owner->get_parameter("FireAimBone", index, &direction_bone, -1);

        xVec3 pos;
        owner->get_parameter("FirePosition", index, &pos, g_O3);
        owner->get_parameter("FireOffset", index, &offset, g_O3);
        // BUG: inverted, get_position reads tag only without a bone
        if (position_bone != -1) {
            xModelTagSetup(&tag, owner->model, &pos);
        }

#if IN_JUL19
        energy.setup(NULL);
#else
        energy.setup(NULL, false);
#endif
        reset();
    }

    void smoke_bone::enter_state(const behavior*)
    {
        emit_remaining = 0.0f;
        time = total_time;
    }

    void smoke_bone::start()
    {
        time = total_time;
    }

    void smoke_bone::update(F32 dt)
    {
        time -= dt;
        xVec3 pos = get_position() + get_direction() * offset;
        z::smoke_trail::emit(emit_remaining, pos, g_O3, dt, &config);
    }

    void smoke_bone::reset()
    {
        time = 0.0f;
    }

    void smoke_bone::setup()
    {
        config = z::smoke_trail::default_config;
        config.SMOKE_EMIT_RATE = 20.0f;
        config.START_ALPHA = 0.2f;
        config.SMOKE_ROTATION_DELTA_MAX = 5.0f;
        config.SMOKE_ROTATION_DELTA_MIN = -5.0f;
        config.SMOKE_SIZE_DELTA = 0.2f;
        config.SMOKE_ALPHA_DELTA = -0.1f;
        config.VELOCITY_RANDOM = 0.1f;
        config.SMOKE_START_SIZE = 0.4f;
        config.SMOKE_VELOCITY.y = 1.0f;
        owner->get_parameter("SmokeBoneTime", index, &total_time, 1.0f);
        owner->get_parameter("SmokeBoneOffset", index, &offset, 0.6f);
        setup_base("Fire");
        time = 0.0f;
    }

    void turret_follow_movepoints::setup()
    {
        const char* movepoint_name;
        owner->get_parameter("TurretMoveMovePoint", &movepoint_name, "");
        U32 movepoint_id = xStrHash(movepoint_name);
        if (movepoint_id) {
            turret_movepoint = (xMovePoint*)zSceneFindObject(movepoint_id);
        } else {
            turret_movepoint = NULL;
        }
        follow_movepoints::setup();
    }

    void turret_follow_movepoints::set_start_movepoint()
    {
        movepoint = turret_movepoint;
    }

    turret::turret()
        : shoot_along_movepoints_state(aim_bones, laser_bones),
          turret_alert_state(aim_bones, laser_bones, glow_bones, smoke_bones)
    {
        add_behavior(&turret_alert_state, -1);
        add_behavior(&shoot_along_movepoints_state, -1);
        add_behavior(&turret_idle_state, -1);
        add_behavior(&take_damage_state, -1);
        add_behavior(&shrapnel_death_state, -1);
        add_behavior(&laser_bones, -1);
        add_behavior(&aim_bones, -1);
        add_behavior(&glow_bones, -1);
        add_behavior(&smoke_bones, -1);
        add_behavior(&follow_movepoints_state, -1);
    }

    void turret::static_scene_setup()
    {
        energy_system::scene_setup();
        muzzel_flash::setup();
    }

    void turret::setup()
    {
        common::setup();
    }

    spin_turret::spin_turret()
        : turret_idle_state(aim_bones), turret_alert_state(aim_bones, laser_bones, glow_bones, smoke_bones)
    {
        add_behavior(&turret_alert_state, -1);
        add_behavior(&turret_idle_state, -1);
        add_behavior(&take_damage_state, -1);
        add_behavior(&shrapnel_death_state, -1);
        add_behavior(&aim_bones, -1);
        add_behavior(&laser_bones, -1);
        add_behavior(&glow_bones, -1);
        add_behavior(&smoke_bones, -1);
        add_behavior(&follow_movepoints_state, -1);
    }

    void spin_turret::static_scene_setup()
    {
        energy_system::scene_setup();
        muzzel_flash::setup();
    }
} // namespace zNPC
