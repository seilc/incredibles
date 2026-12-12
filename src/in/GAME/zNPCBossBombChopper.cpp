#include "xCommon.h"
#include "zNPCBossBombChopper.h"

#include "zGlobals.h"
#include "zNPCLobber.h"
#include "zNPCWeapon.h"
#include "zBomb.h"
#include "zRocket.h"
#include "zMain.h"
#include "zHashes.h"
#include "zThrowableSystem.h"
#include "zHudBossMeter.h"
#include "zCam.h"
#include "xstransvc.h"
#include "xMath.h"

#include "decomp.h"

#include <stdio.h>

namespace
{
    z::smoke_trail::smoke_config smoke_settings;
    zNPC::ElectricitySystem::config flash_config;

    xLightKit* get_default_light_kit()
    {
        U32 id = globals.sceneCur->zen->easset->objectLightKit;
        return id ? (xLightKit*)xSTFindAsset(id) : NULL;
    }

    void set_default_light_kit(xModelInstance* model)
    {
        xModelSetLightKit(model, get_default_light_kit());
    }
} // namespace

namespace zNPC
{
    chopper_attack::chopper_attack(common* npc, const char* name, S32 stage)
    {
        char buffer[128];
        sprintf(buffer, "Stage%iMoveBefore%s", stage, name);
        npc->get_parameter(buffer, &move, true);
    }

    void chopper_follow_movepoints::add_states(xAnimTable* table)
    {
        xAnimTableNewState(table, "FM_T_DoorClose01", AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL,
                           NULL);
        xAnimTableNewState(table, "FM_L_CloseIdle01", AnimState_EndLoop, 0x1, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    }

    void chopper_follow_movepoints::add_transitions(xAnimTable* table)
    {
        xAnimTableNewTransition(table, "FM_T_DoorClose01", "FM_L_CloseIdle01", NULL, NULL, AnimTransition_Default, 0,
                                0.0f, 0.0f, 1, 0, 0.1f);
    }

    void chopper_follow_movepoints::enter_state(const behavior_implementation<common>*)
    {
        if (xEntGetAnimFlags(owner) & 0x40) {
            set_state("FM_T_DoorClose01", 0.15f, NULL);
        } else {
            set_state("FM_L_CloseIdle01", 0.15f, NULL);
        }
    }

    void chopper_follow_movepoints::start(bool sideways)
    {
        sideways_orient = sideways;
        run = true;
        owner->reset_behavior(this);
    }

    void chopper_follow_movepoints::get_next_movepoint()
    {
        follow_movepoints::get_next_movepoint();
        time = HUGE;
        stop = true;
    }

    void chopper_follow_movepoints::get_orientation(xMat3x3* mat, F32 distance)
    {
        xVec3 dir = { 0.0f, 0.0f, 0.0f };
        dir.x = owner->get_target_dir_2d().x;
        dir.z = owner->get_target_dir_2d().y;

        if (sideways_orient) {
            dir = dir.cross(xVec3::m_UnitAxisY);
        }

        xQuat orient;
        if (begin_turn_distance > 0.0f && distance < begin_turn_distance && next_movepoint) {
            xQuat orient1 = calc_orientation(owner->frame->mat.pos, *movepoint->pos, speed_force);
            xQuat orient2 = calc_orientation(dir, 0.0f);
            xQuatSlerp(&orient, &orient2, &orient1, distance / begin_turn_distance);
        } else if (time <= 0.0f) {
            orient = calc_orientation(owner->frame->mat.pos, *movepoint->pos, speed_force);
        } else {
            orient = calc_orientation(dir, 0.0f);
        }

        xQuatToMat(&orient, mat);
    }

    void chopper_follow_movepoints::update(F32 dt)
    {
        if (xEntGetAnimFlags(owner) & 0x1) {
            follow_movepoints::update(dt);
            if (time > 0.0f && xabs(orientation_v) < 0.01f) {
                time = 0.0f;
                run = false;
            }
        }
    }

    void chopper_lob::add_states(xAnimTable* table)
    {
        xAnimTableNewState(table, "CL_T_OpenDoor01", AnimState_EndTransition, 0x40, 1.0f, NULL, NULL, 0.0f, NULL, NULL,
                           NULL);
        xAnimTableNewState(table, "CL_T_ManLobber01", AnimState_EndTransition, 0x40, 1.0f, NULL, NULL, 0.0f, NULL, NULL,
                           NULL);
        xAnimTableNewState(table, "CL_T_FireLobber01", AnimState_EndTransition, 0x40, 1.0f, NULL, NULL, 0.0f, NULL,
                           NULL, NULL);
        xAnimTableNewState(table, "CL_L_FireWait01", AnimState_EndLoop, 0x40, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
        xAnimTableNewState(table, "CL_T_UnmanLobber01", AnimState_EndTransition, 0x40, 1.0f, NULL, NULL, 0.0f, NULL,
                           NULL, NULL);
        xAnimTableNewState(table, "CL_L_OpenIdle01", AnimState_EndLoop, 0x40, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
        xAnimTableNewState(table, "CL_L_CloseIdle01", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
        xAnimTableNewState(table, "CL_L_OpenLoop01", AnimState_EndLoop, 0x40, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    }

    void chopper_lob::add_transitions(xAnimTable* table)
    {
        xAnimTableNewTransition(table, "CL_L_OpenIdle01", "CL_T_ManLobber01", anoriented, NULL, 0, 0, 0.0f, 0.0f, 1, 0,
                                0.1f);
        xAnimTableNewTransition(table, "CL_L_CloseIdle01", "CL_T_OpenDoor01", anoriented, NULL, 0, 0, 0.0f, 0.0f, 1, 0,
                                0.1f);
        xAnimTableNewTransition(table, "CL_T_OpenDoor01", "CL_T_ManLobber01", NULL, NULL, AnimTransition_Default, 0,
                                0.0f, 0.0f, 1, 0, 0.1f);
        xAnimTableNewTransition(table, "CL_T_ManLobber01", "CL_T_FireLobber01", NULL, anfire_cb,
                                AnimTransition_Default, 0, 0.0f, 0.0f, 1, 0, 0.1f);
        xAnimTableNewTransition(table, "CL_T_FireLobber01", "Cl_L_FireWait01", NULL, NULL, AnimTransition_Default, 0,
                                0.0f, 0.0f, 1, 0, 0.1f);
        xAnimTableNewTransition(table, "CL_T_FireLobber01", "CL_T_UnmanLobber01", andone, andone_cb,
                                AnimTransition_Default, 0, 0.0f, 0.0f, 2, 0, 0.1f);
        xAnimTableNewTransition(table, "CL_L_FireWait01", "CL_T_FireLobber01", anfire, anfire_cb, 0, 0, 0.0f, 0.0f, 1,
                                0, 0.1f);
        xAnimTableNewTransition(table, "CL_T_UnmanLobber01", "CL_L_OpenLoop01", NULL, NULL, AnimTransition_Default, 0,
                                0.0f, 0.0f, 1, 0, 0.1f);
    }

    U32 chopper_lob::oriented(xAnimTransition*, xAnimSingle*)
    {
        return owner->frame->mat.at.dot(target_dir) >= 0.99f;
    }

    U32 chopper_lob::fire(xAnimTransition*, xAnimSingle*)
    {
        return timer <= 0.0f && lob_count < 3;
    }

    U32 chopper_lob::fire_cb(xAnimTransition*, xAnimSingle* anim)
    {
        if (anim == owner->model->Anim->Single) {
            timer = wait_time;

            xVec3 bomb_pos;
            xModelTagEval(owner->model, &tag, &bomb_pos);

            xVec3 dir = { 0.0f, 0.0f, 0.0f };
            dir.x = owner->get_target_pos().x - bomb_pos.x;
            dir.z = owner->get_target_pos().z - bomb_pos.z;
            dir.normalize();

            xVec3 target_pos =
                owner->get_target_pos() - dir * MIN(in_front_distance, MAX(0.0f, owner->get_aim_dist() - 7.0f));
            xVec3 bomb_vel = get_lob_velocity(bomb_pos, target_pos, xVec3::m_Null, z::bomb::speed,
                                              z::bomb::default_physics_properties.gravity);
            z::bomb new_bomb(bomb_pos, bomb_vel, fuse_time, z::bomb::default_physics_properties);
            bomb_ids[lob_count] = z::bomb::add(new_bomb);
            lob_count++;
            flash_time = total_flash_time;
        }

        return 0;
    }

    U32 chopper_lob::done(xAnimTransition*, xAnimSingle*)
    {
        return lob_count >= 3;
    }

    U32 chopper_lob::done_cb(xAnimTransition*, xAnimSingle*)
    {
        firing = false;
        return 0;
    }

    void chopper_lob::setup()
    {
        xVec3 position;
        owner->get_parameter("GunPosition", &position, xVec3::m_Null);
        xModelTagSetup(&tag, owner->model, &position);
        owner->get_parameter("InFrontDistance", &in_front_distance, 0.0f);
        owner->get_parameter("TotalFlashTime", &total_flash_time, 0.3f);
        firing = false;
        timer = 0.0f;
        flash_time = 0.0f;
        flash_emit_remaining = 0.0f;
        move::setup();
    }

    void chopper_lob::reset()
    {
        timer = 0.0f;
        flash_time = 0.0f;
        flash_emit_remaining = 0.0f;
        firing = false;
        move::reset();
    }

    void chopper_lob::enter_state(const behavior_implementation<common>*)
    {
        lob_count = 0;
        timer = 0.0f;
        if (xEntGetAnimFlags(owner) & 0x40) {
            // BUG: should be "CL_L_OpenIdle01"
            set_state("CL_T_OpenIdle01", 0.15f, NULL);
        } else {
            set_state("CL_L_CloseIdle01", 0.15f, NULL);
        }
    }

    void chopper_lob::detonate()
    {
        for (S32 i = 0; i < lob_count; i++) {
            z::bomb* bomb = z::bomb::get(bomb_ids[i]);
            if (bomb) {
                bomb->detonate();
            }
        }
    }

    void chopper_lob::exit_state()
    {
        timer = 0.0f;
        firing = false;
    }

    void chopper_lob::update(F32 dt)
    {
        timer -= dt;
        target_dir.assign(owner->get_target_dir_2d().x, 0.0f, owner->get_target_dir_2d().y);
        target_dir = target_dir.cross(xVec3::m_UnitAxisY);
        turn_to_face(&target_dir, dt);

        flash_time -= dt;
        if (flash_time > 0.0f) {
            xModelTagEval(owner->model, &tag, &bomb_pos_start);
            bomb_pos_end = bomb_pos_start;
            bomb_pos_end.y += 0.1f;
#if IN_JUL19
            ElectricitySystem::emit(&bomb_pos_start, &bomb_pos_end, flash_emit_remaining, dt, &flash_config, &g_O3);
#else
            ElectricitySystem::emit(&bomb_pos_start, &bomb_pos_end, flash_emit_remaining, dt, 0xFF, 0xFF, 0xFF,
                                    &flash_config, &g_O3);
#endif
        }
    }

    void chopper_lob::start(F32 fuse, F32 wait)
    {
        fuse_time = fuse;
        wait_time = wait;
        firing = true;
        owner->reset_behavior(this);
    }

    bool chopper_lob::runnable(F32)
    {
        return firing || timer >= 0.0f;
    }

    void chopper_rocket::add_states(xAnimTable* table)
    {
        xAnimTableNewState(table, "CR_T_CloseDoor01", AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL,
                           NULL);
        xAnimTableNewState(table, "CR_L_ClosedSpin01", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
        xAnimTableNewState(table, "CR_T_FireRocket01", AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL,
                           NULL);
        xAnimTableNewState(table, "CR_L_FireWait01", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    }

    void chopper_rocket::add_transitions(xAnimTable* table)
    {
        xAnimTableNewTransition(table, "CR_T_CloseDoor01", "CR_L_ClosedSpin01", NULL, NULL, AnimTransition_Default, 0,
                                0.0f, 0.0f, 1, 0, 0.1f);
        xAnimTableNewTransition(table, "CR_L_ClosedSpin01", "CR_T_FireRocket01", anoriented, NULL, 0, 0, 0.0f, 0.0f, 1,
                                0, 0.1f);
        xAnimTableNewTransition(table, "CR_T_FireRocket01", "CR_L_FireWait01", NULL, NULL, AnimTransition_Default, 0,
                                0.0f, 0.0f, 1, 0, 0.1f);
        xAnimTableNewTransition(table, "CR_L_FireWait01", "CR_T_FireRocket01", anfire, anfire_cb, 0, 0, 0.0f, 0.0f, 1,
                                0, 0.1f);
    }

    U32 chopper_rocket::oriented(xAnimTransition*, xAnimSingle*)
    {
        xVec3 dir = { 0.0f, 0.0f, 0.0f };
        dir.x = owner->get_target_dir_2d().x;
        dir.z = owner->get_target_dir_2d().y;
        return owner->frame->mat.at.dot(dir) >= 0.99f;
    }

    U32 chopper_rocket::fire(xAnimTransition*, xAnimSingle*)
    {
        return timer <= 0.0f && rocket_count < max_rocket_count;
    }

    U32 chopper_rocket::fire_cb(xAnimTransition*, xAnimSingle* anim)
    {
        if (anim == owner->model->Anim->Single) {
            timer = wait_time;
            rocket_count++;

            xVec3 position;
            xModelTagEval(owner->model, &tag[second_rocket_enabled ? rocket_count % 2 : 0], &position);

            z::rocket new_rocket(&ZPLAYER->frame->mat.pos, 1.0f, owner, position, owner->frame->mat.at,
#if IN_JUL19
                                 rocket_turn_speed, 5.0f);
#else
                                 rocket_turn_speed, rocket_speed);
#endif
            z::rocket::add(new_rocket);
        }

        return 0;
    }

    void chopper_rocket::setup()
    {
        owner->get_parameter("MaxRocketCount", &max_rocket_count, 4);
        rocket_count = max_rocket_count;

        xVec3 position;
        owner->get_parameter("RocketPosition1", &position, xVec3::m_Null);
        xModelTagSetup(&tag[0], owner->model, &position);
        owner->get_parameter("RocketPosition2", &position, xVec3::m_Null);
        xModelTagSetup(&tag[1], owner->model, &position);

        timer = 0.0f;
        second_rocket_enabled = true;
        move::setup();
    }

    void chopper_rocket::reset()
    {
        rocket_count = max_rocket_count;
        timer = 0.0f;
        second_rocket_enabled = true;
        move::reset();
    }

    void chopper_rocket::enter_state(const behavior_implementation<common>*)
    {
        timer = 0.0f;
        if (xEntGetAnimFlags(owner) & 0x40) {
            set_state("CR_T_CloseDoor01", 0.15f, NULL);
        } else {
            set_state("CR_L_ClosedSpin01", 0.15f, NULL);
        }
    }

    void chopper_rocket::exit_state()
    {
        rocket_count = max_rocket_count;
    }

    void chopper_rocket::update(F32 dt)
    {
        timer -= dt;
        face_player(dt, -1.0f);
    }

#if IN_JUL19
    void chopper_rocket::start(F32 turn_speed, F32 wait)
#else
    void chopper_rocket::start(F32 speed, F32 turn_speed, F32 wait)
#endif
    {
        rocket_turn_speed = turn_speed;
        wait_time = wait;
#if !IN_JUL19
        rocket_speed = speed;
#endif
        rocket_count = 0;
        owner->reset_behavior(this);
    }

    bool chopper_rocket::runnable(F32)
    {
        return rocket_count < max_rocket_count || timer > 0.0f;
    }

    void chopper_laser::add_states(xAnimTable* table)
    {
        xAnimTableNewState(table, "CG_T_CloseDoor01", AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL,
                           NULL);
        xAnimTableNewState(table, "CG_L_Closed01", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    }

    void chopper_laser::add_transitions(xAnimTable* table)
    {
        xAnimTableNewTransition(table, "CG_T_CloseDoor01", "CG_L_Closed01", NULL, anclosed_cb, AnimTransition_Default,
                                0, 0.0f, 0.0f, 1, 0, 0.1f);
    }

    U32 chopper_laser::closed_cb(xAnimTransition*, xAnimSingle*)
    {
        if (state == CLOSE_DOOR) {
            state = SPIN_UP;
        }
        return 0;
    }

    void chopper_laser::init()
    {
        owner->add_behavior(&laser_bones, -1);
        laser_bones.init();
        owner->add_behavior(&aim_bones, -1);
        aim_bones.init();
        behavior::init();
    }

    void chopper_laser::aim(F32 target_angle, F32 dt)
    {
        xVec3 dir = aim_bones[0].bone_pos();
        xVec3Sub(&dir, ZPLAYER->GetFloorPosition(), &dir);
        target_dir.y = dir.y + floor_offset;
        dir.y = 0.0f;
        target_dir.z = dir.length();
        target_dir.x = target_dir.z * itan(target_angle);

        for (S32 i = 0; i < aim_bones.size(); i++) {
            aim_bones[i].aim_model_space(target_dir, dt);
        }
    }

    bool chopper_laser::is_aimed()
    {
        for (S32 i = 0; i < aim_bones.size(); i++) {
            if (!aim_bones[i].is_aimed_model_space(target_dir)) {
                return false;
            }
        }
        return true;
    }

    void chopper_laser::update(F32 dt)
    {
        timer += dt;

        switch (state) {
        case CLOSE_DOOR:
        case SPIN_UP:
            aim(aim_bones[0].get_min_rotation(), dt);
            if (timer < spin_time) {
                rot_speed += dt * (max_rot_speed / spin_time);
            } else if (state == SPIN_UP && is_aimed()) {
                for (S32 i = 0; i < laser_bones.size(); i++) {
                    laser_bones[i].set_firing(true);
                }
                state = FIRE;
                timer = 0.0f;
            }
            break;
        case FIRE:
        {
            F32 min_rotation = aim_bones[0].get_min_rotation();
            F32 range = aim_bones[0].get_max_rotation() - min_rotation;
            aim(aim_bones[0].get_min_rotation() + 0.5f * range * (1.0f - icos(2.0f * M_PI * timer / period)), HUGE);
            if (timer > fire_time) {
                for (S32 i = 0; i < laser_bones.size(); i++) {
                    laser_bones[i].set_firing(false);
                }
                state = SPIN_DOWN;
                timer = 0.0f;
            }
            break;
        }
        case SPIN_DOWN:
            for (S32 i = 0; i < aim_bones.size(); i++) {
                aim_bones[i].aim_reset(dt);
            }
            if (timer < spin_time) {
                rot_speed -= dt * (max_rot_speed / spin_time);
            } else {
                rot_speed = 0.0f;
                rot.angle = 0.0f;

                bool is_reset = true;
                for (S32 i = 0; i < aim_bones.size(); i++) {
                    if (!aim_bones[i].is_aimed(0.0f)) {
                        is_reset = false;
                        break;
                    }
                }
                if (is_reset) {
                    state = DONE;
                }
            }
            break;
        }

        face_player(dt, -1.0f);
        rot.angle += rot_speed * dt;
    }

    void chopper_laser::exit_state()
    {
        state = DONE;
        for (S32 i = 0; i < laser_bones.size(); i++) {
            laser_bones[i].set_firing(false);
        }
    }

    void chopper_laser::enter_state(const behavior_implementation<common>*)
    {
        angle = 0.0f;
        timer = 0.0f;
        rot.angle = 0.0f;
        if (state == CLOSE_DOOR) {
            set_state("CG_T_CloseDoor01", 0.15f, NULL);
        } else {
            set_state("CG_L_Closed01", 0.15f, NULL);
        }
    }

    void chopper_laser::start(F32 new_period, F32 new_attack_time)
    {
        period = new_period;
        attack_time = new_attack_time;
        if (xEntGetAnimFlags(owner) & 0x40) {
            state = CLOSE_DOOR;
        } else {
            state = SPIN_UP;
        }
        owner->reset_behavior(this);
    }

    void chopper_laser::setup()
    {
        owner->get_parameter("SpinTime", &spin_time, 2.0f);
        owner->get_parameter("FireTime", &fire_time, 6.0f);
        owner->get_parameter("FloorOffset", &floor_offset, 1.0f);
        owner->get_parameter("GunRotSpeed", &max_rot_speed, 3600.0f);
        owner->get_parameter("BoneSpinAxis", &rot.axis, xVec3::m_UnitAxisZ);
        move::setup();
    }

    bool chopper_laser::runnable(F32)
    {
        return state != DONE;
    }

    void chopper_laser::before_anim_matrices(xAnimPlay*, xQuat* quat, xVec3*, S32)
    {
        xQuat q;
        xQuatFromAxisAngle(&q, &rot.axis, rot.angle);
        for (S32 i = 0; i < laser_bones.size(); i++) {
            xQuat* curr = &quat[laser_bones[i].get_bone()];
            xQuatMul(curr, curr, &q);
        }
    }

    // UNUSED: needed to match (speculative code)
    class blurred_blade_bone : public bone_behavior
    {
    public:
        struct blade
        {
            xModelInstance* model;
            F32 time_left;
            F32 rotation;
        };

        bool use_tag;
        S8 bone;
        S8 num_blades;
        S8 current_blade;
        F32 speed;
        F32 rotation;
        F32 delta_rot;
        F32 blades_per_sec;
        F32 life_time;
        F32 blade_alpha;
        blade* blades;
        xVec3 axis;
        xModelTag tag;

        virtual const char* getName() { return "blurred_blade_bone"; }
        virtual void setup();
    };

    DECOMP_FORCEACTIVE("BlurredBladeBone", "BlurredBladeSpeed", "BlurredBladeAxis", "BlurredBladeAlpha",
                       "BlurredBladePosition", "BlurredBladeModel", "BlurredBladesPerFrame", "BlurredBladeLifeTime")
    DECOMP_FORCEFLOAT(5.0f)

    // UNUSED: needed to match (speculative code)
    void blurred_blade_bone::setup()
    {
    }

#if IN_JUL19 || IN_SEP12 || IN_SEP13
    bool manual_explode::damage(zCombatDamageInfo& damageInfo)
    {
        if (damageInfo.damage >= owner->get_combat()->currentHitPoints) {
            owner->reset_behavior(this);
            return true;
        }
        return false;
    }
#endif

    void chopper_damage::add_states(xAnimTable* table)
    {
        xAnimTableNewState(table, "CD_T_HitOpen01", AnimState_EndTransition, 0x40, 1.0f, NULL, NULL, 0.0f, NULL, NULL,
                           NULL);
        xAnimTableNewState(table, "CD_T_HitClose01", AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL,
                           NULL);
        xAnimTableNewState(table, "CD_T_Taunt01", AnimState_EndTransition, 0x40, 1.0f, NULL, NULL, 0.0f, NULL, NULL,
                           NULL);
        xAnimTableNewState(table, "CD_L_OpenIdle01", AnimState_EndLoop, 0x40, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
        xAnimTableNewState(table, "CD_L_CloseIdle01", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    }

    void chopper_damage::add_transitions(xAnimTable* table)
    {
        xAnimTableNewTransition(table, "CD_T_HitOpen01", "CD_T_Taunt01", NULL, NULL, AnimTransition_Default, 0, 0.0f,
                                0.0f, 1, 0, 0.0f);
        xAnimTableNewTransition(table, "CD_T_Taunt01", "CD_L_OpenIdle01", NULL, NULL, AnimTransition_Default, 0, 0.0f,
                                0.0f, 1, 0, 0.0f);
        xAnimTableNewTransition(table, "CD_T_HitClose01", "CD_L_CloseIdle01", NULL, NULL, AnimTransition_Default, 0,
                                0.0f, 0.0f, 1, 0, 0.0f);
    }

    bool chopper_damage::damage(zCombatDamageInfo& damageInfo)
    {
#if IN_JUL19 || IN_SEP12 || IN_SEP13
        if (damageInfo.damage < owner->get_combat()->currentHitPoints) {
            run = true;
            owner->reset_behavior(this);
            return true;
        }
        return false;
#else
        run = true;
        owner->reset_behavior(this);
        return true;
#endif
    }

    void chopper_damage::enter_state(const behavior_implementation<common>*)
    {
        run = false;
        if (xEntGetAnimFlags(owner) & 0x40) {
            set_state("CD_T_HitOpen01", 0.15f, NULL);
        } else {
            set_state("CD_T_HitClose01", 0.15f, NULL);
        }
    }

    bool chopper_damage::runnable(F32 dt)
    {
        return run || in_state("CD_T_HitOpen01", 0.0f, bomb_voyage_model) ||
               in_state("CD_T_HitClose01", dt, bomb_voyage_model) || in_state("CD_T_Taunt01", dt, bomb_voyage_model);
    }

    boss_bomb_chopper* boss_bomb_chopper::chopper;

    boss_bomb_chopper::boss_bomb_chopper()
        : flying_npc_generic<common>(explode_state), lob_state(bomb_voyage_model), damage_state(bomb_voyage_model)
    {
        manager.set_manual_update(true);
#if !IN_JUL19 && !IN_SEP12 && !IN_SEP13
        add_behavior(&explode_state, -1);
#endif
        add_behavior(&follow_movepoints_state, -1);
        add_behavior(&lob_state, -1);
        add_behavior(&rocket_state, -1);
        add_behavior(&laser_state, -1);
        add_behavior(&damage_state, -1);
#if IN_JUL19 || IN_SEP12 || IN_SEP13
        add_behavior(&explode_state, -1);
#endif
        add_behavior(&blade_bones, -1);
        add_behavior(&bob_state, -1);
        add_behavior(&light_bones, -1);
    }

    void boss_bomb_chopper::static_scene_init()
    {
        chopper = NULL;

        smoke_settings = z::smoke_trail::default_config;
        smoke_settings.SMOKE_ALPHA_DELTA = -0.9f;
        smoke_settings.SMOKE_EMIT_RATE = 30.0f;
        smoke_settings.SMOKE_SIZE_DELTA = 2.0f;
        smoke_settings.SMOKE_START_SIZE = 1.3f;
        smoke_settings.SMOKE_VELOCITY.y = 4.0f;
        smoke_settings.START_ALPHA = 0.7f;
        smoke_settings.VELOCITY_RANDOM = 5.0f;
        smoke_settings.SMOKE_COLOR = 0.4f;
        smoke_settings.distance_emit = false;

        flash_config = ElectricitySystem::default_config;
        flash_config.alpha_start_fade = 0.03f;
        flash_config.color_r = 0xFF;
        flash_config.color_g = 0xFF;
        flash_config.color_b = 0xFF;
        flash_config.emit_rate = 150.0f;
        flash_config.lifetime = 0.08f;
        flash_config.size_height_delta_max = 40.0f;
        flash_config.size_height_delta_min = 10.0f;
        flash_config.size_width_delta_max = 40.0f;
        flash_config.size_width_delta_min = 10.0f;
    }

    xFactoryInst* boss_bomb_chopper::create(S32 who, RyzMemGrow* grow, void*)
    {
        if (!chopper) {
            chopper = new (who, grow) boss_bomb_chopper;
        }
        return chopper;
    }

    void boss_bomb_chopper::init_npc(xEntAsset* asset)
    {
        zEntParseModelInfo(this, HASH_boss_bombvoyage_BV_bind_MINF);
        bomb_voyage_model = model;
        common::init_npc(asset);
    }

    struct lob_attack : chopper_attack
    {
        F32 bomb_fuse_time;
        F32 wait_time;
        chopper_lob& attack_state;

        lob_attack(common* npc, chopper_lob& state, S32 stage) : chopper_attack(npc, "Lob", stage), attack_state(state)
        {
            char buffer[128];
            sprintf(buffer, "Stage%iBombFuseTime", stage);
            npc->get_parameter(buffer, &bomb_fuse_time, 8.0f);
            sprintf(buffer, "Stage%iBombWaitTime", stage);
            npc->get_parameter(buffer, &wait_time, 4.0f);
        }

        virtual void start() { attack_state.start(bomb_fuse_time, wait_time); }
        virtual bool face_sideways() { return true; }
    };

    struct laser_attack : chopper_attack
    {
        F32 period;
        F32 attack_time;
        chopper_laser& attack_state;

        laser_attack(common* npc, chopper_laser& state, S32 stage)
            : chopper_attack(npc, "Laser", stage), attack_state(state)
        {
            char buffer[128];
            sprintf(buffer, "Stage%iLaserPeriod", stage);
            npc->get_parameter(buffer, &period, 4.0f);
            sprintf(buffer, "Stage%iLaserAttackTime", stage);
            npc->get_parameter(buffer, &attack_time, 4.0f);
        }

        virtual void start() { attack_state.start(period, attack_time); }
    };

    struct rocket_attack : chopper_attack
    {
#if !IN_JUL19
        F32 rocket_speed;
#endif
        F32 rocket_turn_speed;
        F32 wait_time;
        chopper_rocket& attack_state;

        rocket_attack(common* npc, chopper_rocket& state, S32 stage)
            : chopper_attack(npc, "Rocket", stage), attack_state(state)
        {
            char buffer[128];
#if !IN_JUL19
            sprintf(buffer, "Stage%iRocketSpeed", stage);
            npc->get_parameter(buffer, &rocket_speed, 5.0f);
#endif
            sprintf(buffer, "Stage%iRocketTurnSpeed", stage);
            npc->get_parameter(buffer, &rocket_turn_speed, 7.0f);
            sprintf(buffer, "Stage%iRocketWaitTime", stage);
            npc->get_parameter(buffer, &wait_time, 4.0f);
        }

#if IN_JUL19
        virtual void start() { attack_state.start(rocket_turn_speed, wait_time); }
#else
        virtual void start() { attack_state.start(rocket_speed, rocket_turn_speed, wait_time); }
#endif
    };

    void boss_bomb_chopper::setup()
    {
        flying_npc_generic<common>::setup();
        set_default_light_kit(bomb_voyage_model);

        char buffer[256];
        for (S32 i = 0; i < 6; i++) {
            S32 stage_num = i + 1;
            sprintf(buffer, "Stage%iAttackCount", stage_num);
            get_parameter(buffer, &stages[i].attack_count, 0);

            for (S32 j = 0; j < stages[i].attack_count; j++) {
                sprintf(buffer, "Stage%iAttack%i", stage_num, j + 1);
                const char* attack;
                get_parameter(buffer, &attack, NULL);
                if (!stricmp(attack, "rocket")) {
                    stages[i].attacks[j] = new (eMemStaticType_0, 0) rocket_attack(this, rocket_state, stage_num);
                } else if (!stricmp(attack, "laser")) {
                    stages[i].attacks[j] = new (eMemStaticType_0, 0) laser_attack(this, laser_state, stage_num);
                } else {
                    stages[i].attacks[j] = new (eMemStaticType_0, 0) lob_attack(this, lob_state, stage_num);
                }
            }

            sprintf(buffer, "Stage%iWeakpoint", stage_num);
            xVec3 pos;
            get_parameter(buffer, &pos, xVec3::m_Null);
            xModelTagSetup(&weakpoints[i], model, &pos);
        }

        zThrowableSystemAddTarget(&target_pos, 0xFF, false);
        set_init_state();
    }

    void boss_bomb_chopper::set_init_state()
    {
        zCamPlayer* player_cam = zCamGetDefault();
        F32 radius;
        get_parameter("CameraRadius", &radius, 10.0f);
        player_cam->set_secondary_target(*this, radius, 0.0f);

        current_stage = current_attack = 0;
        follow_movepoints_state.start(stages[current_stage].attacks[current_attack]->face_sideways());

        S32 initially_on_atomics[6] = { 1, 3, 5, 6, 7, 8 };
        S32 on_atomic_index = 0;
        xModelInstance* atomic = model;
        for (S32 i = 0; atomic; i++) {
            if (on_atomic_index < 6 && i == initially_on_atomics[on_atomic_index]) {
                atomic->Flags |= ModelInstance_Render | ModelInstance_Eval;
                on_atomic_index++;
            } else {
                atomic->Flags &= ~(ModelInstance_Render | ModelInstance_Eval);
                if (i == 0) {
                    atomic->Flags |= ModelInstance_Eval;
                }
            }
            atomic = atomic->Next;
        }

        is_invincible = false;
        commonFlags.not_throw_target = 1;

        // BUG: 6 entries, smoke_emit_remaining has 5
        for (S32 i = 0; i < 6; i++) {
            smoke_emit_remaining[i] = 0.0f;
        }
    }

    void boss_bomb_chopper::reset()
    {
        flying_npc_generic<common>::reset();
        set_init_state();
    }

    void boss_bomb_chopper::activate()
    {
        ZPLAYER->pBossMeter->set_stage_count(6);
        common::activate();
    }

    void boss_bomb_chopper::deactivate()
    {
        ZPLAYER->pBossMeter->set_stage_count(0);
        flying_npc_generic<common>::deactivate();
    }

    void boss_bomb_chopper::BehaviorUpdate(F32 dt)
    {
        behavior* current = get_current_behavior();
        if (!current->runnable(dt)) {
            if (follow_movepoints_state.runnable(dt)) {
                follow_movepoints_state.start(stages[current_stage].attacks[current_attack]->face_sideways());
            } else {
                if (current != &follow_movepoints_state) {
                    current_attack++;
                    current_attack %= stages[current_stage].attack_count;
                }

                if (current != &follow_movepoints_state &&
                    stages[current_stage].attacks[current_attack]->move_before()) {
                    follow_movepoints_state.start(stages[current_stage].attacks[current_attack]->face_sideways());
                } else {
                    stages[current_stage].attacks[current_attack]->start();
                }
            }
        }
    }

#if !IN_JUL19
    void boss_bomb_chopper::kill(bool still_collide)
    {
#if IN_SEP12 || IN_SEP13
        common::kill(still_collide);
        xEntShow(this);
#endif
    }
#endif

    void boss_bomb_chopper::damage(const zCombatDamageInfo& damageInfo)
    {
        if (is_invincible || !valid_damage(damageInfo)) {
            return;
        }

        is_invincible = true;
        lob_state.detonate();
        is_invincible = false;

        if (damageInfo.from == ZPLAYER) {
            return;
        }

        zCombatDamageInfo newInfo(damageInfo);
        manager.damage(newInfo);
        deliver_damage(newInfo);
#if IN_JUL19
        ZPLAYER->pBossMeter->set_stage_completed(current_stage);
#endif

        if (get_combat()->currentHitPoints > 0) {
            current_stage++;
#if !IN_JUL19
            ZPLAYER->pBossMeter->set_stage_completed(current_stage);
#endif

            S32 hide = -1, display = -1;
            switch (current_stage) {
            case 1:
                hide = 3;
                display = 9;
                break;
            case 2:
                display = 4;
                break;
            case 3:
                hide = 8;
                rocket_state.disable_second_rocket();
                break;
            case 4:
                hide = 5;
                display = 0;
                break;
            case 5:
                hide = 1;
                display = 2;
                break;
            }

            xModelInstance* atomic = model;
            S32 i = 0;
            while (atomic && (hide >= i || display >= i)) {
                if (i == hide) {
                    atomic->Flags &= ~(ModelInstance_Render | ModelInstance_Eval);
                } else if (i == display) {
                    atomic->Flags |= ModelInstance_Render | ModelInstance_Eval;
                }
                atomic = atomic->Next;
                i++;
            }

            current_attack = 0;
            follow_movepoints_state.delayed_run();
#if !IN_JUL19
        } else {
            ZPLAYER->pBossMeter->set_stage_completed(6);
#endif
        }
    }

    void boss_bomb_chopper::update_npc(F32 dt)
    {
        flying_npc_generic<common>::update_npc(dt);

        xMat4x3Copy((xMat4x3*)bomb_voyage_model->Mat, &frame->mat);
#if !IN_JUL19
        xVec3 offset;
        xMat3x3RMulVec(&offset, &frame->mat, &((xMat4x3*)model->Mat)[1].pos);
        xVec3Add(((xMat4x3*)bomb_voyage_model->Mat)->pos, offset);
#endif
        xModelUpdate(bomb_voyage_model, dt);
        xModelEval(bomb_voyage_model);

        xModelTagEval(model, &weakpoints[current_stage], &target_pos);
        if (current_stage < 5) {
            prev_weakpoint_pos[current_stage] = target_pos;
        }

        for (S32 i = 0; i < current_stage; i++) {
            xVec3 smoke_pos;
            xModelTagEval(model, &weakpoints[i], &smoke_pos);
            xVec3 vel;
            xVec3Sub(vel, smoke_pos, prev_weakpoint_pos[i]);
            xVec3ScaleC(vel, 1.0f / dt);
            z::smoke_trail::emit(smoke_emit_remaining[i], smoke_pos, vel, dt, &smoke_settings);
            xVec3Copy(&prev_weakpoint_pos[i], &smoke_pos);
        }
    }

    void boss_bomb_chopper::render_npc()
    {
        common::render_npc();
        xModelBucket_Add(bomb_voyage_model);
    }
} // namespace zNPC
