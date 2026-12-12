#ifndef ZPARTICLEFXCOMMON_H
#define ZPARTICLEFXCOMMON_H

#include "xMath.h"
#include "xMath2.h"
#include "xMath3.h"
#include "xPtankPool.h"
#include "xRand.h"

class zParticleBase
{
public:
    struct EmitState
    {
    };

    xVec3 position;
    F32 radius;

    void emit(EmitState&) {}
    void emit_uv(EmitState&) {}
    void update_position(F32) {}
    void update_radius(F32) {}
};

template <class PoolT, class Base>
class zParticlePoolType : public Base
{
public:
    typedef PoolT pool_type;

    void update_render(pool_type* pool)
    {
        *pool->pos = position;
        pool->size->assign(radius);
    }

    void update_uv(F32, pool_type*) {}
};

template <class Base>
class zParticleRadiusConst : public Base
{
public:
    struct EmitState : Base::EmitState
    {
        F32 radius;
    };

    void emit(EmitState& emit_state)
    {
        radius = emit_state.radius;
        Base::emit(emit_state);
    }
};

template <class Base>
class zParticleRadiusPercent : public Base
{
public:
    struct EmitState : Base::EmitState
    {
        F32 radius_start;
        F32 radius_end;
    };

    F32 radius_start;
    F32 radius_delta;

    void emit(EmitState& emit_state)
    {
        radius_start = emit_state.radius_start;
        radius_delta = emit_state.radius_end - emit_state.radius_start;
        Base::emit(emit_state);
    }

    void update_radius(F32 percent)
    {
        radius = radius_delta * percent + radius_start;
    }
};

template <class Base>
class zParticleColorWhiteFadeOut : public Base
{
public:
    void update_render(typename Base::pool_type* pool)
    {
        pool->color->r = 0xFF;
        pool->color->g = 0xFF;
        pool->color->b = 0xFF;
        pool->color->a = (U8)(255.0f * (1.0f - time_elapsed / lifetime));
        Base::update_render(pool);
    }
};

template <class Base>
class zParticleColorWhiteOpaque : public Base
{
public:
    void update_render(typename Base::pool_type* pool)
    {
        pool->color->r = 0xFF;
        pool->color->g = 0xFF;
        pool->color->b = 0xFF;
        pool->color->a = 0xFF;
        Base::update_render(pool);
    }
};

template <class Base>
class zParticleColorToBlackFadeOut : public Base
{
public:
    struct EmitState : Base::EmitState
    {
        F32 initial_color;
        F32 initial_alpha;
    };

    F32 initial_color;
    F32 initial_alpha;

    void emit(EmitState& emit_state)
    {
        initial_color = emit_state.initial_color;
        initial_alpha = emit_state.initial_alpha;
        Base::emit(emit_state);
    }

    void update_render(typename Base::pool_type* pool)
    {
        F32 percent = 1.0f - time_elapsed / lifetime;

        pool->color->r = (U8)(initial_color * percent);
        pool->color->g = pool->color->r;
        pool->color->b = pool->color->r;
        pool->color->a = (U8)(initial_alpha * percent);
        Base::update_render(pool);
    }
};

template <class Base>
class zParticleMoverLinearDecel : public Base
{
public:
    struct EmitState : Base::EmitState
    {
        xVec3 travel_dir;
        xVec3 start;
        F32 life;
        F32 life_rand;
        F32 dist;
        F32 dist_rand;
    };

    xVec3 start;
    xVec3 dir;
    F32 time_elapsed;
    F32 lifetime;
    F32 A;
    F32 B;

    void emit(EmitState& emit_state)
    {
        start = emit_state.start;
        dir = emit_state.travel_dir;

        lifetime = emit_state.life_rand * xurand() + emit_state.life;

        if (lifetime < 0.01f) {
            lifetime = 0.01f;
        }

        time_elapsed = 0.0f;

        F32 dist = emit_state.dist_rand * xurand() + emit_state.dist;

        A = 1.5f * dist / lifetime;
        B = -dist / (2.0f * lifetime * lifetime * lifetime);

        Base::emit(emit_state);
    }

    bool update_position(F32 dt)
    {
        time_elapsed += dt;

        if (time_elapsed > lifetime) {
            return true;
        }

        xVec3AddScaled(position, start, dir, time_elapsed * (B * xsqr(time_elapsed) + A));

        update_radius(time_elapsed / lifetime);

        Base::update_position(dt);

        return false;
    }
};

template <class Base>
class zParticleMoverLinearVel : public Base
{
public:
    struct EmitState : Base::EmitState
    {
        xVec3 travel_dir;
        xVec3 start;
        F32 life;
        F32 life_rand;
        F32 vel;
        F32 vel_rand;
    };

    xVec3 start;
    xVec3 velocity;
    F32 time_elapsed;
    F32 lifetime;

    void emit(EmitState& emit_state)
    {
        start = emit_state.start;
        xVec3SMul(velocity, emit_state.travel_dir, emit_state.vel_rand * xurand() + emit_state.vel);

        lifetime = emit_state.life_rand * xurand() + emit_state.life;

        if (lifetime < 0.01f) {
            lifetime = 0.01f;
        }

        time_elapsed = 0.0f;

        Base::emit(emit_state);
    }

    bool update_position(F32 dt)
    {
        time_elapsed += dt;

        if (time_elapsed > lifetime) {
            return true;
        }

        xVec3AddScaled(position, start, velocity, time_elapsed);

        update_radius(time_elapsed / lifetime);

        Base::update_position(dt);

        return false;
    }
};

template <class Base>
class zParticleMoverGravity : public Base
{
public:
    struct EmitState : Base::EmitState
    {
        xVec3 travel_dir;
        F32 vel;
        F32 vel_rand;
        xVec3 start;
        F32 life;
        F32 life_rand;
        F32 gravity;
    };

    xVec3 start;
    xVec3 vel0;
    F32 time_elapsed;
    F32 lifetime;
    F32 A;

    void emit(EmitState& emit_state)
    {
        start = emit_state.start;
        xVec3SMul(vel0, emit_state.travel_dir, emit_state.vel_rand * xurand() + emit_state.vel);

        lifetime = emit_state.life_rand * xurand() + emit_state.life;

        if (lifetime < 0.01f) {
            lifetime = 0.01f;
        }

        time_elapsed = 0.0f;
        A = 0.5f * emit_state.gravity;

        Base::emit(emit_state);
    }

    bool update_position(F32 dt)
    {
        time_elapsed += dt;

        if (time_elapsed > lifetime) {
            return true;
        }

        position.x = vel0.x * time_elapsed + start.x;
        position.z = vel0.z * time_elapsed + start.z;
        position.y = time_elapsed * (A * time_elapsed + vel0.y) + start.y;

        update_radius(time_elapsed / lifetime);

        Base::update_position(dt);

        return false;
    }
};

template <class Base>
class zParticleEmitterConeSurface : public Base
{
public:
    struct EmitState : Base::EmitState
    {
        xVec3 dir;
        xVec3 plane_x;
        xVec3 plane_y;
        F32 out;
        F32 out_rand;
    };

    void emit(EmitState& emit_state)
    {
        F32 angle = 2.0f * M_PI * (xurand() - 0.5f);

        xVec3ScaleC(emit_state.travel_dir, emit_state.plane_x, icos(angle));
        xVec3AddScaled(emit_state.travel_dir, emit_state.plane_y, isin(angle));
        xVec3AddScaled(emit_state.travel_dir, emit_state.dir, emit_state.out_rand * xurand() + emit_state.out);

        Base::emit(emit_state);
    }
};

template <class Base>
class zParticleEmitterConeVolume : public Base
{
public:
    struct EmitState : Base::EmitState
    {
        xVec3 dir;
        F32 dir_random;
    };

    void emit(EmitState& emit_state)
    {
        emit_state.travel_dir = emit_state.dir;
        emit_state.travel_dir.x += emit_state.dir_random * (xurand() - 0.5f);
        emit_state.travel_dir.y += emit_state.dir_random * (xurand() - 0.5f);
        emit_state.travel_dir.z += emit_state.dir_random * (xurand() - 0.5f);

        Base::emit(emit_state);
    }
};

template <S32 TILES_U, S32 TILES_V, class Base>
class zParticleUVStaticTile : public Base
{
public:
    F32 u;
    F32 v;

    void emit_uv(typename Base::EmitState&)
    {
        u = (S32)(TILES_U * xurand() - 0.001f) / (F32)TILES_U;
        v = (S32)(TILES_V * xurand() - 0.001f) / (F32)TILES_V;
    }

    void update_uv(F32, typename Base::pool_type* pool)
    {
        pool->uv[0].assign(u, v);
        pool->uv[1].assign(u + 1.0f / TILES_U, v + 1.0f / TILES_V);
    }
};

void zParticleFXCommon_SceneInit();
#if IN_JUL19
void zParticleFXCommon_EmitEnergyPulse(F32 num_particles, const xVec3& pos, const xVec3& dir, F32 base_radius, F32 base_time, F32 base_rise);
#else
void zParticleFXCommon_EmitEnergyPulse(F32 num_particles, const xVec3& pos, const xVec3& dir, F32 base_radius, F32 base_time, F32 base_rise, F32 radius);
#endif
void zParticleFXCommon_EmitRubble(F32 num_particles, const xVec3& pos, const xVec3& normal, F32 vel, F32 gravity, F32 angle, F32 lifetime, F32 start_radius, F32 end_radius);
void zParticleFXCommon_EmitFlameCone(F32 num_particles, const xVec3& pos, const xVec3& normal, F32 vel, F32 angle, F32 lifetime);
void zParticleFXCommon_EmitLavaDrip(F32& num_particles, const xVec3& pos, const xVec3& normal, F32 lifetime);
void zParticleFXCommon_EmitSparks(F32 num_particles, const xVec3& pos, const xVec3& normal, F32 vel_min, F32 vel_vary, F32 gravity, F32 angle, F32 life_min, F32 life_vary);

#endif
