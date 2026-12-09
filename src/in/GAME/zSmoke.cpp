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

    xParticleBatchGroup batch_group;

    S32 update_particles(U8* mem, S32 count, ptank_pool& apool, F32 dt, void*)
    {
        FPTANK_BEGIN(pos_color_size_uv2, apool);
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
                FPTANK_NEXT(pos_color_size_uv2);

                F32 t1 = p->age;
                F32 t2 = t1 * t1;
                F32 t3 = t1 * t2;
                F32 alpha = 8.067227f * t1 + -14.789916f * t2 + 6.722689f * t3;
                if (alpha > 1.0f) alpha = 1.0f;
                S32 a = alpha * (p->color.a + p->da * t1);
                S32 r = p->color.r + (S32)(p->dr * t1);
                S32 g = p->color.g + (S32)(p->dg * t1);
                S32 b = p->color.b + (S32)(p->db * t1);
                *(U32*)pool_color = a + (b << 8) + (g << 16) + (r << 24);
                *pool_pos = p->loc;
                pool_size->assign(p->size, p->size);
                pool_uv[0] = p->uv[0];
                pool_uv[1] = p->uv[1];
            }

            p->size = oldsize;
            p++;
        }

        FPTANK_END(pos_color_size_uv2);
        return p - (smoke_particle*)mem;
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

    inline void debug_init() {}
} // namespace

void zSmokeSceneEnter()
{
    wind_magnitude_time = wind_yaw_time = wind_pitch_time = 0.0f;
    wind_delta = 0.0f;

    batch_group.create();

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

RwTexture* zSmokeEmitter::get_texture() const
{
    if (!asset->texture)
        return NULL;
    RwTexture* texture = (RwTexture*)xSTFindAsset(asset->texture);
    return texture;
}

void zSmokeEmitter::create_system()
{
    xParticleBatchSystem system;
    set_system(system, get_texture(), asset->flags & asset_type::FLAG_BEHIND_FIRE);
    system_id = xPARTICLEBATCHGROUP_CREATE_SYSTEM(batch_group, system);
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
