#include "xCommon.h"
#include "zSmoke.h"

#include "xCam.h"
#include "xDynAsset.h"
#include "xEnt.h"
#include "xEvent.h"
#include "xMath.h"
#include "xParticleBatch.h"
#include "xRand.h"
#include "xSpacePartitionTree.h"
#include "xstransvc.h"
#if IN_JUL19
#include "xutil.h"
#endif
#include "zBase.h"
#include "zGlobals.h"
#include "zScene.h"

struct zSmokeEmitter::asset_type : xDynAsset
{
    // flags
    enum
    {
        FLAG_ON = 0x1,
        FLAG_BEHIND_FIRE = 0x2
    };

    U32 flags;
    struct
    {
        U32 attach_to;
        xVec3 loc;
        xVec3 dir;
        xVec3 scale;
    } region;
    U32 texture;
    U16 texture_rows;
    U16 texture_columns;
    F32 rate;
    F32 life_min;
    F32 life_max;
    F32 size_min;
    F32 size_max;
    F32 vel_min;
    F32 vel_max;
    F32 growth;
    xVec3 vel_dir;
    F32 vel_dir_vary;
    F32 wind;
    xColor color_birth;
    xColor color_death;
};

namespace {
    namespace tweak {
        namespace wind {
            xTWEAKABLE F32 magnitude_freq = 0.2f;
            xTWEAKABLE F32 magnitude_min = -0.5f;
            xTWEAKABLE F32 magnitude_max = 1.0f;
            xTWEAKABLE F32 yaw_freq = 0.05f;
            xTWEAKABLE F32 yaw_min = DEG2RAD(-45.0f);
            xTWEAKABLE F32 yaw_max = DEG2RAD(45.0f);
            xTWEAKABLE F32 pitch_freq = 1.0f;
            xTWEAKABLE F32 pitch_min = DEG2RAD(-15.0f);
            xTWEAKABLE F32 pitch_max = DEG2RAD(15.0f);
        } // namespace wind
    } // namespace tweak

#if IN_JUL19
    struct smoke_type
    {
        RwTexture* texture;
        S32 system_id;
    };

    struct compare_types
    {
        // GUESSED NAMES: args
        S32 operator()(RwTexture* texture, const smoke_type& type) const
        {
            return texture - type.texture;
        }
    };

    smoke_type types[32];
    S32 types_size;
#endif

    F32 wind_magnitude_time;
    F32 wind_yaw_time;
    F32 wind_pitch_time;
    xVec3 wind_delta;

    struct smoke_particle
    {
        xVec3 loc;
        F32 size;
        xColor color;
        xVec3 vel;
        xVec2 uv[2];
        F32 age;
        F32 age_rate;
        F32 growth;
        F32 wind;
        F32 dr;
        F32 dg;
        F32 db;
        F32 da;
    };

#if !IN_JUL19
    xParticleBatchGroup batch_group;
#endif

    S32 update_particles(U8* mem, S32 count, ptank_pool& apool, F32 dt, void*)
    {
#if IN_JUL19
        ptank_pool__pos_color_size_uv2& pool = (ptank_pool__pos_color_size_uv2&)apool;
#else
        FPTANK_BEGIN(pos_color_size_uv2, apool);
#endif
        smoke_particle* p = (smoke_particle*)mem, *end = p + count;
        while (p != end) {
            p->age += p->age_rate * dt;

            if (p->age >= 1.0f) {
                *p = *--end;
                continue;
            }

            p->vel.x += wind_delta.x * p->wind;
            p->vel.y += wind_delta.y * p->wind;
            p->vel.z += wind_delta.z * p->wind;
            p->loc.x += p->vel.x * dt;
            p->loc.y += p->vel.y * dt;
            p->loc.z += p->vel.z * dt;

            const F32 oldsize = p->size;
            p->size += p->age * p->growth;

            xIF_SPHERE_VISIBLE(p->loc.m_RwV3d, p->size) {
#if IN_JUL19
                pool.next();
                if (!pool.valid()) {
                    end = p;
                    break;
                }

#else
                FPTANK_NEXT(pos_color_size_uv2);

#endif
                F32 t1 = p->age;
#if IN_JUL19
                *pool.color = p->color;
#endif
                F32 t2 = t1 * t1;
#if IN_JUL19
                pool.color->r += (U8)(p->dr * t1 + 0.5f);
                pool.color->g += (U8)(p->dg * t1 + 0.5f);
                pool.color->b += (U8)(p->db * t1 + 0.5f);
#endif
                F32 t3 = t1 * t2;
                F32 alpha = 8.067227f * t1 + -14.789916f * t2 + 6.722689f * t3;
                if (alpha > 1.0f) alpha = 1.0f;
#if IN_JUL19
                alpha *= p->color.a + p->da * t1;
                pool.color->a = alpha + 0.5f;
                *pool.pos = p->loc;
                pool.size->assign(p->size, p->size);
                pool.uv[0] = p->uv[0];
                pool.uv[1] = p->uv[1];
#else
                S32 a = alpha * (p->color.a + p->da * t1);
                S32 r = p->color.r + (S32)(p->dr * t1);
                S32 g = p->color.g + (S32)(p->dg * t1);
                S32 b = p->color.b + (S32)(p->db * t1);
                *(U32*)pool_color = a + (b << 8) + (g << 16) + (r << 24);
                *pool_pos = p->loc;
                pool_size->assign(p->size, p->size);
                pool_uv[0] = p->uv[0];
                pool_uv[1] = p->uv[1];
#endif
            }

            p->size = oldsize;
            p++;
        }

#if IN_JUL19
        return end - (smoke_particle*)mem;
#else
        FPTANK_END(pos_color_size_uv2);
        return p - (smoke_particle*)mem;
#endif
    }

    void set_system(xParticleBatchSystem& system, RwTexture* texture, bool behind_fire)
    {
        system.pool_type = PGT_POS_COLOR_SIZE_UV2;
        system.rs.texture = texture;
        system.rs.src_blend = rwBLENDSRCALPHA;
        system.rs.dst_blend = rwBLENDINVSRCALPHA;
        system.rs.flags = ptank_pool::FLAG_ORDERED;
        system.order_group = 'HOBO';
        system.order_index = behind_fire ? 4 : 6;
        system.stride = sizeof(smoke_particle);
        system.update = update_particles;
        system.context = NULL;
    }

#if IN_JUL19
    // GUESSED NAMES: args, locals
    smoke_type* add_type(RwTexture* texture, bool behind_fire)
    {
        smoke_type& type = types[types_size];
        types_size++;
        xParticleBatchSystem system;
        set_system(system, texture, behind_fire);
        type.texture = texture;
        type.system_id = xParticleBatchAddSystem(system);
        return &type;
    }
#endif

    void perturb_dir(xVec3& dir, F32 mag)
    {
        F32 rand_scale = (1.0f / 4294967296.0f) * mag;
        F32 ang_min = 0.5f * mag;
        xVec3 ang = {
            rand_scale * xrand_RandomInt32() - ang_min,
            rand_scale * xrand_RandomInt32() - ang_min,
            rand_scale * xrand_RandomInt32() - ang_min
        };
        xMat3x3 mat;
        xMat3x3Euler(&mat, &ang);
        xMat3x3LMulVec(&dir, &mat, &dir);
    }

    void update_wind(F32 dt)
    {
        wind_magnitude_time += dt * (2.0f * M_PI * tweak::wind::magnitude_freq);
        wind_magnitude_time = xrmod(wind_magnitude_time);
        F32 magnitude_range = 0.5f * (tweak::wind::magnitude_max - tweak::wind::magnitude_min);
        F32 magnitude = tweak::wind::magnitude_min + magnitude_range * (1.0f + isin(wind_magnitude_time));

        wind_yaw_time += dt * (2.0f * M_PI * tweak::wind::yaw_freq);
        wind_yaw_time = xrmod(wind_yaw_time);
        F32 yaw_range = 0.5f * (tweak::wind::yaw_max - tweak::wind::yaw_min);
        F32 yaw = tweak::wind::yaw_min + yaw_range * (1.0f + isin(wind_yaw_time));

        wind_pitch_time += dt * (2.0f * M_PI * tweak::wind::pitch_freq);
        wind_pitch_time = xrmod(wind_pitch_time);
        F32 pitch_range = 0.5f * (tweak::wind::pitch_max - tweak::wind::pitch_min);
        F32 pitch = tweak::wind::pitch_min + pitch_range * (1.0f + isin(wind_pitch_time));

        F32 sy = isin(yaw), cy = icos(yaw);
        F32 sp = isin(pitch), cp = icos(pitch);
        F32 t = magnitude * dt;
        wind_delta.x = cp * (t * sy);
        wind_delta.y = t * -sp;
        wind_delta.z = cp * (t * cy);
    }

#if IN_JUL19
    inline void random_sphere_offset(xVec3& offset, F32 radius)
    {
        F32 ang = (2.0f * M_PI / 4294967296.0f) * xrand_RandomInt32();
        F32 uz = (2.0f / 4294967296.0f) * xrand_RandomInt32() - 1.0f;
        F32 r = radius * xsqrt(1.0f - uz * uz);
        offset.assign(r * icos(ang), r * isin(ang), uz * radius);
    }
#endif

    inline void debug_init() {}
} // namespace

void zSmokeSceneEnter()
{
#if IN_JUL19
    types_size = 0;
#endif
    wind_magnitude_time = wind_yaw_time = wind_pitch_time = 0.0f;
    wind_delta = 0.0f;

#if !IN_JUL19
    batch_group.create();
#endif

    debug_init();
}

void zSmokeSceneExit()
{
}

void zSmokeUpdate(F32 dt)
{
    update_wind(dt);
    zSmokeEmitter::update_all(dt);
}

#if IN_JUL19
void zSmokeEmitSphere(S32 system_id, const zSmokeSphereVolume& volume, S32 amount)
{
    F32 size_min = volume.size_min;
    F32 size_rand_scale = (1.0f / 4294967296.0f) * (volume.size_max - size_min);
    F32 age_rate_min = 1.0f / volume.life_max;
    F32 age_rate_max = 1.0f / volume.life_min;
    F32 age_rate_rand_scale = (1.0f / 4294967296.0f) * (age_rate_max - age_rate_min);
    xColor color_birth = volume.color_birth;
    F32 dr = (F32)volume.color_death.r - (F32)color_birth.r;
    F32 dg = (F32)volume.color_death.g - (F32)color_birth.g;
    F32 db = (F32)volume.color_death.b - (F32)color_birth.b;
    F32 da = (F32)volume.color_death.a - (F32)color_birth.a;

    F32 cx = volume.center.x, cy = volume.center.y, cz = volume.center.z;
    F32 radius = volume.radius;

    xVec3 vel_dir = volume.vel_dir;
    F32 vel_dir_vary = volume.vel_dir_vary;
    F32 vel_min = volume.vel_min;
    F32 vel_rand_scale = (1.0f / 4294967296.0f) * (volume.vel_max - vel_min);
    F32 growth = volume.growth;
    F32 wind = volume.wind;

    S32 texture_rows = volume.texture_rows;
    S32 max_frame = texture_rows * volume.texture_columns;
    F32 du = 1.0f / volume.texture_columns;
    F32 dv = 1.0f / texture_rows;
    while (amount > 0) {
        U8* mem;
        S32 have = xParticleBatchEmit(system_id, amount, &mem);
        if (!have) {
            break;
        }

        smoke_particle* p = (smoke_particle*)mem, *endp = p + have;
        for (; p != endp; p++) {
            p->size = size_min + size_rand_scale * xrand_RandomInt32();
            p->age = 0.0f;
            p->age_rate = age_rate_min + age_rate_rand_scale * xrand_RandomInt32();
            p->color = color_birth;
            p->dr = dr; p->dg = dg; p->db = db; p->da = da;

            random_sphere_offset(p->loc, radius);
            p->loc.x += cx; p->loc.y += cy; p->loc.z += cz;

            p->vel = vel_dir;
            perturb_dir(p->vel, vel_dir_vary);
            p->vel *= vel_min + vel_rand_scale * xrand_RandomInt32();

            p->growth = p->size * growth;
            p->wind = wind;

            // BUG: ui and vi use rows, not columns
            S32 frame = xrand_RandomInt32() % max_frame, ui = frame % texture_rows, vi = frame / texture_rows;
            p->uv[0].assign(du * ui, dv * vi);
            p->uv[1].assign(p->uv[0].x + du, p->uv[0].y + dv);
        }

        amount -= have;
    }
}
#endif

void zSmokeEmitter::load(xBase& data, xDynAsset& asset, size_t asset_size)
{
    ((zSmokeEmitter&)data).load((asset_type&)asset);
}

void zSmokeEmitter::load(const asset_type& a)
{
    asset = (asset_type*)&a;

    xBaseInit(this, asset);
    baseType = eBaseTypeSmokeEmitter;
    eventFunc = cb_dispatch;
    if (linkCount) link = (xLinkAsset*)(asset + 1);

    create_system();
    refresh_mat();
    reset();

    flags = asset->flags;

    xMat3x3 dir_mat;
    xMat3x3Euler(&dir_mat, &asset->vel_dir);
    vel_dir = dir_mat.at;
    max_frame = asset->texture_rows * asset->texture_columns;
    du = 1.0f / asset->texture_columns;
    dv = 1.0f / asset->texture_rows;
    age_rate_min = 1.0f / asset->life_max;
    F32 age_rate_max = 1.0f / asset->life_min;
    age_rate_range = age_rate_max - age_rate_min;
    dr = (F32)asset->color_death.r - (F32)asset->color_birth.r;
    dg = (F32)asset->color_death.g - (F32)asset->color_birth.g;
    db = (F32)asset->color_death.b - (F32)asset->color_birth.b;
    da = (F32)asset->color_death.a - (F32)asset->color_birth.a;

    debug_init();
}

void zSmokeEmitter::reset()
{
    emitted = 0.0f;
    flags = asset->flags;
}

void zSmokeEmitter::update(F32 dt)
{
    debug_update(dt);

    F32 rate = asset->rate;

    emitted += rate * dt;
    S32 emit = emitted;
    if (emit <= 0) return;

    emitted -= emit;

    U8* mem;
    while (emit > 0) {
        S32 have = xParticleBatchEmit(system_id, emit, &mem);
        if (!have) {
            break;
        }

        smoke_particle* p = (smoke_particle*)mem, *endp = p + have;
        for (; p != endp; p++) {
            p->size = asset->size_min + xurand() * (asset->size_max - asset->size_min);
            p->age = 0.0f;
            p->age_rate = age_rate_min + xurand() * age_rate_range;
            p->color = asset->color_birth;
            p->dr = dr; p->dg = dg; p->db = db; p->da = da;

            p->loc.assign(xurand(), xurand(), xurand());
            xMat4x3Toworld(&p->loc, &emit_mat, &p->loc);

            p->vel = vel_dir;
            perturb_dir(p->vel, asset->vel_dir_vary);
            p->vel *= asset->vel_min + xurand() * (asset->vel_max - asset->vel_min);

            p->growth = p->size * asset->growth;
            p->wind = asset->wind;

            // BUG: ui and vi use rows, not columns
            S32 frame = xrand_RandomInt32() % max_frame;
            S32 ui = frame % asset->texture_rows, vi = frame / asset->texture_rows;
            p->uv[0].assign(du * ui, dv * vi);
            p->uv[1].assign(p->uv[0].x + du, p->uv[0].y + dv);
        }

        emit -= have;
    }
}

#if IN_JUL19
void zSmokeEmitter::prepare_volume(zSmokeSphereVolume& volume) const
{
    volume.size_min = asset->size_min;
    volume.size_max = asset->size_max;
    volume.life_min = asset->life_min;
    volume.life_max = asset->life_max;
    volume.vel_min = asset->vel_min;
    volume.vel_max = asset->vel_max;
    volume.growth = asset->growth;
    volume.vel_dir = vel_dir;
    volume.vel_dir_vary = asset->vel_dir_vary;
    volume.wind = asset->wind;
    volume.color_birth = asset->color_birth;
    volume.color_death = asset->color_death;
    volume.texture_columns = asset->texture_columns;
    volume.texture_rows = asset->texture_rows;
}
#endif

RwTexture* zSmokeEmitter::get_texture() const
{
    if (!asset->texture)
        return NULL;
    RwTexture* texture = (RwTexture*)xSTFindAsset(asset->texture);
    return texture;
}

void zSmokeEmitter::create_system()
{
#if IN_JUL19
    RwTexture* texture = get_texture(); // GUESSED NAME
    smoke_type* end = types + types_size; // GUESSED NAME
    smoke_type* type = binary_find(types, end, texture, compare_types()); // GUESSED NAME
    if (type == end)
        type = add_type(texture, asset->flags & asset_type::FLAG_BEHIND_FIRE);
    system_id = type->system_id;
#else
    xParticleBatchSystem system;
    set_system(system, get_texture(), asset->flags & asset_type::FLAG_BEHIND_FIRE);
    system_id = xPARTICLEBATCHGROUP_CREATE_SYSTEM(batch_group, system);
#endif
}

void zSmokeEmitter::refresh_mat()
{
    xMat3x3Euler(&emit_mat, &asset->region.dir);
    emit_mat.right *= asset->region.scale.x;
    emit_mat.up *= asset->region.scale.y;
    emit_mat.at *= asset->region.scale.z;
    emit_mat.pos.assign(-0.5f, -0.5f, -0.5f);
    xMat3x3RMulVec(&emit_mat.pos, &emit_mat, &emit_mat.pos);
    emit_mat.pos += asset->region.loc;
}

void zSmokeEmitter::update_all(F32 dt)
{
    zScene& scene = *globals.sceneCur;
    zSmokeEmitter* it = (zSmokeEmitter*)scene.baseList[eBaseTypeSmokeEmitter], *end = it + scene.baseCount[eBaseTypeSmokeEmitter];

    for (; it != end; it++) {
        if (it->flags & asset_type::FLAG_ON)
            it->update(dt);
    }
}

void zSmokeEmitter::cb_dispatch(xBase*, xBase* to, U32 event, const F32*, xBase*, U32)
{
    zSmokeEmitter& e = *(zSmokeEmitter*)to;

    switch (event) {
    case eEventOn:
        e.flags |= asset_type::FLAG_ON;
        break;
    case eEventOff:
        e.flags &= ~asset_type::FLAG_ON;
        e.emitted = 0.0f;
        break;
    }
}
