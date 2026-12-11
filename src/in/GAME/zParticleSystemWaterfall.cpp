#include "xCommon.h"
#include "zParticleSystemWaterfall.h"

#include "containers.h"
#include "xCam.h"
#include "xColor.h"
#include "xGlobals.h"
#include "xMath.h"
#include "xPtankPool.h"
#include "xRand.h"
#include "xSpacePartitionTree.h"
#include "xstransvc.h"
#include "zParticleLocator.h"

#include <stddef.h>

zParticleGenerator* zParticleSystemWaterfall::create_generator(zParticleAsset& asset)
{
    zParticleGeneratorWaterfall* gen = new (eMemStaticType_0, 0) zParticleGeneratorWaterfall;
    gen->create(*this, asset);
    return gen;
}

void zParticleSystemWaterfall::scene_enter()
{
    batch_group.create();
}

void zParticleSystemWaterfall::update(F32 dt)
{
    update_generators<zParticleGeneratorWaterfall>(dt);
}

S32 zParticleSystemWaterfall::get_asset_size() const
{
    return sizeof(asset_data);
}

S32 zParticleSystemWaterfall::update_particles(U8* mem, S32 count, ptank_pool& apool, F32 dt, void*)
{
#if IN_JUL19
    ptank_pool__pos_color_size& pool = (ptank_pool__pos_color_size&)apool;
#else
    FPTANK_BEGIN(pos_color_size, apool);
#endif
    particle_instance* p = (particle_instance*)mem, *end = p + count;

    while (p != end) {
        p->vel.y += p->gravity * dt;
        p->loc.y += p->vel.y * dt;
        p->height_vel += p->height_accel * dt;
        p->height += p->height_vel * dt;
        if (p->height > p->height_max) {
            p->height = p->height_max;
        }

        F32 yupper = p->loc.y + 0.5f * p->height;
        if (yupper < p->ymin) {
            *p = *--end;
            continue;
        }

        p->loc.x += p->vel.x * dt;
        p->loc.z += p->vel.z * dt;

        xVec4 v;
        v.x = p->loc.x;
        v.y = p->loc.y;
        v.z = p->loc.z;
#if IN_JUL19
        v.w = MAX(p->width, p->height);
#else
        v.w = p->height;
#endif

        xIF_SPHERE_VISIBLE((RwV3d&)v, v.w) {
#if IN_JUL19
            pool.next();
            if (!pool.valid()) {
                end = p;
                break;
            }

            *pool.pos = p->loc;
            *pool.color = p->color;
            pool.size->assign(p->width, p->height);
#else
            FPTANK_NEXT(pos_color_size);

            *pool_pos = p->loc;
            *(U32*)pool_color = *(U32*)&p->color;
            pool_size->assign(p->width, p->height);
#endif
        }

        p++;
    }

#if IN_JUL19
    return end - (particle_instance*)mem;
#else
    FPTANK_END(pos_color_size);
    return p - (particle_instance*)mem;
#endif
}

void zParticleGeneratorWaterfall::update(F32 dt)
{
    if (!locator.active())
        return;

    locator.update(dt);

    emitted += asset->rate * dt;
    S32 emit = emitted;
    if (emit <= 0)
        return;

    emitted -= emit;

    const zParticleSystemWaterfall::asset_data& a = *(zParticleSystemWaterfall::asset_data*)(asset + 1);
    const xMat4x3& mat = locator.get_frame();

    xVec3 vel_dir;
    if (a.flags & zParticleSystemWaterfall::asset_data::FLAG_TRANSFORM_VELOCITY)
        xMat3x3RMulVec(&vel_dir, &mat, &this->vel_dir);
    else
        vel_dir = this->vel_dir;

    F32 width_min = a.width_min;
    F32 width_delta = (1.0f / 4294967296.0f) * (a.width_max - a.width_min);
    F32 vel_min = a.vel_min;
    F32 vel_delta = (1.0f / 4294967296.0f) * (a.vel_max - a.vel_min);
    F32 vel_dir_vary = a.vel_dir_vary;
    F32 intensity_min = a.intensity_min;
    F32 intensity_delta = (1.0f / 4294967296.0f) * (a.intensity_max - intensity_min);
    F32 red = (255.99f / 255.0f) * a.color.r;
    F32 green = (255.99f / 255.0f) * a.color.g;
    F32 blue = (255.99f / 255.0f) * a.color.b;
    U8 alpha = a.color.a;
    F32 gravity = -a.gravity;
    F32 ymin = mat.pos.y - a.kill_yoffset;
    F32 height_start_min = a.height_start_min;
    F32 height_start_delta = (1.0f / 4294967296.0f) * (a.height_start_max - a.height_start_min);
    F32 height_vel = a.height_vel;
    F32 height_accel = a.height_accel;
    F32 height_max = a.height_max;

    for (; emit > 0;) {
        U8* mem;
        S32 have = xParticleBatchEmit(batch_id, emit, &mem);
        if (!have)
            break;

        zParticleSystemWaterfall::particle_instance* p = (zParticleSystemWaterfall::particle_instance*)mem, *endp = p + have;

        locator.make_locations(p, sizeof(zParticleSystemWaterfall::particle_instance), have, 0);

        for (; p != endp; p++) {
            p->width = width_min + width_delta * xrand_RandomInt32();
            p->color = g_WHITE;
            p->ymin = ymin;

            p->vel = vel_dir;
            perturb_dir(p->vel, vel_dir_vary);
            p->vel *= vel_min + vel_delta * xrand_RandomInt32();

            F32 intensity = intensity_min + intensity_delta * xrand_RandomInt32();
            p->color.r = intensity * red;
            p->color.g = intensity * green;
            p->color.b = intensity * blue;
            p->color.a = alpha;

            p->gravity = gravity;

            p->height = height_start_min + height_start_delta * xrand_RandomInt32();
            p->height_vel = height_vel;
            p->height_accel = height_accel;
            p->height_max = height_max;
        }

        emit -= have;
    }
}

void zParticleGeneratorWaterfall::create(zParticleSystemWaterfall& system, zParticleAsset& asset)
{
    zParticleGenerator::create(system, asset);
    this->system = &system;
    locator.create();

    attach_to = get_attach_entity(asset);

    xParticleBatchSystem batch;
    batch.pool_type = PGT_POS_COLOR_SIZE;
    batch.rs.texture = !asset.texture ? NULL : (RwTexture*)xSTFindAsset(asset.texture);
    batch.rs.src_blend = rwBLENDSRCALPHA;
    batch.rs.dst_blend = rwBLENDINVSRCALPHA;
    batch.rs.flags = ptank_pool::FLAG_ORDERED;
    batch.order_group = 'HOBO';
    batch.order_index = 1;
    batch.stride = sizeof(zParticleSystemWaterfall::particle_instance);
    batch.update = zParticleSystemWaterfall::update_particles;
    batch.context = NULL;

    batch_id = xPARTICLEBATCHGROUP_CREATE_SYSTEM(system.batch_group, batch);

    const zParticleSystemWaterfall::asset_data& a = *(zParticleSystemWaterfall::asset_data*)(&asset + 1);
    F32 yaw = a.vel_dir.yaw, pitch = a.vel_dir.pitch;
    F32 sy = isin(yaw), cy = icos(yaw);
    F32 sp = isin(pitch), cp = icos(pitch);
    vel_dir.assign(sy * cp, -sp, cy * cp);

    reset();
}

void zParticleGeneratorWaterfall::reset()
{
    zParticleGenerator::reset();
    emitted = 0.0f;
    locator.restart();
    locator.deactivate();
    if (flags & FLAG_ON)
        locator.activate(*asset, attach_to);
}

void zParticleGeneratorWaterfall::activate()
{
    zParticleGenerator::activate();

    locator.activate(*asset, attach_to);
}

void zParticleGeneratorWaterfall::deactivate()
{
    zParticleGenerator::deactivate();
    locator.deactivate();
}

namespace
{
    namespace tweak
    {
        namespace waterfall_mist
        {
            xTWEAKABLE F32 alpha_coeff1 = 13.88889f;
            xTWEAKABLE F32 alpha_coeff2 = -26.38889f;
            xTWEAKABLE F32 alpha_coeff3 = 12.5f;
        } // namespace waterfall_mist
    } // namespace tweak
} // namespace

zParticleGenerator* zParticleSystemWaterfallMist::create_generator(zParticleAsset& asset)
{
    zParticleGeneratorWaterfallMist* gen = new (eMemStaticType_0, 0) zParticleGeneratorWaterfallMist;
    gen->create(*this, asset);
    return gen;
}

void zParticleSystemWaterfallMist::scene_enter()
{
    batch_group.create();
}

void zParticleSystemWaterfallMist::update(F32 dt)
{
    update_generators<zParticleGeneratorWaterfallMist>(dt);
}

S32 zParticleSystemWaterfallMist::get_asset_size() const
{
    return sizeof(asset_data);
}

S32 zParticleSystemWaterfallMist::update_particles(U8* mem, S32 count, ptank_pool& apool, F32 dt, void*)
{
    ptank_pool__pos_color_size_rot& pool = (ptank_pool__pos_color_size_rot&)apool;
    F32 a1 = tweak::waterfall_mist::alpha_coeff1;
    F32 a2 = tweak::waterfall_mist::alpha_coeff2;
    F32 a3 = tweak::waterfall_mist::alpha_coeff3;

    particle_instance* p = (particle_instance*)mem, *end = p + count;

    while (p != end) {
#if IN_JUL19
        p->age += p->age_rate * dt;

        F32 t = p->age;
#else
        p->age += dt;

        F32 t = p->age * p->age_rate;
#endif
        if (t >= 1.0f) {
            *p = *--end;
            continue;
        }

        F32 age = p->age;

        xVec4 v;
        v.x = p->x + p->dx * age;
        v.y = p->y + p->dy * age;
        v.z = p->z + p->dz * age;
        v.w = p->w + p->dw * t;
        v.y += 0.5f * v.w;

        xIF_SPHERE_VISIBLE((RwV3d&)v, v.w) {
            pool.next();
            if (!pool.valid()) {
                end = p;
                break;
            }

            pool.pos->assign(v.x, v.y, v.z);
            pool.size->assign(v.w, v.w);

            *pool.color = p->color;

            F32 t2 = xsqr(t), t3 = t * t2;
            F32 alpha = a1 * t + a2 * t2 + a3 * t3;
            if (alpha < 1.0f) {
                pool.color->a = alpha * p->color.a + 0.5f;
            }

            p->rot += p->rot_vel * dt;
            if (p->rot > M_PI) p->rot -= 2.0f * M_PI;
            else if (p->rot < -M_PI) p->rot += 2.0f * M_PI;
            pool.SetRot(p->rot);
        }

        p++;
    }

    return end - (particle_instance*)mem;
}

void zParticleGeneratorWaterfallMist::update(F32 dt)
{
    if (!locator.active())
        return;

    locator.update(dt);

    emitted += asset->rate * dt;
    S32 emit = emitted;
    if (emit <= 0)
        return;

    emitted -= emit;

    const zParticleSystemWaterfallMist::asset_data& a = *(zParticleSystemWaterfallMist::asset_data*)(asset + 1);
    F32 life_min = a.life_min;
    F32 life_delta = (1.0f / 4294967296.0f) * (a.life_max - life_min);
    F32 size_birth = a.size_birth;
    F32 size_death = a.size_death;
    F32 size_vary = (1.0f / 4294967296.0f) * a.size_vary;
    F32 intensity_min = a.intensity_min;
    F32 intensity_delta = (1.0f / 4294967296.0f) * (a.intensity_max - intensity_min);
    F32 red = (255.99f / 255.0f) * a.color.r;
    F32 green = (255.99f / 255.0f) * a.color.g;
    F32 blue = (255.99f / 255.0f) * a.color.b;
    U8 alpha = a.color.a;
    F32 rot_vel_min = a.rot_vel_min;
    F32 rot_vel_delta = (1.0f / 65535.0f) * (a.rot_vel_max - rot_vel_min);
    F32 vel_min = a.vel_min;
    F32 vel_delta = (1.0f / 4294967296.0f) * (a.vel_max - vel_min);
    F32 vel_pitch_delta = (1.0f / 4294967296.0f) * a.vel_pitch_max;

    xVec3 center;
    locator.get_center(center);
    F32 cx = center.x, cz = center.z;

    for (; emit > 0;) {
        U8* mem;
        S32 have = xParticleBatchEmit(batch_id, emit, &mem);
        if (!have)
            break;

        zParticleSystemWaterfallMist::particle_instance* p = (zParticleSystemWaterfallMist::particle_instance*)mem, *endp = p + have;

        locator.make_locations(p, sizeof(zParticleSystemWaterfallMist::particle_instance), have, offsetof(zParticleSystemWaterfallMist::particle_instance, x));

        for (; p != endp; p++) {
            F32 life = life_min + life_delta * xrand_RandomInt32();
            p->age = 0.0f;
            p->age_rate = 1.0f / life;

            F32 scale = 1.0f + size_vary * xrand_RandomInt32();
            p->w = scale * size_birth;
            p->dw = scale * size_death - p->w;

            F32 intensity = intensity_min + intensity_delta * xrand_RandomInt32();
            p->color.r = intensity * red;
            p->color.g = intensity * green;
            p->color.b = intensity * blue;
            p->color.a = alpha;

            U32 rval = xrand_RandomInt32();
            p->rot = (2.0f * M_PI / 32767.0f) * (rval & 0x7FFF) - M_PI;
            p->rot_vel = (rval >> 16) * rot_vel_delta + rot_vel_min;
            if (rval & 0x8000) {
                p->rot_vel = -p->rot_vel;
            }

            F32 vel = vel_min + vel_delta * xrand_RandomInt32();
            F32 vel_pitch = vel_pitch_delta * xrand_RandomInt32();
            F32 dx = p->x - cx, dz = p->z - cz;
            F32 dist2 = xsqr(dx) + xsqr(dz);
            F32 idist = dist2 <= xsqr(0.01f) ? 0.0f : xinvsqrt(dist2);
            F32 sp = vel * isin(vel_pitch), cp = vel * icos(vel_pitch);

            p->dx = cp * dx * idist;
            p->dy = sp;
            p->dz = cp * dz * idist;
        }

        emit -= have;
    }
}

void zParticleGeneratorWaterfallMist::create(zParticleSystemWaterfallMist& system, zParticleAsset& asset)
{
    zParticleGenerator::create(system, asset);
    this->system = &system;
    locator.create();

    attach_to = get_attach_entity(asset);

    xParticleBatchSystem batch;
    batch.pool_type = PGT_POS_COLOR_SIZE_ROT;
    batch.rs.texture = !asset.texture ? NULL : (RwTexture*)xSTFindAsset(asset.texture);
    batch.rs.src_blend = rwBLENDSRCALPHA;
    batch.rs.dst_blend = rwBLENDINVSRCALPHA;
    batch.rs.flags = ptank_pool::FLAG_ORDERED;
    batch.order_group = 'HOBO';
    batch.order_index = 2;
    batch.stride = sizeof(zParticleSystemWaterfallMist::particle_instance);
    batch.update = zParticleSystemWaterfallMist::update_particles;
    batch.context = NULL;

    batch_id = xPARTICLEBATCHGROUP_CREATE_SYSTEM(system.batch_group, batch);

    reset();
}

void zParticleGeneratorWaterfallMist::reset()
{
    zParticleGenerator::reset();
    emitted = 0.0f;
    locator.restart();
    locator.deactivate();
    if (flags & FLAG_ON)
        locator.activate(*asset, attach_to);
}

void zParticleGeneratorWaterfallMist::activate()
{
    zParticleGenerator::activate();

    locator.activate(*asset, attach_to);
}

void zParticleGeneratorWaterfallMist::deactivate()
{
    zParticleGenerator::deactivate();
    locator.deactivate();
}

zParticleGenerator* zParticleSystemWaterfallSplash::create_generator(zParticleAsset& asset)
{
    zParticleGeneratorWaterfallSplash* gen = new (eMemStaticType_0, 0) zParticleGeneratorWaterfallSplash;
    gen->create(*this, asset);
    return gen;
}

void zParticleSystemWaterfallSplash::scene_enter()
{
    batch_group.create();
}

void zParticleSystemWaterfallSplash::update(F32 dt)
{
    update_generators<zParticleGeneratorWaterfallSplash>(dt);
}

S32 zParticleSystemWaterfallSplash::get_asset_size() const
{
    return sizeof(asset_data);
}

S32 zParticleSystemWaterfallSplash::update_particles(U8* mem, S32 count, ptank_pool& apool, F32 dt, void*)
{
    ptank_pool__pos_color_size_rot& pool = (ptank_pool__pos_color_size_rot&)apool;

    particle_instance* p = (particle_instance*)mem, *end = p + count;

    while (p != end) {
#if IN_JUL19
        p->age += p->age_rate * dt;

        F32 t = p->age;
#else
        p->age += dt;

        F32 t = p->age * p->age_rate;
#endif
        if (t >= 1.0f) {
            *p = *--end;
            continue;
        }

        F32 age = p->age;

        F32 y = p->y + p->dy * age + p->ay * age * age;
        F32 w = p->w + p->dw * t;
        F32 yupper = y + 0.5f * w;
        if (yupper < p->ymin) {
            *p = *--end;
            continue;
        }

        xVec4 v;
        v.x = p->x + p->dx * age;
        v.y = y;
        v.z = p->z + p->dz * age;
        v.w = w;

        xIF_SPHERE_VISIBLE((RwV3d&)v, v.w) {
            pool.next();
            if (!pool.valid()) {
                end = p;
                break;
            }

            pool.pos->assign(v.x, v.y, v.z);
            pool.size->assign(v.w, v.w);

            *pool.color = p->color;
            pool.color->a = p->color.a * (1.0f - t) + 0.5f;

            pool.SetRot(p->rot);
        }

        p++;
    }

    return end - (particle_instance*)mem;
}

void zParticleGeneratorWaterfallSplash::update(F32 dt)
{
    if (!locator.active())
        return;

    locator.update(dt);

    emitted += asset->rate * dt;
    S32 emit = emitted;
    if (emit <= 0)
        return;

    emitted -= emit;

    const zParticleSystemWaterfallSplash::asset_data& a = *(zParticleSystemWaterfallSplash::asset_data*)(asset + 1);
    const xMat4x3& mat = locator.get_frame();
    F32 life_min = a.life_min;
    F32 life_delta = (1.0f / 4294967296.0f) * (a.life_max - life_min);
    F32 size_birth = a.size_birth;
    F32 size_death = a.size_death;
    F32 size_vary = (1.0f / 4294967296.0f) * a.size_vary;
    F32 ay = -0.5f * a.gravity;
    F32 ymin = mat.pos.y - a.kill_yoffset;
    F32 intensity_min = a.intensity_min;
    F32 intensity_delta = (1.0f / 4294967296.0f) * (a.intensity_max - intensity_min);
    F32 red = (255.99f / 255.0f) * a.color.r;
    F32 green = (255.99f / 255.0f) * a.color.g;
    F32 blue = (255.99f / 255.0f) * a.color.b;
    U8 alpha = a.color.a;
    F32 vel_min = a.vel_min;
    F32 vel_delta = (1.0f / 4294967296.0f) * (a.vel_max - vel_min);
    F32 vel_pitch_min = a.vel_pitch_min;
    F32 vel_pitch_delta = (1.0f / 4294967296.0f) * (a.vel_pitch_max - a.vel_pitch_min);

    xVec3 center;
    locator.get_center(center);
    F32 cx = center.x, cz = center.z;

    for (; emit > 0;) {
        U8* mem;
        S32 have = xParticleBatchEmit(batch_id, emit, &mem);
        if (!have)
            break;

        zParticleSystemWaterfallSplash::particle_instance* p = (zParticleSystemWaterfallSplash::particle_instance*)mem, *endp = p + have;

        locator.make_locations(p, sizeof(zParticleSystemWaterfallSplash::particle_instance), have, offsetof(zParticleSystemWaterfallSplash::particle_instance, x));

        for (; p != endp; p++) {
            F32 life = life_min + life_delta * xrand_RandomInt32();
            p->age = 0.0f;
            p->age_rate = 1.0f / life;

            F32 scale = 1.0f + size_vary * xrand_RandomInt32();
            p->w = scale * size_birth;
            p->dw = scale * size_death - p->w;

            p->ay = ay;
            p->ymin = ymin;

            F32 intensity = intensity_min + intensity_delta * xrand_RandomInt32();
            p->color.r = intensity * red;
            p->color.g = intensity * green;
            p->color.b = intensity * blue;
            p->color.a = alpha;

            p->rot = (2.0f * M_PI / 4294967296.0f) * xrand_RandomInt32() - M_PI;

            F32 vel = vel_min + vel_delta * xrand_RandomInt32();
            F32 vel_pitch = vel_pitch_min + vel_pitch_delta * xrand_RandomInt32();
            F32 dx = p->x - cx, dz = p->z - cz;
            F32 dist2 = xsqr(dx) + xsqr(dz);
            F32 idist = dist2 <= xsqr(0.01f) ? 0.0f : xinvsqrt(dist2);
            F32 sp = vel * isin(vel_pitch), cp = vel * icos(vel_pitch);

            p->dx = cp * dx * idist;
            p->dy = sp;
            p->dz = cp * dz * idist;
        }

        emit -= have;
    }
}

void zParticleGeneratorWaterfallSplash::create(zParticleSystemWaterfallSplash& system, zParticleAsset& asset)
{
    zParticleGenerator::create(system, asset);
    this->system = &system;
    locator.create();

    attach_to = get_attach_entity(asset);

    xParticleBatchSystem batch;
    batch.pool_type = PGT_POS_COLOR_SIZE_ROT;
    batch.rs.texture = !asset.texture ? NULL : (RwTexture*)xSTFindAsset(asset.texture);
    batch.rs.src_blend = rwBLENDSRCALPHA;
    batch.rs.dst_blend = rwBLENDINVSRCALPHA;
    batch.rs.flags = ptank_pool::FLAG_ORDERED;
    batch.order_group = 'HOBO';
    batch.order_index = 3;
    batch.stride = sizeof(zParticleSystemWaterfallSplash::particle_instance);
    batch.update = zParticleSystemWaterfallSplash::update_particles;
    batch.context = NULL;

    batch_id = xPARTICLEBATCHGROUP_CREATE_SYSTEM(system.batch_group, batch);

    reset();
}

void zParticleGeneratorWaterfallSplash::reset()
{
    zParticleGenerator::reset();
    emitted = 0.0f;
    locator.restart();
    locator.deactivate();
    if (flags & FLAG_ON)
        locator.activate(*asset, attach_to);
}

void zParticleGeneratorWaterfallSplash::activate()
{
    zParticleGenerator::activate();

    locator.activate(*asset, attach_to);
}

void zParticleGeneratorWaterfallSplash::deactivate()
{
    zParticleGenerator::deactivate();
    locator.deactivate();
}
