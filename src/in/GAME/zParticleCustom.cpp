#include "xCommon.h"
#include "zParticleCustom.h"

#include "xCam.h"
#include "xDebugTweak.h"
#include "xFont.h"
#include "xMath.h"
#include "xParticleBatch.h"
#include "xPtankPool.h"
#include "xRand.h"
#include "xSpacePartitionTree.h"
#include "xstransvc.h"
#include "zGlobals.h"
#include "zHashes.h"

namespace
{
    namespace tweak
    {
        namespace spark
        {
            xTWEAKABLE U32 texture = HASH_spark_single2;
            xTWEAKABLE F32 glow = 1.0f;
            xTWEAKABLE F32 color_red = 1.0f;
            xTWEAKABLE F32 color_green = 1.0f;
            xTWEAKABLE F32 color_blue = 1.0f;
            xTWEAKABLE F32 color_alpha = 1.0f;
        } // namespace spark

        namespace glint
        {
            xTWEAKABLE U32 texture = HASH_spark_single2;
            xTWEAKABLE F32 glow = 1.0f;
            xTWEAKABLE F32 color_red = 1.0f;
            xTWEAKABLE F32 color_green = 1.0f;
            xTWEAKABLE F32 color_blue = 1.0f;
            xTWEAKABLE F32 color_alpha = 1.0f;
        } // namespace glint

        namespace pebble
        {
            xTWEAKABLE U32 texture = HASH_Rubble_Sprite;
            xTWEAKABLE F32 gravity = 15.0f;
            xTWEAKABLE U32 color = 0xFFFFFFFF;
            xTWEAKABLE F32 bounce_xzdamp = 0.4f;
            xTWEAKABLE F32 bounce_ydamp = 0.5f;
            xTWEAKABLE F32 bounce_kill_vel = 1.0f;
        } // namespace pebble

        namespace dust
        {
            xTWEAKABLE U32 texture = HASH_fx_bot_dust;
            xTWEAKABLE F32 growth = 3.0f;
            xTWEAKABLE F32 vel_decay = 5.0f;
            xTWEAKABLE F32 color_red = 0.5f;
            xTWEAKABLE F32 color_green = 0.5f;
            xTWEAKABLE F32 color_blue = 0.5f;
            xTWEAKABLE F32 intensity_min = 0.5f;
            xTWEAKABLE F32 intensity_max = 0.7f;
        } // namespace dust

        namespace fire_smoke
        {
            xTWEAKABLE U32 texture = HASH_ExplosionFlash_Smoke_tan_64;
            xTWEAKABLE F32 growth = 2.0f;
            xTWEAKABLE F32 color_red = 0.4f;
            xTWEAKABLE F32 color_green = 0.4f;
            xTWEAKABLE F32 color_blue = 0.4f;
            xTWEAKABLE F32 color_alpha = 1.0f;
        } // namespace fire_smoke

        void add_tweaks() {}
    } // namespace tweak

    xParticleBatchGroup particle_batch_group;

    struct
    {
        S32 spark;
        S32 glint;
        S32 pebble;
        S32 dust;
        S32 fire_smoke;
    } system_id;

    void register_particle_system(S32& system_id, ptank_group_type pool_type, U32 texture_id, U32 src_blend,
                                  U32 dst_blend, S32 order_index, S32 flags, S32 stride,
                                  xParticleBatchUpdateCallback update);

    inline void register_particle_system(S32& system_id, ptank_group_type pool_type, U32 texture_id, U32 src_blend,
                                         U32 dst_blend, S32 order_index, S32 flags, S32 stride,
                                         xParticleBatchUpdateCallback update, const char* debug_name)
    {
        register_particle_system(system_id, pool_type, texture_id, src_blend, dst_blend, order_index, flags, stride,
                                 update);
    }

    void register_particle_system(S32& system_id, ptank_group_type pool_type, U32 texture_id, U32 src_blend,
                                  U32 dst_blend, S32 order_index, S32 flags, S32 stride,
                                  xParticleBatchUpdateCallback update)
    {
        xParticleBatchSystem system;
        system.pool_type = pool_type;
        system.rs.flags = flags | ptank_pool::FLAG_ORDERED;
        system.rs.src_blend = src_blend;
        system.rs.dst_blend = dst_blend;
        system.rs.texture = texture_id == 0 ? NULL : (RwTexture*)xSTFindAsset(texture_id, NULL);
        system.order_group = 'HOBO';
        system.order_index = order_index;
        system.stride = stride;
        system.update = update;
        system.context = NULL;
        system_id = particle_batch_group.create_system(system);
    }

    struct spark_particle
    {
        F32 age;
        F32 age_rate;
        F32 size;
        xVec3 loc;
        xVec3 vel;
    };

    S32 update_spark_particles(U8* mem, S32 count, ptank_pool& apool, F32 dt, void*)
    {
        FPTANK_BEGIN(pos_color_size, apool);

        F32 base_glow = 255.9f * tweak::spark::glow;
        F32 base_red = 255.9f * tweak::spark::color_red * tweak::spark::color_alpha;
        F32 base_green = 255.9f * tweak::spark::color_green * tweak::spark::color_alpha;
        F32 base_blue = 255.9f * tweak::spark::color_blue * tweak::spark::color_alpha;

        spark_particle* p = (spark_particle*)mem, *end = p + count;
        while (p != end) {
            p->age += dt;

            F32 age1 = p->age;
            F32 t1 = age1 * p->age_rate;
            if (t1 >= 1.0f) {
                end--;
                *p = *end;
                continue;
            }

            F32 age2 = age1 * age1;

            xVec4 loc;
            loc.x = p->loc.x + p->vel.x * age1;
            loc.y = p->loc.y + p->vel.y * age1 + -10.0f * age2;
            loc.z = p->loc.z + p->vel.z * age1;
            loc.w = p->size;

            xIF_SPHERE_VISIBLE((RwV3d&)loc, loc.w) {
                FPTANK_NEXT(pos_color_size);

                F32 it1 = 1.0f - t1;
                F32 red = base_red * it1;
                F32 green = base_green * it1;
                F32 blue = base_blue * it1;
                F32 glow = base_glow * it1;

                *(U32*)pool_color = (U32)glow + ((U32)blue << 8) + ((U32)green << 16) + ((U32)red << 24);
                *pool_pos = (xVec3&)loc;
                pool_size->assign(loc.w);
            }

            p++;
        }

        FPTANK_END(pos_color_size);
        return p - (spark_particle*)mem;
    }
} // namespace

void zParticleCustomEmitSpark(const xVec3* loc, const xVec3* vel, S32 amount, F32 life_min, F32 life_range,
                              F32 size_min, F32 size_range, F32 dt)
{
    life_range *= 1.0f / 4294967296.0f;
    size_range *= 1.0f / 4294967296.0f;
    F32 age = 0.0f;
    F32 dage = dt / amount;

    while (amount > 0) {
        U8* mem;
        S32 have = xParticleBatchEmit(system_id.spark, amount, &mem);
        if (!have)
            break;

        spark_particle* p = (spark_particle*)mem;
        spark_particle* endp = p + have;
        for (; p != endp; p++) {
            F32 life = life_min + life_range * xrand_RandomInt32();
            p->size = size_min + size_range * xrand_RandomInt32();
            p->age = age;
            p->age_rate = 1.0f / life;
            p->loc = *loc;
            p->vel = *vel;
            loc++;
            vel++;
            age += dage;
        }

        amount -= have;
    }
}

namespace
{
    struct glint_particle
    {
        F32 age;
        F32 age_rate;
        F32 length;
        F32 length_vel;
        F32 length_clamp;
        F32 width;
        xVec3 loc;
        xVec3 vel;
    };

    S32 update_glint_particles(U8* mem, S32 count, ptank_pool& apool, F32 dt, void*)
    {
        FPTANK_BEGIN(color_mat, apool);

        const xMat4x3& cam_mat = *(xMat4x3*)RwFrameGetMatrix(RwCameraGetFrame(globals.screen->icam));
        F32 Ax = cam_mat.at.x, Ay = cam_mat.at.y, Az = cam_mat.at.z;

        F32 base_glow = 255.9f * tweak::glint::glow;
        F32 base_red = 255.9f * tweak::glint::color_red * tweak::glint::color_alpha;
        F32 base_green = 255.9f * tweak::glint::color_green * tweak::glint::color_alpha;
        F32 base_blue = 255.9f * tweak::glint::color_blue * tweak::glint::color_alpha;

        glint_particle* p = (glint_particle*)mem, *end = p + count;
        while (p != end) {
            p->age += dt;

            F32 age1 = p->age;
            F32 t1 = age1 * p->age_rate;
            if (t1 >= 1.0f) {
                end--;
                *p = *end;
                continue;
            }

            F32 length = p->length + p->length_vel * age1;
            if (length > p->length_clamp)
                length = p->length_clamp;

            F32 Vx = p->vel.x, Vy = p->vel.y, Vz = p->vel.z;

            F32 Vmag2 = Vx * Vx + Vy * Vy + Vz * Vz;
            F32 Uscale = length * (Vmag2 < EPSILON ? 0.0f : xinvsqrt(Vmag2));
            F32 Ux = Vx * Uscale;
            F32 Uy = Vy * Uscale;
            F32 Uz = Vz * Uscale;

            F32 age2 = age1 * age1;

            xVec4 loc;
            loc.x = p->loc.x + Vx * age1 - 0.5f * Ux;
            loc.y = p->loc.y + Vy * age1 + -10.0f * age2 - 0.5f * Uy;
            loc.z = p->loc.z + Vz * age1 - 0.5f * Uz;
            loc.w = 0.5f * length;

            xIF_SPHERE_VISIBLE((RwV3d&)loc, loc.w) {
                FPTANK_NEXT(color_mat);

                F32 it1 = 1.0f - t1;
                F32 red = base_red * it1;
                F32 green = base_green * it1;
                F32 blue = base_blue * it1;
                F32 glow = base_glow * it1;
                *(U32*)pool_color = (U32)glow + ((U32)blue << 8) + ((U32)green << 16) + ((U32)red << 24);

                F32 Rx = Vy * Az - Ay * Vz, Ry = Vz * Ax - Az * Vx, Rz = Vx * Ay - Ax * Vy;

                F32 Rmag2 = Rx * Rx + Ry * Ry + Rz * Rz;
                F32 Rscale = p->width * (Rmag2 < EPSILON ? 0.0f : xinvsqrt(Rmag2));

                pool_mat->right.assign(Rx * Rscale, Ry * Rscale, Rz * Rscale);
                pool_mat->up.assign(Ux, Uy, Uz);
                pool_mat->pos = (xVec3&)loc;
            }

            p++;
        }

        FPTANK_END(color_mat);
        return p - (glint_particle*)mem;
    }
} // namespace

void zParticleCustomEmitGlint(const xVec3* loc, const xVec3* vel, const F32* length_vel, S32 amount, F32 life_min,
                              F32 life_range, F32 width_min, F32 width_range, F32 length_min, F32 length_range,
                              F32 length_clamp_min, F32 length_clamp_range, F32 dt)
{
    life_range *= 1.0f / 4294967296.0f;
    width_range *= 1.0f / 4294967296.0f;
    length_range *= 1.0f / 4294967296.0f;
    length_clamp_range *= 1.0f / 4294967296.0f;
    F32 age = 0.0f;
    F32 dage = dt / amount;

    while (amount > 0) {
        U8* mem;
        S32 have = xParticleBatchEmit(system_id.glint, amount, &mem);
        if (!have)
            break;

        glint_particle* p = (glint_particle*)mem;
        glint_particle* endp = p + have;
        for (; p != endp; p++) {
            F32 life = life_min + life_range * xrand_RandomInt32();
            p->width = width_min + width_range * xrand_RandomInt32();
            p->age = age;
            p->age_rate = 1.0f / life;
            p->loc = *loc;
            p->vel = *vel;
            p->length_vel = *length_vel;
            F32 rlen = xrand_RandomInt32();
            p->length = length_min + length_range * rlen;
            p->length_clamp = length_clamp_min + length_clamp_range * rlen;

            age += dage; loc++; vel++; length_vel++;
        }

        amount -= have;
    }
}

namespace
{
    struct pebble_particle
    {
        xVec3 loc;
        xVec3 vel;
        F32 size;
        F32 plane_y;
    };

    S32 update_pebble_particles(U8* mem, S32 count, ptank_pool& apool, F32 dt, void*)
    {
        FPTANK_BEGIN(pos_color_size, apool);
        pebble_particle* p = (pebble_particle*)mem, *end = p + count;
        while (p != end) {
            F32 oldy = p->loc.y;
            p->loc.x += p->vel.x * dt;
            p->loc.y += p->vel.y * dt + -0.5f * tweak::pebble::gravity * (dt * dt);
            p->loc.z += p->vel.z * dt;

            F32 dv = -tweak::pebble::gravity * dt;
            p->vel.y += dv;

            F32 asize = xabs(p->size);
            F32 plane_y = p->plane_y;
            F32 under = plane_y - p->loc.y;
            if (under >= 0.0f) {
                if (oldy < plane_y) {
                    if (under >= asize) {
                        end--;
                        *p = *end;
                        continue;
                    }
                } else if (p->vel.y < 0.0f) {
                    p->vel.x *= tweak::pebble::bounce_xzdamp;
                    p->vel.y *= -tweak::pebble::bounce_ydamp;
                    p->vel.z *= tweak::pebble::bounce_xzdamp;
                    if (p->vel.y < tweak::pebble::bounce_kill_vel - dv)
                        p->vel.y = 0.0f;
                    else
                        p->loc.y = plane_y;
                } else {
                    p->loc.y = plane_y;
                }
            }

            xVec4 loc;
            loc.x = p->loc.x;
            loc.y = p->loc.y + 0.5f * asize;
            loc.z = p->loc.z;
            loc.w = asize;

            xIF_SPHERE_VISIBLE((RwV3d&)loc, loc.w) {
                FPTANK_NEXT(pos_color_size);

                *(U32*)pool_color = tweak::pebble::color;
                *pool_pos = (xVec3&)loc;
                pool_size->assign(p->size, asize);
            }

            p++;
        }

        FPTANK_END(pos_color_size);
        return p - (pebble_particle*)mem;
    }
} // namespace

void zParticleCustomEmitPebble(const xVec3* loc, const xVec3* vel, S32 amount, F32 plane_y, F32 size_min,
                               F32 size_range, F32 dt)
{
    size_range *= 1.0f / 4294967296.0f;
    F32 age = 0.0f, dage = dt / amount;

    while (amount > 0) {
        U8* mem;
        S32 have = xParticleBatchEmit(system_id.pebble, amount, &mem);
        if (!have)
            break;

        pebble_particle* p = (pebble_particle*)mem, *endp = p + have;
        for (; p != endp; p++, loc++, vel++) {
            U32 rsize = xrand_RandomInt32();
            p->plane_y = plane_y;
            p->size = size_min + size_range * rsize;
            if (rsize & 0x1)
                p->size = -p->size;

            p->loc = *loc;
            p->vel = *vel;
            p->loc.x = loc->x + vel->x * age;
            p->loc.y = loc->y + vel->y * age + -0.5f * tweak::pebble::gravity * (age * age);
            p->loc.z = loc->z + vel->z * age;
            p->vel.x = vel->x;
            p->vel.y = vel->y + -tweak::pebble::gravity * dt;
            p->vel.z = vel->z;
            if (p->loc.y < plane_y)
                p->loc.y = plane_y;

            age += dage;
        }

        amount -= have;
    }
}

namespace
{
    struct dust_particle
    {
        F32 age;
        F32 age_rate;
        F32 size;
        F32 scale_yoffset;
        xVec3 loc;
        xVec3 vel;
        xColor color;
        U8 frame;
        U8 pad1;
        S8 xflip;
        S8 yflip;
    };

    F32 dust_vel_decay;

    void pre_update_dust_particles(F32 dt)
    {
        dust_vel_decay = xexp(-tweak::dust::vel_decay * dt);
    }

    S32 update_dust_particles(U8* mem, S32 count, ptank_pool& apool, F32 dt, void*)
    {
        FPTANK_BEGIN(pos_color_size_uv2, apool);

        F32 growth = tweak::dust::growth - 1.0f;
        F32 vel_decay = dust_vel_decay;
        dust_particle* p = (dust_particle*)mem, *end = p + count;
        while (p != end) {
            p->age += dt;

            F32 t1 = p->age * p->age_rate;
            if (t1 >= 1.0f) {
                end--;
                *p = *end;
                continue;
            }

            p->vel *= vel_decay;
            p->loc.x += p->vel.x * dt;
            p->loc.y += p->vel.y * dt;
            p->loc.z += p->vel.z * dt;

            F32 size = p->size + growth * (p->size * t1);

            xVec4 loc;
            loc.x = p->loc.x;
            loc.y = p->loc.y + p->scale_yoffset * size;
            loc.z = p->loc.z;
            loc.w = size;

            xIF_SPHERE_VISIBLE((RwV3d&)loc, loc.w) {
                FPTANK_NEXT(pos_color_size_uv2);

                *(U32*)pool_color = *(U32*)&p->color;

                F32 t2 = t1 * t1;
                F32 t3 = t1 * t2;
                F32 max_alpha = p->color.a, alpha = max_alpha * (17.77778f * t1 + -30.66667f * t2 + 12.88889f * t3);
                if (alpha < max_alpha)
                    pool_color->a = (U8)(alpha + 0.5f);

                *pool_pos = (xVec3&)loc;
                pool_size->assign(size * p->xflip, size * p->yflip);

                F32 u = 0.5f * (p->frame & 0x1);
                F32 v = 0.25f * (p->frame & 0x2);
                pool_uv[0].assign(u, v);
                pool_uv[1].assign(u + 0.5f, v + 0.5f);
            }

            p++;
        }

        FPTANK_END(pos_color_size_uv2);
        return p - (dust_particle*)mem;
    }
} // namespace

void zParticleCustomEmitDust(const xVec3* loc, const xVec3* vel, S32 amount, F32 alpha, F32 life_min, F32 life_range,
                             F32 size_min, F32 size_range, F32 scale_yoffset, F32 dt)
{
    F32 base_red = 255.9f * tweak::dust::color_red;
    F32 base_green = 255.9f * tweak::dust::color_green;
    F32 base_blue = 255.9f * tweak::dust::color_blue;
    U32 ualpha = 255.9f * alpha;
    life_range *= 1.0f / 4294967296.0f;
    size_range *= 1.0f / 4294967296.0f;
    F32 intensity_range = (tweak::dust::intensity_max - tweak::dust::intensity_min) * (1.0f / 4294967296.0f);
    F32 age = 0.0f, dage = dt / amount;

    while (amount > 0) {
        U8* mem;
        S32 have = xParticleBatchEmit(system_id.dust, amount, &mem);
        if (!have)
            break;

        dust_particle* p = (dust_particle*)mem, *endp = p + have;
        for (; p != endp; p++) {
            F32 life = life_min + life_range * xrand_RandomInt32();
            p->size = size_min + size_range * xrand_RandomInt32();
            p->age = age;
            p->age_rate = 1.0f / life;
            p->scale_yoffset = scale_yoffset;
            p->vel = *vel;
            p->loc.x = loc->x + vel->x * age;
            p->loc.y = loc->y + vel->y * age;
            p->loc.z = loc->z + vel->z * age;

            U32 rval = xrand_RandomInt32();
            F32 intensity = tweak::dust::intensity_min + intensity_range * rval;
            F32 red = base_red * intensity;
            F32 green = base_green * intensity;
            F32 blue = base_blue * intensity;
            *(U32*)&p->color = ualpha + ((U32)blue << 8) + ((U32)green << 16) + ((U32)red << 24);
            p->frame = rval & 0x3;
            p->xflip = 1 - ((rval >> 1) & 0x2);
            p->yflip = 1 - ((rval >> 2) & 0x2);

            age += dage; loc++; vel++;
        }

        amount -= have;
    }
}

namespace
{
    struct fire_smoke_particle
    {
        F32 age;
        F32 age_rate;
        F32 size;
        xVec3 loc;
        xVec3 vel;
        S8 xflip;
        S8 yflip;
        U8 pad1;
        U8 pad2;
    };

    S32 update_fire_smoke_particles(U8* mem, S32 count, ptank_pool& apool, F32 dt, void*)
    {
        FPTANK_BEGIN(pos_color_size, apool);

        const F32 growth = tweak::fire_smoke::growth - 1.0f;
        const F32 base_red = 255.9f * tweak::fire_smoke::color_red;
        const F32 base_green = 255.9f * tweak::fire_smoke::color_green;
        const F32 base_blue = 255.9f * tweak::fire_smoke::color_blue;
        const F32 base_alpha = 255.9f * tweak::fire_smoke::color_alpha;

        const F32 a1 = 8.067227f * base_alpha, a2 = -14.789916f * base_alpha, a3 = 6.722689f * base_alpha;

        const U32 color = ((U32)base_blue << 8) + ((U32)base_green << 16) + ((U32)base_red << 24);

        fire_smoke_particle* p = (fire_smoke_particle*)mem;
        fire_smoke_particle* end = p + count;
        while (p != end) {
            p->age += dt;
            F32 age1 = p->age;
            F32 t1 = age1 * p->age_rate;
            if (t1 >= 1.0f) {
                end--;
                *p = *end;
                continue;
            }

            F32 age2 = age1 * age1;
            F32 size = p->size + growth * (p->size * t1);
            xVec4 loc;
            loc.x = p->loc.x + p->vel.x * age1;
            loc.y = p->loc.y + p->vel.y * age1;
            loc.z = p->loc.z + p->vel.z * age1;
            loc.w = size;

            xIF_SPHERE_VISIBLE((RwV3d&)loc, loc.w) {
                FPTANK_NEXT(pos_color_size);

                F32 t2 = t1 * t1;
                F32 t3 = t1 * t2, alpha = a1 * t1 + a2 * t2 + a3 * t3;
                if (alpha > base_alpha)
                    alpha = base_alpha;
                *(U32*)pool_color = color | (S32)alpha;

                *pool_pos = (xVec3&)loc;
                pool_size->assign(size * p->xflip, size * p->yflip);
            }

            p++;
        }

        FPTANK_END(pos_color_size);
        return p - (fire_smoke_particle*)mem;
    }
} // namespace

void zParticleCustomEmitFireSmoke(const xVec3* loc, const xVec3* vel, S32 amount, F32 life_min, F32 life_range,
                                  F32 size_min, F32 size_range, F32 dt)
{
    life_range *= 1.0f / 4294967296.0f;
    size_range *= 1.0f / 4294967296.0f;

    F32 age = 0.0f;
    F32 dage = dt / amount;
    while (amount > 0) {
        U8* mem;
        S32 have = xParticleBatchEmit(system_id.fire_smoke, amount, &mem);
        if (!have)
            break;

        fire_smoke_particle* p = (fire_smoke_particle*)mem;
        fire_smoke_particle* endp = p + have;
        for (; p != endp; p++) {
            F32 life = life_min + life_range * xrand_RandomInt32();
            p->size = size_min + size_range * xrand_RandomInt32();
            p->age = age;
            p->age_rate = 1.0f / life;
            p->vel = *vel;
            p->loc.x = loc->x + vel->x * age;
            p->loc.y = loc->y + vel->y * age;
            p->loc.z = loc->z + vel->z * age;
            U32 rval = xrand_RandomInt32();
            p->xflip = 1 - ((rval >> 1) & 0x2);
            p->yflip = 1 - ((rval >> 2) & 0x2);

            age += dage; loc++; vel++;
        }

        amount -= have;
    }
}

void zParticleCustomSceneEnter()
{
    particle_batch_group.create();

    register_particle_system(system_id.spark, PGT_POS_COLOR_SIZE, tweak::spark::texture, rwBLENDONE, rwBLENDONE, 8,
                             ptank_pool::FLAG_BRIGHT, sizeof(spark_particle), update_spark_particles, "spark");
    register_particle_system(system_id.glint, PGT_COLOR_MAT, tweak::glint::texture, rwBLENDONE, rwBLENDONE, 8,
                             ptank_pool::FLAG_BRIGHT, sizeof(glint_particle), update_glint_particles, "glint");
    register_particle_system(system_id.pebble, PGT_POS_COLOR_SIZE, tweak::pebble::texture, rwBLENDSRCALPHA,
                             rwBLENDINVSRCALPHA, 0, ptank_pool::FLAG_ZWRITE, sizeof(pebble_particle),
                             update_pebble_particles, "pebble");
    register_particle_system(system_id.dust, PGT_POS_COLOR_SIZE_UV2, tweak::dust::texture, rwBLENDSRCALPHA,
                             rwBLENDINVSRCALPHA, 6, 0, sizeof(dust_particle), update_dust_particles, "dust");
    register_particle_system(system_id.fire_smoke, PGT_POS_COLOR_SIZE, tweak::fire_smoke::texture, rwBLENDSRCALPHA,
                             rwBLENDINVSRCALPHA, 6, 0, sizeof(fire_smoke_particle), update_fire_smoke_particles,
                             "fire_smoke");

    tweak::add_tweaks();
}

void zParticleCustomUpdate(F32 dt)
{
    pre_update_dust_particles(dt);
}
