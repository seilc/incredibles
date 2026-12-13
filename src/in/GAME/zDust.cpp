#include "xCommon.h"
#include "zDust.h"

#include "xCam.h"
#include "xDebugTweak.h"
#include "xFont.h"
#include "xMath.h"
#include "xParticleBatch.h"
#include "xPtankPool.h"
#include "xRand.h"
#include "xstransvc.h"
#include "zGlobals.h"
#include "zHashes.h"

// GUESSED NAMES
#define RING_CHAINS 2
#define MAX_RING_SEGMENTS 8

struct zDustRingEmitter::activity_data
{
    zDustRingEmitter* owner;
    F32 emitted[RING_CHAINS];
#if !IN_JUL19
    F32 intensity_min;
    F32 intensity_delta;
    U8 alpha;
    U8 pad1;
    U8 pad2;
    U8 pad3;
#endif
};

namespace
{
    enum
    {
        RING_CHAIN_RANDOM,
        RING_CHAIN_ROTATE,
        RING_CHAIN_WAVE,
        RING_CHAIN_TYPES
    };

    struct ring_chain_data
    {
        F32 emit_rate;
        S32 type;
        S32 segments;
        F32 rot_vel;
        F32 rot_mag;
        F32 dcos;
        F32 dsin;
    };

    void reset_ring_chains();
    S32 update_dust_particles(U8* mem, S32 count, ptank_pool& apool, F32 dt, void*);
    S32 update_dust_particles_uv2(U8* mem, S32 count, ptank_pool& apool, F32 dt, void*);

    namespace tweak
    {
        namespace ring
        {
            xTWEAKABLE F32 emit_rate = 500.0f;
            xTWEAKABLE F32 size_min = 0.3f;
            xTWEAKABLE F32 size_max = 0.4f;
            xTWEAKABLE F32 vel_min = 5.0f;
            xTWEAKABLE F32 vel_max = 7.0f;
            xTWEAKABLE F32 life_min = 1.0f;
            xTWEAKABLE F32 life_max = 1.2f;
            xTWEAKABLE F32 growth = 1.5f;
            xTWEAKABLE F32 intensity_min = 0.75f;
#if IN_JUL19
            xTWEAKABLE F32 intensity_max = 0.3f;
#else
            xTWEAKABLE F32 intensity_max = 1.0f;
#endif
            xTWEAKABLE F32 vel_decay = 3.0f;
            xTWEAKABLE F32 rot_vel_min = 4.0f;
            xTWEAKABLE F32 rot_vel_max = 8.0f;
            xTWEAKABLE F32 base_alpha = 1.0f;
            xTWEAKABLE F32 alpha_coeff1 = 17.77778f;
            xTWEAKABLE F32 alpha_coeff2 = -30.66667f;
            xTWEAKABLE F32 alpha_coeff3 = 12.88889f;

            xTWEAKABLE ring_chain_data chain[RING_CHAINS] = {
                { 0.4f, RING_CHAIN_RANDOM, 8, 1.0f, 1.0f, M_SQRT1_2, M_SQRT1_2 },
                { 0.6f, RING_CHAIN_WAVE, 6, 1.5f, 0.3f, M_SQRT1_2, M_SQRT1_2 }
            };
        } // namespace ring

        namespace dirt
        {
            xTWEAKABLE U32 texture = HASH_fx_bot_dust;
            S32 texture_rows = 2;
            S32 texture_columns = 2;
        } // namespace dirt

        void add_tweaks() {}
    } // namespace tweak

    struct dust_particle
    {
        xVec3 loc;
        F32 size;
        xVec3 vel;
        F32 rot;
        F32 age;
        F32 age_rate;
        F32 dsize;
        xColor color;
        F32 rot_vel;
        const xVec2* uv;
        F32 pad1;
        F32 pad2;
    };

    S32 dirt_system_id;
    F32 ring_vel_decay;
    xVec2* dirt_uvs;
    bool refreshed_ring_chains;
    F32 ring_chain_ang[RING_CHAINS];
    xVec2 ring_chain[RING_CHAINS][MAX_RING_SEGMENTS];

    void set_uv_frames(xVec2* uv, S32 rows, S32 columns)
    {
        F32 du = 1.0f / columns, dv = 1.0f / rows, v = 0.0f;

        for (S32 row = 0; row < rows; row++, v += dv) {
            F32 u = 0.0f;

            for (S32 col = 0; col < columns; col++, u += du) {
                uv->assign(u, v);
                uv++;
                uv->assign(u + du, v + dv);
                uv++;
            }
        }
    }

    void create_dirt_system()
    {
        S32 uvpairs = tweak::dirt::texture_rows * tweak::dirt::texture_columns;

        dirt_uvs = (xVec2*)xMEMALLOC(uvpairs * sizeof(xVec2) * 2, 0);
        set_uv_frames(dirt_uvs, tweak::dirt::texture_rows, tweak::dirt::texture_columns);

        RwTexture* dirt_texture = !tweak::dirt::texture ? NULL : (RwTexture*)xSTFindAsset(tweak::dirt::texture);

        xParticleBatchSystem system;
        system.pool_type = uvpairs == 1 ? PGT_POS_COLOR_SIZE_ROT : PGT_POS_COLOR_SIZE_ROT_UV2;
        system.rs.texture = dirt_texture;
        system.rs.src_blend = rwBLENDSRCALPHA;
        system.rs.dst_blend = rwBLENDINVSRCALPHA;
        system.rs.flags = 0;
        system.order_group = 0;
        system.order_index = 0;
        system.stride = sizeof(dust_particle);
        system.update = uvpairs == 1 ? update_dust_particles : update_dust_particles_uv2;
        system.context = NULL;
        dirt_system_id = xPARTICLEBATCHADDSYSTEM(system);
    }

    S32 update_dust_particles(U8* mem, S32 count, ptank_pool& apool, F32 dt, void*)
    {
        ptank_pool__pos_color_size_rot& pool = (ptank_pool__pos_color_size_rot&)apool;
        F32 vel_decay = ring_vel_decay;

        F32 max_alpha = 255.0f * tweak::ring::base_alpha;
#if IN_JUL19
        F32 a1 = max_alpha * tweak::ring::alpha_coeff1;
        F32 a2 = max_alpha * tweak::ring::alpha_coeff2;
        F32 a3 = max_alpha * tweak::ring::alpha_coeff3;
#else
        F32 a1 = tweak::ring::alpha_coeff1;
        F32 a2 = tweak::ring::alpha_coeff2;
        F32 a3 = tweak::ring::alpha_coeff3;
#endif

        dust_particle* p = (dust_particle*)mem, *end = p + count;

        while (p != end) {
            p->age += p->age_rate * dt;

            if (p->age >= 1.0f) {
                *p = *--end;
                continue;
            }

            p->size += p->dsize * dt;
            F32 hsize = 0.5f * p->size;

            p->vel *= vel_decay;
            p->loc.x += p->vel.x * dt;
            p->loc.y += p->vel.y * dt + hsize;
            p->loc.z += p->vel.z * dt;
            p->rot += p->rot_vel * (1.0f - p->age) * dt;
            if (p->rot > M_PI)
                p->rot -= 2.0f * M_PI;
            else if (p->rot < -M_PI)
                p->rot += 2.0f * M_PI;

            xIF_SPHERE_VISIBLE(p->loc.m_RwV3d, p->size) {
                pool.next();
                if (!pool.valid()) {
                    end = p;
                    break;
                }

                F32 t1 = p->age, t2 = t1 * t1, t3 = t1 * t2;

#if IN_JUL19
                *pool.color = p->color;
#else
                *(U32*)pool.color = *(U32*)&p->color;
#endif
                F32 alpha = a1 * t1 + a2 * t2 + a3 * t3;
                if (alpha < 0.0f)
                    pool.color->a = 0;
#if IN_JUL19
                else if (alpha < max_alpha)
                    pool.color->a = alpha + 0.5f;
#else
                else if (alpha < 1.0f)
                    pool.color->a = alpha * p->color.a + 0.5f;
#endif

                *pool.pos = p->loc;
                pool.size->assign(p->size, p->size);
                pool.SetRot(p->rot);
            }

            p->loc.y -= hsize;
            p++;
        }

        return end - (dust_particle*)mem;
    }

    S32 update_dust_particles_uv2(U8* mem, S32 count, ptank_pool& apool, F32 dt, void*)
    {
        ptank_pool__pos_color_size_rot_uv2& pool = (ptank_pool__pos_color_size_rot_uv2&)apool;
        F32 vel_decay = ring_vel_decay;

        F32 max_alpha = 255.0f * tweak::ring::base_alpha;
#if IN_JUL19
        F32 a1 = max_alpha * tweak::ring::alpha_coeff1;
        F32 a2 = max_alpha * tweak::ring::alpha_coeff2;
        F32 a3 = max_alpha * tweak::ring::alpha_coeff3;
#else
        F32 a1 = tweak::ring::alpha_coeff1;
        F32 a2 = tweak::ring::alpha_coeff2;
        F32 a3 = tweak::ring::alpha_coeff3;
#endif

        dust_particle* p = (dust_particle*)mem, *end = p + count;

        while (p != end) {
            p->age += p->age_rate * dt;

            if (p->age >= 1.0f) {
                *p = *--end;
                continue;
            }

            p->size += p->dsize * dt;
            F32 hsize = 0.5f * p->size;

            p->vel *= vel_decay;
            p->loc.x += p->vel.x * dt;
            p->loc.y += p->vel.y * dt + hsize;
            p->loc.z += p->vel.z * dt;
            p->rot += p->rot_vel * (1.0f - p->age) * dt;
            if (p->rot > M_PI)
                p->rot -= 2.0f * M_PI;
            else if (p->rot < -M_PI)
                p->rot += 2.0f * M_PI;

            xIF_SPHERE_VISIBLE(p->loc.m_RwV3d, p->size) {
                pool.next();
                if (!pool.valid()) {
                    end = p;
                    break;
                }

                F32 t1 = p->age, t2 = t1 * t1, t3 = t1 * t2;

#if IN_JUL19
                *pool.color = p->color;
#else
                *(U32*)pool.color = *(U32*)&p->color;
#endif
                F32 alpha = a1 * t1 + a2 * t2 + a3 * t3;
                if (alpha < 0.0f)
                    pool.color->a = 0;
#if IN_JUL19
                else if (alpha < max_alpha)
                    pool.color->a = alpha + 0.5f;
#else
                else if (alpha < 1.0f)
                    pool.color->a = alpha * p->color.a + 0.5f;
#endif

                *pool.pos = p->loc;
                pool.size->assign(p->size, p->size);
                *pool.rot = p->rot;

                pool.uv[0] = p->uv[0];
                pool.uv[1] = p->uv[1];
            }

            p->loc.y -= hsize;
            p++;
        }

        return end - (dust_particle*)mem;
    }

    void move_ring_chain(xVec2* chain, xVec2* end_chain, F32 x, F32 z, F32 dcos, F32 dsin)
    {
        chain->x = x;
        chain->y = z;
        chain++;

        for (; chain != end_chain; chain++) {
            chain->x = dcos * x - dsin * z;
            z = dcos * z + dsin * x;
            x = chain->x;
            chain->y = z;
        }
    }

    void refresh_ring_chains()
    {
        if (refreshed_ring_chains)
            return;

        refreshed_ring_chains = true;
        F32 dt = globals.update_dt;

        for (S32 i = 0; i < RING_CHAINS; i++) {
            const ring_chain_data& data = tweak::ring::chain[i];
            if (data.type != RING_CHAIN_RANDOM) {
                ring_chain_ang[i] = xrmod(ring_chain_ang[i] + data.rot_vel * dt);
                F32 ang = data.type == RING_CHAIN_ROTATE ? ring_chain_ang[i] : data.rot_mag * isin(ring_chain_ang[i]);

                move_ring_chain(ring_chain[i], ring_chain[i] + data.segments, icos(ang), isin(ang), data.dcos, data.dsin);
            }
        }
    }

    void reset_ring_chains()
    {
        for (S32 i = 0; i < RING_CHAINS; i++)
            ring_chain_ang[i] = (2.0f * M_PI / 4294967296.0f) * xrand_RandomInt32();

        refreshed_ring_chains = false;
    }

    void get_ring_dir(F32& dx, F32& dz, const ring_chain_data& data, const xVec2* chain)
    {
        if (data.type == RING_CHAIN_RANDOM) {
            F32 rand_ang = (2.0f * M_PI / 4294967296.0f) * xrand_RandomInt32() - M_PI;
            dx = icos(rand_ang);
            dz = isin(rand_ang);
        } else {
            S32 seg = xrand_RandomInt32() % data.segments;
            dx = chain[seg].x;
            dz = chain[seg].y;
        }
    }
} // namespace

void zDustSceneEnter()
{
    create_dirt_system();

    zDustRingEmitter::scene_enter();

    zDustReset();

    tweak::add_tweaks();
}

void zDustReset()
{
    reset_ring_chains();

    zDustRingEmitter::reset_all();
}

void zDustUpdate(F32 dt)
{
    zDustRingEmitter::update_all(dt);
}

void zDustRender()
{
    refreshed_ring_chains = false;
}

S32 zDustRingEmitter::activities_used;
zDustRingEmitter::activity_data* zDustRingEmitter::activities;

void zDustRingEmitter::create()
{
    data = NULL;
}

void zDustRingEmitter::reset()
{
    if (data && data->owner)
        deactivate();
    data = NULL;
}

void zDustRingEmitter::load_default_config(config_type& cfg)
{
    cfg.radius_inner = cfg.radius_outer = 0.0f;
#if IN_JUL19
    cfg.intensity = 0.4f;
#else
    cfg.intensity = 1.0f;
    cfg.alpha = 1.0f;
    cfg.rate_scale = 1.0f;
#endif
}

void zDustRingEmitter::set_config(const config_type* cfg)
{
    this->cfg = cfg;
#if !IN_JUL19
    if (data)
        refresh_activity();
#endif
}

bool zDustRingEmitter::activate()
{
    if (data)
        return true;

    if (activities_used >= MAX_ACTIVE)
        return false;
    data = start_activity();
    data->owner = this;

    for (S32 i = 0; i < RING_CHAINS; i++)
        data->emitted[i] = 0.0f;

#if !IN_JUL19
    refresh_activity();
#endif

    return true;
}

void zDustRingEmitter::deactivate()
{
    if (!data)
        return;

    stop_activity(data);
    data = NULL;
}

void zDustRingEmitter::kickup(const xVec3& center, F32 force, F32 dt)
{
    refresh_ring_chains();

    F32 cx = center.x;
    F32 cy = center.y;
    F32 cz = center.z;
    F32 radius_min = cfg->radius_inner;
    F32 radius_delta = cfg->radius_outer - radius_min;

    F32 size_min = tweak::ring::size_min * force;

    F32 size_max = tweak::ring::size_max * force;
    F32 size_delta = (size_max - size_min) * (1.0f / 65535.0f);
    F32 vmag_min = force * tweak::ring::vel_min;
    F32 vmag_delta = force * ((tweak::ring::vel_max - tweak::ring::vel_min) * (1.0f / 4294967296.0f));
    F32 life_min = tweak::ring::life_min;
    F32 life_delta = (tweak::ring::life_max - life_min) * (1.0f / 65535.0f);
    F32 rot_vel_min = tweak::ring::rot_vel_min;
    F32 rot_vel_delta = (tweak::ring::rot_vel_max - rot_vel_min) * (2.0f * M_PI / 65535.0f);
    F32 growth = tweak::ring::growth;

#if IN_JUL19
    F32 intensity_min = 255.0f * cfg->intensity;
    F32 intensity_delta = (255.0f * tweak::ring::intensity_max - intensity_min) * (1.0f / 4294967296.0f);
    U8 alpha = 255;
#else
    F32 intensity_min = data->intensity_min;
    F32 intensity_delta = data->intensity_delta;
    U8 alpha = data->alpha;
#endif
    S32 dirt_frames = tweak::dirt::texture_rows * tweak::dirt::texture_columns;
    for (S32 i = 0; i < RING_CHAINS; i++) {
#if IN_JUL19
        F32 emit_rate = tweak::ring::emit_rate * tweak::ring::chain[i].emit_rate;
#else
        F32 emit_rate = tweak::ring::emit_rate * tweak::ring::chain[i].emit_rate * cfg->rate_scale;
#endif
        data->emitted[i] += emit_rate * force * dt;
        S32 emit = data->emitted[i];
        if (emit <= 0)
            continue;

        data->emitted[i] -= emit;

        U32 rval;
        while (emit > 0) {
            U8* mem;
            S32 have = xParticleBatchEmit(dirt_system_id, emit, &mem);
            if (!have)
                break;

            dust_particle* p = (dust_particle*)mem, *endp = p + have;
            for (; p != endp; p++) {
                rval = xrand_RandomInt32();

                F32 dx, dz;
                S32 chain_index = rval & 1;
                get_ring_dir(dx, dz, tweak::ring::chain[i], ring_chain[i]);

                F32 rr = 1.0f - (1.0f / 65535.0f) * (rval >> 16);
                rr *= rr;
                F32 rand_radius = radius_delta * rr + radius_min;

                p->loc.x = rand_radius * dx + cx;
                p->loc.y = cy;
                p->loc.z = rand_radius * dz + cz;

                F32 vmag = vmag_delta * xrand_RandomInt32() + vmag_min;
                p->vel.x = dx * vmag;
                p->vel.y = 0.0f;
                p->vel.z = dz * vmag;

                rval = xrand_RandomInt32();
                F32 life = life_delta * (rval & 0xFFFF) + life_min;
                p->age = 0.0f;
                p->age_rate = 1.0f / life;
                p->size = (rval >> 16) * size_delta + size_min;
                p->dsize = growth * p->size * p->age_rate;

                rval = xrand_RandomInt32();
                F32 intensity = (rval >> 16) * intensity_delta + intensity_min;
                p->color.r = p->color.g = p->color.b = intensity + 0.5f;
                p->color.a = alpha;

                S32 frame = (U16)rval % dirt_frames;
                p->uv = dirt_uvs + frame * 2;

                rval = xrand_RandomInt32();
                p->rot = (2.0f * M_PI / 65535.0f) * (rval & 0xFFFF) - M_PI;
                p->rot_vel = rot_vel_delta * (rval >> 16) + rot_vel_min;
                if (rval & 0x10000)
                    p->rot_vel = -p->rot_vel;
            }

            emit -= have;
        }
    }
}

#if !IN_JUL19
void zDustRingEmitter::refresh_activity()
{
    F32 intensity_min = 255.9f * tweak::ring::intensity_min * cfg->intensity;
    if (intensity_min > 255.9f)
        intensity_min = 255.9f;
    F32 intensity_max = 255.9f * tweak::ring::intensity_max * cfg->intensity;
    if (intensity_max > 255.9f)
        intensity_max = 255.9f;
    F32 intensity_delta = (intensity_max - intensity_min) * (1.0f / 4294967296.0f);
    data->intensity_min = intensity_min;
    data->intensity_delta = intensity_delta;

    data->alpha = 255.0f * tweak::ring::base_alpha * cfg->alpha + 0.5f;
}
#endif

void zDustRingEmitter::scene_enter()
{
    activities = new (eMemStaticType_0, 0) activity_data[MAX_ACTIVE];
    activities_used = 0;
}

void zDustRingEmitter::reset_all()
{
    // BUG: clears activities_used before the loop
    activities_used = 0;
    activity_data* act = activities, * const end_act = act + activities_used;

    for (; act != end_act; act++)
        act->owner = NULL;
}

void zDustRingEmitter::update_all(F32 dt)
{
    ring_vel_decay = xexp(-tweak::ring::vel_decay * dt);
}

zDustRingEmitter::activity_data* zDustRingEmitter::start_activity()
{
    activity_data* activity = activities + activities_used;
    activities_used++;
    return activity;
}

void zDustRingEmitter::stop_activity(activity_data* activity)
{
    activities_used--;
    activity_data* tail_activity = activities + activities_used;
    if (activity == tail_activity)
        return;
    *activity = *tail_activity;
    activity->owner->data = activity;
}
