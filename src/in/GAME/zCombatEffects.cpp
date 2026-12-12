#include "xCommon.h"
#include "zCombatEffects.h"

#include "containers.h"
#include "xCam.h"
#include "xDebugTweak.h"
#include "xDecal.h"
#include "xEntMotion.h"
#include "xFX.h"
#include "xGlobals.h"
#include "xHud.h"
#if IN_JUL19
#include "xIm3DHelper.h"
#endif
#include "xMath.h"
#include "xParticleBatch.h"
#include "xPtankPool.h"
#include "xRand.h"
#include "xScrFx.h"
#include "xSpacePartitionTree.h"
#include "xstransvc.h"
#include "xSurface.h"
#include "xutil.h"
#include "zAnimCache.h"
#include "zBase.h"
#if IN_JUL19
#include "zCam.h"
#endif
#include "zCombat.h"
#include "zFXRibbonPool.h"
#include "zGlobals.h"
#include "zMain.h"
#include "zNPCCommon.h"
#include "zNPCTypes.h"
#include "zPlayer.h"
#include "zSurface.h"
#include "zSurfAsset.h"

#include <stdio.h>
#include <string.h>

// GUESSED NAMES
#define MAX_DECAL_EMITTERS 1
#define MAX_PAR_EMITTERS 3
#define MAX_SLAM_LAND_RIBBONS 3

namespace {

struct decal_data
{
    F32 size;
    U8 emitter;
    U8 first;
    U8 last;
    U8 pad;
};

struct proj_decal_data
{
    U8 type;
    U8 pad1;
    U8 pad2;
    U8 pad3;
};

struct par_data
{
    U8 emitter;
    U8 pad1;
    U8 pad2;
    U8 pad3;
};

struct hit_effect_data
{
    decal_data decal_splash;
    proj_decal_data decal_mark;
    par_data par_splash;
};

hit_effect_data hit_effects[3][zAHE_COUNT] = {
    {
        { { 0.0f, 1, 0, 0 }, { 3 }, { 3 } },
        { { 0.3f, 0, 0, 255 }, { 0 }, { 0 } },
        { { 0.5f, 0, 0, 255 }, { 1 }, { 0 } },
        { { 0.65f, 0, 0, 255 }, { 2 }, { 0 } },
        { { 0.5f, 0, 0, 255 }, { 0 }, { 0 } },
        { { 1.0f, 0, 0, 255 }, { 1 }, { 0 } },
        { { 2.0f, 0, 0, 255 }, { 2 }, { 0 } },
        { { 0.5f, 0, 0, 255 }, { 0 }, { 3 } },
        { { 1.0f, 0, 0, 255 }, { 1 }, { 3 } },
        { { 2.0f, 0, 0, 255 }, { 2 }, { 3 } },
    },
    {
        { { 0.0f, 1, 0, 0 }, { 3 }, { 3 } },
        { { 0.3f, 0, 0, 255 }, { 0 }, { 1 } },
        { { 0.5f, 0, 0, 255 }, { 1 }, { 1 } },
        { { 0.65f, 0, 0, 255 }, { 2 }, { 1 } },
        { { 0.5f, 0, 0, 255 }, { 0 }, { 1 } },
        { { 1.0f, 0, 0, 255 }, { 1 }, { 1 } },
        { { 2.0f, 0, 0, 255 }, { 2 }, { 1 } },
        { { 0.5f, 0, 0, 255 }, { 0 }, { 3 } },
        { { 1.0f, 0, 0, 255 }, { 1 }, { 3 } },
        { { 2.0f, 0, 0, 255 }, { 2 }, { 3 } },
    },
    {
        { { 0.0f, 1, 0, 0 }, { 3 }, { 3 } },
        { { 0.3f, 0, 0, 255 }, { 0 }, { 2 } },
        { { 0.5f, 0, 0, 255 }, { 1 }, { 2 } },
        { { 0.65f, 0, 0, 255 }, { 2 }, { 2 } },
        { { 0.5f, 0, 0, 255 }, { 0 }, { 2 } },
        { { 1.0f, 0, 0, 255 }, { 1 }, { 2 } },
        { { 2.0f, 0, 0, 255 }, { 2 }, { 2 } },
        { { 0.5f, 0, 0, 255 }, { 0 }, { 3 } },
        { { 1.0f, 0, 0, 255 }, { 1 }, { 3 } },
        { { 2.0f, 0, 0, 255 }, { 2 }, { 3 } },
    },
};

const xDecalEmitter::curve_node splash_curve[3] = {
    { 0.0f, { 255, 255, 255, 128 }, 0.1f },
    { 0.5f, { 255, 255, 255, 128 }, 5.0f },
    { 1.0f, { 255, 255, 255, 0 }, 10.0f },
};

xDecalEmitter::config decal_config[MAX_DECAL_EMITTERS] = {
    {
        xDecalEmitter::FLAG_NOZTEST | xDecalEmitter::FLAG_ORIENT_CAMERA,
        0.15f,
        rwBLENDSRCALPHA,
        rwBLENDONE,
        { { { 0.0f, 0.0f }, { 1.0f, 1.0f } }, 1, 1, xDecalEmitter::TM_RANDOM },
    },
};

struct decal_emitter_data
{
    const char* debug_name;
    S32 max_size;
    const char* texture;
    const xDecalEmitter::curve_node* curve;
    size_t curve_size;
    xDecalEmitter emitter;
};

decal_emitter_data decal_emitters[MAX_DECAL_EMITTERS] = {
    { "Attack Splash", 32, "Hit_Flash", splash_curve, ARRAY_LENGTH(splash_curve) },
};

#if IN_JUL19
class ParticleSystem
{
    S32 system_id;

protected:
    xVec3 loc;
    xVec3 dir;

public:
    F32 time;

    virtual void setup() = 0;
    virtual void reset(const xVec3& loc, const xVec3& dir) { this->loc = loc; this->dir = dir; }
    virtual void emit(F32 dt) = 0;
    virtual void add_tweaks(const char* prefix) = 0;
    virtual const char* tweak_name() = 0;
};

xTWEAKABLE F32 spark_min_life = 0.1f;
xTWEAKABLE F32 spark_max_life = 0.5f;
xTWEAKABLE F32 spark_min_size = 0.02f;
xTWEAKABLE F32 spark_max_size = 0.05f;
xTWEAKABLE F32 spark_velocity = 10.0f;
xTWEAKABLE F32 spark_emit_rate = 200.0f;
xTWEAKABLE F32 spark_gravity = 0.1f;
xTWEAKABLE F32 spark_slow = 20.0f;
xTWEAKABLE F32 spark_fade_start = 0.1f;
xTWEAKABLE U8 spark_r = 0xFF;
xTWEAKABLE U8 spark_g = 0xFF;
xTWEAKABLE U8 spark_b = 0xFF;
xTWEAKABLE F32 spark_system_emit_time = 0.1f;
xTWEAKABLE F32 spark_glow = 1.0f;

class SparkParticleSystem : public ParticleSystem
{
    struct SparkParticle
    {
        xVec3 pos;
        F32 size;
        xVec3 vel;
        F32 life;
    };

    S32 system_id;
    F32 emit_remaining;
    RwTexture* texture;
    xParticleBatchSystem batch_system;

    virtual const char* tweak_name() { return "metal"; }

    virtual void setup()
    {
        texture = (RwTexture*)xSTFindAsset(xStrHash("spark_single"));

        if (!texture) {
            return;
        }

        batch_system.context = this;
        batch_system.update = update;
        batch_system.order_group = 'HOBO';
        batch_system.order_index = 8;
        batch_system.pool_type = PGT_POS_COLOR_SIZE;
        batch_system.rs.flags = ptank_pool::FLAG_BRIGHT;
        batch_system.rs.src_blend = rwBLENDSRCALPHA;
        batch_system.rs.dst_blend = rwBLENDONE;
        batch_system.rs.texture = texture;
        batch_system.stride = sizeof(SparkParticle);
        system_id = xPARTICLEBATCHADDSYSTEM(batch_system);
    }

    virtual void reset(const xVec3& loc, const xVec3& dir)
    {
        ParticleSystem::reset(loc, dir);
        emit_remaining = 0.0f;
        time = spark_system_emit_time;
    }

    virtual void add_tweaks(const char* prefix)
    {
    }

    virtual void emit(F32 dt)
    {
        if (!texture) {
            return;
        }

        F32 time_passed = (1.0f - emit_remaining) / spark_emit_rate;
        emit_remaining = emit_remaining + spark_emit_rate * dt;

        S32 emit = emit_remaining;

        while (emit > 0) {
            SparkParticle* p;
            S32 count = xParticleBatchEmit(system_id, emit, (U8**)&p);

            if (count == 0) {
                emit_remaining = 0.0f;
                break;
            }

            SparkParticle* end = p + count;

            while (p != end) {
                if (p == end) {
                    break;
                }

                p->life = (spark_max_life - spark_min_life) * xurand() + spark_min_life - time_passed;
                p->size = (spark_max_size - spark_min_size) * xurand() + spark_min_size;
                p->vel.x = spark_velocity * (xurand() - 0.5f);
                p->vel.y = spark_velocity * (xurand() - 0.5f);
                p->vel.z = spark_velocity * (xurand() - 0.5f);

                F32 dir_dot = p->vel.dot(dir);
                if (dir_dot < 0.0f) {
                    p->vel -= dir * dir_dot * 2.0f;
                }

                F32 vel_length = p->vel.length();
                p->vel = p->vel * (MAX(vel_length - spark_slow * dt, 0.0f) / vel_length);

                p->pos = loc;

                xVec3AddScaled(p->pos, p->pos, p->vel, time_passed);

                time_passed += 1.0f / spark_emit_rate;
                p++;
            }

            emit_remaining -= count;
            emit -= count;
        }
    }

    static S32 update(U8* mem, S32 count, ptank_pool& pool_, F32 dt, void*)
    {
        ptank_pool__pos_color_size& pool = (ptank_pool__pos_color_size&)pool_;

        SparkParticle* p = (SparkParticle*)mem;

        SparkParticle* end = p + count;

        while (p != end) {
            p->vel.y -= spark_gravity * p->life;

            F32 vel_length = p->vel.length();
            p->vel = p->vel * (MAX(vel_length - spark_slow * dt, 0.0f) / vel_length);

            p->pos += p->vel * dt;

            p->life -= dt;

            if (p->life < 0.0f) {
                // BUG: copies the next-to-last particle, not the last
                *p = (--end)[-1];
                continue;
            }

            xIF_SPHERE_VISIBLE(p->pos.m_RwV3d, p->size) {
                pool.next();
                if (!pool.valid()) {
                    break;
                }

                *pool.pos = p->pos;

                pool.color->b = spark_b;
                pool.color->g = spark_g;
                pool.color->r = spark_r;

                F32 alpha = MIN(spark_glow * ((p->life - spark_fade_start) / spark_fade_start), 1.0f);
                pool.color->a = 255.0f * alpha;

                pool.size->assign(p->size, p->size);
            }

            p++;
        }

        return end - (SparkParticle*)mem;
    }
};
#endif

xTWEAKABLE F32 rock_alpha = 1.0f;
xTWEAKABLE F32 rock_size = 0.18f;
xTWEAKABLE F32 rock_velocity = 2.0f;
xTWEAKABLE F32 rock_random_velocity = 4.0f;
xTWEAKABLE F32 rock_lifetime = 1.6f;
xTWEAKABLE F32 rock_emit_rate = 100.0f;
xTWEAKABLE F32 rock_min_y_vel = 1.5f;
xTWEAKABLE F32 rock_gravity = 20.0f;
xTWEAKABLE F32 rock_color = 1.0f;
xTWEAKABLE F32 rock_bounce_factor = 0.5f;
xTWEAKABLE F32 rock_system_emit_time = 0.1f;

#if IN_JUL19
class RockParticleSystem : public ParticleSystem
#else
class RockParticleSystem : public zCombatEffects::ParticleSystem
#endif
{
    struct RockParticle
    {
        xVec3 pos;
        F32 size;
        xVec3 vel;
        F32 rot;
        F32 a;
        F32 c;
        F32 life;
        F32 pad;
    };

    S32 system_id;
    F32 emit_remaining;
    F32 bounce_y;
    RwTexture* texture;
    xParticleBatchSystem batch_system;

    virtual const char* tweak_name() { return "rocks"; }

    virtual void setup()
    {
        texture = (RwTexture*)xSTFindAsset(xStrHash("combat_hit_rocks"));

        if (!texture) {
            return;
        }

        batch_system.context = this;
        batch_system.update = update;
        batch_system.order_group = 'HOBO';
        batch_system.order_index = 10;
        batch_system.pool_type = PGT_POS_COLOR_SIZE_ROT;
        batch_system.rs.src_blend = rwBLENDSRCALPHA;
        batch_system.rs.dst_blend = rwBLENDINVSRCALPHA;
        batch_system.rs.flags = 0;
        batch_system.rs.texture = texture;
        batch_system.stride = sizeof(RockParticle);
        system_id = xPARTICLEBATCHADDSYSTEM(batch_system);
    }

    virtual void reset(const xVec3& loc, const xVec3& dir)
    {
        if (!texture) {
            return;
        }

        ParticleSystem::reset(loc, dir);
        emit_remaining = 0.0f;
        time = rock_system_emit_time;

        if (ZPLAYER->IsFloorColliding())
            bounce_y = ZPLAYER->GetFloorPosition()->y;
        else
            bounce_y = -HUGE;
    }

    virtual void add_tweaks(const char* prefix)
    {
    }

    virtual void emit(F32 dt)
    {
        if (!texture) {
            return;
        }

        F32 time_passed = (1.0f - emit_remaining) / rock_emit_rate;
        emit_remaining = emit_remaining + rock_emit_rate * dt;

        S32 emit = emit_remaining;

        while (emit > 0) {
            RockParticle* p;
            S32 count = xParticleBatchEmit(system_id, emit, (U8**)&p);

            if (count == 0) {
                emit_remaining = 0.0f;
                break;
            }

            RockParticle* end = p + count;

            while (p != end) {
                if (p == end) {
                    break;
                }

                p->a = rock_alpha;
                p->c = rock_color;
                p->size = rock_size * xurand();
                p->vel.x = rock_random_velocity * (xurand() - 0.5f);
                p->vel.y = rock_random_velocity * (xurand() - 0.5f);
                p->vel.z = rock_random_velocity * (xurand() - 0.5f);
                p->vel += dir * rock_velocity;

                p->vel.y = MAX(rock_min_y_vel, p->vel.y);

                p->rot = M_PI * xurand();
                p->life = rock_lifetime - time_passed;

                p->pos = loc;
                xVec3AddScaled(p->pos, p->pos, p->vel, time_passed);
                p->pos.y -= 0.5f * rock_gravity * time_passed * time_passed;

                time_passed += 1.0f / rock_emit_rate;
                p++;
            }

            emit_remaining -= count;
            emit -= count;
        }
    }

    static S32 update(U8* mem, S32 count, ptank_pool& pool_, F32 dt, void* context)
    {
        RockParticleSystem* system = (RockParticleSystem*)context;
        ptank_pool__pos_color_size_rot& pool = (ptank_pool__pos_color_size_rot&)pool_;

        RockParticle* p = (RockParticle*)mem;

        RockParticle* end = p + count;

        while (p != end) {
            F32 bounce_y = system->bounce_y + p->size / 2.0f;
            p->vel.y -= rock_gravity * dt;

            p->pos += p->vel * dt;

            if (p->pos.y < bounce_y) {
                p->pos.y = bounce_y + (bounce_y - p->pos.y);
                p->vel.y = -p->vel.y;
                p->vel *= rock_bounce_factor;
            }

            p->life -= dt;

            if (p->life < 0.0f) {
                // BUG: copies the next-to-last particle, not the last
                *p = (--end)[-1];
                continue;
            }

            xIF_SPHERE_VISIBLE(p->pos.m_RwV3d, p->size) {
                pool.next();
                if (!pool.valid()) {
                    break;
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

        return end - (RockParticle*)mem;
    }
};

#if !IN_JUL19
} // namespace

void zCombatEffects::SparkParticleSystem::setup()
{
    texture = (RwTexture*)xSTFindAsset(xStrHash("spark_single"));

    if (!texture) {
        return;
    }

    batch_system.context = this;
    batch_system.update = update;
    batch_system.order_group = 'HOBO';
    batch_system.order_index = 8;
    batch_system.pool_type = PGT_POS_COLOR_SIZE;
    batch_system.rs.flags = ptank_pool::FLAG_BRIGHT;
    batch_system.rs.src_blend = rwBLENDSRCALPHA;
    batch_system.rs.dst_blend = rwBLENDONE;
    batch_system.rs.texture = texture;
    batch_system.stride = sizeof(SparkParticle);
    system_id = xPARTICLEBATCHADDSYSTEM(batch_system);
    cfg.set_defaults();
}

void zCombatEffects::SparkParticleSystem::reset(const xVec3& loc, const xVec3& dir)
{
    ParticleSystem::reset(loc, dir);
    emit_remaining = 0.0f;
    time = cfg.spark_system_emit_time;
}

void zCombatEffects::SparkParticleSystem::add_tweaks(const char* prefix)
{
}

void zCombatEffects::SparkParticleSystem::emit(F32 dt)
{
    if (!texture) {
        return;
    }

    F32 time_passed = (1.0f - emit_remaining) / cfg.spark_emit_rate;
    emit_remaining = emit_remaining + cfg.spark_emit_rate * dt;

    S32 emit = emit_remaining;

    while (emit > 0) {
        SparkParticle* p;
        S32 count = xParticleBatchEmit(system_id, emit, (U8**)&p);

        if (count == 0) {
            emit_remaining = 0.0f;
            break;
        }

        SparkParticle* end = p + count;

        while (p != end) {
            if (p == end) {
                break;
            }

            p->cfg = &cfg;
            p->life = (cfg.spark_max_life - cfg.spark_min_life) * xurand() + cfg.spark_min_life - time_passed;
            p->size = (cfg.spark_max_size - cfg.spark_min_size) * xurand() + cfg.spark_min_size;
            p->vel.x = cfg.spark_velocity * (xurand() - 0.5f);
            p->vel.y = cfg.spark_velocity * (xurand() - 0.5f);
            p->vel.z = cfg.spark_velocity * (xurand() - 0.5f);

            F32 dir_dot = p->vel.dot(dir);
            if (dir_dot < 0.0f) {
                p->vel -= dir * dir_dot * 2.0f;
            }

            F32 vel_length = p->vel.length();
            p->vel = p->vel * (MAX(vel_length - cfg.spark_slow * dt, 0.0f) / vel_length);

            p->pos = loc;

            xVec3AddScaled(p->pos, p->pos, p->vel, time_passed);

            time_passed += 1.0f / cfg.spark_emit_rate;
            p++;
        }

        emit_remaining -= count;
        emit -= count;
    }
}

S32 zCombatEffects::SparkParticleSystem::update(U8* mem, S32 count, ptank_pool& pool_, F32 dt, void*)
{
    ptank_pool__pos_color_size& pool = (ptank_pool__pos_color_size&)pool_;

    SparkParticle* p = (SparkParticle*)mem;

    SparkParticle* end = p + count;

    while (p != end) {
        p->vel.y -= p->cfg->spark_gravity * p->life;

        F32 vel_length = p->vel.length();
        p->vel = p->vel * (MAX(vel_length - p->cfg->spark_slow * dt, 0.0f) / vel_length);

        p->pos += p->vel * dt;

        p->life -= dt;

        if (p->life < 0.0f) {
            // BUG: copies the next-to-last particle, not the last
            *p = (--end)[-1];
            continue;
        }

        xIF_SPHERE_VISIBLE(p->pos.m_RwV3d, p->size) {
            pool.next();
            if (!pool.valid()) {
                break;
            }

            *pool.pos = p->pos;

            pool.color->b = p->cfg->spark_b;
            pool.color->g = p->cfg->spark_g;
            pool.color->r = p->cfg->spark_r;

            F32 alpha = MIN(p->cfg->spark_glow * ((p->life - p->cfg->spark_fade_start) / p->cfg->spark_fade_start), 1.0f);
            pool.color->a = 255.0f * alpha;

            pool.size->assign(p->size, p->size);
        }

        p++;
    }

    return end - (SparkParticle*)mem;
}

namespace {
#endif

xTWEAKABLE F32 bits_min_life = 0.7f;
xTWEAKABLE F32 bits_max_life = 1.0f;
xTWEAKABLE F32 bits_min_size = 0.05f;
xTWEAKABLE F32 bits_max_size = 0.1f;
xTWEAKABLE F32 bits_rot_max = 50.0f;
xTWEAKABLE F32 bits_rot_min = -50.0f;
xTWEAKABLE F32 bits_velocity = 7.0f;
xTWEAKABLE F32 bits_emit_rate = 50.0f;
xTWEAKABLE F32 bits_gravity = 30.0f;
xTWEAKABLE U8 bits_r = 0x9B;
xTWEAKABLE U8 bits_g = 0x9B;
xTWEAKABLE U8 bits_b = 0x9B;
xTWEAKABLE F32 bits_system_emit_time = 0.1f;
xTWEAKABLE F32 bits_bounce_factor = 0.0f;

#if IN_JUL19
class BitsParticleSystem : public ParticleSystem
#else
class BitsParticleSystem : public zCombatEffects::ParticleSystem
#endif
{
    struct BitParticle
    {
        xVec3 pos;
        F32 size;
        xVec3 vel;
        F32 life;
        F32 rot;
        F32 rot_change;
        F32 u;
        F32 v;
    };

    S32 system_id;
    F32 emit_remaining;
    F32 bounce_y;
    RwTexture* texture;
    xParticleBatchSystem batch_system;

    virtual const char* tweak_name() { return "bits"; }

    virtual void setup()
    {
        texture = (RwTexture*)xSTFindAsset(xStrHash("combat_hit_bits"));

        if (!texture) {
            return;
        }

        batch_system.context = this;
        batch_system.update = update;
        batch_system.order_group = 'HOBO';
        batch_system.order_index = 9;
        batch_system.pool_type = PGT_POS_COLOR_SIZE_ROT_UV2;
        batch_system.rs.flags = 0;
        batch_system.rs.src_blend = rwBLENDSRCALPHA;
        batch_system.rs.dst_blend = rwBLENDONE;
        batch_system.rs.texture = texture;
        batch_system.stride = sizeof(BitParticle);
        system_id = xPARTICLEBATCHADDSYSTEM(batch_system);
    }

    virtual void reset(const xVec3& loc, const xVec3& dir)
    {
        if (!texture) {
            return;
        }

        ParticleSystem::reset(loc, dir);
        emit_remaining = 0.0f;
        time = bits_system_emit_time;

        if (ZPLAYER->IsFloorColliding())
            bounce_y = ZPLAYER->GetFloorPosition()->y;
        else
            bounce_y = -HUGE;
    }

    virtual void add_tweaks(const char* prefix)
    {
    }

    virtual void emit(F32 dt)
    {
        if (!texture) {
            return;
        }

        F32 time_passed = (1.0f - emit_remaining) / bits_emit_rate;
        emit_remaining = emit_remaining + bits_emit_rate * dt;

        S32 emit = emit_remaining;

        while (emit > 0) {
            BitParticle* p;
            S32 count = xParticleBatchEmit(system_id, emit, (U8**)&p);

            if (count == 0) {
                emit_remaining = 0.0f;
                break;
            }

            BitParticle* end = p + count;

            while (p != end) {
                if (p == end) {
                    break;
                }

                p->rot_change = (bits_rot_max - bits_rot_min) * xurand() + bits_rot_min;
                p->rot = 2.0f * M_PI * xurand() - M_PI;

                p->life = (bits_max_life - bits_min_life) * xurand() + bits_min_life - time_passed;

                p->u = xurand() > 0.5f ? 0.5f : 0.0f;
                p->v = xurand() > 0.5f ? 0.5f : 0.0f;

                p->size = (bits_max_size - bits_min_size) * xurand() + bits_min_size;

                p->vel.x = bits_velocity * (xurand() - 0.5f);
                p->vel.y = bits_velocity * (xurand() - 0.5f);
                p->vel.z = bits_velocity * (xurand() - 0.5f);

                F32 dir_dot = p->vel.dot(dir);
                if (dir_dot < 0.0f) {
                    p->vel -= dir * dir_dot * 2.0f;
                }

                p->pos = loc;

                xVec3AddScaled(p->pos, p->pos, p->vel, time_passed);
                p->pos.y -= 0.5f * bits_gravity * time_passed * time_passed;
                p->vel.y -= bits_gravity * time_passed;

                time_passed += 1.0f / bits_emit_rate;
                p++;
            }

            emit_remaining -= count;
            emit -= count;
        }
    }

    static S32 update(U8* mem, S32 count, ptank_pool& pool_, F32 dt, void* context)
    {
        BitsParticleSystem* system = (BitsParticleSystem*)context;
        ptank_pool__pos_color_size_rot_uv2& pool = (ptank_pool__pos_color_size_rot_uv2&)pool_;

        BitParticle* p = (BitParticle*)mem;

        BitParticle* end = p + count;

        while (p != end) {
            p->vel.y -= bits_gravity * dt;
            p->rot += p->rot_change * dt;
            p->rot = xrmod(M_PI + p->rot) - M_PI;

            F32 bounce_y = system->bounce_y + p->size / 2.0f;

            p->pos += p->vel * dt;

            if (p->pos.y < bounce_y) {
                p->pos.y = bounce_y + (bounce_y - p->pos.y);
                p->vel.y = -p->vel.y;
                p->rot_change *= bits_bounce_factor;
                p->vel *= bits_bounce_factor;
            }

            p->life -= dt;

            if (p->life < 0.0f) {
                // BUG: copies the next-to-last particle, not the last
                *p = (--end)[-1];
                continue;
            }

            xIF_SPHERE_VISIBLE(p->pos.m_RwV3d, p->size) {
                pool.next();
                if (!pool.valid()) {
                    break;
                }

                *pool.pos = p->pos;

                pool.color->b = bits_b;
                pool.color->g = bits_g;
                pool.color->r = bits_r;
                pool.color->a = 255;

                *pool.rot = p->rot;

                pool.uv[0].assign(p->u, p->v);
                pool.uv[1].assign(0.5f + p->u, 0.5f + p->v);

                pool.size->assign(p->size, p->size);
            }

            p++;
        }

        return end - (BitParticle*)mem;
    }
};

#if IN_JUL19
ParticleSystem* par_emitters[MAX_PAR_EMITTERS];
#else
zCombatEffects::ParticleSystem* par_emitters[MAX_PAR_EMITTERS];
#endif
xResponseCurve proj_curve;

void add_effect_tweaks()
{
}

void init_decal_emitters()
{
    for (S32 i = 0; i < MAX_DECAL_EMITTERS; i++) {
        decal_emitter_data& ded = decal_emitters[i];
        ded.emitter.init(ded.max_size, ded.debug_name);
        ded.emitter.cfg = decal_config[i];
        ded.emitter.set_texture(ded.texture);
        ded.emitter.set_curve(ded.curve, ded.curve_size);
        ded.emitter.refresh_config();
    }

    static const xDecal::curve_node proj_decal_curve[3] = {
        { 0.0f, { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f } },
        { 0.9f, { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f } },
        { 1.0f, { 1.0f, 1.0f, 1.0f, 0.0f, 1.0f, 1.0f } },
    };

    proj_curve.reset(6, proj_decal_curve, ARRAY_LENGTH(proj_decal_curve));
}

void emit_decal(const decal_data& decal, const xVec3& loc, const xVec3& dir)
{
    if (decal.emitter >= MAX_DECAL_EMITTERS) return;
    xDecalEmitter& emitter = decal_emitters[decal.emitter].emitter;

    S32 first = range_limit<S32>(decal.first, 0, emitter.texture_units());
    S32 last = range_limit<S32>(decal.last, 0, emitter.texture_units());
    if (first >= last) return;
    S32 which = first + (xrand_RandomInt32() >> 13) % (last - first);

    xMat4x3 mat;
    xMat3x3LookVec2(&mat, &dir);
    mat.pos = loc + dir * 0.05f;

    xVec3 decalsize;
    decalsize.assign(decal.size);
    emitter.emit(mat, decalsize, which);
}

void emit_surface_decal(const xVec3& loc, const xVec3& dir, const zHitDecalData& data)
{
    xMat4x3 mat;
    xMat3x3LookVec2(&mat, &dir);

    mat.pos = loc + dir * 1.0f;

    xDecal::emit_context ec;
    memset(&ec, 0, sizeof(ec));

    ec.blend_mode = xDecal::BLEND_MODE_ADDITIVE;
    ec.curve = &proj_curve;
    ec.life = 60.0f;
    ec.max_dist = 2.0f;
    ec.size.x = data.x_size;
    ec.size.y = data.y_size;
    ec.texture = (RwTexture*)xSTFindAsset(data.texture);
    ec.uv[0].x = 0.0f;
    ec.uv[0].y = 0.0f;
    ec.uv[1].x = 1.0f;
    ec.uv[1].y = 1.0f;

    xDecal::emit_env(ec, mat);
}

void init_par_emitters()
{
#if IN_JUL19
    static SparkParticleSystem sparkSystem;
#else
    static zCombatEffects::SparkParticleSystem sparkSystem;
#endif
    static RockParticleSystem rockSystem;
    static BitsParticleSystem bitsSystem;

    par_emitters[0] = &bitsSystem;
    par_emitters[1] = &sparkSystem;
    par_emitters[2] = &rockSystem;

    for (S32 i = 0; i < MAX_PAR_EMITTERS; i++) {
#if IN_JUL19
        ParticleSystem& ed = *par_emitters[i];
#else
        zCombatEffects::ParticleSystem& ed = *par_emitters[i];
#endif
        ed.setup();
    }
}

} // namespace

void zCombatEffects::init_emitters()
{
    init_decal_emitters();
    init_par_emitters();

    add_effect_tweaks();
}

void zCombatEffects::hit_effect(const zAttackTableState* runningAttack, xSurface* surface, const xVec3* hit_loc,
#if IN_JUL19
                                const xVec3* hit_norm, const xVec3*, const xEnt* target)
#else
                                const xVec3* hit_norm, const xVec3*, const xEnt* target, bool connect)
#endif
{
    if (runningAttack->hitEffect != zAHE_NONE && runningAttack->hitEffect < zAHE_COUNT) {
        bool no_hit_effect = false;
        const zSurfaceProps* sp = surface == NULL ? NULL : (const zSurfaceProps*)surface->moprops;
        U32 hitSurfaceType = 0;
        if (sp && sp->asset) {
            U32 surfaceType = sp->asset->surf_type;
            if (surfaceType == 9 || surfaceType == 10) {
                hitSurfaceType = 1;
            } else if (surfaceType == 13 || surfaceType == 12 || surfaceType == 11) {
                hitSurfaceType = 2;
            }
        } else if (target && target->baseType == eBaseTypeNPC) {
            const zNPC::common* npc = (const zNPC::common*)target;
            switch (npc->get_type()) {
            case NPC_TYPE_MELEE_BOT:
            case NPC_TYPE_MINE:
            case NPC_TYPE_ORACLE:
            case NPC_TYPE_TURRET:
            case NPC_TYPE_SPIN_TURRET:
            case NPC_TYPE_SECURITY_BIRD:
            case NPC_TYPE_CAR:
            case NPC_TYPE_TANK:
            case NPC_TYPE_FLY_SHOOTER:
            case NPC_TYPE_VELOCIPOD:
            case NPC_TYPE_VELOCIPOD_DASH:
            case NPC_TYPE_MISSILE:
            case NPC_TYPE_HELIBOT:
            case NPC_TYPE_BOT_LOB_WATER:
            case NPC_TYPE_BOT_LEAP:
                hitSurfaceType = 1;
                break;
            case NPC_TYPE_MELEE:
            case NPC_TYPE_SHOOTER:
            case NPC_TYPE_VIOLET_GUN:
            case NPC_TYPE_FIRE_STREAMER:
            case NPC_TYPE_WATER_STREAMER:
            case NPC_TYPE_FRIENDLY:
            case NPC_TYPE_MELEE_SHIELDED:
            case NPC_TYPE_LOBBER:
            case NPC_TYPE_FLY_ROCKET:
            case NPC_TYPE_FLY_LOBBER:
                no_hit_effect = true;
                break;
            }
        }

        hit_effect_data& hit_effect = hit_effects[hitSurfaceType][runningAttack->hitEffect];

        if (sp && sp->asset) {
            const zHitDecalData& decalData = sp->asset->hit_decal_data[hit_effect.decal_mark.type];
            if (decalData.texture) {
                emit_surface_decal(*hit_loc, *hit_norm, decalData);
            }
        }

#if IN_JUL19
        emit_decal(hit_effect.decal_splash, *hit_loc, *hit_norm);
#else
        if (connect) {
            emit_decal(hit_effect.decal_splash, *hit_loc, *hit_norm);
        }
#endif
        if (!no_hit_effect && hit_effect.par_splash.emitter < MAX_PAR_EMITTERS)
            par_emitters[hit_effect.par_splash.emitter]->reset(*hit_loc, *hit_norm);
    }
    if (runningAttack->flashAlpha && !xfeq0(runningAttack->flashTime)) {
        xColor start = { 255, 255, 255, runningAttack->flashAlpha };
        xColor end = { 255, 255, 255, 0 };
        xScrFxFade(&start, &end, runningAttack->flashTime, 0);
    }
    if (runningAttack->flashAlpha && !xfeq0(runningAttack->flashTime)) {
        xColor start = { 255, 255, 255, runningAttack->flashAlpha };
        xColor end = { 255, 255, 255, 0 };
        xScrFxFade(&start, &end, runningAttack->flashTime, 0);
    }
}

void zCombatEffects::update_hit_effects(F32 dt)
{
    for (S32 i = 0; i < MAX_PAR_EMITTERS; i++) {
        if (par_emitters[i]->time > 0.0f) {
            par_emitters[i]->emit(dt);
            par_emitters[i]->time -= dt;
        }
    }
}

namespace {

struct spiral_config
{
    U32 flags;
    F32 life_time;
    F32 duration;
    xVec3 offset;
    F32 freq;
    F32 radius_inner;
    F32 radius_outer;
    F32 orient;
    F32 ang_offset;
    F32 fade;
    F32 taper;
    F32 rate;
};

struct spiral_data
{
    U32 ribbon_flags;
    F32 emit_frac;
    F32 time;
};

// UNUSED: needed to match (speculative code)
void init_spiral_ribbons()
{
    xTWEAK_REMOVE("Combat|Effects|Spiral Ribbon");
}

void start_spiral_ribbon(xFXRibbon&, spiral_config&, spiral_data& data)
{
    data.ribbon_flags = 1;
    data.emit_frac = 0.0f;
    data.time = 0.0f;
}

void spiral_ribbon_emit(xFXRibbon& ribbon, spiral_config& cfg, spiral_data& data, const xVec3& center, F32 frac)
{
    F32 ang = 2.0f * M_PI * (frac * cfg.freq) + cfg.ang_offset;
    F32 rfrac = (cfg.flags & 0x1) ? isin(M_PI * frac) : frac;
    F32 radius = cfg.radius_inner + rfrac * (cfg.radius_outer - cfg.radius_inner);
    xVec3 tan = { isin(ang), 0.0f, icos(ang) };
    xVec3 loc = center + tan * radius;

    F32 alpha = 1.0f - cfg.fade * frac;
    F32 scale = 1.0f - cfg.taper * frac;
    F32 so = isin(cfg.orient), co = icos(cfg.orient);
    xVec3 otan = { tan.x * co, so, tan.z * co };
    ribbon.insert(loc, otan, scale, alpha, data.ribbon_flags);

    data.ribbon_flags = 0;
}

void update_spiral_ribbon(xFXRibbon& ribbon, spiral_config& cfg, spiral_data& data, const xVec3& center, F32 dt)
{
    if (!(cfg.flags & 0x2) && data.time + dt > cfg.duration) {
        return;
    }

    const F32 oldtime = data.time; data.time += dt;

    data.emit_frac += cfg.rate * dt;
    S32 emit = data.emit_frac;
    if (emit <= 0) return;
    data.emit_frac -= emit;
    xVec3 loc = center + cfg.offset;
    F32 iduration = 1.0f / cfg.duration;
    F32 frac = oldtime * iduration;
    F32 newfrac = data.time * iduration;
    F32 inc = (newfrac - frac) / emit;
    for (S32 i = 0; i < emit; i++, frac += inc)
        spiral_ribbon_emit(ribbon, cfg, data, loc, frac);
}

xFXRibbon slam_drop_ribbon;
spiral_config slam_drop_cfg = { 3, 1.0f, 4.0f, { 0.0f, 1.0f, 0.0f }, 10.0f, 0.2f, 1.0f, DEG2RAD(70.0f), 0.0f, 0.0f, 0.0f, 60.0f };
spiral_data slam_drop_data;

} // namespace

void zCombatEffects::init_slam_drop_ribbon()
{
}

void zCombatEffects::start_slam_drop_ribbon() { start_spiral_ribbon(slam_drop_ribbon, slam_drop_cfg, slam_drop_data); }

void zCombatEffects::update_slam_drop_ribbon(const xVec3& center, F32 dt) { update_spiral_ribbon(slam_drop_ribbon, slam_drop_cfg, slam_drop_data, center, dt); }

namespace {

xFXRibbon slam_land_ribbon[MAX_SLAM_LAND_RIBBONS];
spiral_config slam_land_cfg[MAX_SLAM_LAND_RIBBONS] = {
    { 0, 0.3f, 0.3f, { 0.0f, 0.5f, 0.0f }, 3.0f, 0.0f, 5.0f, DEG2RAD(70.0f), 0.0f, 1.0f, 0.75f, 180.0f },
    { 0, 0.3f, 0.4f, { 0.0f, 0.5f, 0.0f }, 3.1f, 0.0f, 5.0f, DEG2RAD(70.0f), DEG2RAD(120.0f), 1.0f, 0.75f, 180.0f },
    { 0, 0.3f, 0.4f, { 0.0f, 0.5f, 0.0f }, 2.8f, 0.0f, 5.0f, DEG2RAD(70.0f), DEG2RAD(240.0f), 1.0f, 0.75f, 180.0f },
};
spiral_data slam_land_data[MAX_SLAM_LAND_RIBBONS];

} // namespace

void zCombatEffects::init_slam_land_ribbon()
{
    char name[64];
    for (S32 i = 0; i < MAX_SLAM_LAND_RIBBONS; i++) {
        sprintf(name, "Body Slam Land %d", i);
    }
}

void zCombatEffects::start_slam_land_ribbon()
{
    for (S32 i = 0; i < MAX_SLAM_LAND_RIBBONS; i++)
        start_spiral_ribbon(slam_land_ribbon[i], slam_land_cfg[i], slam_land_data[i]);
}

void zCombatEffects::update_slam_land_ribbon(const xVec3& center, F32 dt)
{
    for (S32 i = 0; i < MAX_SLAM_LAND_RIBBONS; i++)
        update_spiral_ribbon(slam_land_ribbon[i], slam_land_cfg[i], slam_land_data[i], center, dt);
}

namespace {

xFXRibbon::curve_node punch_streak_ribbon_curve[3] = {
    { 0.0f, { 255, 255, 255, 32 }, 1.0f },
    { 0.6f, { 255, 255, 255, 60 }, 0.4f },
    { 1.0f, { 255, 255, 255, 0 }, 0.0f },
};

#if IN_JUL19
RwRaster* streak_head_raster;
#endif

inline void default_ribbon(xFXRibbon* effect)
{
#if IN_JUL19
    xFXRibbon::config_type& cfg = *(xFXRibbon::config_type*)effect->get_config();
#else
    static xFXRibbon::config_type cfg;
#endif
    cfg.flags = 5;
    cfg.blend_src = rwBLENDSRCALPHA;
    cfg.blend_dst = rwBLENDONE;
    cfg.life_time = 0.25f;
    cfg.pivot = 0.5f;
    cfg.curve = punch_streak_ribbon_curve;
    cfg.curve_size = ARRAY_LENGTH(punch_streak_ribbon_curve);
    cfg.raster = xFXRibbon::get_raster("Punch_streak");
    effect->set_config(&cfg);
}

void fix_punch_streak_ribbon(xFXRibbon* effect, const xVec3* volatile diff)
{
    for (xFXRibbon::joint_iterator it = effect->begin(); it != effect->end(); ++it) {
        xVec3 dir;
        if (effect->size() > 1) {
            if (it + 1 == effect->end()) {
                dir = it->loc - (it - 1)->loc;
            }
            else if (it == effect->begin()) {
                dir = (it + 1)->loc - it->loc;
            } else {
                dir = (it + 1)->loc - (it - 1)->loc;
            }

            dir.safe_normalize(xVec3::m_Null);
            it->norm = dir.cross(globals.cam->mat.at);
        }

        if (diff) {
            it->loc += *diff;
        }
    }
}

xTWEAKABLE F32 segmentLayDist = 0.2f;
xTWEAKABLE S32 averagePrevNormals = 4;

} // namespace

void zCombatEffects::PunchEffect::SetPunchEffectColor(xColor color)
{
    for (S32 i = 0; i < ARRAY_LENGTH(punch_streak_ribbon_curve); i++) {
        punch_streak_ribbon_curve[i].color.r = color.r;
        punch_streak_ribbon_curve[i].color.g = color.g;
        punch_streak_ribbon_curve[i].color.b = color.b;
    }
}

void zCombatEffects::PunchEffect::Init()
{
#if IN_JUL19
    RwTexture* texture = (RwTexture*)xSTFindAsset(xStrHash("Hit_Flash")); // GUESSED NAME
    if (texture) {
        streak_head_raster = RwTextureGetRaster(texture);
        xFXHighDynamicRangeTunePalette(streak_head_raster, 1.0f, true);
    }
#endif
}

void zCombatEffects::PunchEffect::Start(const zAttackTableState* runningAttack)
{
    time = 0.0f;
    lastTime = 0.0f;

    for (U32 i = 0; i < MAXIMUM_BONE_FX; i++) {
        zFXRibbonPoolDelete(up[i]);

        if (runningAttack->effectBoneOutside[i].bone != 0xFFFF) {
            up[i] = zFXRibbonPoolNew();
            if (up[i]) {
                default_ribbon(up[i]);
            }
        }
    }
}

void zCombatEffects::PunchEffect::Continue(const zAttackTableState*)
{
    time = 0.0f;
    lastTime = 0.0f;
}

void zCombatEffects::PunchEffect::Stop()
{
    time = -1.0f;
}

void zCombatEffects::PunchEffect::updateRibbon(U32 index, const xVec3* cacheElement, const xEntFrame* frame, U32 addCount)
{
    xVec3 prevElement;
    if (up[index]->size()) {
        xMat3x3RMulVec(&prevElement, &frame->mat, cacheElement - 1);
        xVec3Add(&prevElement, &prevElement, &frame->oldmat.pos);
    }

    xQuat oldOrient, newOrient;
    xQuatFromMat(&oldOrient, &frame->oldmat);
    xQuatFromMat(&newOrient, &frame->mat);

    for (U32 i = 0; i < addCount; i++) {
        xVec3 center;
        F32 percent = 1.0f;
        if (addCount > 1) {
            percent = (F32)i / (addCount - 1);
        }
        xVec3 pos = frame->mat.pos * percent + frame->oldmat.pos * (1.0f - percent);

        xQuat orient;
        xMat3x3 orientMat;
        xQuatSlerp(&orient, &oldOrient, &newOrient, percent);
        xQuatToMat(&orient, &orientMat);
        xMat3x3RMulVec(&center, &orientMat, cacheElement);
        xVec3Add(&center, &center, &pos);

        if (up[index]->size() == 0) {
            up[index]->insert(center, xVec3::m_Null, 0.0f, 0.0f, 0);
            distance[index] = 0.0f;
            averageWidth[index] = xVec3::m_Null;
        } else {
            xVec3 dir = center - prevElement;
            distance[index] += (center - prevElement).length();

            xVec3* prevWidth = &up[index]->begin()->norm;

            if (xfeq0(dir.length2())) {
                continue;
            }

            dir.normalize();
            xVec3 widthDir = dir.cross(globals.cam->mat.at);
            if (xfeq0(widthDir.length2())) {
                continue;
            }

            widthDir.normalize();
            averageWidth[index] += widthDir;
            if (distance[index] >= segmentLayDist) {
                averageWidth[index].safe_normalize(widthDir);
                xVec3 negWidthDir = -averageWidth[index];
                xVec3 norm;
                if (xVec3Dot(prevWidth, &negWidthDir) > xVec3Dot(prevWidth, &averageWidth[index])) {
                    norm = negWidthDir;
                } else {
                    norm = averageWidth[index];
                }

                for (S32 count = 0; count < (S32)up[index]->size() && count < averagePrevNormals; count++) {
                    norm += (up[index]->begin() + count)->norm;
                }

                norm.normalize();
                up[index]->insert(center, norm, 1.0f, 1.0f, 0);
                averageWidth[index] = xVec3::m_Null;
                distance[index] = 0.0f;
            }
        }

        prevElement = center;
        cacheElement++;
    }
}

void zCombatEffects::PunchEffect::Update(const zAttackTableState* runningAttack, xEnt* attacker, F32 dt)
{
    if (runningAttack->effect & zAE_PARTICLE_TRAIL) {
        ProceduralUpdate(runningAttack, attacker, dt);
        return;
    }

    U32 cachePos = lastTime / (1.0f / 240.0f);
    time += dt;

    U32 addCount = (time - lastTime) / (1.0f / 240.0f);
    for (U32 i = 0; i < MAXIMUM_BONE_FX; i++) {
        if (!up[i]) {
            continue;
        }

        if (runningAttack->flags & zASF_STREAK_FOLLOWS_ATTACKER) {
            xVec3 diff = attacker->frame->mat.pos - attacker->frame->oldmat.pos;
            fix_punch_streak_ribbon(up[i], &diff);
        } else {
            fix_punch_streak_ribbon(up[i], NULL);
        }

        updateRibbon(i, &runningAttack->bonePositions[i]->data[cachePos], attacker->frame, addCount);
    }

    lastTime += (1.0f / 240.0f) * addCount;
}

void zCombatEffects::PunchEffect::ProceduralUpdate(const zAttackTableState* runningAttack, xEnt* attacker, F32)
{
    zAttackStateRunTimeData* runningAttackData = &zCombatGetFrom(attacker)->runningAttackData;
    xFuncPiece x, y, z;
    x.next = NULL;
    y.next = NULL;
    z.next = NULL;

    for (U32 i = 0; i < MAXIMUM_BONE_FX; i++) {
        if (!up[i]) {
            continue;
        }

        if (runningAttack->flags & zASF_STREAK_FOLLOWS_ATTACKER) {
            xVec3 diff = attacker->frame->mat.pos - attacker->frame->oldmat.pos;
            fix_punch_streak_ribbon(up[i], &diff);
        } else {
            fix_punch_streak_ribbon(up[i], NULL);
        }

        if (up[i]->size() == 0) {
            up[i]->insert(runningAttackData->bonePosVel[i].currPos, xVec3::m_Null, 0.0f, 0.0f, 0);
            distance[i] = 0.0f;
            averageWidth[i] = xVec3::m_Null;
            continue;
        }

        xVec3 diff;
        xVec3Sub(&diff, &runningAttackData->bonePosVel[i].currPos, &runningAttackData->bonePosVel[i].oldPos);
        F32 dist = xVec3Length(&diff); // GUESSED NAME
        xVec3* posF = &runningAttackData->bonePosVel[i].currPos;
        xVec3* velI = &runningAttackData->bonePosVel[i].oldVel;
        xVec3* velF = &runningAttackData->bonePosVel[i].currVel;

        F32 maxParam;
        if (dist < 0.001f) {
            maxParam = 0.001f;
        } else {
            xVec3SMulBy(&diff, 1.0f / dist);
            F32 avgVel = xVec3Dot(&diff, velI);
            avgVel += xVec3Dot(&diff, velF);
            avgVel *= 0.5f;
            if (avgVel < 0.0f) {
                avgVel = -avgVel;
            }
            if (avgVel < 0.001f) {
                avgVel = 0.001f;
            }
            maxParam = dist / avgVel;
        }

        xFuncPiece_EndPointsAndSlopes(&x, 0.0f, maxParam, runningAttackData->bonePosVel[i].oldPos.x, posF->x, velI->x,
                                      velF->x);
        xFuncPiece_EndPointsAndSlopes(&y, 0.0f, maxParam, runningAttackData->bonePosVel[i].oldPos.y, posF->y, velI->y,
                                      velF->y);
        xFuncPiece_EndPointsAndSlopes(&z, 0.0f, maxParam, runningAttackData->bonePosVel[i].oldPos.z, posF->z, velI->z,
                                      velF->z);

        S32 numTimes = dist / segmentLayDist;
        if (numTimes < 1) {
            numTimes = 1;
        }

        F32 incr = maxParam / (numTimes - 0.01f);
        F32 param = incr;
        xVec3 prevPos; // GUESSED NAME
        xVec3Copy(&prevPos, &runningAttackData->bonePosVel[i].oldPos);

        bool notDone = true;
        while (notDone) {
            if (param >= maxParam) {
                notDone = false;
                param = maxParam;
            }

            xVec3 pos;
            pos.x = xFuncPiece_Eval(&x, param);
            pos.y = xFuncPiece_Eval(&y, param);
            pos.z = xFuncPiece_Eval(&z, param);

            xVec3* prevWidth = &up[i]->begin()->norm;

            xVec3 dir;
            xVec3Sub(&dir, &pos, &prevPos);
            xVec3Normalize(&dir, &dir);

            xVec3 widthDir; // GUESSED NAME
            xVec3Cross(&widthDir, &dir, &globals.cam->mat.at);
            F32 len2 = xVec3Length2(&widthDir); // GUESSED NAME
            if (xfeq0(len2)) {
                xVec3Copy(&widthDir, prevWidth);
            } else {
                xVec3SMulBy(&widthDir, 1.0f / xsqrt(len2));
            }

            xVec3 negWidthDir; // GUESSED NAME
            xVec3Inv(&negWidthDir, &widthDir);

            xVec3 norm;
            if (xVec3Dot(prevWidth, &negWidthDir) > xVec3Dot(prevWidth, &widthDir)) {
                xVec3Copy(&norm, &negWidthDir);
            } else {
                xVec3Copy(&norm, &widthDir);
            }

            for (S32 count = 0; count < (S32)up[i]->size() && count < averagePrevNormals; count++) {
                xVec3AddTo(&norm, &(up[i]->begin() + count)->norm);
            }

            xVec3Normalize(&norm, &norm);
            up[i]->insert(pos, norm, 1.0f, 1.0f, 0);
            xVec3Copy(&prevPos, &pos);
            param += incr;
        }

        xVec3Copy(&runningAttackData->bonePosVel[i].oldPos, &runningAttackData->bonePosVel[i].currPos);
        xVec3Copy(&runningAttackData->bonePosVel[i].oldVel, &runningAttackData->bonePosVel[i].currVel);
    }
}

void zCombatEffects::PunchEffect::RenderModels()
{
}

void zCombatEffects::PunchEffect::RenderEffects()
{
#if IN_JUL19
    xFXHighDynamicRangeBrighten(true);
#endif
    U32 effectCount = 0;
    xFXRibbon* ribbons[MAXIMUM_BONE_FX];
    for (U32 i = 0; i < MAXIMUM_BONE_FX; i++) {
        if (up[i]) {
            if (up[i]->size() == 0) {
                if (IsFinished()) {
                    zFXRibbonPoolDelete(up[i]);
                }
            } else {
                ribbons[effectCount] = up[i];
                effectCount++;
            }
        }
    }

#if IN_JUL19
    if (!streak_head_raster || !effectCount) {
        return;
    }

    // GUESSED NAMES
    U32 old_cull = xIm3DHelperSetRenderState(rwRENDERSTATECULLMODE, rwCULLMODECULLNONE);
    U32 old_src = xIm3DHelperSetRenderState(rwRENDERSTATESRCBLEND, rwBLENDSRCALPHA);
    U32 old_dst = xIm3DHelperSetRenderState(rwRENDERSTATEDESTBLEND, rwBLENDONE);
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, streak_head_raster);

    if (effectCount == 1) {
        // GUESSED NAMES
        RwIm3DVertex verts[4];
        xFXRibbon::joint_data& joint = *ribbons[0]->begin();
        xColor color;
        F32 width;

        ribbons[0]->eval_joint(joint, color, width);
        width *= 0.5f;
        xMat4x3& mat = zCamGetMatrix(); // GUESSED NAME
        xVec3 right = mat.right * width; // GUESSED NAME
        xVec3 up = mat.up * width; // GUESSED NAME
        xIm3DHelperMakeQuadStrip(verts, joint.loc, right, up, color);
        RwIm3DTransform(verts, 4, NULL, rwIM3D_VERTEXUV | rwIM3D_VERTEXXYZ | rwIM3D_VERTEXRGBA);
        RwIm3DRenderPrimitive(rwPRIMTYPETRISTRIP);
        RwIm3DEnd();
    } else {
        // GUESSED NAMES
        xMat4x3& mat = zCamGetMatrix();
        RwIm3DVertex verts[MAXIMUM_BONE_FX * 6];

        for (U32 i = 0; i < effectCount; i++) {
            // GUESSED NAMES
            xFXRibbon::joint_data& joint = *ribbons[i]->begin();
            xColor color;
            F32 width;

            ribbons[i]->eval_joint(joint, color, width);
            width *= 0.5f;
            xVec3 right = mat.right * width; // GUESSED NAME
            xVec3 up = mat.up * width; // GUESSED NAME
            xIm3DHelperMakeQuadList(verts + i * 6, joint.loc, right, up, color);
        }

        RwIm3DTransform(verts, effectCount * 6, NULL, rwIM3D_VERTEXUV | rwIM3D_VERTEXXYZ | rwIM3D_VERTEXRGBA);
        RwIm3DRenderPrimitive(rwPRIMTYPETRILIST);
        RwIm3DEnd();
    }

    xIm3DHelperRestoreRenderState(old_cull, rwRENDERSTATECULLMODE, rwCULLMODECULLNONE);
    xIm3DHelperRestoreRenderState(old_src, rwRENDERSTATESRCBLEND, rwBLENDSRCALPHA);
    xIm3DHelperRestoreRenderState(old_dst, rwRENDERSTATEDESTBLEND, rwBLENDONE);
    xFXHighDynamicRangeBrighten(false);
#endif
}

#if IN_JUL19
namespace {

// UNUSED: needed to match (speculative code)
void render_shockwave(F32 ang)
{
    xMat4x3 mat;
    xMat4x3RotY(&mat, ang);
    xSTFindAsset(xStrHash("SuperPunchShockWave"));
}

} // namespace
#endif
