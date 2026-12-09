#include "xCommon.h"
#include "zFXFireTrail.h"

#include "xCam.h"
#include "xGlobals.h"
#include "xMath.h"
#include "xParticleBatch.h"
#include "xPtankPool.h"
#include "xRand.h"
#include "xstransvc.h"
#include "xString.h"

fire_trail::config fire_trail::default_config;

void fire_trail::setup()
{
    default_config.emit_rate = 300.0f;
    default_config.glow = 0.2f;
    default_config.max_life = 0.3f;
    default_config.max_size = 0.1f;
    default_config.min_life = 0.3f;
    default_config.min_size = 0.1f;
    default_config.size_delta = 6.0f;
    default_config.slow = 0.0f;
    default_config.velocity = 2.0f;
    default_config.gravity = 0.1f;
    default_config.fade_start = 0.1f;
    default_config.color = g_WHITE;
    default_config.system_emit_time = 0.1f;
    default_config.min_rot = -2.0f;
    default_config.max_rot = 2.0f;
    default_config.start_speed = 0.0f;

    need_setup = true;
}

bool fire_trail::need_setup = true;
S32 fire_trail::system_id;

void fire_trail::scene_setup()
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
    batch_system.rs.src_blend = rwBLENDONE;
    batch_system.rs.dst_blend = rwBLENDONE;
    batch_system.rs.texture = texture;
    batch_system.stride = sizeof(particle);

    system_id = xPARTICLEBATCHADDSYSTEM(batch_system);

    need_setup = false;
}

void fire_trail::add_tweaks(const char* prefix, config* fire)
{
}

void fire_trail::emit(const xVec3& position, const xVec3& normal, F32& emit_remaining, const xVec3& velocity, F32 dt,
                      xVec3*, config* cfg)
{
    if (need_setup) {
        scene_setup();
    }

    F32 time_passed = emit_remaining / cfg->emit_rate;
    emit_remaining = emit_remaining + cfg->emit_rate * dt;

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

            p->life = xurand() * (cfg->max_life - cfg->min_life) + cfg->min_life - dt;
            p->size = xurand() * (cfg->max_size - cfg->min_size) + cfg->min_size;
            p->size += cfg->size_delta * dt / 2.0f;
            p->vel = normal * cfg->start_speed;
            p->rot = M_PI * (xurand() - 0.5f);
            p->rot_delta = xurand() * (cfg->max_rot - cfg->min_rot) + cfg->min_rot;
            p->size_delta = cfg->size_delta;
            p->size_delta += cfg->size_delta2 * dt / 2.0f;
            p->size += p->size_delta * dt / 2.0f;

            xVec3 vel;
            vel.x = cfg->velocity * (xurand() - 0.5f);
            vel.y = cfg->velocity * (xurand() - 0.5f);
            vel.z = cfg->velocity * (xurand() - 0.5f);

            F32 dir_dot = vel.dot(normal);
            if (dir_dot < 0.0f) {
                vel -= normal * dir_dot * 2.0f;
            }

            p->vel += vel;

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

S32 fire_trail::update(U8* mem, S32 count, ptank_pool& pool_, F32 dt, void*)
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

        p->size_delta += p->cfg->size_delta2 * dt;
        p->size += p->size_delta * dt;

        xIF_SPHERE_VISIBLE(p->pos.m_RwV3d, p->size) {
            pool.next();
            if (!pool.valid()) {
                break;
            }

            *pool.pos = p->pos;

            pool.SetRot(p->rot);

            F32 fade;
            if (p->life < p->cfg->fade_start)
                fade = p->life / p->cfg->fade_start;
            else
                fade = 1.0f;

            pool.color->b = p->cfg->color.b * fade;
            pool.color->g = p->cfg->color.g * fade;
            pool.color->r = p->cfg->color.r * fade;
            pool.color->a = 255.0f * p->cfg->glow;

            pool.size->assign(p->size, p->size);
        }

        p++;
    }

    return end - (particle*)mem;
}
