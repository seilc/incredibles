#include "xCommon.h"
#include "zNPCLobber.h"

#include "zBomb.h"
#include "zNPCArmor.h"
#include "zNPCWeapon.h"

namespace zNPC
{
    static ElectricitySystem::config flash_config;

    xVec3 get_lob_velocity(const xVec3& bomb_position, const xVec3& target_position, const xVec3& target_velocity,
                           F32 bomb_speed, F32 bomb_gravity)
    {
        xVec3 direction;
        xVec3 Vp = target_velocity;
        xVec3 Pt = target_position;
        xVec3 Pb;
        xVec3Copy(&Pb, &bomb_position);
        Vp.y = 0.0f;
        Pt.y = 0.0f;
        Pb.y = 0.0f;
        xVec3 Pp;
        xVec3Sub(Pp, Pt, Pb);

        F32 a = Vp.dot(Vp) - xsqr(bomb_speed);
        F32 b = 2.0f * Pp.dot(Vp);
        F32 characteristic = xsqr(b) - 4.0f * a * Pp.dot(Pp);
        F32 time = (-b - xsqrt(MAX(0.0f, characteristic))) / (2.0f * a);

        if (characteristic < 0.0f || time < 0.0f) {
            xVec3Sub(direction, target_position, bomb_position);
            F32 dist = direction.length();
            if (!xfeq0(dist)) {
                direction /= dist;
            }
            xVec3ScaleC(direction, bomb_speed);
            direction.y = 0.5f * bomb_gravity * (dist / bomb_speed);
        } else {
            xVec3Copy(&direction, &Vp);
            xVec3AddScaled(direction, Pp, 1.0f / time);
            direction.y = (target_position.y - bomb_position.y) / time + 0.5f * bomb_gravity * time;
            if (direction.y > 40.0f) {
                direction.y = 40.0f;
            }
        }

        return direction;
    }

    bool human_lob::runnable(F32 dt)
    {
        wait -= dt;
        last_dt = dt;
        return in_state("LB_T_Lob01", dt, NULL) ||
               (owner->get_target_dist_2d() > inner_radius && owner->get_target_dist_2d() < outer_radius &&
                wait <= 0.0f);
    }

    bool human_lob::grabbable(GrabType grabType)
    {
        return grabType != eGrabTypeMrIGroundToss;
    }

    void human_lob::reset()
    {
        lob_generic<move>::reset();
        emit_remaining = 0.0f;
        flash_time = 0.0f;
    }

#if !IN_JUL19
    bool human_lob::system_event(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget,
                                 U32 toParamWidgetID)
    {
        switch (toEvent) {
        case eEventNPCTurretSetAttackRadius:
            outer_radius = *toParam;
            break;
        }

        return lob_generic<move>::system_event(from, to, toEvent, toParam, toParamWidget, toParamWidgetID);
    }
#endif

    void human_lob::enter_state(const behavior_implementation<common>* prev_behavior)
    {
        behavior_implementation<common>::enter_state(prev_behavior);
        if (can_shoot_player(NULL, NULL)) {
            start_attack(NULL, NULL);
            set_state("LB_T_GunCock01", 0.15f, NULL);
        } else {
            set_state("LB_L_Pivot01", 0.15f, NULL);
        }
    }

    void human_lob::add_states(xAnimTable* table)
    {
        xAnimTableNewState(table, "LB_L_Pivot01", AnimState_EndLoop, 2, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
        xAnimTableNewState(table, "LB_T_Lob01", AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
        xAnimTableNewState(table, "LB_T_GunCock01", AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL,
                           NULL);
    }

    void human_lob::add_transitions(xAnimTable* table)
    {
        xAnimTableNewTransition(table, "LB_L_Pivot01", "LB_T_GunCock01", ancan_shoot_player, anstart_attack, 0, 0,
                                0.0f, 0.0f, 3, 0, 0.0f);
        xAnimTableNewTransition(table, "LB_T_GunCock01", "LB_T_Lob01", NULL, anlob_bomb, AnimTransition_Default, 0,
                                0.0f, 0.0f, 3, 0, 0.0f);
    }

    U32 human_lob::lob_bomb(xAnimTransition*, xAnimSingle*)
    {
        if (flash_bones != NULL && flash_bones->size() > 0) {
            (*flash_bones)[0].flash();
        }
        launch();
        wait = delay;
        return 0;
    }

    void human_lob::update(F32 dt)
    {
        if (xEntGetAnimFlags(owner) & 0x2) {
            face_player(dt, -1.0f);
        }

        firing_attack_generic<move>::update(dt);

        if (wait < -lob_timeout && !attacker.is_attacking()) {
            wait = retry_wait_time;
        }

        flash_time -= dt;
        if (flash_time > 0.0f) {
            if (use_tag) {
                xModelTagEval(owner->model, &gun_tag, &bomb_pos_start);
            } else {
                bomb_pos_start = owner->get_bone_world_position_offset(gun, gun_offset);
            }
            bomb_pos_end = bomb_pos_start;
            bomb_pos_end.y += 0.1f;
#if IN_JUL19
            ElectricitySystem::emit(&bomb_pos_start, &bomb_pos_end, emit_remaining, dt, &flash_config, &g_O3);
#else
            ElectricitySystem::emit(&bomb_pos_start, &bomb_pos_end, emit_remaining, dt, 0, 0x96, 0xFF,
                                    &flash_config, &g_O3);
#endif
        }
    }

    void human_lob::setup()
    {
        owner->get_parameter("BlastRadius", &blast_radius, 3.0f);
        owner->get_parameter("BombDamage", &bomb_damage, 10);
        F32 default_inner_radius;
        owner->get_parameter("ChaseRadius", &default_inner_radius, 6.0f);
        owner->get_parameter("LobInnerRadius", &inner_radius, default_inner_radius);
        owner->get_parameter("LobRadius", &outer_radius, 17.0f);
        owner->get_parameter("TotalFlashTime", &total_flash_time, 0.3f);
        owner->get_parameter("LobTimeout", &lob_timeout, 2.0f);
        owner->get_parameter("LobRetryWaitTime", &retry_wait_time, 2.0f);
        owner->get_parameter("LobGravity", &gravity, 35.0f);
        lob_generic<move>::setup();
        emit_remaining = 0.0f;
        flash_time = 0.0f;

        flash_config = ElectricitySystem::default_config;
        flash_config.alpha_start_fade = 0.03f;
        flash_config.color_b = 0x96;
        flash_config.color_r = 0;
        flash_config.emit_rate = 150.0f;
        flash_config.lifetime = 0.08f;
        flash_config.size_height_delta_max = 40.0f;
        flash_config.size_height_delta_min = 10.0f;
        flash_config.size_width_delta_max = 40.0f;
        flash_config.size_width_delta_min = 10.0f;
    }

    void human_lob::launch()
    {
        xVec3 target_pos =
            owner->get_aim_pos() -
            owner->get_aim_dir() * CLAMP(in_front_distance, 0.0f, MAX(0.0f, owner->get_aim_dist() - 7.0f));

        xVec3 bomb_pos;
        if (use_tag) {
            xModelTagEval(owner->model, &gun_tag, &bomb_pos);
        } else {
            bomb_pos = owner->get_bone_world_position_offset(gun, gun_offset);
        }

        xVec3 bomb_vel = get_lob_velocity(bomb_pos, target_pos, xVec3::m_Null, z::bomb::speed, gravity);

        xBallPhysicsProperties physics_properties = z::bomb::default_physics_properties;
        physics_properties.gravity = gravity;

        z::bomb new_bomb(bomb_pos, bomb_vel, 8.0f, physics_properties);
        z::bomb::add(new_bomb);

        flash_time = total_flash_time;
    }

    lobber::lobber()
    {
        add_behavior(&defend_state, -1);
        add_behavior(&stuck_state, -1);
        add_behavior(&on_edge_state, -1);
        add_behavior(&chase_state, -1);
        add_behavior(&back_away_state, -1);
        add_behavior(&run_attack_state, -1);
        add_behavior(&lob_state, -1);
        add_behavior(&home_state, -1);
        add_behavior(&patrol_movepoints_state, -1);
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

    void lobber::setup()
    {
        common::setup();
        Armor::AddArmor(this);
    }
} // namespace zNPC
