#include "xCommon.h"
#include "zNPCBotLeap.h"

#include "xCam.h"
#include "xCollide.h"
#include "xEvent.h"
#include "xFXHighDynamicRange.h"
#include "xGlobals.h"
#include "xIM.h"
#include "xMath.h"
#include "xModelBucket.h"
#include "xParticleBatch.h"
#include "xPtankPool.h"
#include "xRand.h"
#include "xRenderBuffer.h"
#include "xString.h"
#include "xstransvc.h"
#include "zBomb.h"
#include "zEnergyStream.h"
#include "zGlobals.h"
#include "zMain.h"
#include "zShrapnel.h"
#include "zshell.h"

namespace zNPC
{
    light_dust::config light_dust::default_config;
    S32 light_dust::system_id = -1;
    bool light_dust::need_setup;
    F32 MAX_EFFECT_ELEVATION = 30.0f;
    xSndGroupHandle bot_leap::hFallingGroup = ISND_INVALID_SND_GROUP_HANDLE;

    void light_dust::setup()
    {
        need_setup = true;

        default_config.min_life = 1.0f;
        default_config.max_life = 1.0f;
        default_config.min_size = 0.2f;
        default_config.max_size = 0.2f;
        default_config.velocity_min = 50.0f;
        default_config.velocity_max = 50.0f;
        default_config.emit_rate = 300.0f;
        default_config.gravity = 0.1f;
        default_config.slow = 500.0f;
        default_config.fade_start = 0.2f;
        default_config.gravity = 0.0f;
        default_config.r = 255;
        default_config.g = 255;
        default_config.b = 255;
#if !IN_JUL19
        default_config.cinematic_only = 0;
#endif
        default_config.system_emit_time = 0.1f;
        default_config.glow = 0.2f;
        default_config.min_rot = -5.0f;
        default_config.max_rot = 5.0f;
        default_config.size_delta = 2.0f;
        default_config.start_velocity.assign(0.0f, 0.0f, 0.0f);
    }

    void light_dust::scene_setup()
    {
        RwTexture* texture = (RwTexture*)xSTFindAsset(xStrHash("fx_bot_dust"));

        xParticleBatchSystem batch_system;
        batch_system.context = NULL;
        batch_system.update = update;
        batch_system.pool_type = PGT_POS_COLOR_SIZE_ROT_UV2;
        batch_system.rs.flags = 0;
        batch_system.rs.src_blend = rwBLENDSRCALPHA;
        batch_system.rs.dst_blend = rwBLENDINVSRCALPHA;
        batch_system.rs.texture = texture;
        batch_system.stride = sizeof(particle);

        system_id = xPARTICLEBATCHADDSYSTEM(batch_system);
    }

    void light_dust::emit(const xVec3& position, const xVec3& normal, F32& emit_remaining, const xVec3& velocity,
                          F32 dt, config* cfg)
    {
        if (need_setup) {
            need_setup = false;
            scene_setup();
        }

        F32 time_passed = (1.0f - emit_remaining) / cfg->emit_rate;
        emit_remaining += cfg->emit_rate * dt;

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

                p->life = xurand() * (cfg->max_life - cfg->min_life) + cfg->min_life - time_passed;
                p->size = xurand() * (cfg->max_size - cfg->min_size) + cfg->min_size;

                p->vel.assign(xurand() - 0.5f, xurand() - 0.5f, xurand() - 0.5f);
                p->vel -= normal * p->vel.dot(normal);
                p->vel.safe_normalize(g_O3);

                p->vel *= xurand() * (cfg->velocity_max - cfg->velocity_min) + cfg->velocity_min;
                p->vel += cfg->start_velocity;
                p->rot = M_PI * (xurand() - 0.5f);
                p->rot_delta = xurand() * (cfg->max_rot - cfg->min_rot) + cfg->min_rot;

                F32 dir_dot = p->vel.dot(normal);
                if (dir_dot < 0.0f) {
                    p->vel -= normal * dir_dot * 2.0f;
                }

                p->texture_index = 4.0f * xurand();

                F32 vel_length = p->vel.length();
                p->vel = p->vel * (MAX(vel_length - cfg->slow * dt, 0.0f) / vel_length);
                p->vel.y += cfg->size_delta / 2.0f;
                p->vel.y -= cfg->gravity * dt;

                xVec3AddScaled(p->pos, position, velocity, time_passed);

                p->pos.y += p->size / 2.0f;
                p->cfg = cfg;

                xVec3AddScaled(p->pos, p->pos, p->vel, dt);

                dt -= 1.0f / cfg->emit_rate;
                time_passed += 1.0f / cfg->emit_rate;
                p++;
            }

            emit_remaining -= count;
            emit -= count;
        }
    }

    S32 light_dust::update(U8* mem, S32 count, ptank_pool& pool_, F32 dt, void*)
    {
        ptank_pool__pos_color_size_rot_uv2& pool = (ptank_pool__pos_color_size_rot_uv2&)pool_;
        S32 cinematic_not_running = globals.cmgr == NULL ? TRUE : FALSE;

        particle* p = (particle*)mem;
        particle* end = p + count;

        while (p != end) {
            p->life -= dt;

#if IN_JUL19
            if (p->life < 0.0f) {
#else
            if (p->life < 0.0f || (cinematic_not_running & p->cfg->cinematic_only)) {
#endif
                // BUG: copies the second-to-last particle, not the last
                *p = (--end)[-1];
                continue;
            }

            F32 vel_length = MAX(0.0001f, p->vel.length());
            p->vel = p->vel * (MAX(vel_length - p->cfg->slow * dt, 0.0f) / vel_length);

            p->vel.y -= p->cfg->gravity * dt;
            p->pos += p->vel * dt;

            p->rot += p->rot_delta * dt;
            p->rot = xDangleClamp(p->rot);

            p->size += p->cfg->size_delta * dt;

            xIF_SPHERE_VISIBLE(p->pos.m_RwV3d, p->size) {
                pool.next();
                if (!pool.valid()) {
                    break;
                }

                *pool.pos = p->pos;

                pool.color->b = p->cfg->b;
                pool.color->g = p->cfg->g;
                pool.color->r = p->cfg->r;

                if (p->texture_index > 1) {
                    pool.uv->y = 0.5f;
                } else {
                    pool.uv->y = 0.0f;
                }

                if (p->texture_index % 2 == 1) {
                    pool.uv->x = 0.5f;
                } else {
                    pool.uv->x = 0.0f;
                }

                pool.uv[1].assign(pool.uv->x + 0.5f, pool.uv->y + 0.5f);

                pool.SetRot(p->rot);

                F32 alpha;
                if (p->life < p->cfg->fade_start) {
                    alpha = p->life / p->cfg->fade_start;
                } else {
                    alpha = 1.0f;
                }

                pool.color->a = 255.0f * (alpha * p->cfg->glow);

                pool.size->assign(p->size, p->size);
            }

            p++;
        }

        return end - (particle*)mem;
    }

    void movepoint_jump::exit_state()
    {
        zEntEvent(owner, current, eEventArrive);

        bot_leap* pBotLeap = (bot_leap*)owner;
        if (pBotLeap->hFalling != ISNDHANDLE_INVALID) {
            xSndMgrStop(pBotLeap->hFalling);
        }
    }

    bool movepoint_jump::system_event(xBase* from, xBase* to, U32 toEvent, const F32* toParam,
                                      xBase* toParamWidget, U32 toParamWidgetID)
    {
        switch (toEvent) {
        case eEventLaunchNPC:
            force_jump = true;
            return true;
        }

        return false;
    }

    void movepoint_jump::enter_state(const behavior_implementation<common>* prev_behavior)
    {
        exhaust_point = owner->get_bone_world_position(exhaust_bone);
        exhaust_point.y += exhaust_offset;
        time = exhaust_time;

        bot_leap* pBotLeap = (bot_leap*)owner;
        // BUG: plays only when already playing, so never
        if (pBotLeap->hFalling != ISNDHANDLE_INVALID) {
            pBotLeap->hFalling = xSndMgrPlay(bot_leap::hFallingGroup, xSnd_FOLLOW, NULL, NULL, pBotLeap);
        }

        bot_jump::enter_state(prev_behavior);
    }

    void movepoint_jump::setup()
    {
        current = owner->movepoint;
        start_height = current->pos->y;
        owner->get_parameter("TooCloseRadius", &too_close_radius, 15.0f);
        owner->get_parameter("ExhaustTime", &exhaust_time, 0.4f);
        owner->get_parameter("ExhaustSmokeOffset", &exhaust_smoke_offset, -2.5f);
        owner->get_parameter("ExhaustBone", &exhaust_bone, 1);
        owner->get_parameter("ExhaustOffset", &exhaust_offset, 0.0f);
        owner->get_parameter("LandingThrustHeight", &landing_thrust_height, 3.0f);
        force_jump = false;
        jet_emit_remaining = 0.0f;
        smoke_emit_remaining = 0.0f;
        bot_jump::setup();

        jet_config = z::JetParticleSystem::default_config;
        jet_config.b = 155;
        jet_config.emit_rate = 400.0f;
        jet_config.max_life = 0.15f;
        jet_config.min_life = 0.1f;
        jet_config.max_size = 0.6f;
        jet_config.min_size = 0.6f;
        jet_config.size_delta = 2.0f;
        jet_config.start_velocity.y = -20.0f;

        smoke_config = z::smoke_trail::default_config;
        smoke_config.SMOKE_ALPHA_DELTA = -0.1f;
        smoke_config.SMOKE_COLOR = 1.0f;
        smoke_config.SMOKE_EMIT_RATE = 20.0f;
        smoke_config.SMOKE_ROTATION_DELTA_MIN = -5.0f;
        smoke_config.SMOKE_ROTATION_DELTA_MAX = 5.0f;
        smoke_config.SMOKE_VELOCITY = 0.0f;
        smoke_config.VELOCITY_RANDOM = 20.0f;
        smoke_config.START_ALPHA = 0.1f;
        smoke_config.SMOKE_VELOCITY.y = -30.0f;
        smoke_config.SMOKE_SIZE_DELTA = 2.0f;
        smoke_config.SMOKE_START_SIZE = 2.0f;
    }

    void movepoint_jump::reset()
    {
        current = owner->movepoint;
        start_height = current->pos->y;
        jet_emit_remaining = 0.0f;
        smoke_emit_remaining = 0.0f;
        force_jump = false;
        bot_jump::reset();
    }

    void movepoint_jump::update(F32 dt)
    {
        bot_jump::update(dt);

        time -= dt;
        if (time > 0.0f || (owner->frame->mat.pos.y - current->pos->y < landing_thrust_height &&
                            !in_state("BJ_T_Land01", 0.0f, NULL))) {
            exhaust_point = owner->get_bone_world_position(exhaust_bone);
            exhaust_point.y += exhaust_offset;
            dpos = owner->frame->mat.pos - owner->frame->oldmat.pos;
            xVec3 velocity = dpos / dt;
            z::JetParticleSystem::emit(exhaust_point, -g_Y3, jet_emit_remaining, g_O3, dt, &owner->frame->mat,
                                       &jet_config);
            exhaust_point.y += exhaust_smoke_offset;
            smoke_config.floor = start_height;
            z::smoke_trail::emit(smoke_emit_remaining, exhaust_point, velocity, dt, &smoke_config);
        }
    }

    bool movepoint_jump::runnable(F32 dt)
    {
        if (!current->on) {
            owner->get_combat()->currentHitPoints = 0;
            explode_state.player_hit();
            return false;
        }

        if (bot_jump::runnable(dt)) {
            return true;
        }

        if (owner->get_target_dist() < too_close_radius || force_jump) {
            F32 max_dist_2;
            if (force_jump) {
                force_jump = false;
                max_dist_2 = 0.0f;
            } else {
                max_dist_2 = (ZPLAYER->frame->mat.pos - *current->pos).length2();
            }

            xMovePoint* next_movepoint = current;
            for (S32 i = 0; i < current->asset->numPoints; i++) {
                if (current->nodes[i]->on) {
                    F32 dist_2 = (ZPLAYER->frame->mat.pos - *current->nodes[i]->pos).length2();
                    if (dist_2 >= max_dist_2) {
                        max_dist_2 = dist_2;
                        next_movepoint = current->nodes[i];
                    }
                }
            }

            if (next_movepoint != current) {
                start_height = current->pos->y;
                current = next_movepoint;

                xVec3 pos = *current->pos;
                xVec3 dir;
                owner->navigation_behavior->setup_jump(pos, dir);

                if (owner->get_current_behavior() == this) {
                    enter_state(this);
                }

                return true;
            }

            return false;
        }

        return false;
    }

    void door_close::add_states(xAnimTable* table)
    {
        xAnimTableNewState(table, "DC_T_Close01", AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    }

    void door_close::enter_state(const behavior_implementation<common>*)
    {
        set_state("DC_T_Close01", 0.15f, NULL);
    }

    bool door_close::runnable(F32 dt)
    {
        return xEntGetAnimFlags(owner) & 0x1 || in_state("DC_T_Close01", dt, NULL);
    }

    void bot_idle::add_states(xAnimTable* table)
    {
        xAnimTableNewState(table, "BI_L_Idle01", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    }

    void bot_idle::enter_state(const behavior_implementation<common>*)
    {
        set_state("BI_L_Idle01", 0.15f, NULL);
    }

    void icbm_missile::update(F32 dt)
    {
        F32 old_timer = timer;
        timer -= dt;
        xCam::spring_interp(target, pos_blend_v, target, impact_pos, dt, pos_blend_speed);

        xVec3 vel;
        vel.x = vel.z = 0.0f;
        if (timer > 0.5f * lifetime) {
            model->Mat->pos.y += missile_speed * dt;
            vel.y = missile_speed;
        } else {
            if (old_timer > 0.5f * lifetime) {
                model->Mat->at.x = 0.0f;
                model->Mat->at.y = -1.0f;
                model->Mat->at.z = 0.0f;
                model->Mat->up.x = 0.0f;
                model->Mat->up.y = 0.0f;
                model->Mat->up.z = -1.0f;
                model->Mat->right.x = -1.0f;
                model->Mat->right.y = 0.0f;
                model->Mat->right.z = 0.0f;
            }

            model->Mat->pos.x = target.x;
            model->Mat->pos.y = MAX(0.0f, timer) * missile_speed + target.y;
            model->Mat->pos.z = target.z;
            vel.y = -missile_speed;
        }

        if (model->Mat->pos.y < impact_pos.y + MAX_EFFECT_ELEVATION) {
            xVec3 smoke_position = *(xVec3*)&model->Mat->pos;
            if (vel.y > 0.0f) {
                smoke_position.y += smoke_offset;
            } else {
                smoke_position.y -= smoke_offset;
            }
            z::smoke_trail::emit(smoke_emit, smoke_position, vel, dt, &z::smoke_trail::default_config);

            xVec3 jet_position = *(xVec3*)&model->Mat->pos;
            if (vel.y > 0.0f) {
                jet_position.y += jet_offset;
            } else {
                jet_position.y -= jet_offset;
            }
            z::JetParticleSystem::emit(jet_position, -g_Y3, jet_emit, vel, dt, NULL, &jet_config);
        }

        if (timer <= 0.0f) {
            if (shrapnel) {
                shrapnel->initCB(shrapnel, model, &vel, NULL);
            }
            cylinder_damage(owner, target, damage_radius, 50.0f, damage, away_knockback, up_knockback);
        }
    }

    void icbm_missile::render()
    {
        if (model->Mat->pos.y < impact_pos.y + MAX_EFFECT_ELEVATION) {
            xModelBucket_Add(model);
        }
    }

    namespace
    {
        U32 oldsrcblend;
        U32 olddestblend;
        U32 oldcullmode;
        U32 laser_count;
        RwIm3DVertex* vert;

        inline void draw_laser_begin(RwRaster* raster)
        {
            vert = gRenderBuffer.m_vertex;
            laser_count = 0;
            RwRenderStateGet(rwRENDERSTATESRCBLEND, &oldsrcblend);
            RwRenderStateGet(rwRENDERSTATEDESTBLEND, &olddestblend);
            RwRenderStateGet(rwRENDERSTATECULLMODE, &oldcullmode);
            RwRenderStateSet(rwRENDERSTATECULLMODE, (void*)rwCULLMODECULLNONE);
            RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDONE);
            RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDONE);
            RwRenderStateSet(rwRENDERSTATETEXTURERASTER, (void*)raster);
            xFXHighDynamicRangeBrighten(true);
        }

        inline void set_vert(RwIm3DVertex& vert, const xVec3& loc, F32 u, F32 v, const xColor& color)
        {
            RwIm3DVertexSetPos(&vert, loc.x, loc.y, loc.z);
            RwIm3DVertexSetU(&vert, u);
            RwIm3DVertexSetV(&vert, v);
            RwIm3DVertexSetRGBA(&vert, color.r, color.g, color.b, color.a);
        }

        inline void draw_laser(const xVec3& target, F32 thickness, xColor color)
        {
            xVec3 start = { target.x, target.y - 20.0f, target.z };
            xVec3 end = { target.x, 120.0f + target.y, target.z };

            xVec3 right = g_Y3.cross(globals.cam->mat.at);
            F32 len2 = right.length2();
            if (len2 < 0.01f) {
                right.assign(1.0f, 0.0f, 0.0f);
            } else {
                right *= 1.0f / xsqrt(len2);
            }

            xVec3 offset = right * (0.5f * thickness);
            set_vert(vert[laser_count * 6], start - offset, 0.001f, 0.001f, color);
            set_vert(vert[laser_count * 6 + 1], end - offset, 0.999f, 0.001f, color);
            set_vert(vert[laser_count * 6 + 2], start + offset, 0.001f, 0.999f, color);
            vert[laser_count * 6 + 3] = vert[laser_count * 6 + 2];
            vert[laser_count * 6 + 4] = vert[laser_count * 6 + 1];
            set_vert(vert[laser_count * 6 + 5], end + offset, 0.999f, 0.999f, color);
            laser_count++;
        }

        inline void draw_laser_end()
        {
            if (laser_count) {
#if IN_JUL19
                RwIm3DTransform(vert, laser_count * 6, NULL, rwIM3D_VERTEXUV | rwIM3D_VERTEXXYZ | rwIM3D_VERTEXRGBA);
                RwError error; // GUESSED NAME
                RwErrorGet(&error);
                RwIm3DRenderPrimitive(rwPRIMTYPETRILIST);
                RwIm3DEnd();
#else
                xIMRenderLegacy(vert, laser_count * 6, NULL, rwPRIMTYPETRILIST);
#endif
            }

            RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)oldsrcblend);
            RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)olddestblend);
            // BUG: restores the source blend as the dest blend, not the cull mode
            RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)oldsrcblend);
            xFXHighDynamicRangeBrighten(false);
        }
    } // namespace

    void icbm_missile::render_extra()
    {
        F32 t = timer / lifetime;
        F32 radius = t * target_circle_radius;
        F32 angle = t * target_rotation;

        draw_laser_begin(laser_raster);

        for (S32 i = 0; i < num_target_lasers; i++) {
            F32 laser_angle = angle + 2.0f * M_PI * i / num_target_lasers;
            xVec3 rotation = { icos(laser_angle), 0.0f, isin(laser_angle) };
            rotation *= radius;
            xVec3 point = target + rotation;
            draw_laser(point, thickness, color);
        }

        draw_laser_end();
    }

    void icbm_missile::setup()
    {
        owner->get_parameter("MissileTrackTime", &lifetime, 1.0f);
        owner->get_parameter("DamageRadius", &damage_radius, 1.0f);
        owner->get_parameter("Damage", &damage, 10);
        owner->get_parameter("UpKnockback", &up_knockback, 8.0f);
        owner->get_parameter("AwayKnockback", &away_knockback, 8.0f);
        owner->get_parameter("MissileSpringSpeed", &pos_blend_speed, 5.0f);
        owner->get_parameter("MissileSpeed", &missile_speed, 60.0f);
        owner->get_parameter("MissleSmokeOffset", &smoke_offset, 0.0f);
        owner->get_parameter("MissleJetOffset", &jet_offset, 0.0f);

        const char* shrapnel_name;
        owner->get_parameter("MissileShrapnel", &shrapnel_name, NULL);
        if (shrapnel_name) {
            shrapnel = (zShrapnelAsset*)xSTFindAsset(xStrHash(shrapnel_name));
        }

        const char* model_name;
        owner->get_parameter("MissileModel", &model_name, NULL);
        model = z::get_model(model_name);
        timer = 0.0f;

        jet_config = z::JetParticleSystem::default_config;
        jet_config.b = 155;
        jet_config.emit_rate = 400.0f;
        jet_config.max_life = 0.15f;
        jet_config.min_life = 0.1f;
        jet_config.max_size = 0.6f;
        jet_config.min_size = 0.6f;
        jet_config.size_delta = 2.0f;
        jet_config.start_velocity.y = -20.0f;
        num_target_lasers = 4;
#if IN_JUL19 || IN_SEP12 || IN_SEP13
        thickness = 0.02f;
#else
        thickness = 0.05f;
#endif
        target_circle_radius = 10.0f;
        target_rotation = 2.0f * M_PI;
        color = g_RED;

        RwTexture* laser_texture = (RwTexture*)xSTFindAsset(xStrHash("fx_bot_leap_laser"));
        if (laser_texture == NULL) {
            laser_raster = NULL;
        } else {
            laser_raster = laser_texture->raster;
        }
    }

    void icbm_missile::reset()
    {
        timer = 0.0f;
    }

    void icbm_missile::launch(const xVec3& initial_pos)
    {
        timer = lifetime;
        pos_blend_v.assign(0.0f);
        target = owner->frame->mat.pos;
        xVec3Copy((xVec3*)&model->Mat->pos, &initial_pos);
        model->Mat->at.x = 0.0f;
        model->Mat->at.y = 1.0f;
        model->Mat->at.z = 0.0f;
        model->Mat->up.x = 0.0f;
        model->Mat->up.y = 0.0f;
        model->Mat->up.z = 1.0f;
        model->Mat->right.x = 1.0f;
        model->Mat->right.y = 0.0f;
        model->Mat->right.z = 0.0f;
        smoke_emit = 0.0f;
        impact_pos = owner->get_target_pos();

        xRay3 ray;
        ray.origin = impact_pos;
        ray.origin += 1.0f;
        ray.dir = -xVec3::m_UnitAxisY;
        ray.min_t = 0.0f;
        ray.max_t = 20.0f;
        ray.flags = XRAY3_USE_MIN | XRAY3_USE_MAX;

        xCollis collisionRecord;
        collisionRecord.flags = 0;
        collisionRecord.dist = HUGE;
        collisionRecord.optr = NULL;
        collisionRecord.mptr = NULL;

        xRayHitsSceneFlags(globals.sceneCur, &ray, &collisionRecord, k_XENT_COLLTYPE_NPC,
                           k_XENT_COLLTYPE_STAT | k_XENT_COLLTYPE_ENV);
        impact_pos.y = ray.origin.y - collisionRecord.dist;
    }

    bool icbm_missile::system_event(xBase* from, xBase* to, U32 toEvent, const F32* toParam,
                                    xBase* toParamWidget, U32 toParamWidgetID)
    {
        switch (toEvent) {
        case eEventNPCGoToSleep:
            timer = 0.0f;
        }

        return false;
    }

    void icbm_attack::add_states(xAnimTable* table)
    {
        xAnimTableNewState(table, "IA_L_Idle01", AnimState_EndLoop, 1, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
        xAnimTableNewState(table, "IA_T_Close01", AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
        xAnimTableNewState(table, "IA_L_Wait01", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
        xAnimTableNewState(table, "IA_T_Open01", AnimState_EndTransition, 1, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
        xAnimTableNewStateMany(table, "IA_T_Pivot01", 2, AnimState_EndTransition, 3, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
        xAnimTableNewStateMany(table, "IA_T_Fire01", 2, AnimState_EndTransition, 1, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
        xAnimTableNewStateMany(table, "IA_L_FireCool01", 2, AnimState_EndLoop, 1, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    }

    void icbm_attack::add_transitions(xAnimTable* table)
    {
        xAnimTableNewTransition(table, "IA_T_Open01", "IA_T_Fire01", ancan_shoot_player, anstart_attack,
                                AnimTransition_Default, 0, 0.0f, 0.0f, 3, 0, 0.1f);
        xAnimTableNewTransition(table, "IA_T_Open01", "IA_L_Wait01", anis_facing_player, NULL,
                                AnimTransition_Default, 0, 0.0f, 0.0f, 2, 0, 0.1f);
        xAnimTableNewTransition(table, "IA_T_Open01", "IA_T_Pivot01", NULL, ancalc_turn_speed,
                                AnimTransition_Default, 0, 0.0f, 0.0f, 1, 0, 0.1f);
        xAnimTableNewTransition(table, "IA_L_Wait01", "IA_T_Fire01", ancan_shoot_player, anstart_attack, 0, 0,
                                0.0f, 0.0f, 3, 0, 0.5f);
        xAnimTableNewTransition(table, "IA_L_Wait01", "IA_T_Pivot01", annot_facing_player, ancalc_turn_speed, 0, 0,
                                0.0f, 0.0f, 2, 0, 0.1f);
        xAnimTableNewTransition(table, "IA_T_Pivot#", "IA_T_Fire01", ancan_shoot_player, anstart_attack,
                                AnimTransition_Default, 0, 0.0f, 0.0f, 3, 0, 0.1f);
        xAnimTableNewTransition(table, "IA_T_Pivot#", "IA_L_Wait01", anis_facing_player, NULL,
                                AnimTransition_Default, 0, 0.0f, 0.0f, 2, 0, 0.5f);
        xAnimTableNewTransition(table, "IA_T_Pivot01", "IA_T_Pivot02", NULL, ancalc_turn_speed,
                                AnimTransition_Default, 0, 0.0f, 0.0f, 1, 0, 0.1f);
        xAnimTableNewTransition(table, "IA_T_Pivot02", "IA_T_Pivot01", NULL, ancalc_turn_speed,
                                AnimTransition_Default, 0, 0.0f, 0.0f, 1, 0, 0.1f);
        xAnimTableNewTransition(table, "IA_T_Fire{#}", "IA_T_Close01", anfinished_launching, anstart_reloading,
                                AnimTransition_Default, 0, 0.0f, 0.0f, 2, 0, 0.1f);
        xAnimTableNewTransition(table, "IA_T_Fire{#}", "IA_L_FireCool@", NULL, ancooldown,
                                AnimTransition_Default, 0, 0.0f, 0.0f, 1, 0, 0.1f);
        xAnimTableNewTransition(table, "IA_T_Fire01 IA_L_FireCool01", "IA_T_Fire02", annext_attack, anattack2, 0, 0,
                                0.0f, 0.0f, 1, 0, 0.1f);
        xAnimTableNewTransition(table, "IA_T_Fire02 IA_L_FireCool02", "IA_T_Fire01", annext_attack, anattack1, 0, 0,
                                0.0f, 0.0f, 1, 0, 0.1f);
        xAnimTableNewTransition(table, "IA_T_Close01", "IA_L_Idle01", NULL, NULL, AnimTransition_Default, 0, 0.0f,
                                0.0f, 1, 0, 0.1f);
        xAnimTableNewTransition(table, "IA_L_Idle01", "IA_T_Open01", anreload_timer_up, andone_reloading, 0, 0,
                                0.0f, 0.0f, 1, 0, 0.1f);
    }

    U32 icbm_attack::calc_turn_speed(xAnimTransition* tran, xAnimSingle* anim)
    {
        set_turn_speed(tran->Dest);
        light_dust_emit_time = emit_dust_time;
        light_dust_delay_time = dust_wait_time;
        return 0;
    }

    U32 icbm_attack::start_attack(xAnimTransition* tran, xAnimSingle* anim)
    {
        timer = 0.0f;
        attacker.attack(owner);
        attack1(tran, anim);
        return 0;
    }

    U32 icbm_attack::done_reloading(xAnimTransition* tran, xAnimSingle* anim)
    {
        reloading = false;
        return 0;
    }

    U32 icbm_attack::start_reloading(xAnimTransition* tran, xAnimSingle* anim)
    {
        timer = 0.0f;
        num_fired = 0;
        reloading = true;
        attacker.finished_attack(owner);
        return 0;
    }

    U32 icbm_attack::attack1(xAnimTransition* tran, xAnimSingle* anim)
    {
        attack(0);
        return 0;
    }

    void icbm_attack::attack(S32 gun)
    {
        xVec3 pos;
        xModelTagEval(owner->model, &gun_pos[gun], &pos);
        missile_state.launch(pos);
        num_fired++;
    }

    U32 icbm_attack::attack2(xAnimTransition* tran, xAnimSingle* anim)
    {
        attack(1);
        return 0;
    }

    U32 icbm_attack::reload_timer_up(xAnimTransition* tran, xAnimSingle* anim)
    {
        return timer >= reload_time;
    }

    U32 icbm_attack::next_attack(xAnimTransition* tran, xAnimSingle* anim)
    {
        if (num_fired < num_to_fire && timer >= fire_timings[num_fired - 1]) {
            timer = 0.0f;
            return 1;
        }

        return 0;
    }

    U32 icbm_attack::cooldown(xAnimTransition* tran, xAnimSingle* anim)
    {
        xSndMgrPlay(cool_noise_group, xSnd_FOLLOW, NULL, NULL, owner);
        return 0;
    }

    bool icbm_attack::system_event(xBase* from, xBase* to, U32 toEvent, const F32* toParam,
                                   xBase* toParamWidget, U32 toParamWidgetID)
    {
        switch (toEvent) {
        case eEventNPCGoToSleep:
            sleeping = true;
            break;
        case eEventNPCWakeUp:
            sleeping = false;
            break;
        }

        return false;
    }

    U32 icbm_attack::can_shoot_player(xAnimTransition* tran, xAnimSingle* anim)
    {
#if IN_JUL19
        return !missile_state.runnable(0.0f) && firing_attack_generic<move>::can_shoot_player(tran, anim);
#else
        return !missile_state.runnable(0.0f) && facing_player && owner->senses.CanSeeTarget() &&
               owner->can_attack_cinematic();
#endif
    }

    U32 icbm_attack::finished_launching(xAnimTransition* tran, xAnimSingle* anim)
    {
        return num_fired >= num_to_fire;
    }

    void icbm_attack::reset()
    {
        reloading = false;
        timer = 0.0f;
        num_fired = 0;
        owner->get_parameter("StartSleeping", &sleeping, false);
        firing_attack_generic<move>::reset();
    }

    void icbm_attack::setup()
    {
        char* sprintf_string = "FirePause%02d";
        char buffer[128];
        F32 val;

        timer = 0.0f;
        reloading = false;
        num_fired = 0;
        num_to_fire = 0;
        do {
            num_to_fire++;
            sprintf(buffer, sprintf_string, num_to_fire);
            owner->get_parameter(buffer, &val, -1.0f);
        } while (val != -1.0f);

        if (num_to_fire > 1) {
            fire_timings = (F32*)xMEMALLOC((num_to_fire - 1) * sizeof(F32), 0);
        } else {
            fire_timings = NULL;
        }

        for (S32 i = 0; i < num_to_fire - 1; i++) {
            sprintf(buffer, sprintf_string, i + 1);
            owner->get_parameter(buffer, &fire_timings[i], 0.0f);
        }

        owner->get_parameter("StartSleeping", &sleeping, false);
        owner->get_parameter("AttackRadius", &max_fire_radius, 30.0f);
        owner->get_parameter("ReloadTime", &reload_time, 5.0f);

        for (S32 i = 0; i < MAX_GUNS; i++) {
            sprintf(buffer, "GunPosition%d", i + 1);
            xVec3 pos;
            owner->get_parameter(buffer, &pos, xVec3::m_Null);
            xModelTagSetup(&gun_pos[i], owner->model, &pos);
        }

        const char* noise_name;
        owner->get_parameter("CoolNoiseGroup", &noise_name, "CoolNoise");
        cool_noise_group = xSndMgrGetSoundGroup(xStrHash(noise_name));

        firing_attack_generic<move>::setup();
        owner->get_parameter("LightDustEmitTime", &emit_dust_time, 0.2f);
        owner->get_parameter("LightDustDelayTime", &dust_wait_time, 0.4f);
    }

    bool icbm_attack::runnable(F32 dt)
    {
        timer += dt;
        return owner->get_target_dist() <= max_fire_radius && !jump_state.runnable(0.0f) && !sleeping;
    }

    void icbm_attack::enter_state(const behavior_implementation<common>* prev_behavior)
    {
        dust_emit_remaining = 0.0f;
        light_dust_emit_time = 0.0f;
        light_dust_delay_time = 0.0f;
        firing_attack_generic<move>::enter_state(prev_behavior);

        if (reloading) {
            reloading = timer < reload_time;
        } else if (num_fired > 0 && timer < fire_timings[num_fired - 1]) {
            timer = reload_time - (fire_timings[num_fired - 1] - timer);
            reloading = true;
        }

        if (reloading) {
            set_state("IA_L_Idle01", 0.15f, NULL);
        } else if (xEntGetAnimFlags(owner) & 0x1) {
            if (can_shoot_player(NULL, NULL)) {
                start_attack(NULL, NULL);
                set_state("IA_T_Fire01", 0.15f, NULL);
            } else {
                set_state("IA_T_Pivot01", 0.15f, NULL);
                set_turn_speed(owner->model->Anim->Single->State);
            }
        } else {
            set_state("IA_T_Open01", 0.15f, NULL);
        }

        num_fired = 0;
        emit_remaining = 0.0f;
    }

    void icbm_attack::exit_state()
    {
        attacker.exit_state(owner);
        firing_attack_generic<move>::exit_state();
    }

    void icbm_attack::update(F32 dt)
    {
        firing_attack_generic<move>::update(dt);
        if (xEntGetAnimFlags(owner) & 0x2) {
            face_player(dt, -1.0f);
        }

        light_dust_delay_time -= dt;
        if (light_dust_delay_time <= 0.0f) {
            light_dust_emit_time -= dt;
            if (light_dust_emit_time > 0.0f) {
                light_dust::emit(owner->frame->mat.pos, g_Y3, dust_emit_remaining, g_O3, dt,
                                 &light_dust::default_config);
            }
        }
    }

    void icbm_attack::set_turn_speed(xAnimState* state)
    {
        F32 duration = state->Data->Duration / state->Speed;
        turn_speed = xabs(get_angle_difference(&owner->get_target_dir())) / duration;
    }

    void charge_energy::add_tweaks(const char* prefix)
    {
    }

    void charge_energy::setup()
    {
        owner->get_parameter("EnergyBone", &energy_bone, 1);
        owner->get_parameter("EnergyOffset", &energy_offset, 0.0f);
        owner->get_parameter("EnergyRadius", &radius, 1.4f);
        owner->get_parameter("EnergyMaxTime", &max_time, 1.5f);
        owner->get_parameter("EnergyMinTime", &min_time, 1.0f);
        owner->get_parameter("MinAngleDelta", &min_angle_delta, 90.0f);
        min_angle_delta = DEG2RAD(min_angle_delta);
        owner->get_parameter("MaxAngleDelta", &max_angle_delta, 90.0f);
        max_angle_delta = DEG2RAD(max_angle_delta);
        owner->get_parameter("MinDistance2", &min_distance_2, xsqr(6.0f));
        reset();
    }

    void charge_energy::stop_streams()
    {
        streams_on = false;
        for (S32 i = 0; i < MAX_CHARGE_STREAMS; i++) {
            EnergyStream* stream = EnergyStream::get(energy_stream_handle[i]);
            if (stream) {
                stream->remove();
            }
        }
    }

    void charge_energy::start_streams()
    {
        streams_on = true;
        for (S32 i = 0; i < MAX_CHARGE_STREAMS; i++) {
            stream_parameters[i].time = -1.0f;
            EnergyStream stream(&stream_start[i], &stream_end, &EnergyStream::default_config);
            energy_stream_handle[i] = EnergyStream::add(stream);
        }
    }

    void charge_energy::exit_state()
    {
        stop_streams();
    }

    void charge_energy::set_source(const xVec3& pos)
    {
        if ((owner->frame->mat.pos - pos).length2() < (source - owner->frame->mat.pos).length2()) {
            source = pos;
        }
    }

    void charge_energy::reset()
    {
        stop_streams();
        for (S32 i = 0; i < MAX_CHARGE_STREAMS; i++) {
            stream_parameters[i].time = -1.0f;
            stream_parameters[i].angle_delta = 1.0f;
            i++;
            if (i >= MAX_CHARGE_STREAMS) {
                break;
            }

            stream_parameters[i].time = -1.0f;
            stream_parameters[i].angle_delta = -1.0f;
        }
    }

    void charge_energy::calc_stream_start(S32 i)
    {
        stream_start[i] = source;
        stream_start[i].x += radius * icos(stream_parameters[i].angle);
        stream_start[i].z += radius * isin(stream_parameters[i].angle);
    }

    void charge_energy::update(F32 dt)
    {
        stream_end = owner->get_bone_world_position(energy_bone);
        stream_end.y += energy_offset;
        F32 dist_2 = (source - stream_end).length2();

        if (streams_on || (dist_2 <= min_distance_2 && owner->commonFlags.active)) {
            for (S32 i = 0; i < MAX_CHARGE_STREAMS; i++) {
                stream_parameters[i].angle += stream_parameters[i].angle_delta * dt;
                stream_parameters[i].time -= dt;
                if (stream_parameters[i].time < 0.0f) {
                    stream_parameters[i].time = min_time + (max_time - min_time) * xurand();
                    stream_parameters[i].angle = 2.0f * (M_PI * xurand());
                    bool negative = stream_parameters[i].angle_delta < 0.0f;
                    stream_parameters[i].angle_delta =
                        min_angle_delta + (max_angle_delta - min_angle_delta) * xurand();
                    if (negative) {
                        stream_parameters[i].angle_delta = -stream_parameters[i].angle_delta;
                    }

                    calc_stream_start(i);
                    EnergyStream* stream = EnergyStream::get(energy_stream_handle[i]);
                    if (stream) {
                        stream->recalculate();
                    }
                } else {
                    calc_stream_start(i);
                }
            }
        }

        if (streams_on && (dist_2 > min_distance_2 || jump_state.runnable(0.0f))) {
            stop_streams();
        } else if (!streams_on && dist_2 <= min_distance_2 && !jump_state.runnable(0.0f) &&
                   owner->commonFlags.active) {
            start_streams();
        }
    }

    bot_leap::bot_leap() : jump_state(explode_state), icbm_state(jump_state, missile_state), energy(jump_state)
    {
        add_behavior(&idle_state, -1);
        add_behavior(&jump_state, -1);
        add_behavior(&door_close_state, -1);
        add_behavior(&icbm_state, -1);
        add_behavior(&explode_state, -1);
        add_behavior(&energy, -1);
        add_behavior(&NPCSmokeBehaviorState, -1);
        add_behavior(&missile_state, -1);
        hFallingGroup = xSndMgrGetSoundGroup(xStrHash("Falling"));
        hFalling = ISNDHANDLE_INVALID;
    }

    void bot_leap::setup()
    {
        common::setup();
        if (movepoint) {
            energy.set_source(frame->mat.pos);
        }
    }

    void bot_leap::reset()
    {
        common::reset();
        if (movepoint) {
            energy.set_source(frame->mat.pos);
        }
    }

    void bot_leap::static_scene_setup()
    {
        light_dust::setup();
    }

    void bot_leap::update_npc(F32 dt)
    {
        common::update_npc(dt);
        if (jump_state.runnable(dt)) {
            energy.set_source(*jump_state.get_movepoint()->pos);
        }
    }
} // namespace zNPC
