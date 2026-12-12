#include "xCommon.h"
#include "zRocket.h"

#include "xCam.h"
#include "xCollideSweptSphere.h"
#include "xGlobals.h"
#include "xMath.h"
#include "xModel.h"
#include "xModelBucket.h"
#include "xParticleBatch.h"
#include "xPtankPool.h"
#include "xRand.h"
#include "xSndMgr.h"
#include "xstransvc.h"
#include "xString.h"
#include "xutil.h"
#include "zBomb.h"
#include "zGlobals.h"
#include "zMain.h"
#include "zMrIncrediblePlayer.h"
#include "zShrapnelAsset.h"
#include "zshell.h"
#include "zSplash.h"
#include "zSurface.h"

namespace
{
    z::JetParticleSystem::config rocket_jet_config;
} // namespace

namespace z
{
    F32 ROCKET_BOUND_RADIUS = 0.24f;
    const F32 MAX_ROCKET_LIFETIME = 10.0f;
    F32 ROCKET_ACCELERATION = 2.0f;

    zShrapnelAsset* rocket::shrapnel;
    xSndGroupHandle rocket::flying_noise_group = ISND_INVALID_SND_GROUP_HANDLE;
#if !IN_JUL19
    xSndGroupHandle rocket::splash_soundgroup = ISND_INVALID_SND_GROUP_HANDLE;
    S32 rocket::splash = -1;
#endif

    void rocket::setup()
    {
        shrapnel = (zShrapnelAsset*)xSTFindAsset(xStrHash("missile_shrapnel"));
#if IN_JUL19
        flying_noise_group = xSndMgrGetSoundGroup(xStrHash("ROCKET_LOOP"));
#else
        flying_noise_group = xSndMgrGetSoundGroup("ROCKET_LOOP");
#endif

        rocket_jet_config = JetParticleSystem::default_config;
        rocket_jet_config.start_velocity.y = 0.0f;
        rocket_jet_config.size_delta = 5.0f;
        JetParticleSystem::setup();

#if !IN_JUL19
        splash_soundgroup = xSndMgrGetSoundGroup("ROCKET_SPLASH_SGRP");
        splash = zSplashFindType("Player Fall Splash");
#endif
    }

    void rocket::destroy()
    {
        free_model(model);
    }

    void rocket::collide(const xVec3& dpos, F32)
    {
        if (xfeq0(velocity.length2())) {
            return;
        }

        xSweptSphere sws;
        memset(&sws, 0, sizeof(sws));

        xVec3 start = position;
        xVec3 end = position + dpos;
        xSweptSpherePrepare(&sws, &start, &end, ROCKET_BOUND_RADIUS);

        if (xSweptSphereToStatDyn(&sws, xglobals->sceneCur, NULL, k_XENT_COLLTYPE_PC, 0) ||
            xSweptSphereToEnv(&sws, xglobals->sceneCur->env)) {
#if IN_JUL19
            detonate();
#else
            xSweptSphereGetResults(&sws);
            detonate(&sws);
#endif
            return;
        }

        const xSphere* extra_spheres[5];
        S32 num_spheres = ZPLAYER->GetCollisionSpheres(extra_spheres);
        for (S32 i = 0; i < num_spheres; i++) {
            if (xSweptSphereToSphere(&sws, extra_spheres[i])) {
#if IN_JUL19
                detonate();
#else
                detonate(NULL);
#endif
                return;
            }
        }
    }

    void rocket::update(F32 dt)
    {
        if (flying_noise == XSNDMGR_INVALID_SND_HANDLE && flying_noise_group != ISND_INVALID_SND_GROUP_HANDLE) {
#if IN_JUL19
            flying_noise = xSndMgrPlay(flying_noise_group, 0, NULL);
#else
            flying_noise = xSndMgrPlay(flying_noise_group, xSnd_FOLLOW, &position, &velocity);
#endif
        }

        time -= dt;

#if !IN_JUL19
        if (globals.sceneCur->sceneID == IDTAG('O','M','0','4') && ((zMrIncrediblePlayer*)ZPLAYER)->zip.buddy &&
            (globals.cam->mat.pos - position).dot(globals.cam->mat.at) > 0.0f) {
            xSndMgrStop(flying_noise);
            set_used(false);
            return;
        }
#endif

        if (time < 0.0f) {
            xSndMgrStop(flying_noise);
            set_used(false);
            return;
        }

        collide(velocity * dt, dt);
        if (!is_used()) {
            return;
        }

        position += velocity * dt;

        F32 speed = velocity.length(); // GUESSED NAME

        if (!xfeq0(turn_speed)) {
            xVec3 cur_target_pos = *target_pos;
            cur_target_pos.y += above_target_pos;

            xVec3 direction_to_player = cur_target_pos - position;
            direction_to_player.safe_normalize(g_NZ3);

            if (direction_to_player.dot(velocity) > 0.0f) {
                xVec3 perpendicular_direction = velocity - direction_to_player * velocity.dot(direction_to_player);
                F32 perpendicular_length = perpendicular_direction.length(); // GUESSED NAME
                if (perpendicular_length > 0.01f) {
                    perpendicular_direction /= perpendicular_length;
                    velocity -= perpendicular_direction * MIN(perpendicular_length, turn_speed * dt);
                }
            }
        }

#if IN_JUL19
        velocity = velocity * (MIN(20.0f, ROCKET_ACCELERATION * dt + speed) / velocity.length());
#else
        F32 new_speed = velocity.length(); // GUESSED NAME
        if (new_speed > 0.0001f) {
            velocity = velocity * (MIN(MAX(new_speed, 20.0f), ROCKET_ACCELERATION * dt + speed) / new_speed);
        }
#endif

        xVec3 smoke_pos;
        xVec3Copy(&smoke_pos, &position);
        xVec3AddScaled(&smoke_pos, &((xMat4x3*)model->Mat)->at, -0.3f);
        smoke_trail::emit(emit_remaining, smoke_pos, velocity, dt, &smoke_trail::default_config);

        xVec3 jet_pos;
        xVec3Copy(&jet_pos, &position);
        xVec3AddScaled(&jet_pos, &((xMat4x3*)model->Mat)->at, 0.0f);
        JetParticleSystem::emit(jet_pos, -((xMat4x3*)model->Mat)->at, jet_emit_remaining, velocity, dt, NULL,
                                &rocket_jet_config);
    }

#if IN_JUL19
    void rocket::detonate()
#else
    void rocket::detonate(xSweptSphere* sws)
#endif
    {
        xSndMgrStop(flying_noise);
        set_used(false);

        sphere_damage(source, position, 1.5f, 10, 20.0f, 5.0f);

#if IN_JUL19
        if (shrapnel) {
            set_model_matrix();
            shrapnel->initCB(shrapnel, model, NULL, NULL);
        }
#else
        zSurfAssetIN* asset = NULL;
        if (sws) {
            xSurface* surface = zSurfaceGetSurface(sws);
            asset = zSurfaceGetProps(surface)->asset;
        }

        if (asset && asset->swimmable_surface) {
            zSplashEmit(splash, sws->worldContact);
            xSndMgrPlay(splash_soundgroup, 0, NULL);
        } else if (shrapnel) {
            set_model_matrix();
            shrapnel->initCB(shrapnel, model, NULL, NULL);
        }
#endif
    }

    void rocket::set_model_matrix() const
    {
        xMat4x3* mat = (xMat4x3*)model->Mat; // GUESSED NAME

        mat->at = velocity;
        mat->at.safe_normalize(g_NX3);

        xVec3 up = { 0.0f, 1.0f, 0.0f }; // GUESSED NAME
        if (mat->at.dot(up) < 0.9f) {
            mat->up = up - mat->at * mat->at.dot(up);
            mat->up.safe_normalize(up);
        } else {
            xVec3 back = { 0.0f, 0.0f, -1.0f }; // GUESSED NAME
            mat->up = back - mat->at * mat->at.dot(back);
            mat->up.safe_normalize(back);
        }

        mat->right = mat->up.cross(mat->at);
        mat->pos = position;
    }

    void rocket::render() const
    {
        if (model) {
            set_model_matrix();
            xModelBucket_Add(model);
        }
    }

    void rocket::post_render_2d() const
    {
    }

    void rocket::post_render_3d() const
    {
    }

    rocket::rocket(xVec3* target_pos, F32 above_target_pos, xEnt* source, const xVec3& position,
                   const xVec3& direction, F32 turn_speed, F32 rocket_speed)
        : lightweight<rocket, 20>(true), turn_speed(turn_speed), time(MAX_ROCKET_LIFETIME), position(position),
          velocity(direction * rocket_speed), source(source), flying_noise(XSNDMGR_INVALID_SND_HANDLE),
          emit_remaining(0.0f), jet_emit_remaining(0.0f)
    {
        this->target_pos = target_pos;
        this->above_target_pos = above_target_pos;
    }

    rocket& rocket::operator=(const rocket& r)
    {
        set_used(r.is_used());
        velocity = r.velocity;
        position = r.position;
        time = r.time;
        turn_speed = r.turn_speed;
        flying_noise = r.flying_noise;
        target_pos = r.target_pos;
        above_target_pos = r.above_target_pos;
        return *this;
    }

    rocket::rocket() : lightweight<rocket, 20>(false), flying_noise(XSNDMGR_INVALID_SND_HANDLE)
    {
        model = get_model("helicopter_BV_rocket");
        xModelSetLightKit(model, (xLightKit*)xSTFindAsset(globals.sceneCur->zen->easset->objectLightKit));
    }

    bool JetParticleSystem::need_setup = true;
    JetParticleSystem::config JetParticleSystem::default_config;
    S32 JetParticleSystem::system_id;

    void JetParticleSystem::setup()
    {
        default_config.min_life = 0.1f;
        default_config.max_life = 0.1f;
        default_config.min_size = 0.2f;
        default_config.max_size = 0.2f;
        default_config.velocity = 10.0f;
        default_config.emit_rate = 200.0f;
        default_config.gravity = 0.1f;
        default_config.slow = 20.0f;
#if IN_JUL19
        default_config.fade_start = 0.1f;
#else
        default_config.fade_start = 0.0f;
#endif
        default_config.r = 255;
        default_config.g = 255;
        default_config.b = 255;
        default_config.system_emit_time = 0.1f;
        default_config.glow = 1.0f;
        default_config.min_rot = -2.0f;
        default_config.max_rot = 2.0f;
        default_config.size_delta = 15.0f;
        default_config.start_velocity.assign(0.0f, 0.0f, 0.0f);
        default_config.normal_emit_speed = 0.0f;

        need_setup = true;
    }

    void JetParticleSystem::scene_setup()
    {
        RwTexture* texture = (RwTexture*)xSTFindAsset(xStrHash("ExplosionFlash_Tan_64"));

        if (!texture) {
            return;
        }

        xParticleBatchSystem batch_system;
        batch_system.context = NULL;
        batch_system.update = update;
        batch_system.pool_type = PGT_POS_COLOR_SIZE_ROT;
        batch_system.rs.flags = ptank_pool::FLAG_BRIGHT;
        batch_system.rs.src_blend = rwBLENDSRCALPHA;
        batch_system.rs.dst_blend = rwBLENDONE;
        batch_system.rs.texture = texture;
        batch_system.stride = sizeof(particle);

        system_id = xPARTICLEBATCHADDSYSTEM(batch_system);

        need_setup = false;
    }

    void JetParticleSystem::emit(xVec3 position, xVec3 normal, F32& emit_remaining, xVec3 velocity, F32 dt,
                                 xMat4x3* mat, config* cfg)
    {
        if (need_setup) {
            scene_setup();
        }

        F32 time_passed = emit_remaining / cfg->emit_rate;
        emit_remaining = emit_remaining + cfg->emit_rate * dt;

        S32 emit = emit_remaining;

        if (mat) {
            xMat4x3Tolocal(&position, mat, &position);
            xMat3x3LMulVec(&velocity, mat, &velocity);
            xMat3x3LMulVec(&normal, mat, &normal);
        }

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

                p->life = xurand() * (cfg->max_life - cfg->min_life) + cfg->min_life - dt;
                p->size = xurand() * (cfg->max_size - cfg->min_size) + cfg->min_size;
                p->size += cfg->size_delta * dt / 2.0f;
                p->vel.x = cfg->velocity * (xurand() - 0.5f) + cfg->start_velocity.x;
                p->vel.y = cfg->velocity * (xurand() - 0.5f) + cfg->start_velocity.y;
                p->vel.z = cfg->velocity * (xurand() - 0.5f) + cfg->start_velocity.z;
                p->vel += normal * cfg->normal_emit_speed;
                p->rot = M_PI * (xurand() - 0.5f);
                p->rot_delta = xurand() * (cfg->max_rot - cfg->min_rot) + cfg->min_rot;

                F32 dir_dot = p->vel.dot(normal);
                if (dir_dot < 0.0f) {
                    p->vel -= normal * dir_dot * 2.0f;
                }

                p->mat = mat;

                F32 vel_length = p->vel.length();
                if (vel_length != 0.0f) {
                    p->vel = p->vel * (MAX(vel_length - cfg->slow * dt, 0.0f) / vel_length);
                }

                xVec3AddScaled(p->pos, position, velocity, time_passed);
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

    S32 JetParticleSystem::update(U8* mem, S32 count, ptank_pool& pool_, F32 dt, void*)
    {
        ptank_pool__pos_color_size_rot& pool = (ptank_pool__pos_color_size_rot&)pool_;

        particle* p = (particle*)mem;
        particle* end = p + count;

        while (p != end) {
            p->life -= dt;

            if (p->life < 0.0f) {
                end--;
                // BUG: Should be *p = *end
                *p = *(end - 1);
                continue;
            }

            F32 vel_length = p->vel.length();
            if (vel_length != 0.0f) {
                p->vel = p->vel * (MAX(vel_length - p->cfg->slow * dt, 0.0f) / vel_length);
            }

            p->pos += p->vel * dt;

            p->rot += p->rot_delta * dt;
            p->rot = xDangleClamp(p->rot);

            p->size += p->cfg->size_delta * dt;

            xVec3 oldpos = p->pos;
            if (p->mat) {
                xMat4x3Toworld(&p->pos, p->mat, &p->pos);
            }

            xIF_SPHERE_VISIBLE(p->pos.m_RwV3d, p->size) {
                pool.next();
                if (!pool.valid()) {
                    p->pos = oldpos;
                    continue;
                }

                *pool.pos = p->pos;

                pool.color->b = p->cfg->b;
                pool.color->g = p->cfg->g;
                pool.color->r = p->cfg->r;

                pool.SetRot(p->rot);

#if IN_JUL19 || IN_SEP12 || IN_SEP13
                F32 fade = MIN(p->cfg->glow * ((p->life - p->cfg->fade_start) / p->cfg->fade_start), 1.0f);
#else
                F32 fade = 1.0f;
                if (p->cfg->fade_start > 0.0f) {
                    fade = MIN(p->cfg->glow * ((p->life - p->cfg->fade_start) / p->cfg->fade_start), 1.0f);
                }
#endif

                pool.color->a = 255.0f * fade;

                pool.size->assign(p->size, p->size);
            }

            p->pos = oldpos;
            p++;
        }

        return end - (particle*)mem;
    }

    smoke_trail::smoke_config smoke_trail::default_config;
    S32 smoke_trail::system_id = -1;
    static bool need_setup = true;

    void smoke_trail::setup()
    {
        need_setup = true;

        default_config.floor = -HUGE;
        default_config.SMOKE_ALPHA_DELTA = -0.5f;
        default_config.SMOKE_SIZE_DELTA = 0.7f;
        default_config.SMOKE_START_SIZE = 0.7f;
        default_config.SMOKE_VELOCITY.assign(0.0f, 0.0f, 0.0f);
#if IN_JUL19
        default_config.SMOKE_EMIT_RATE = 5.0f;
#else
        default_config.SMOKE_EMIT_RATE = 3.5f;
#endif
        default_config.SMOKE_ROTATION_DELTA_MIN = -2.0f;
        default_config.SMOKE_ROTATION_DELTA_MAX = 2.0f;
        default_config.SMOKE_COLOR = 0.7f;
        default_config.VELOCITY_RANDOM = 0.5f;
        default_config.START_ALPHA = 1.0f;
        default_config.distance_emit = true;
    }

    void smoke_trail::scene_setup()
    {
        RwTexture* texture = (RwTexture*)xSTFindAsset(xStrHash("rocket_smoke"));

        xParticleBatchSystem batch_system;
        batch_system.context = NULL;
        batch_system.update = update;
        batch_system.pool_type = PGT_POS_COLOR_SIZE_ROT;
        batch_system.rs.flags = 0;
        batch_system.rs.src_blend = rwBLENDSRCALPHA;
        batch_system.rs.dst_blend = rwBLENDINVSRCALPHA;
        batch_system.rs.texture = texture;
        batch_system.stride = sizeof(particle);

        system_id = xPARTICLEBATCHADDSYSTEM(batch_system);

        need_setup = false;
    }

    S32 smoke_trail::update(U8* mem, S32 count, ptank_pool& pool_, F32 dt, void*)
    {
        ptank_pool__pos_color_size_rot& pool = (ptank_pool__pos_color_size_rot&)pool_;

        particle* p = (particle*)mem;
        particle* end = p + count;

        while (p != end) {
            p->a += p->cfg->SMOKE_ALPHA_DELTA * dt;

            if (p->a <= 0.0f) {
                end--;
                // BUG: Should be *p = *end
                *p = *(end - 1);
                continue;
            }

            xVec3AddScaled(&p->pos, &p->vel, dt);
            p->pos.y = MAX(p->size / 2.0f + p->cfg->floor, p->pos.y);

            p->size += p->cfg->SMOKE_SIZE_DELTA * dt;
            p->rot += p->rot_delta * dt;
            p->rot = xrmod(p->rot + M_PI) - M_PI;

            xIF_SPHERE_VISIBLE(p->pos.m_RwV3d, p->size) {
                pool.next();
                if (!pool.valid()) {
                    return p - (particle*)mem;
                }

                *pool.pos = p->pos;

                pool.SetRot(p->rot);

                pool.color->b = 255.0f * p->c;
                pool.color->g = 255.0f * p->c;
                pool.color->r = 255.0f * p->c;
                pool.color->a = 255.0f * p->a;

                pool.size->assign(p->size, p->size);
            }

            p++;
        }

        return end - (particle*)mem;
    }

    void smoke_trail::emit(F32& emit_remaining, const xVec3 position, const xVec3& velocity, F32 dt, smoke_config* cfg)
    {
        if (need_setup) {
            scene_setup();
        }

        F32 emit_rate;
        if (cfg->distance_emit) {
            emit_rate = cfg->SMOKE_EMIT_RATE * velocity.length();
            if (emit_rate < cfg->SMOKE_EMIT_RATE)
                emit_rate = cfg->SMOKE_EMIT_RATE;
        } else {
            emit_rate = cfg->SMOKE_EMIT_RATE;
        }

        F32 time_passed = emit_remaining / emit_rate;
        emit_remaining += emit_rate * dt;

        dt -= time_passed;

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

                p->a = cfg->SMOKE_ALPHA_DELTA * dt + cfg->START_ALPHA;
                p->c = cfg->SMOKE_COLOR;
                p->size = cfg->SMOKE_SIZE_DELTA * dt + cfg->SMOKE_START_SIZE;
                p->vel = cfg->SMOKE_VELOCITY;
                p->vel.x += cfg->VELOCITY_RANDOM * (xurand() - 0.5f);
                p->vel.y += cfg->VELOCITY_RANDOM * (xurand() - 0.5f);
                p->vel.z += cfg->VELOCITY_RANDOM * (xurand() - 0.5f);
                p->rot = 2.0f * M_PI * xurand() - M_PI;
                p->rot_delta = xurand() * (cfg->SMOKE_ROTATION_DELTA_MAX - cfg->SMOKE_ROTATION_DELTA_MIN) + cfg->SMOKE_ROTATION_DELTA_MIN;
                p->cfg = cfg;

                xVec3AddScaled(p->pos, position, velocity, time_passed);
                xVec3AddScaled(p->pos, p->pos, p->vel, dt);

                time_passed += 1.0f / emit_rate;
                dt -= 1.0f / emit_rate;
                p++;
            }

            emit_remaining -= count;
            emit -= count;
        }
    }
} // namespace z
