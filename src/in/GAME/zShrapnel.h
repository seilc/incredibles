#ifndef ZSHRAPNEL_H
#define ZSHRAPNEL_H

#include "zShrapnelAsset.h"
#include "xCollide.h"
#include "xParEmitter.h"
#include "zExplosion.h"
#include "zLightning.h"

struct xCurveAsset;

struct zFragBone
{
    S32 index;
    xVec3 offset;
};

enum zFragLocType
{
    eFragLocBone,
    eFragLocBoneUpdated,
    eFragLocBoneLocal,
    eFragLocBoneLocalUpdated,
    eFragLocTag,
    eFragLocTagUpdated,
    eFragLocCount,
    eFragLocForceSize = FORCEENUMSIZEINT
};

union zFragLocInfo
{
    zFragBone bone;
    xModelTag tag;
};

struct zFragLocation
{
    zFragLocType type;
    zFragLocInfo info;
    F32 rand_radius;
};

struct zFragProjectileAsset : zFragAsset
{
    U32 modelInfoID;
    RpAtomic* modelFile;
    zFragLocation launch;
    zFragLocation vel;
    zFragLocation velPlusMinus;
    zFragLocation rot;
    zFragLocation rotPlusMinus;
    F32 bounce;
    S32 maxBounces;
    U32 flags;
    U32 childID;
    zShrapnelAsset* child;
    F32 minScale;
    F32 maxScale;
    U32 scaleCurveID;
    xCurveAsset* scaleCurve;
    F32 gravity;
};

struct zFragShrapnelAsset : zFragAsset
{
    U32 shrapnelID;
    zShrapnelAsset* shrapAsset;
};

struct zFragParticleAsset : zFragAsset
{
    zFragLocation source;
    zFragLocation vel;
    xParEmitterCustomSettings emit;
    U32 dummy0;
    void* dummy1;
};

struct zFragLightningAsset : zFragAsset
{
    zFragLocation start;
    zFragLocation end;
    U32 startParentID;
    U32 endParentID;
};

struct zFragSoundAsset : zFragAsset
{
    U32 assetID;
    zFragLocation source;
};

struct zFragShockwaveAsset : zFragAsset
{
    U32 modelInfoID;
    F32 birthRadius;
    F32 deathRadius;
    F32 birthVelocity;
    F32 deathVelocity;
    F32 birthSpin;
    F32 deathSpin;
    F32 birthColor[4];
    F32 deathColor[4];
};

struct zFragExplosionAsset : zFragAsset
{
    U32 type;
    zFragLocation loc;
    U32 flags;
};

struct zFragDistortionAsset : zFragAsset
{
    U32 type;
    zFragLocation loc;
    U32 flags;
    F32 radius;
    F32 duration;
    F32 intensity;
    F32 freq;
    F32 repeat_delay;
};

struct zFragFireAsset : zFragAsset
{
    zFragLocation loc;
    U32 flags;
    F32 radius;
    F32 scale;
    F32 fuel;
    F32 heat;
    F32 damage;
    F32 knockback;
};

struct zFragGroup
{
    zFrag* list[21];
};

struct zFragShrapnel
{
    zFragShrapnelAsset* fasset;
};

struct zFragParticle
{
    zFragParticleAsset* fasset;
    bool no_last_position;
    F32 emit_remaining;
    xVec3 last_position;
};

struct zFragProjectile
{
    zFragProjectileAsset* fasset;
    xModelInstance* model;
    xParabola path;
    F32 angVel;
    F32 t;
    F32 tColl;
    S32 numBounces;
    F32 scale;
    F32 alpha;
    F32 bounceC1;
    F32 bounceC2;
    xVec3 N;
    xVec3 axis;
};

struct zFragLightning
{
    zFragLightningAsset* fasset;
    xModelInstance* startParent;
    xModelInstance* endParent;
    zLightning* lightning;
};

struct zFragSound
{
    zFragSoundAsset* fasset;
    iSndHandle soundID;
};

struct zFragShockwave
{
    zFragShockwaveAsset* fasset;
    F32 currSize;
    F32 currVelocity;
    F32 deltVelocity;
    F32 currSpin;
    F32 deltSpin;
    F32 currColor[4];
    F32 deltColor[4];
};

struct zFragExplosion
{
    zFragExplosionAsset* fasset;
    zExplosion::trail_emitter trail;
    xVec3 initPos;
};

struct zFragDistortion
{
    zFragDistortionAsset* fasset;
    xVec3 loc;
    S32 type;
    F32 repeat_time;
};

struct zFragFire
{
    zFragFireAsset* fasset;
};

union zFragInfo
{
    zFragGroup group;
    zFragShrapnel shrapnel;
    zFragParticle particle;
    zFragProjectile projectile;
    zFragLightning lightning;
    zFragSound sound;
    zFragShockwave shockwave;
    zFragExplosion explosion;
    zFragDistortion distortion;
    zFragFire fire;
};

struct zFrag
{
    zFragType type;
    zFragInfo info;
    F32 delay;
    F32 alivetime;
    F32 lifetime;
    void (*update)(zFrag*, F32);
    void (*destroy)(zFrag*);
    xModelInstance* parent[2];
    zFrag* prev;
    zFrag* next;
};

void zShrapnel_GameInit();
void zShrapnel_DefaultInit(zShrapnelAsset* shrap, xModelInstance* parent, xVec3* initOffset, zShrapnelFragCallback cb);

inline void zShrapnel_CalcBounceCoefficients(F32& c1, F32& c2, F32 bounce, F32 friction)
{
    c1 = (friction - 1.0f) * bounce - (1.0f + friction);
    c2 = friction * (bounce - 1.0f) + 1.0f;
}

#endif
