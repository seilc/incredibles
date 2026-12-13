#ifndef ZSHRAPNEL_H
#define ZSHRAPNEL_H

#include "zShrapnelAsset.h"
#include "xCollide.h"
#include "xParEmitter.h"
#include "zExplosion.h"
#include "zLightning.h"

struct xCurveAsset;
struct zScene;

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

// zFragProjectileAsset::flags
// GUESSED NAMES
#define k_ZFRAGPROJECTILEASSET_ENV_COLLISION ((U32)0x1)
#define k_ZFRAGPROJECTILEASSET_SCALE_CURVE_PERCENT ((U32)0x4)
#define k_ZFRAGPROJECTILEASSET_HAS_VELOCITY ((U32)0x8)
#define k_ZFRAGPROJECTILEASSET_DEFER_PATH_SETUP ((U32)0x10)
#define k_ZFRAGPROJECTILEASSET_ORIENT_TO_PATH ((U32)0x20)
#define k_ZFRAGPROJECTILEASSET_IGNORE_SPAWN_VELOCITY ((U32)0x40)
#define k_ZFRAGPROJECTILEASSET_FROZEN ((U32)0x80)
#define k_ZFRAGPROJECTILEASSET_ROTATE_FROM_ASSET ((U32)0x100)
#define k_ZFRAGPROJECTILEASSET_RANDOM_ROTATION ((U32)0x200)
#define k_ZFRAGPROJECTILEASSET_RANDOM_VELOCITY ((U32)0x400)
#define k_ZFRAGPROJECTILEASSET_HIDDEN ((U32)0x800)
#define k_ZFRAGPROJECTILEASSET_MATRIX_SCALE ((U32)0x1000)
#define k_ZFRAGPROJECTILEASSET_ADDITIVE_BLEND ((U32)0x2000)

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
#if !IN_JUL19
    F32 bounceC1;
    F32 bounceC2;
#endif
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
#if !IN_JUL19
    void (*destroy)(zFrag*);
#endif
    xModelInstance* parent[2];
    zFrag* prev;
    zFrag* next;
};

zFrag* zFrag_Alloc(zFragType type);
void zFrag_Free(zFrag* frag);
void zShrapnel_GameInit();
void zShrapnel_FragShrapnelSceneInit(zFragShrapnelAsset* asset);
void zShrapnel_ProjectileSceneInit(zFragProjectileAsset* asset);
void zShrapnel_ParticleSceneInit(zFragParticleAsset* asset);
void zShrapnel_SetShrapnelAssetInitCB(zShrapnelAsset* sasset);
void zShrapnel_SceneInit(zScene*);
void zShrapnel_Update(F32 dt);
void zShrapnel_Reset();
void zShrapnel_Render();
void zShrapnel_DefaultInit(zShrapnelAsset* shrap, xModelInstance* parent, xVec3* initVel, zShrapnelFragCallback cb);
void zShrapnel_GameInit_Cinematic();
void zShrapnel_SceneInit_Cinematic();
void zShrapnel_CinematicInit(zShrapnelAsset* shrap, RpAtomic* cinModel, RwMatrix* animMat, xVec3* initVel,
                             zShrapnelFragCallback cb);
void zFragLoc_Setup(zFragLocation* loc, xModelInstance* parent);
void zFragLoc_InitMat(zFragLocation* loc, xMat4x3* mat, xModelInstance* parent);
void zFragLoc_InitVec(zFragLocation* loc, xVec3* vec, xModelInstance* parent);
void zFragLoc_InitDir(zFragLocation* loc, xVec3* vec, xModelInstance* parent);
bool zFrag_DefaultInit(zFrag* frag, zFragAsset* fasset);
void zFrag_DefaultParticleUpdate(zFrag* frag, F32 dt);
void zFrag_ParticleManager(F32 dt);
void zFrag_ProjectileCollData(zFrag* frag);
void zFrag_ProjectileSetupPath(zFrag* frag, zFragProjectileAsset* passet);
void zFrag_DefaultProjectileUpdate(zFrag* frag, F32 dt);
void zFrag_DeleteProjectile(zFrag* frag);
void zFrag_ProjectileManager(F32 dt);
void zFrag_DefaultLightningUpdate(zFrag* frag, F32 dt);
void zFrag_LightningManager(F32 dt);
void zFrag_DefaultSoundUpdate(zFrag* frag, F32 dt);
void zFrag_SoundManager(F32 dt);
void zFrag_DefaultShrapnelUpdate(zFrag* frag, F32 dt);
void zFrag_ProjectileRenderer();

inline void zShrapnel_CalcBounceCoefficients(F32& c1, F32& c2, F32 bounce, F32 friction)
{
    c1 = (friction - 1.0f) * bounce - (1.0f + friction);
    c2 = friction * (bounce - 1.0f) + 1.0f;
}

#endif
