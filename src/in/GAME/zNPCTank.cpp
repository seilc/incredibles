#include "xCommon.h"
#include "zNPCTank.h"

#include "xCam.h"
#include "xDecal.h"
#include "xGlobals.h"
#include "xMath.h"
#include "xParticleBatch.h"
#include "xPtankPool.h"
#include "xRand.h"
#include "xstransvc.h"
#include "xutil.h"
#include "zBomb.h"
#include "zEvent.h"
#include "zFXEnergySystem.h"
#include "zHudBossMeter.h"
#include "zMain.h"
#include "zNPCArmor.h"
#include "zPlayer.h"

#include <stdio.h>

namespace
{
    const zFlameThrowerCfg FTCfgTank = {
        2.0f, 10.0f, 18.0f, 100.0f, 30.0f, 0.1f, 0.0f, 0.0f, 0.0f, 0.07f, 0.02f, 0.05f, 2.7f, -4.0f, 1.1f, 255.0f, 0.0f,
        128, 10.5f, 100.0f, 16.0f, 3.5f, 0.0f, 0.0f, 0.1f, 0.4f, -2.0f, 0.2f, 5.0f, -2.5f, 0.75f, 255.0f
    };

    const xDecalEmitter::curve_node tread_curve[2] = {
        { 0.0f, { 0xFF, 0xFF, 0xFF, 0xFF }, 1.0f },
        { 1.0f, { 0xFF, 0xFF, 0xFF, 0x00 }, 1.0f },
    };

    xDecalEmitter tread_emitter;
} // namespace

namespace zNPC
{
    class churn_rock
    {
    public:
        struct particle
        {
            xVec3 pos;
            F32 size;
            F32 life;
            xVec3 velocity;
            F32 ground;
            F32 pad0;
            F32 pad1;
            F32 pad2;
        };

        static S32 system_id;
        static F32 life;
        static F32 fade_start;
        static F32 min_size;
        static F32 max_size;
        static F32 emit_rate;
        static xVec3 vel;
        static F32 gravity;
        static F32 bounce;

        static void setup()
        {
            RwTexture* texture = (RwTexture*)xSTFindAsset(xStrHash("combat_hit_rocks"));
            if (texture) {
                xParticleBatchSystem batch_system;
                batch_system.context = NULL;
                batch_system.update = update;
                batch_system.pool_type = PGT_POS_COLOR_SIZE;
                batch_system.rs.texture = texture;
                batch_system.rs.flags = 0;
                batch_system.rs.src_blend = rwBLENDSRCALPHA;
                batch_system.rs.dst_blend = rwBLENDINVSRCALPHA;
                batch_system.stride = sizeof(particle);
                system_id = xPARTICLEBATCHADDSYSTEM(batch_system);
            }
        }

        static void emit(const xVec3& position, F32& emit_remaining, F32 dt)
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

                    p->life = life - dt;
                    p->size = min_size + xurand() * (max_size - min_size);
                    p->pos = position;
                    p->velocity.x = vel.x * (xurand() - 0.5f);
                    p->velocity.y = vel.y * MAX(0.0f, xurand() - 0.5f);
                    p->velocity.z = vel.z * (xurand() - 0.5f);
                    p->ground = position.y;
                    time_passed += 1.0f / emit_rate;
                    dt -= 1.0f / emit_rate;
                    p++;
                }

                emit_remaining -= count;
                emit -= count;
            }
        }

        static S32 update(U8* mem, S32 count, ptank_pool& pool_, F32 dt, void*)
        {
            ptank_pool__pos_color_size& pool = (ptank_pool__pos_color_size&)pool_;
            particle* p = (particle*)mem;
            particle* end = p + count;

            while (p != end) {
                p->life -= dt;
                if (p->life < 0.0f) {
                    // BUG: copies the next-to-last particle, not the last
                    *p = (--end)[-1];
                    continue;
                }

                p->pos += p->velocity * dt;
                p->velocity.y -= gravity * dt;

                if (p->pos.y < p->ground) {
                    p->pos.y = p->ground + (p->ground - p->pos.y);
                    p->velocity.y = MAX(0.0f, -p->velocity.y - bounce);
                    if (p->velocity.y == 0.0f) {
                        p->pos.y = p->ground;
                    }
                }

                xIF_SPHERE_VISIBLE(p->pos.m_RwV3d, p->size) {
                    pool.next();
                    if (!pool.valid()) {
                        break;
                    }

                    *pool.pos = p->pos;
                    pool.color->b = 255;
                    pool.color->g = 255;
                    pool.color->r = 255;
                    pool.color->a = 255.0f * MIN(p->life / fade_start, 1.0f);
                    pool.size->assign(p->size, p->size);
                }

                p++;
            }

            return end - (particle*)mem;
        }
    };

    S32 churn_rock::system_id = -1;
    F32 churn_rock::life = 1.0f;
    F32 churn_rock::fade_start = 0.1f;
    F32 churn_rock::min_size = 0.05f;
    F32 churn_rock::max_size = 0.2f;
    F32 churn_rock::emit_rate = 30.0f;
    xVec3 churn_rock::vel = { 6.0f, 60.0f, 6.0f };
    F32 churn_rock::gravity = 30.0f;
    F32 churn_rock::bounce = 10.0f;

    light_dust::config wheel_bone::dust_config;

    void wheel_bone::add_wheel_bones(common* owner)
    {
        char bone_parameter_name[100], radius_parameter_name[100], axis_parameter_name[100];
        char tilt_parameter_name[100], tilt_axis_parameter_name[100];
        U32 number = 1;
        bool should_continue = true;

        while (should_continue) {
            sprintf(bone_parameter_name, "WheelBone%d", number);

            S32 bone;
            owner->get_parameter(bone_parameter_name, &bone, -1);
            if (bone != -1) {
                wheel_bone* wheel = new (xMEMALLOC(sizeof(wheel_bone), 0)) wheel_bone;
                wheel->bone = bone;
                wheel->last_position = owner->get_bone_world_position(bone);

                sprintf(radius_parameter_name, "WheelRadius%d", number);
                sprintf(axis_parameter_name, "WheelAxis%d", number);
                sprintf(tilt_parameter_name, "WheelTilt%d", number);
                sprintf(tilt_axis_parameter_name, "WheelTiltAxis%d", number);

                S32 tread_count;
                owner->get_parameter("WheelTreadCount", number, &tread_count, 17);
                owner->get_parameter("WheelTreadWidth", number, &wheel->tread_width, 1.0f);
                owner->get_parameter("WheelTreadHeight", number, &wheel->tread_height, 0.5f);
                wheel->emit_period = 2.0f * M_PI / tread_count;
                owner->get_parameter(radius_parameter_name, &wheel->radius, 1.0f);
                owner->get_parameter(axis_parameter_name, &wheel->rotation.axis, xVec3::m_UnitAxisX);

                xRot wheel_tilt;
                owner->get_parameter(tilt_parameter_name, &wheel_tilt.angle, 0.0f);
                owner->get_parameter(tilt_axis_parameter_name, &wheel_tilt.axis, xVec3::m_UnitAxisZ);

                wheel->rotation.axis.safe_normalize(xVec3::m_UnitAxisX);
                wheel->rotation.angle = 0.0f;
                wheel_tilt.angle = DEG2RAD(wheel_tilt.angle);
                wheel_tilt.axis.safe_normalize(xVec3::m_UnitAxisZ);
                xQuatFromRot(&wheel->tilt, &wheel_tilt);

                owner->add_behavior(wheel);
            } else {
                should_continue = false;
            }

            number++;
        }
    }

    void wheel_bone::update(F32 dt)
    {
        xVec3 position = owner->get_bone_world_position(bone);

#if !IN_JUL19
        if (had_last_position) {
#endif
            F32 distance = (position - last_position).dot(owner->frame->mat.at);
            if (distance > 0.01f) {
                xVec3 ground_position = position;
                ground_position.y = owner->frame->mat.pos.y;
                churn_rock::emit(ground_position, emit_remaining, dt);
                light_dust::emit(ground_position, g_Y3, dust_emit, g_O3, dt, &dust_config);
            }

            last_position = position;
            rotation.angle -= distance / radius;
            emit_angle += distance / radius;

#if !IN_JUL19
            bool emit = false;
#endif
            if (emit_angle >= emit_period) {
                emit_angle -= emit_period;
#if !IN_JUL19
                emit = true;
            } else if (emit_angle <= -emit_period) {
                emit_angle += emit_period;
                emit = true;
            }

            if (emit) {
#endif
                xMat4x3 emit_mat;
                emit_mat.pos = owner->get_bone_world_position(bone);
                xVec3AddScaled(&emit_mat.pos, (xVec3*)&owner->model->Mat[bone].up, -radius);
                xVec3Copy(&emit_mat.at, &owner->frame->mat.up);
                xVec3ScaleC(emit_mat.up, owner->frame->mat.at, tread_height);
                xVec3ScaleC(emit_mat.right, owner->frame->mat.right, tread_width);
                tread_emitter.emit(emit_mat, -1);
            }
#if !IN_JUL19
        } else {
            had_last_position = true;
            xVec3Copy(&last_position, &position);
        }
#endif
    }

    void wheel_bone::before_anim_matrices(xAnimPlay*, xQuat* pQuat, xVec3*, S32)
    {
        xQuat q;
        xQuatFromRot(&q, &rotation);
        xQuatMul(&q, &tilt, &q);
        xQuatMul(&pQuat[bone], &q, &pQuat[bone]);
    }

    void wheel_bone::setup()
    {
        emit_remaining = 0.0f;
        dust_emit = 0.0f;
        dust_config = light_dust::default_config;
        dust_config.emit_rate = 100.0f;
        dust_config.min_life = dust_config.max_life = 0.5f;
#if !IN_JUL19
        emit_angle = 0.0f;
        rotation.angle = 0.0f;
        had_last_position = false;
#endif
    }

    void wheel_bone::reset()
    {
        emit_remaining = dust_emit = 0.0f;
#if !IN_JUL19
        emit_angle = 0.0f;
        rotation.angle = 0.0f;
        had_last_position = false;
#endif
    }

    zIncrediSlam::config shockwave_attack::cfg;

    void shockwave_attack::add_states(xAnimTable* table)
    {
        xAnimTableNewState(
            table, "SA_T_SlamDown01", AnimState_EndTransition, 0x4, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
        xAnimTableNewState(
            table, "SA_T_SlamUp01", AnimState_EndTransition, 0x4, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
        xAnimTableNewState(table, "SA_L_Idle01", AnimState_EndLoop, 0x4, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    }

    void shockwave_attack::add_transitions(xAnimTable* table)
    {
        xAnimTableNewTransition(
            table, "SA_T_SlamDown01", "SA_T_SlamUp01", NULL, anstart_wave, AnimTransition_Default, 0, 0.0f, 0.0f, 1, 0,
            0.0f);
        xAnimTableNewTransition(
            table, "SA_T_SlamUp01", "SA_L_Idle01", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1, 0, 0.0f);
    }

    void shockwave_attack::enter_state(const behavior_implementation<common>*)
    {
        set_state("SA_T_SlamDown01", 0.15f, NULL);
    }

    U32 shockwave_attack::start_wave(xAnimTransition*, xAnimSingle*)
    {
        zIncrediSlamMgr::StartSlam(owner->frame->mat, max_radius, 0, &cfg, ZPLAYER, true);
        return 0;
    }

    void shockwave_attack::update(F32 dt)
    {
        face_player(dt, -1.0f);
        time += dt;

        F32 radius = time * cfg.waveParams.speed / 20.0f;
        if (owner->get_target_dist_2d() <= radius) {
            xVec3 knockback = { 0.0f, 0.0f, 0.0f };
            knockback.x = knockback_away * owner->get_target_dir_2d().x;
            knockback.y = knockback_up;
            knockback.z = knockback_away * owner->get_target_dir_2d().y;
            zCombatDamage(
                ZPLAYER,
                zCombatDamageInfo(owner, 10, zHS_KNOCKBACK, zHT_GENERAL, knockback, xVec3::m_Null, xVec3::m_Null));
        }
    }

    void shockwave_attack::setup()
    {
        owner->get_parameter("ShockwaveRange", &max_radius, 9.0f);
        owner->get_parameter("MaxWaveRadius", &max_radius, max_radius);
        owner->get_parameter("WaveKnockbackUp", &knockback_up, 10.0f);
        owner->get_parameter("WaveKnockbackAway", &knockback_away, 15.0f);

        const char* texture_name;
        owner->get_parameter("WaveTexture", &texture_name, "Shockwave");

        cfg = zIncrediSlam::default_config;

        U32 slamParticleTextureID = xStrHash("rocket_smoke");
        U32 slamWaveTextureID = xStrHash("fx_bot_slam");
        cfg.particleTex = (RwTexture*)xSTFindAsset(slamParticleTextureID);

        RwTexture* tex = (RwTexture*)xSTFindAsset(slamWaveTextureID);
        if (tex) {
            cfg.textureRaster = tex->raster;
        }

        cfg.delta_rot = 1.0f;
        cfg.genParTime = 0.003f;
        cfg.gravity = -3.0f;
        cfg.num_waves = 1;
        cfg.start_alpha = 0.4f;
        cfg.waveParams.endSize = 4.0f;
        cfg.waveParams.height = 2.0f;
        cfg.waveParams.life = 0.4f;
        cfg.waveParams.plife = 1.5f;
        cfg.waveParams.scrollSpeed = 0.0f;
        cfg.waveParams.speed = 700.0f;
        cfg.waveParams.startSize = 1.5f;
        cfg.waveParams.velAdd.y = 0.0f;
        time = HUGE;
        move::setup();
    }

    void shockwave_attack::reset()
    {
        time = HUGE;
    }

    void light_damage::add_states(xAnimTable* table)
    {
        xAnimTableNewState(
            table, "LD_T_Laser01", AnimState_EndTransition, 0x4, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
        xAnimTableNewState(table, "LD_T_Lob01", AnimState_EndTransition, 0x8, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
        xAnimTableNewState(
            table, "LD_T_FlameThrower01", AnimState_EndTransition, 0x10, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    }

    void light_damage::enter_state(const behavior_implementation<common>*)
    {
        run = false;

        U32 flags = xEntGetAnimFlags(owner);
        if (flags & 0x8) {
            set_state("LD_T_Lob01", 0.15f, NULL);
        } else if (flags & 0x10) {
            set_state("LD_T_FlameThrower01", 0.15f, NULL);
        } else {
            set_state("LD_T_Laser01", 0.15f, NULL);
        }
    }

    void tank_sleep::setup()
    {
        asleep = true;
        owner->get_parameter("DetectRadius", &detect_radius, 40.0f);
    }

    void tank_sleep::reset()
    {
        asleep = true;
        ZPLAYER->pBossMeter->set_stage_count(0);
    }

    bool tank_sleep::runnable(F32 dt)
    {
        bool in_anim = in_state("SP_T_Open01", dt, NULL);
        return asleep || in_anim;
    }

    void tank_sleep::add_states(xAnimTable* table)
    {
        xAnimTableNewState(table, "SP_L_Sleep01", AnimState_EndLoop, 0x1, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
        xAnimTableNewState(
            table, "SP_T_Open01", AnimState_EndTransition, 0x1, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    }

    void tank_sleep::enter_state(const behavior_implementation<common>*)
    {
        set_state("SP_L_Sleep01", 0.15f, NULL);
    }

    void tank_sleep::add_transitions(xAnimTable* table)
    {
        xAnimTableNewTransition(
            table, "SP_L_Sleep01", "SP_T_Open01", anis_player_close, anwake_up, 0, 0, 0.0f, 0.0f, 1, 0, 0.1f);
    }

    U32 tank_sleep::is_player_close(xAnimTransition*, xAnimSingle*)
    {
        return owner->get_target_dist() < detect_radius;
    }

    U32 tank_sleep::wake_up(xAnimTransition*, xAnimSingle*)
    {
        asleep = false;
        ZPLAYER->pBossMeter->set_stage_count(1);
#if !IN_JUL19
        ZPLAYER->pBossMeter->set_health(1.0f);
#endif
        return 0;
    }

    bool tank_sleep::system_event(xBase*, xBase*, U32 toEvent, const F32*, xBase*, U32)
    {
        switch (toEvent) {
        case eEventNPCWakeUp:
            wake_up(NULL, NULL);
            set_state("SP_T_Open01", 0.15f, NULL);
            break;
        }

        return false;
    }

    void laser_beam::init()
    {
        owner->add_behavior(&uber_bones);
        uber_bones.init();
    }

    void laser_beam::update(F32 dt)
    {
        for (S32 i = aim_begin; i < aim_end; i++) {
            xVec3 aim_dir;
            xVec3Sub(aim_dir, aim_pos, aim_bones[i].bone_pos());
            aim_bones[i].aim(aim_dir, dt);
        }
    }

    void laser_beam::setup()
    {
        owner->get_parameter("LaserBeamAimMin", &aim_begin, 1);
        owner->get_parameter("LaserBeamAimMax", &aim_end, aim_bones.size());
        aim_begin--;
        move::setup();
    }

    void laser_beam::exit_state()
    {
        for (S32 i = aim_begin; i < aim_end; i++) {
            aim_bones[i].auto_reset();
        }

        for (S32 i = 0; i < uber_bones.size(); i++) {
            uber_bones[i].stop_firing();
        }
    }

    void tank_beam::add_states(xAnimTable* table)
    {
        xAnimTableNewState(table, "TB_L_Lasers01", AnimState_EndLoop, 0x4, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
        xAnimTableNewState(table, "TB_L_Lob01", AnimState_EndLoop, 0x8, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
        xAnimTableNewState(
            table, "TB_L_FlameThrower01", AnimState_EndLoop, 0x10, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    }

    void tank_beam::exit_state()
    {
        laser_beam::exit_state();
    }

    void tank_beam::enter_state(const behavior_implementation<common>* prev_behavior)
    {
        start = true;

        U32 flags = xEntGetAnimFlags(owner);
        if (flags & 0x8) {
            set_state("TB_L_Lob01", 0.15f, NULL);
        } else if (flags & 0x10) {
            set_state("TB_L_FlameThrower01", 0.15f, NULL);
        } else {
            set_state("TB_L_Lasers01", 0.15f, NULL);
        }

        behavior_implementation<common>::enter_state(prev_behavior);
    }

    void tank_beam::update(F32 dt)
    {
        if (start && !uber_bones[0].runnable(0.0f)) {
            xVec2 facing = { 0.0f, 0.0f };
            facing.x = owner->frame->mat.at.x;
            facing.y = owner->frame->mat.at.z;
            if (facing.dot(owner->get_target_dir_2d()) < 0.95f) {
                face_player(dt, -1.0f);
                return;
            }

            start = false;
            aim_pos = owner->get_target_pos();
            for (S32 i = 0; i < uber_bones.size(); i++) {
                uber_bones[i].fire();
            }
        }

        laser_beam::update(dt);
    }

    void tank_beam::start_attack(F32)
    {
        owner->reset_behavior(this);
    }

    void tank_flamethrower::init()
    {
        owner->add_behavior(&flame_bones);
        flame_bones.init();
    }

    void tank_flamethrower::add_states(xAnimTable* table)
    {
        xAnimTableNewState(
            table, "TF_T_FlipFlameFwdLaserBk01", AnimState_EndTransition, 0x4, 1.0f, NULL, NULL, 0.0f, NULL, NULL,
            NULL);
        xAnimTableNewState(
            table, "TF_T_FlipFlameFwdLobBk01", AnimState_EndTransition, 0x8, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
        xAnimTableNewState(
            table, "TF_L_FlameThrower01", AnimState_EndLoop, 0x10, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
        xAnimTableNewState(
            table, "TF_T_Reload01", AnimState_EndTransition, 0x10, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    }

    void tank_flamethrower::start_attack(F32 attack_param)
    {
        flame_turn_speed = max_angle / attack_param;
        rot_angle = max_angle;
        owner->reset_behavior(this);
    }

    void tank_flamethrower::add_transitions(xAnimTable* table)
    {
        xAnimTableNewTransition(
            table, "TF_T_Flip*", "TF_L_FlameThrower01", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 3, 0, 0.0f);
        xAnimTableNewTransition(
            table, "TF_L_FlameThrower01", "TF_T_Reload01", anreload, NULL, 0, 0, 0.0f, 0.0f, 3, 0, 0.0f);
    }

    U32 tank_flamethrower::reload(xAnimTransition*, xAnimSingle*)
    {
        return state == DONE;
    }

    void tank_flamethrower::reset()
    {
        state = DONE;
        move::reset();
    }

    void tank_flamethrower::setup()
    {
        state = DONE;
        owner->get_parameter("FlameRange", &flame_range, 15.0f);
        owner->get_parameter("FlameRotationAngle", &max_angle, 720.0f);
        max_angle = DEG2RAD(max_angle);
        owner->get_parameter("FlameBone1", &bone, 0);
        owner->get_parameter("FlameAimMin", &aim_begin, 1);
        owner->get_parameter("FlameAimMax", &aim_end, aim_bones.size());
        owner->get_parameter("FlameExtendTime", &extend_time, FTCfgTank.PARTICLE_A_LIFE);
        aim_begin--;

        for (S32 i = 0; i < flame_bones.size(); i++) {
            flame_bones[i].set_config(FTCfgTank);
        }

        npc_move::setup();
    }

    void tank_flamethrower::exit_state()
    {
        for (S32 i = 0; i < flame_bones.size(); i++) {
            flame_bones[i].turn_off();
        }

        for (S32 i = aim_begin; i < aim_end; i++) {
            aim_bones[i].auto_reset();
        }
    }

    void tank_flamethrower::enter_state(const behavior_implementation<common>*)
    {
        U32 flags = xEntGetAnimFlags(owner);
        if (flags & 0x8) {
            set_state("TF_T_FlipFlameFwdLobBk01", 0.15f, NULL);
        } else if (flags & 0x10) {
            set_state("TF_L_FlameThrower01", 0.15f, NULL);
        } else {
            set_state("TF_T_FlipFlameFwdLaserBk01", 0.15f, NULL);
        }

        state = GET_IN_POSITION;
    }

    bool tank_flamethrower::aim(F32 dt)
    {
        bool aimed = true;
        for (S32 i = aim_begin; i < aim_end; i++) {
            xVec3 dir = { 0.0f, 0.0f, 0.0f };
#if IN_JUL19
            dir.y = 1.0f + owner->frame->mat.pos.y - aim_bones[i].bone_pos().y;
#else
            dir.y = 1.0f + ZPLAYER->GetFloorPosition()->y - aim_bones[i].bone_pos().y;
#endif
            dir.z = owner->get_target_dist_2d();
#if IN_JUL19
            aimed &= aim_bones[i].aim_model_space(dir, dt);
#else
            aimed &= xabs(aim_bones[i].aim_model_space(dir, dt)) <= 0.1f;
#endif
        }

        return aimed;
    }

    bool tank_flamethrower::aim_reset(F32 dt)
    {
        bool reset = true;
        for (S32 i = aim_begin; i < aim_end; i++) {
            reset &= aim_bones[i].aim_reset(dt);
        }

        return reset;
    }

    void tank_flamethrower::update(F32 dt)
    {
        switch (state) {
        case GET_IN_POSITION:
            if (owner->get_target_dist_2d() > flame_range) {
                move_to(owner->get_target_pos(), dt, false, true, true);
            } else {
                face_player(dt, -1.0f);
            }

            if (xEntGetAnimFlags(owner) & 0x10) {
                xVec2 dir = owner->get_target_dir_2d();
                xVec2 at = { 0.0f, 0.0f };
                at.x = owner->frame->mat.at.x;
                at.y = owner->frame->mat.at.z;
                if (aim(dt) && owner->get_target_dist_2d() <= flame_range && at.dot(dir) > 0.99f) {
                    timer = extend_time;
                    state = EXTEND_FLAME;
                    for (S32 i = 0; i < flame_bones.size(); i++) {
                        flame_bones[i].turn_on();
                    }
                }
            }
            break;
        case EXTEND_FLAME:
            timer -= dt;
            if (timer <= 0.0f) {
                rot_angle = 0.0f;
                state = SPIN_ATTACK;
            }
            break;
        case SPIN_ATTACK:
            turn(-flame_turn_speed * dt);
            rot_angle += flame_turn_speed * dt;
            aim(dt);
            if (rot_angle >= 4.0f * M_PI) {
                for (S32 i = 0; i < flame_bones.size(); i++) {
                    flame_bones[i].turn_off();
                }

                rot_angle = 0.0f;
                state = RESET_AIM;
            }
            break;
        case RESET_AIM:
            if (aim_reset(dt)) {
                state = DONE;
            }
        case DONE:
            face_player(dt, -1.0f);
            break;
        }
    }

    bool tank_flamethrower::runnable(F32 dt)
    {
        return state != DONE || in_state("TF_T_Reload01", dt, NULL);
    }

    void tank_lob::add_states(xAnimTable* table)
    {
        xAnimTableNewState(
            table, "TG_T_FlipLobFwdLaserBk01", AnimState_EndTransition, 0x4, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
        xAnimTableNewState(
            table, "TG_T_FlipLobFwdFlameBk01", AnimState_EndTransition, 0x10, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
        xAnimTableNewState(table, "TG_L_Pivot01", AnimState_EndLoop, 0x8, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
        xAnimTableNewState(table, "TG_T_Lob01", AnimState_EndTransition, 0x8, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
        xAnimTableNewState(table, "TG_L_Wait01", AnimState_EndLoop, 0x8, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
        xAnimTableNewState(
            table, "TG_T_Reload01", AnimState_EndTransition, 0x8, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    }

    void tank_lob::add_transitions(xAnimTable* table)
    {
#if IN_JUL19
        xAnimTableNewTransition(
            table, "TG_T_Flip*", "TG_T_Lob01", anshoot_player, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 3, 0, 0.0f);
#else
        xAnimTableNewTransition(
            table, "TG_T_Flip*", "TG_T_Lob01", anshoot_player, anlob_bomb, AnimTransition_Default, 0, 0.0f, 0.0f, 3, 0,
            0.0f);
#endif
        xAnimTableNewTransition(
            table, "TG_T_Flip*", "TG_L_Pivot01", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 2, 0, 0.0f);
#if IN_JUL19
        xAnimTableNewTransition(
            table, "TG_L_Pivot01", "TG_T_Lob01", anshoot_player, NULL, 0, 0, 0.0f, 0.0f, 3, 0, 0.0f);
        xAnimTableNewTransition(
            table, "TG_T_Lob01", "TG_L_Wait01", NULL, anlob_bomb, AnimTransition_Default, 0, 0.0f, 0.0f, 1, 0, 0.0f);
        xAnimTableNewTransition(table, "TG_L_Wait01", "TG_T_Lob01", antime_up, NULL, 0, 0, 0.0f, 0.0f, 1, 0, 0.0f);
#else
        xAnimTableNewTransition(
            table, "TG_L_Pivot01", "TG_T_Lob01", anshoot_player, anlob_bomb, 0, 0, 0.0f, 0.0f, 3, 0, 0.0f);
        xAnimTableNewTransition(
            table, "TG_T_Lob01", "TG_L_Wait01", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1, 0, 0.0f);
        xAnimTableNewTransition(
            table, "TG_L_Wait01", "TG_T_Lob01", antime_up, anlob_bomb, 0, 0, 0.0f, 0.0f, 1, 0, 0.0f);
#endif
        xAnimTableNewTransition(
            table, "TG_L_Wait01", "TG_T_Reload01", andone_lobbing, anreload, 0, 0, 0.0f, 0.0f, 3, 0, 0.0f);
    }

    U32 tank_lob::done_lobbing(xAnimTransition*, xAnimSingle*)
    {
        if (lobbing()) {
            return FALSE;
        }

        return z::bomb::get(bomb_ids[lob_count - 1]) == NULL;
    }

    U32 tank_lob::time_up(xAnimTransition*, xAnimSingle*)
    {
        return timer <= 0.0f && owner->get_target_dist_2d() < outer_radius && lobbing();
    }

    U32 tank_lob::reload(xAnimTransition*, xAnimSingle*)
    {
        is_lobbing = false;
        return 0;
    }

    U32 tank_lob::shoot_player(xAnimTransition*, xAnimSingle*)
    {
        return can_shoot_player(NULL, NULL) && owner->get_target_dist_2d() < outer_radius;
    }

    void tank_lob::enter_state(const behavior_implementation<common>* prev_behavior)
    {
        behavior_implementation<common>::enter_state(prev_behavior);

        U32 flags = xEntGetAnimFlags(owner);
        if (flags & 0x8) {
            firing_attack_generic<npc_move>::update(0.0f);
            if (shoot_player(NULL, NULL)) {
                set_state("TG_T_Lob01", 0.15f, NULL);
            } else {
                set_state("TG_L_Pivot01", 0.15f, NULL);
            }
        } else if (flags & 0x10) {
            set_state("TG_T_FlipLobFwdFlameBk01", 0.15f, NULL);
        } else {
            set_state("TG_T_FlipLobFwdLaserBk01", 0.15f, NULL);
        }

        lob_count = 0;
        is_lobbing = true;
    }

    void tank_lob::exit_state()
    {
        tank* the_tank = (tank*)owner;
        the_tank->invincible(true);

        for (S32 i = 0; i < lob_count; i++) {
            z::bomb* bomb = z::bomb::get(bomb_ids[i]);
            if (bomb != NULL) {
                bomb->detonate();
            }
        }

        the_tank->invincible(false);
    }

    void tank_lob::start_attack(F32 attack_param)
    {
        max_wait_timer = attack_param;
        owner->reset_behavior(this);
    }

    void tank_lob::setup()
    {
        lob_generic<npc_move>::setup();
        is_lobbing = false;
        owner->get_parameter("BombTimer", &bomb_timer, 8.0f);
        owner->get_parameter("LobRadius", &outer_radius, 20.0f);
    }

    void tank_lob::reset()
    {
        is_lobbing = false;
        lob_generic<npc_move>::reset();
    }

    void tank_lob::update(F32 dt)
    {
        timer -= dt;
        last_dt = dt;
        firing_attack_generic<npc_move>::update(dt);

        if (owner->get_target_dist_2d() > outer_radius) {
            move_to(owner->get_target_pos(), dt, false, true, true);
        } else {
            face_player(dt, -1.0f);
        }
    }

    bool tank_lob::runnable(F32 dt)
    {
        return is_lobbing || in_state("TG_T_Reload01", dt, NULL);
    }

    U32 tank_lob::lob_bomb(xAnimTransition*, xAnimSingle*)
    {
        timer = max_wait_timer;

        xVec3 target_pos = owner->get_aim_pos();
        xVec3AddScaled(target_pos, owner->get_aim_dir(), -in_front_distance);

        xVec3 bomb_pos;
        if (use_tag) {
            xModelTagEval(owner->model, &gun_tag, &bomb_pos);
        } else {
            bomb_pos = owner->get_bone_world_position_offset(gun, gun_offset);
        }

        xVec3 bomb_vel = get_lob_velocity(
            bomb_pos, target_pos, xVec3::m_Null, z::bomb::speed, z::bomb::default_physics_properties.gravity);
        z::bomb new_bomb(bomb_pos, bomb_vel, bomb_timer, z::bomb::default_physics_properties);
        bomb_ids[lob_count] = z::bomb::add(new_bomb);
        lob_count++;
        return 0;
    }

    void laser_aim_manager::aim(common* owner, F32 angle, F32 dt)
    {
        S32 bone = aim_bones[0].get_bone();
        target_dir[0].z = owner->get_aim_dist();
#if IN_JUL19
        target_dir[0].y = y_aim_height - owner->model->Mat[bone + 1].pos.y;
#else
        target_dir[0].y = y_aim_height - owner->model->Mat[bone + 1].pos.y +
                          (ZPLAYER->GetFloorPosition()->y - owner->frame->mat.pos.y);
#endif
        target_dir[0].x = -target_dir[0].z * itan(angle);
        aim_bones[0].aim_model_space(target_dir[0], dt);
        aim_bones[1].aim_model_space(target_dir[0], dt);

        target_dir[1].x = -target_dir[0].x;
        target_dir[1].y = target_dir[0].y;
        target_dir[1].z = target_dir[0].z;
        aim_bones[2].aim_model_space(target_dir[1], dt);
        aim_bones[3].aim_model_space(target_dir[1], dt);
    }

    bool laser_aim_manager::done_aiming_in()
    {
        if (speed > 0.0f) {
            return current_angle >= target_angle;
        }

        return current_angle <= target_angle;
    }

    void laser_aim_manager::aim_in(common* owner, F32 dt)
    {
        current_angle += speed * dt;
        aim(owner, current_angle, dt);
    }

    bool laser_aim_manager::done_aiming_out()
    {
        for (S32 i = 0; i < NUM_LASER_AIM_BONES; i++) {
            if (!aim_bones[i].is_aimed_model_space(target_dir[i / 2])) {
                return false;
            }
        }

        return true;
    }

    void laser_aim_manager::aim_out(common* owner, F32 dt)
    {
        target_angle = aim_bones[1].get_min_rotation();
        aim(owner, target_angle, dt);
    }

    void laser_aim_manager::aim_reset(F32 dt)
    {
        for (S32 i = 0; i < NUM_LASER_AIM_BONES; i++) {
            aim_bones[i].aim_reset(dt);
        }
    }

    bool laser_aim_manager::done_resetting()
    {
        for (S32 i = 0; i < NUM_LASER_AIM_BONES; i++) {
            if (!aim_bones[i].is_aimed(0.0f)) {
                return false;
            }
        }

        return true;
    }

    void laser_aim_manager::auto_reset()
    {
        for (S32 i = 0; i < NUM_LASER_AIM_BONES; i++) {
            aim_bones[i].auto_reset();
        }
    }

    void laser_aim_manager::init_aim_in(F32 time)
    {
        current_angle = target_angle;
        target_angle = aim_bones[1].get_max_rotation();
        speed = (target_angle - current_angle) / time;
    }

    void laser_system::init()
    {
        owner->add_behavior(&laser_bones);
        laser_bones.init();
    }

    void laser_system::ready_lasers(F32 dt)
    {
        aimer.aim_out(owner, dt);

        if (timer > 0.0f) {
            rot.angle += dt * (max_rot_speed / wind_time);
        } else {
            started = aimer.done_aiming_out();

            xVec2 at = { 0.0f, 0.0f };
            at.x = owner->frame->mat.at.x;
            at.y = owner->frame->mat.at.z;
            if (!started || at.dot(owner->get_target_dir_2d()) < fire_cone) {
                timer += dt;
            } else {
                firing = true;
                for (S32 i = 0; i < laser_bones.size(); i++) {
                    laser_bones[i].set_firing(true);
                }

                aimer.init_aim_in(attack_time);
            }
        }
    }

    void laser_system::fire_lasers(F32 dt)
    {
        aimer.aim_in(owner, dt);
        firing = !aimer.done_aiming_in();
        if (!firing) {
            for (S32 i = 0; i < laser_bones.size(); i++) {
                laser_bones[i].set_firing(false);
            }
        }
    }

    void laser_system::stop_lasers(F32 dt)
    {
        aimer.aim_reset(dt);
        if (!finished) {
            finished = aimer.done_resetting();
        }

        if (timer > -wind_time) {
            rot.angle -= dt * (max_rot_speed / wind_time);
        } else {
            rot.angle = 0.0f;
        }
    }

    void laser_system::update(F32 dt)
    {
        if (firing) {
            fire_lasers(dt);
        } else {
            F32 old_timer = timer;
            timer -= dt;
            if (old_timer > 0.0f) {
                ready_lasers(dt);
            } else {
                stop_lasers(dt);
            }
        }

        angle += rot.angle * dt;
    }

    void laser_system::setup()
    {
        owner->get_parameter("BoneSpinAxis", &rot.axis, xVec3::m_UnitAxisZ);
        owner->get_parameter("MaxBoneSpinDegreesPerSec", &max_rot_speed, 3600.0f);
        owner->get_parameter("LaserWindUpTime", &wind_time, 2.0f);
        owner->get_parameter("LaserAimHeight", &aimer.y_aim_height, 1.5f);
        owner->get_parameter("LaserFireCone", &fire_cone, 10.0f);
        fire_cone = icos(DEG2RAD(fire_cone));
        max_rot_speed = DEG2RAD(max_rot_speed);
        init_spin();
        move::setup();
    }

    void laser_system::init_spin()
    {
        rot.angle = 0.0f;
        timer = -HUGE;
        angle = 0.0f;
    }

    void laser_system::exit_state()
    {
        if (runnable(0.0f)) {
            aimer.auto_reset();
        }

        init_spin();

        if (firing) {
            for (S32 i = 0; i < laser_bones.size(); i++) {
                laser_bones[i].set_firing(false);
            }

            firing = false;
        }
    }

    void laser_system::before_anim_matrices(xAnimPlay*, xQuat* quat, xVec3*, S32)
    {
        xQuat q;
        xQuatFromAxisAngle(&q, &rot.axis, angle);

        for (S32 i = 0; i < laser_bones.size(); i++) {
            xQuat* curr = &quat[laser_bones[i].get_bone()];
            xQuatMul(curr, curr, &q);
        }
    }

    void tank_laser_system::add_states(xAnimTable* table)
    {
        xAnimTableNewState(table, "TL_L_Laser01", AnimState_EndLoop, 0x4, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
        xAnimTableNewState(
            table, "TL_T_FromLob01", AnimState_EndTransition, 0x8, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
        xAnimTableNewState(
            table, "TL_T_FromFlame01", AnimState_EndTransition, 0x10, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
        xAnimTableNewState(
            table, "TL_T_Reload01", AnimState_EndTransition, 0x4, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    }

    void tank_laser_system::add_transitions(xAnimTable* table)
    {
        xAnimTableNewTransition(
            table, "TL_T_From*", "TL_L_Laser01", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1, 0, 0.1f);
        xAnimTableNewTransition(
            table, "TL_L_Laser01", "TL_T_Reload01", anfiring_done, NULL, 0, 0, 0.0f, 0.0f, 1, 0, 0.1f);
    }

    U32 tank_laser_system::firing_done(xAnimTransition*, xAnimSingle*)
    {
        return done();
    }

    void tank_laser_system::enter_state(const behavior_implementation<common>*)
    {
        U32 flags = xEntGetAnimFlags(owner);
        if (flags & 0x8) {
            set_state("TL_T_FromLob01", 0.15f, NULL);
        } else if (flags & 0x10) {
            set_state("TL_T_FromFlame01", 0.15f, NULL);
        } else {
            set_state("TL_L_Laser01", 0.15f, NULL);
        }

        run = true;
    }

    void tank_laser_system::update(F32 dt)
    {
        if (xEntGetAnimFlags(owner) & 0x4) {
            laser_system::update(dt);
        }

        if (!firing) {
            face_player(dt, -1.0f);
        }
    }

    bool tank_laser_system::runnable(F32 dt)
    {
        if (done()) {
            run = in_state("TL_T_Reload01", dt, NULL);
        }

        return run;
    }

    void tank_laser_system::exit_state()
    {
        laser_system::exit_state();
        run = false;
    }

    void tank_laser_system::start_attack(F32 attack_param)
    {
        owner->reset_behavior(this);
        timer = wind_time;
        attack_time = attack_param;
        finished = false;
        started = false;
    }

    tank::tank()
        : laser_state(aim_bones), flamethrower_state(aim_bones), eye_beam_state(aim_bones)
    {
        manager.set_manual_update(true);
        add_behavior(&damage_state);
        add_behavior(&explode_state);
        add_behavior(&sleep_state);
        add_behavior(&laser_state);
        add_behavior(&lob_state);
        add_behavior(&flamethrower_state);
        add_behavior(&shockwave_state);
        add_behavior(&eye_beam_state);
        add_behavior(&aim_bones);
        add_behavior(&NPCSmokeBehaviorState);
    }

    void tank::static_scene_setup()
    {
        churn_rock::setup();
        energy_system::scene_setup();
        muzzel_flash::setup();
        tread_emitter.init(64, "TreadEmitter");
        tread_emitter.cfg.flags = 0;
        tread_emitter.cfg.life_time = 10.0f;
        tread_emitter.cfg.blend_src = rwBLENDSRCALPHA;
        tread_emitter.cfg.blend_dst = rwBLENDINVSRCALPHA;
        tread_emitter.cfg.texture.uv[0].x = 0.0f;
        tread_emitter.cfg.texture.uv[0].y = 0.0f;
        tread_emitter.cfg.texture.uv[1].x = 1.0f;
        tread_emitter.cfg.texture.uv[1].y = 1.0f;
        tread_emitter.cfg.texture.rows = 2;
        tread_emitter.cfg.texture.cols = 1;
        tread_emitter.cfg.texture.mode = xDecalEmitter::TM_RANDOM;
        tread_emitter.set_texture("tank_tread");
        tread_emitter.set_curve(tread_curve, ARRAY_LENGTH(tread_curve));
        tread_emitter.refresh_config();
    }

    void tank::reset()
    {
        common::reset();
        is_invincible = false;
        stage = 0;
        current_attack = 0x4;
        set_behavior(&sleep_state);
#if !IN_JUL19
        initialized = false;
#endif
    }

    void tank::setup()
    {
        wheel_bone::add_wheel_bones(this);
        Armor::AddArmor(this);
        common::setup();
        is_invincible = false;
        get_parameter("ShockwaveRange", &shockwave_range, 9.0f);

        for (S32 i = 0; i < MAX_STAGES; i++) {
            char buffer[1024];
            sprintf(buffer, "Stage%iLaserRotationSpeed", i + 1);
            get_parameter(buffer, &attack_param[0][i], 5.0f - i);
            sprintf(buffer, "Stage%iBombTime", i + 1);
            get_parameter(buffer, &attack_param[3][i], 6.0f - i);
            sprintf(buffer, "Stage%iFlameThrowerTime", i + 1);
            get_parameter(buffer, &attack_param[1][i], 5.0f - i);
        }

        stage = 0;
        current_attack = 0x4;
        set_behavior(&sleep_state);
        attack_list[0] = &laser_state;
        attack_list[1] = &flamethrower_state;
        attack_list[2] = &eye_beam_state;
        attack_list[3] = &lob_state;
#if !IN_JUL19
        initialized = false;
#endif
    }

    void tank::damage(const zCombatDamageInfo& damageInfo)
    {
        if (!valid_damage(damageInfo) || damageInfo.from == NULL || is_invincible ||
            damageInfo.from->baseType != eBaseTypeProjBomb) {
            return;
        }

        deliver_damage(damageInfo);
        if (get_combat()->currentHitPoints > 0) {
            current_attack &= ~0x4;
            current_attack |= 0x8;
            damage_state.start();
            stage = MAX_STAGES * (1.0f - (F32)get_combat()->currentHitPoints / get_combat()->maximumHitPoints);
        } else {
            ZPLAYER->pBossMeter->set_stage_count(0);
        }

        zCombatDamageInfo newInfo(damageInfo);
        manager.damage(newInfo);

        ZPLAYER->pBossMeter->set_health((F32)get_combat()->currentHitPoints / get_combat()->maximumHitPoints);
    }

    void tank::BehaviorUpdate(F32 dt)
    {
#if IN_JUL19
        if (explode_state.runnable(dt)) {
#else
        if (!initialized) {
            reset_behavior(&sleep_state);
            initialized = true;
        } else if (explode_state.runnable(dt)) {
#endif
            reset_behavior(&explode_state);
        } else if (get_target_dist() <= shockwave_range && get_current_behavior() != &shockwave_state) {
            if (!(current_attack & 0x8)) {
                current_attack |= 0x4;
            }

            shockwave_state.start();
        } else if (!get_current_behavior()->runnable(dt)) {
            if (current_attack & 0x4) {
                current_attack &= ~0x4;
            } else {
                current_attack &= ~0x8;
                current_attack++;
                current_attack %= MAX_ATTACKS;
            }

            attack_list[current_attack]->start_attack(attack_param[current_attack][stage]);
        }
    }

    void tank::update_npc(F32 dt)
    {
        common::update_npc(dt);
    }
} // namespace zNPC
