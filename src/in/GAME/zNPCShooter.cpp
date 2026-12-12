#include "xCommon.h"
#include "zNPCShooter.h"

#include "xCollide.h"
#include "xEvent.h"
#include "xMath.h"
#include "xstransvc.h"
#include "zGlobals.h"
#include "zHashes.h"
#include "zNPCArmor.h"
#include "zParticleFXCommon.h"
#include "zParticleSystemHelper.h"

namespace
{
    class MuzzleSystem : public RegisterOnFirstEmitSystem<zParticleEmitterConeVolume<zParticleColorWhiteFadeOut<zParticleMoverLinearDecel<zParticleRadiusConst<zParticlePoolType<ptank_pool__pos_color_size, zParticleBase> > > > >, MuzzleSystem>
    {
        void Register()
        {
            U32 texture_name_hash = HASH_spark_single_muzzle;
            RwTexture* texture = (RwTexture*)xSTFindAsset(texture_name_hash);

            zPARTICLESYSTEM_REGISTER_NAMED(rwBLENDSRCALPHA, rwBLENDINVSRCALPHA, 0, NULL, texture);
        }
    };

    MuzzleSystem muzzle_flash_system;

    void MuzzleFlash_LevelInit()
    {
        new (&muzzle_flash_system) MuzzleSystem;
#if IN_JUL19
        muzzle_flash_system.Reset();
#else
        muzzle_flash_system.SceneInit();
#endif
    }

    void MuzzleFlash_Emit(const xVec3& pos, const xVec3& dir)
    {
        MuzzleSystem::EmitState emit_state;

        emit_state.dir = dir;
        emit_state.dir_random = 0.3f;
        emit_state.start = pos;
        emit_state.radius = 0.15f;
        emit_state.life = 0.7f * 0.3f;
        emit_state.life_rand = 0.3f * 0.3f;
        emit_state.dist = 1.0f;
        emit_state.dist_rand = 1.0f;

        F32 num_particles = 10.0f;
        muzzle_flash_system.Emit(num_particles, emit_state);
    }
} // namespace

namespace zNPC
{
    xVec3 estimate_fire_dir(const xVec3& player_pos, const xVec3& player_dir, const xVec3& laser_position, F32 aim_y,
                            F32 target_dist_2d)
    {
        xVec3 direction;
        xVec3Copy(&direction, &player_pos);
        xVec3AddScaled(direction, player_dir, target_dist_2d);
        direction.y = aim_y;
        xVec3Sub(direction, direction, laser_position);
        direction.normalize();
        return direction;
    }

    void shoot::setup()
    {
        move::setup();
        has_fired = true;
        owner->get_parameter("ShootAttackRadius", &attack_radius, 1.5f);
        owner->get_parameter("ChaseRadius", &too_close_radius, 1.5f);
        owner->get_parameter("MaxAimTime", &aim_speed, 0.5f);
        aim_speed = 1.0f / aim_speed;
        current_wait_time = 0.0f;
        shots_left = shots_in_group;
        running = false;
    }

    bool shoot::system_event(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget,
                             U32 toParamWidgetID)
    {
        switch (toEvent) {
        case eEventSetShotDelay:
            wait_time = toParam[0];
            break;
        case eEventSetShotsInGroup:
            shots_in_group = toParam[0];
            break;
        }
        return false;
    }

    void shoot::reset()
    {
        move::reset();
        owner->get_parameter("ShotsInGroup", &shots_in_group, 3);
        owner->get_parameter("ShotDelay", &wait_time, 0.15f);
        has_fired = true;
        current_wait_time = 0.0f;
        shots_left = shots_in_group;
        running = false;
    }

    bool shoot::runnable(F32 dt)
    {
#if !IN_JUL19
        if (!running && !owner->can_attack()) {
            return false;
        }
#endif

        if (owner->get_aim_dist() < attack_radius &&
            (owner->get_aim_dist() > too_close_radius ||
             (owner->get_current_behavior() != NULL && (owner->get_current_behavior() == stuck_state ||
                                                        owner->get_current_behavior() == edge_state))) &&
            owner->senses.CanSeeTarget()) {
            if (running) {
                return true;
            }
            return owner->get_target_dist_2d() / owner->get_aim_dist() >= M_SQRT1_2 && clear_shot();
        }

        return !has_fired || in_state("RT_T_Reload01", dt, NULL);
    }

    void shoot::enter_state(const behavior_implementation<common>* prev_behavior)
    {
        running = true;
        if (can_first_shoot(NULL, NULL)) {
            set_state("RT_T_GunCock01", 0.15f, NULL);
            set_shots(NULL, NULL);
        } else {
            set_state("RT_L_AttackReady01", 0.15f, NULL);
        }
        has_fired = false;
#if !IN_JUL19
        attacker.attack(owner);
#endif
        behavior_implementation<common>::enter_state(prev_behavior);
    }

    U32 shoot::aimed(xAnimTransition* tran, xAnimSingle* anim)
    {
        return xfeq0(owner->model->Anim->Single->BilinearLerp[0] - target_aim);
    }

    U32 shoot::begin_aiming(xAnimTransition* tran, xAnimSingle* anim)
    {
        target_aim = xacos(owner->get_target_dist_2d() / owner->get_aim_dist());
        if (owner->get_aim_dir().y < 0.0f) {
            target_aim = -target_aim;
        }
        target_aim /= M_PI / 4.0f;
        target_aim = CLAMP(target_aim, -1.0f, 1.0f);
        target_aim += 1.0f;
        owner->model->Anim->Single->BilinearLerp[0] = 1.0f;
        return FALSE;
    }

    void shoot::update(F32 dt)
    {
        if (xEntGetAnimFlags(owner) & 0x2) {
            face_player(dt, -1.0f);
        }

        if (xEntGetAnimFlags(owner) & 0x40) {
            owner->model->Anim->Single->BilinearLerp[0] +=
                CLAMP(target_aim - owner->model->Anim->Single->BilinearLerp[0], -aim_speed * dt, aim_speed * dt);
        }

        current_wait_time -= dt;
        first_shot_timer -= dt;
    }

    U32 shoot::set_lerp(xAnimTransition* tran, xAnimSingle* anim)
    {
        owner->model->Anim->Single->BilinearLerp[0] = target_aim;
        return FALSE;
    }

    U32 shoot::send_first_fire_event(xAnimTransition* tran, xAnimSingle* anim)
    {
        aim_dir = estimate_fire_dir(owner->frame->mat.pos, owner->frame->mat.at, laser_bones[0].get_position(),
                                    owner->get_aim_pos().y, owner->get_target_dist_2d());
        return send_fire_event(tran, anim);
    }

    U32 shoot::send_fire_event(xAnimTransition* tran, xAnimSingle* anim)
    {
        has_fired = true;
        shots_left--;
        current_wait_time = wait_time;

        for (S32 i = 0; i < laser_bones.size(); i++) {
            laser_bones[i].fire(aim_dir, 0.0f);
            MuzzleFlash_Emit(laser_bones[i].get_position(), laser_bones[i].get_direction());
        }

        return set_lerp(tran, anim);
    }

    U32 shoot::can_shoot(xAnimTransition* tran, xAnimSingle* anim)
    {
        return current_wait_time < 0.0f && shots_left > 0 && clear_shot();
    }

    U32 shoot::fail_attack(xAnimTransition* tran, xAnimSingle* anim)
    {
        return current_wait_time < 0.0f && shots_left > 0;
    }

    U32 shoot::can_first_shoot(xAnimTransition* tran, xAnimSingle* anim)
    {
#if IN_JUL19
        return owner->can_attack() && is_facing_player(0.999f) && clear_first_shot();
#else
        return is_facing_player(0.999f) && clear_first_shot();
#endif
    }

    U32 shoot::finished_attack(xAnimTransition* tran, xAnimSingle* anim)
    {
#if IN_JUL19
        attacker.finished_attack(owner);
#endif
        return FALSE;
    }

    U32 shoot::done_reloading(xAnimTransition* tran, xAnimSingle* anim)
    {
        done_attack();
        return FALSE;
    }

    U32 shoot::set_shots(xAnimTransition* tran, xAnimSingle* anim)
    {
#if IN_JUL19
        attacker.attack(owner);
#endif
        shots_left = shots_in_group;
        return FALSE;
    }

    U32 shoot::no_shots(xAnimTransition* tran, xAnimSingle* anim)
    {
        return shots_left <= 0;
    }

    bool shoot::grabbable(GrabType grabType)
    {
        return grabType != eGrabTypeMrIGroundToss;
    }

    void shoot::exit_state()
    {
        running = false;
#if !IN_JUL19
        attacker.finished_attack(owner);
#endif
        attacker.exit_state(owner);
    }

    bool shoot::clear_first_shot()
    {
        if (first_shot_timer < 0.0f) {
            first_shot_timer = max_first_shot_timer;
            bool clear = clear_shot();
            if (!clear) {
                done_attack();
            }
            return clear;
        }
        return false;
    }

    bool shoot::clear_shot()
    {
        xRay3 ray;
        ray.dir = owner->get_aim_dir();
        ray.origin = laser_bones[0].get_position() + ray.dir;
        ray.min_t = 0.0f;
        ray.max_t = 50.0f;
        ray.flags = XRAY3_USE_MIN | XRAY3_USE_MAX;

        xCollis coll;
        coll.flags = 0;
        coll.dist = HUGE;
        coll.optr = NULL;
        coll.mptr = NULL;

        xRayHitsSceneFlags(globals.sceneCur, &ray, &coll, k_XENT_COLLTYPE_NPC, k_XENT_COLLTYPE_NPC);
        return (coll.flags & k_HIT_IT) ? false : true;
    }

    void shoot::add_states(xAnimTable* table)
    {
        xAnimTableNewStateMany(table, "RT_T_Attack01", 2, AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL,
                               NULL, NULL);
        xAnimTableNewState(table, "RT_L_AttackReady01", AnimState_EndLoop, 0x2, 1.0f, NULL, NULL, 0.0f, NULL, NULL,
                           NULL);
        xAnimTableNewState(table, "RT_L_AttackWait01", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL,
                           NULL);
        xAnimTableNewState(table, "RT_L_Aim01", AnimState_EndLoop, 0x40, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
        xAnimTableNewState(table, "RT_T_Reload01", AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL,
                           NULL);
        xAnimTableNewState(table, "RT_T_GunCock01", AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL,
                           NULL);
    }

    void shoot::add_transitions(xAnimTable* table)
    {
        xAnimTableNewTransition(table, "RT_L_Aim01", "RT_T_Attack01", anaimed, ansend_first_fire_event, 0, 0, 0.0f,
                                0.0f, 1, 0, 0.0f);
        xAnimTableNewTransition(table, "RT_T_Attack01 RT_L_AttackWait01", "RT_T_Attack02", ancan_shoot,
                                ansend_fire_event, 0, 0, 0.0f, 0.0f, 3, 0, 0.0f);
        xAnimTableNewTransition(table, "RT_T_Attack02", "RT_T_Attack01", ancan_shoot, ansend_fire_event, 0, 0, 0.0f,
                                0.0f, 3, 0, 0.0f);
#if IN_JUL19
        xAnimTableNewTransition(table, "RT_T_Attack#", "RT_T_Reload01", anno_shots, anfinished_attack,
                                AnimTransition_Default, 0, 0.0f, 0.0f, 2, 0, 0.0f);
        xAnimTableNewTransition(table, "RT_T_Attack#", "RT_L_AttackWait01", NULL, anset_lerp, AnimTransition_Default,
                                0, 0.0f, 0.0f, 1, 0, 0.0f);
        xAnimTableNewTransition(table, "RT_L_AttackWait01", "RT_T_Reload01", anfail_attack, anfinished_attack, 0, 0,
                                0.0f, 0.0f, 2, 0, 0.0f);
        xAnimTableNewTransition(table, "RT_T_Reload01", "RT_L_AttackReady01", NULL, andone_reloading,
                                AnimTransition_Default, 0, 0.0f, 0.0f, 1, 0, 0.0f);
        xAnimTableNewTransition(table, "RT_L_AttackReady01", "RT_T_GunCock01", ancan_first_shoot, anset_shots, 0, 0,
                                0.0f, 0.0f, 1, 0, 0.0f);
        xAnimTableNewTransition(table, "RT_T_GunCock01", "RT_L_Aim01", NULL, anbegin_aiming, AnimTransition_Default, 0,
                                0.0f, 0.0f, 1, 0, 0.0f);
#else
        xAnimTableNewTransition(table, "RT_T_Attack#", "RT_T_Reload01", anno_shots, anfinished_attack,
                                AnimTransition_Default, 0, 0.0f, 0.0f, 2, 0, 0.1f);
        xAnimTableNewTransition(table, "RT_T_Attack#", "RT_L_AttackWait01", NULL, anset_lerp, AnimTransition_Default,
                                0, 0.0f, 0.0f, 1, 0, 0.1f);
        xAnimTableNewTransition(table, "RT_L_AttackWait01", "RT_T_Reload01", anfail_attack, anfinished_attack, 0, 0,
                                0.0f, 0.0f, 2, 0, 0.1f);
        xAnimTableNewTransition(table, "RT_T_Reload01", "RT_L_AttackReady01", NULL, andone_reloading,
                                AnimTransition_Default, 0, 0.0f, 0.0f, 1, 0, 0.1f);
        xAnimTableNewTransition(table, "RT_L_AttackReady01", "RT_T_GunCock01", ancan_first_shoot, anset_shots, 0, 0,
                                0.0f, 0.0f, 1, 0, 0.1f);
        xAnimTableNewTransition(table, "RT_T_GunCock01", "RT_L_Aim01", NULL, anbegin_aiming, AnimTransition_Default, 0,
                                0.0f, 0.0f, 1, 0, 0.1f);
#endif
    }

    void wait_shoot::setup()
    {
        shoot::setup();
        owner->get_parameter("GroupDelay", &time_between_volleys, 3.0f);
        volley_timer = 0.0f;
    }

    void wait_shoot::reset()
    {
        shoot::reset();
        volley_timer = 0.0f;
    }

    bool wait_shoot::runnable(F32 dt)
    {
        volley_timer -= dt;
        return volley_timer < 0.0f && shoot::runnable(dt);
    }

    void wait_shoot::done_attack()
    {
        volley_timer = time_between_volleys;
    }

    bool strafe_shoot::runnable(F32 dt)
    {
        return !strafe_state.runnable(dt) && shoot::runnable(dt);
    }

    bool strafe::runnable(F32 dt)
    {
        return distance > 0.0f && (running || owner->get_current_behavior() == shoot_state);
    }

#if !IN_JUL19
    bool strafe::grabbable(GrabType grabType)
    {
        return grabType != eGrabTypeMrIGroundToss;
    }
#endif

    void strafe::add_states(xAnimTable* table)
    {
        xAnimTableNewState(table, "ST_L_Left01", AnimState_EndLoop, 0x400, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
        xAnimTableNewState(table, "ST_L_Right01", AnimState_EndLoop, 0x400, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
        xAnimTableNewState(table, "ST_L_Turn01", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    }

    void strafe::add_transitions(xAnimTable* table)
    {
        xAnimTableNewTransition(table, "ST_L_Turn01", "ST_L_Left01", anstart_strafe_left, NULL, 0, 0, 0.0f, 0.0f, 1,
                                0, 0.1f);
        xAnimTableNewTransition(table, "ST_L_Turn01", "ST_L_Right01", anstart_strafe_right, NULL, 0, 0, 0.0f, 0.0f, 1,
                                0, 0.1f);
    }

    void strafe::setup()
    {
        owner->get_parameter("StrafeMaxDistance", &max_distance, 5.0f);
        owner->get_parameter("StrafeMinDistance", &min_distance, 1.0f);
        npc_move::setup();
    }

    void strafe::update(F32 dt)
    {
        face_player(dt, -1.0f);
        if (xEntGetAnimFlags(owner) & 0x400) {
            owner->frame->dpos *= 3.0f;
            if (physics_move(dt)) {
                distance -= (owner->frame->mat.pos - owner->frame->oldmat.pos).length();
            } else {
                distance = 0.0f;
            }
        } else if (is_facing_player(0.99f)) {
            start();
        }
    }

    U32 strafe::start_strafe_left(xAnimTransition* tran, xAnimSingle* anim)
    {
        return started && left;
    }

    U32 strafe::start_strafe_right(xAnimTransition* tran, xAnimSingle* anim)
    {
        return started && !left;
    }

    void strafe::enter_state(const behavior_implementation<common>* prev_behavior)
    {
        running = true;
        if (!is_facing_player(0.99f)) {
            started = false;
            set_state("ST_L_Turn01", 0.15f, NULL);
        } else {
            start();
            if (left) {
                set_state("ST_L_Left01", 0.15f, NULL);
            } else {
                set_state("ST_L_Right01", 0.15f, NULL);
            }
        }
    }

    void strafe::exit_state()
    {
        running = false;
        distance = 0.0f;
    }

    void strafe::start()
    {
        F32 angle = distance / owner->get_target_dist_2d();
        xVec3 dir = { 0.0f, 0.0f, 0.0f };
        dir.x = owner->get_target_dir_2d().x;
        dir.z = owner->get_target_dir_2d().y;
        xVec3 right = dir.cross(left ? xVec3::m_UnitAxisY : -xVec3::m_UnitAxisY);
        xVec3 dest = owner->get_target_pos() + right * isin(angle) + dir * icos(angle);
        if (!owner->navigation_behavior->pos_on_mesh(dest)) {
            left = !left;
        }
        started = true;
    }

    void strafe::go()
    {
        distance = min_distance + xurand() * (max_distance - min_distance);
        left = xurand() >= 0.5f;
    }

    shooter::shooter() : strafe_state(&shoot_state), shoot_state(laser_bones, strafe_state, &stuck_state, &on_edge_state)
    {
        add_behavior(&defend_state, -1);
        add_behavior(&stuck_state, -1);
        add_behavior(&on_edge_state, -1);
        add_behavior(&strafe_state, -1);
        add_behavior(&chase_state, -1);
        add_behavior(&run_attack_state, -1);
        add_behavior(&shoot_state, -1);
        add_behavior(&home_state, -1);
        add_behavior(&busy_state, -1);
        add_behavior(&patrol_movepoints_state, -1);
        add_behavior(&scramble_state, -1);
        add_behavior(&take_damage_state, -1);
        add_behavior(&npc_jump_state, -1);
        add_behavior(&carry_state, -1);
        add_behavior(&projectile_state, -1);
#if IN_JUL19
        add_behavior(&ledge_thrown_state, -1);
#endif
        add_behavior(&laser_bones, -1);
    }

    void shooter::static_scene_setup()
    {
        MuzzleFlash_LevelInit();
    }

    void shooter::setup()
    {
        glare_bone::add_glare_bones(this);
        common::setup();
        Armor::AddArmor(this);
    }

    void shooter::update_npc(F32 dt)
    {
        common::update_npc(dt);
    }
} // namespace zNPC
