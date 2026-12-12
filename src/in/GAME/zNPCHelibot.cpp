#include "xCommon.h"
#include "zNPCHelibot.h"

#include "xCam.h"
#include "xMath.h"
#include "xParticleBatch.h"
#include "xRand.h"
#include "xString.h"
#include "xstransvc.h"
#include "zHashes.h"
#include "xGlobals.h"
#include "zMain.h"
#include "zPlayer.h"
#include "zThrowableSystem.h"

namespace zNPC
{
    class glow_streak
    {
    public:
        struct particle
        {
            xVec3 pos;
            F32 size;
            F32 life;
            F32 alpha;
            F32 rot;
            F32 rot_delta;
            xVec3 velocity;
            F32 pad0;
        };

        static S32 system_id;
        static F32 rot_delta;
        static F32 life;
        static F32 start_alpha;
        static F32 fade_start;
        static F32 size;
        static F32 emit_rate;
        static F32 slow;
        static F32 horizontal_speed;
        static F32 max_y;
        static F32 min_y;
        static xColor color;

        // GUESSED NAMES: locals
        static void setup()
        {
            RwTexture* texture = (RwTexture*)xSTFindAsset(xStrHash("fx_bot_vapor"));

            xParticleBatchSystem batch_system;
            batch_system.context = NULL;
            batch_system.update = update;
            batch_system.pool_type = PGT_POS_COLOR_SIZE_ROT;
            batch_system.rs.texture = texture;
            batch_system.rs.flags = ptank_pool::FLAG_BRIGHT;
            batch_system.rs.src_blend = rwBLENDSRCALPHA;
            batch_system.rs.dst_blend = rwBLENDINVSRCALPHA;
            batch_system.stride = sizeof(particle);
            system_id = xPARTICLEBATCHADDSYSTEM(batch_system);
        }

        // GUESSED NAMES: args, locals
        static void emit(const xVec3& position, F32& emit_remaining, const xVec3& velocity, F32 dt)
        {
            F32 time_passed = (1.0f - emit_remaining) / emit_rate;
            emit_remaining += emit_rate * dt;
            S32 emit = emit_remaining;

            while (emit > 0) {
                particle* p;
                S32 count = xParticleBatchEmit(system_id, emit, (U8**)&p);
                if (count == 0) {
                    emit_remaining = 0.0f;
                    break;
                }

                particle* end = p + count;
                while (p != end) {
                    if (p == end) {
                        break;
                    }

                    F32 angle = 2.0f * (M_PI * (xurand() - 0.5f));
                    p->velocity.assign(isin(angle), 0.0f, icos(angle));
                    p->velocity *= horizontal_speed;
                    p->velocity.y = min_y + (max_y - min_y) * xurand();
                    p->rot = 2.0f * (M_PI * (xurand() - 0.5f));
                    p->rot_delta = rot_delta * (xurand() - 0.5f);
                    p->life = life - dt;
                    p->size = size;
                    p->pos = position + velocity * time_passed + p->velocity * dt;
                    p->alpha = start_alpha;
                    p++;
                    time_passed += 1.0f / emit_rate;
                    dt -= 1.0f / emit_rate;
                }

                emit -= count;
                emit_remaining -= count;
            }
        }

        static S32 update(U8* mem, S32 count, ptank_pool& pool_, F32 dt, void*)
        {
            ptank_pool__pos_color_size_rot& pool = (ptank_pool__pos_color_size_rot&)pool_;
            particle* p = (particle*)mem;
            particle* end = p + count;

            while (p != end) {
                p->life -= dt;
                if (p->life < 0.0f) {
                    // BUG: copies the next-to-last particle, not the last
                    *p = (--end)[-1];
                    continue;
                }

                if (p->life < fade_start) {
                    p->alpha = start_alpha * (p->life / fade_start);
                }

                p->rot += p->rot_delta * dt;
                p->rot = xDangleClamp(p->rot);
                p->pos += p->velocity * dt;

                F32 speed = p->velocity.length(); // GUESSED NAME
                F32 new_speed = MAX(0.0f, speed - slow * dt); // GUESSED NAME
                if (speed > 0.0f) {
                    p->velocity *= new_speed / speed;
                } else {
                    p->velocity = g_O3;
                }

                xIF_SPHERE_VISIBLE(p->pos.m_RwV3d, p->size) {
                    pool.next();
                    if (!pool.valid()) {
                        break;
                    }

                    *pool.pos = p->pos;
                    pool.SetRot(p->rot);
                    pool.color->b = color.b;
                    pool.color->g = color.g;
                    pool.color->r = color.r;
                    pool.color->a = 255.0f * p->alpha;
                    pool.size->assign(p->size, p->size);
                }

                p++;
            }

            return end - (particle*)mem;
        }
    };

    S32 glow_streak::system_id;
    F32 glow_streak::rot_delta = 1.0f;
    F32 glow_streak::life = 2.0f;
    F32 glow_streak::start_alpha = 0.4f;
    F32 glow_streak::fade_start = 2.0f;
    F32 glow_streak::size = 1.5f;
    F32 glow_streak::emit_rate = 70.0f;
    F32 glow_streak::slow = 150.0f;
    F32 glow_streak::horizontal_speed = 5.0f;
    F32 glow_streak::max_y = -15.0f;
    F32 glow_streak::min_y = -10.0f;
    xColor glow_streak::color = { 255, 255, 255, 255 };

    void energy_glow_bone::setup()
    {
        setup_base("Energy");
        owner->get_parameter("EnergyGlowOffset", index, &offset, 0.5f);
        owner->get_parameter("EnergyGlowMinVelocity", index, &min_velocity, 5.0f);
        reset();
    }

    void energy_glow_bone::reset()
    {
        emit_remaining = 0.0f;
        last_position = get_position();
    }

    void energy_glow_bone::update(F32 dt)
    {
        xVec3 position = get_position() + get_direction() * offset;
        xVec3 v = position - last_position;
        v /= dt;
        if (v.length() >= min_velocity &&
            (!owner->get_combat() || owner->get_combat()->currentHitPoints > 0)) {
            glow_streak::emit(last_position, emit_remaining, v, dt);
        }
        last_position = position;
    }

    static const xVec3 AIM_TARGET = { 0.0f, 1.0f, 2.0f };

    void heli_attack::add_transitions(xAnimTable* table)
    {
        xAnimTableNewTransition(table, "HA_T_Notice01", "HA_L_Shoot01", ancan_attack, anattack_started_cb,
                                AnimTransition_Default, 0, 0.0f, 0.0f, 2, 0, 0.1f);
        xAnimTableNewTransition(table, "HA_T_Notice01", "HA_L_Pivot01", NULL, NULL, AnimTransition_Default, 0, 0.0f,
                                0.0f, 1, 0, 0.1f);
        xAnimTableNewTransition(table, "HA_L_Pivot01", "HA_L_Shoot01", ancan_attack, anattack_started_cb, 0, 0, 0.0f,
                                0.0f, 1, 0, 0.1f);
        xAnimTableNewTransition(table, "HA_L_Shoot01", "HA_L_Pivot01", anis_done_attacking, anattack_finished_cb, 0,
                                0, 0.0f, 0.0f, 1, 0, 0.1f);
    }

    void heli_attack::add_states(xAnimTable* table)
    {
        xAnimTableNewState(table, "HA_T_Notice01", AnimState_EndTransition, 2, 1.0f, NULL, NULL, 0.0f, NULL, NULL,
                           NULL);
        xAnimTableNewState(table, "HA_L_Pivot01", AnimState_EndLoop, 2, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
        xAnimTableNewState(table, "HA_L_Shoot01", AnimState_EndLoop, 1, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    }

    // GUESSED NAMES: args
    U32 heli_attack::can_attack(xAnimTransition* tran, xAnimSingle* anim)
    {
        return owner->can_attack() && orient_blend_v < 0.01f && is_done_aiming(tran, anim);
    }

    // GUESSED NAMES: locals
    U32 heli_attack::attack_started_cb(xAnimTransition*, xAnimSingle*)
    {
        timer = 0.0f;
        for (S32 i = 0; i < energy_bones.size(); i++) {
            energy_bones[i].fire(true);
        }
        return 0;
    }

    // GUESSED NAMES: locals
    U32 heli_attack::is_done_attacking(xAnimTransition*, xAnimSingle*)
    {
        if (timer < pause_time) {
            return 0;
        }

        for (S32 i = 0; i < aim_bones.size(); i++) {
            if (!aim_bones[i].is_aimed_model_space(AIM_TARGET)) {
                return 0;
            }
        }
        return 1;
    }

    // GUESSED NAMES: locals
    U32 heli_attack::is_done_aiming(xAnimTransition*, xAnimSingle*)
    {
        for (S32 i = 0; i < aim_bones.size(); i++) {
            if (!aim_bones[i].is_aimed_model_space(-g_Y3)) {
                return 0;
            }
        }
        return 1;
    }

    // GUESSED NAMES: locals
    U32 heli_attack::attack_finished_cb(xAnimTransition*, xAnimSingle*)
    {
        detected = false;
        timer = 0.0f;
        wait_timer = wait_time;
        for (S32 i = 0; i < energy_bones.size(); i++) {
            energy_bones[i].fire(false);
        }
        return 0;
    }

    void heli_attack::enter_state(const behavior_implementation<common>*)
    {
        detected = true;
        timer = 0.0f;
        set_state("HA_T_Notice01", 0.15f, NULL);
    }

    void heli_attack::exit_state()
    {
        for (S32 i = 0; i < aim_bones.size(); i++) {
            aim_bones[i].auto_reset();
        }
        for (S32 i = 0; i < energy_bones.size(); i++) {
            energy_bones[i].fire(false);
        }
        attacker.exit_state(owner);
    }

    // GUESSED NAMES: args, locals
    void heli_attack::set_aim(const xVec3& direction, F32 dt)
    {
        for (S32 i = 0; i < aim_bones.size(); i++) {
            aim_bones[i].aim_model_space(direction, dt);
        }
    }

    void heli_attack::update(F32 dt)
    {
        if (xEntGetAnimFlags(owner) & 0x2) {
            F32 up_component = xsqrt(0.75f); // GUESSED NAME
            xVec3 aim_dir = owner->get_aim_dir();
            F32 dot = aim_dir.dot(xVec3::m_UnitAxisY); // GUESSED NAME
            xVec3 non_y_component = aim_dir - xVec3::m_UnitAxisY * dot;
            if (non_y_component.length() < 0.5f) {
                xVec3 remain;
                if (non_y_component.length() < 0.0001f) {
                    remain = xVec3::m_UnitAxisZ;
                } else {
                    remain = non_y_component.normal();
                }

                if (dot > 0.0f) {
                    aim_dir = remain * 0.5f + xVec3::m_UnitAxisY * up_component;
                } else {
                    aim_dir = remain * 0.5f - xVec3::m_UnitAxisY * up_component;
                }
            }

            aim_dir = -aim_dir;

            xQuat target_orient, current_orient;
            xMat3x3 target_orient_mat;
            xMat3x3LookVec(&target_orient_mat, &aim_dir);
            xQuatFromMat(&target_orient, &target_orient_mat);
            xQuatFromMat(&current_orient, &owner->frame->mat);
            xCam::spring_interp(current_orient, orient_blend_v, current_orient, target_orient, dt, orient_blend_speed);
            xQuatToMat(&current_orient, &owner->frame->mat);
            set_aim(-g_Y3, dt);
        } else if (xEntGetAnimFlags(owner) & 0x1) {
            timer += dt;
            if (timer >= pause_time) {
                set_aim(AIM_TARGET, dt);
            }
        }
    }

    void heli_attack::setup()
    {
        owner->get_parameter("DetectRadius", &detect_radius, 10.0f);
        owner->get_parameter("DetectPlayerSpeed", &speed_limit_2, 0.1f);
        owner->get_parameter("FacePlayerSpeed", &orient_blend_speed, 8.0f);
        owner->get_parameter("AttackPauseTime", &pause_time, 0.8f);
        owner->get_parameter("AttackWaitTime", &wait_time, 0.5f);
        speed_limit_2 *= speed_limit_2;
        orient_blend_v = 0.0f;
        detected = false;
        wait_timer = 0.0f;
    }

    void heli_attack::reset()
    {
        detected = false;
        orient_blend_v = 0.0f;
        wait_timer = 0.0f;
    }

    bool heli_attack::runnable(F32 dt)
    {
        wait_timer -= dt;
        if (wait_timer > 0.0f) {
            return false;
        }

        if (detected) {
            return true;
        }

        if (owner->get_target_dist() > detect_radius ||
            ZPLAYER->frame->mat.pos.y > owner->frame->mat.pos.y + 1.0f) {
            return false;
        }

#if IN_JUL19
        F32 speed_2 = (ZPLAYER->frame->mat.pos - ZPLAYER->frame->oldmat.pos).length2() / (dt * dt); // GUESSED NAME
        return speed_2 >= speed_limit_2 && owner->senses.CanSeeTarget();
#else
        return owner->senses.CanSeeTarget();
#endif
    }

    void fall_turn_death::update(F32 dt)
    {
        xQuat current_orient;
        F32 old_timer = timer;
        timer += dt;
        if (timer < slerp_time) {
            xQuatFromMat(&current_orient, &owner->frame->mat);
            xQuatSlerp(&current_orient, &start_orient, &target_orient, timer / slerp_time);
            xQuatToMat(&current_orient, &owner->frame->mat);
        } else if (old_timer < slerp_time) {
            xQuatToMat(&target_orient, &owner->frame->mat);
        }
        fall_swap_death::update(dt);
    }

    void fall_turn_death::reset()
    {
        fall_swap_death::reset();
    }

    void fall_turn_death::setup()
    {
        owner->get_parameter("FallSlerpTime", &slerp_time, 0.3f);
        fall_swap_death::setup();
    }

    void fall_turn_death::enter_state(const behavior_implementation<common>* prev_behavior)
    {
        timer = 0.0f;
        xQuatFromMat(&start_orient, &owner->frame->mat);

        xMat3x3 target_mat;
        target_mat.at = owner->frame->mat.at;
        target_mat.at.y = 0.0f;
        target_mat.at.safe_normalize(xVec3::m_UnitAxisZ);
        target_mat.up = xVec3::m_UnitAxisY;
        xVec3Cross(&target_mat.right, &target_mat.up, &target_mat.at);
        xQuatFromMat(&target_orient, &target_mat);

        fall_swap_death::enter_state(prev_behavior);
    }

    const xBallPhysicsProperties helibot::physics_properties = {
#if IN_JUL19
        0.5f, 0.0f, 10.0f, 0.85f, 25.0f, "Helibot Splash"
#else
        0.5f, 0.0f, 10.0f, 0.85f, 25.0f, 1.0f, "Helibot Splash", 0, 0, 0.0f, 0.0f
#endif
    };

    helibot::helibot()
        : flying_npc_generic<common>(fall_state), fall_state(&physics_state), timebomb_state(&explode_state),
          physics_state(physics_properties), attack_state(aim_bones, energy_bones)
    {
        add_behavior(&energy_bones, -1);
        add_behavior(&collide_detect_state, -1);
        add_behavior(&spline_path_state, -1);
        add_behavior(&attack_state, -1);
        add_behavior(&explode_state, -1);
        add_behavior(&timebomb_state, -1);
        add_behavior(&fall_state, -1);
        add_behavior(&aim_bones, -1);
        add_behavior(&hover, -1);
        add_behavior(&energy_glow_bones, -1);
        add_behavior(&blade_bones, -1);
        add_behavior(&physics_state, -1);
        add_behavior(&bone_spin_state, -1);
        add_behavior(&NPCSmokeBehaviorState, -1);
    }

    void helibot::scene_setup()
    {
        if (!zThrowableSystemModelAdded(asset->modelInfoID)) {
            zThrowableSystemRegister(asset->modelInfoID, HASH_boT, 30.0f, 30.0f, 3.0f, 6.0f * M_PI, 25.0f,
                                     zThrowableSystemSmallCollideCB, NULL, RobotDestroyCB, NULL, NULL,
#if IN_JUL19
                                     physics_properties.splash_name);
#else
                                     physics_properties.splash_name, 0, NULL, NULL);
#endif
        }
        common::scene_setup();
    }

    bool helibot::grabbable(GrabType)
    {
        return get_current_behavior() == &timebomb_state;
    }

#if !IN_JUL19
    xVec3 helibot::get_future_position(F32 time) const
    {
        if (get_current_behavior() == &spline_path_state) {
            return spline_path_state.get_future_position(time);
        }
        return frame->mat.pos;
    }
#endif

    void helibot::update_npc(F32 dt)
    {
        flying_npc_generic<common>::update_npc(dt);
        if (get_current_behavior() == &timebomb_state || get_current_behavior() == &fall_state ||
            get_current_behavior() == &explode_state) {
            for (S32 i = 0; i < blade_bones.size(); i++) {
                blade_bones[i].disable();
            }
        }
    }

    void helibot::static_scene_setup()
    {
        physics_death::static_setup();
        energy_bone::static_scene_setup();
        glow_streak::setup();
        light_dust::setup();
    }
} // namespace zNPC
