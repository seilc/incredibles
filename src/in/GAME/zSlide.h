#ifndef ZSLIDE_H
#define ZSLIDE_H

#include "xEnt.h"

struct zParticleExtended
{
    U32 unk0;
    // GUESSED NAMES
    F32 dt;
    F32 mass;
    xVec3 pos;
    xVec3 vel;
    xVec3 motion;
    xVec3 forces;
    xVec3 impulse;

    void ZeroImpulse()
    {
        impulse.x = impulse.y = impulse.z = 0.0f;
    }
};

struct zParticle : zParticleExtended
{
    xVec3 accel; // GUESSED NAME
    F32 unk54;

    F32 InvMass() const
    {
        return 1.0f / mass;
    }

    xVec3& GetForces()
    {
        return forces;
    }

    void ComputeForces()
    {
        forces = impulse * mass / dt;
        ZeroImpulse();
    }

    // GUESSED NAMES: args
    void GetNonImpulseAccel(xVec3& a)
    {
        a = accel;
    }

    // GUESSED NAMES: args, locals
    void GetAirMotion(xVec3& out)
    {
        ComputeForces();
        xVec3 force = GetForces();
        if (force.x || force.y || force.z) {
            xVec3 a = force * InvMass();
            vel += a * dt;
        }
        xVec3 g;
        GetNonImpulseAccel(g);
        out = (vel + g * dt * 0.5f) * dt;
        motion = out;
        vel += g * dt;
    }
};

struct zActor : zParticle
{
    // GUESSED NAMES
    xVec3 projectedForce;
    xVec3 normal;
    xVec3 contactNormal;
    F32 airTime;
    bool active;

    U8 unk84[0xC];
    xVec3 lastContactNormal; // GUESSED NAME
    U8 unk9C[0x18];
    // GUESSED NAMES
    F32 forceScale;
    S32 state;

    zActor()
    {
        active = false;
        Init();
    }

    void Init()
    {
        Reset();
    }

    void Reset()
    {
        vel.x = vel.y = vel.z = 0.0f;
        pos.x = pos.y = pos.z = 0.0f;
        forces.x = forces.y = forces.z = 0.0f;
        projectedForce.x = projectedForce.y = projectedForce.z = 0.0f;
        normal.x = 0.0f;
        normal.y = 0.0f;
        normal.z = 1.0f;
        accel.x = 0.0f;
        accel.y = -9.8f;
        accel.z = 0.0f;
        impulse.x = impulse.y = impulse.z = 0.0f;
        mass = 120.0f;
        dt = 0.0f;
        state = 1;
        unk54 = 1.0f;
        forceScale = 1.0f;
        motion = vel;
    }

    // GUESSED NAMES: args, locals
    void GetMotion(xVec3& out)
    {
        xVec3 dv = GetProjectedForce() * InvMass() * dt;
        vel += dv;
        GetProjectedVector(&vel, normal, vel);
        xVec3 g;
        g.x = g.y = g.z = 0.0f;
        GetNonImpulseAccel(g);
        out = (vel + g * 0.5f * dt) * dt;
        motion = out;
        vel += g * dt;
    }

    // GUESSED NAMES: args
    void GetProjectedVector(xVec3* out, const xVec3& n, const xVec3& v)
    {
        *out = v - n * xVec3Dot(&v, &n);
    }

    // GUESSED NAMES: locals
    xVec3& GetProjectedForce()
    {
        ComputeForces();
        xVec3 force = GetForces();
        projectedForce.x = projectedForce.y = projectedForce.z = 0.0f;
        if (force.x || force.y || force.z) {
            F32 mag = force.length();
            xVec3Normalize(&force, &force);
            mag *= std::sinf(xacos(xVec3Dot(force.x, force.y, force.z, normal.x, normal.y, normal.z)));
            GetProjectedVector(&projectedForce, normal, force);
            mag *= forceScale;
            SetVectorLength(projectedForce, mag);
        }
        return projectedForce;
    }

    // GUESSED NAMES: args
    void SetVectorLength(xVec3& v, F32 len)
    {
        xVec3Normalize(&v, &v);
        v *= len;
    }
};

struct zSlideConstraints
{
    // GUESSED NAMES
    F32 maxSpeed;
    F32 minSpeed;
    F32 pushSpeed;
    F32 minFwdInput;
    F32 pushAccel;
    F32 wallCos;
    F32 accelScale;
    F32 unk1C;
    F32 maxSlopeCos;
    F32 unk24;
    F32 unk28;
    F32 impulseScale;

    zSlideConstraints()
    {
        Init();
    }

    void Init();
};

struct zSlide
{
    U8 unk0[0x14];
    // GUESSED NAMES
    zSlideConstraints constraints;
    bool steep;

    zSlide();

    void Update(xEnt* ent, F32 x, F32 z, F32, zActor* actor);
    bool Move(xEnt* ent, F32 dt, zActor* actor, S32&, bool);
};

void zJumpOnSlide(xEnt* ent, zActor* actor);

#endif
