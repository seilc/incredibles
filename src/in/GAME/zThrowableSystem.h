#ifndef ZTHROWABLESYSTEM_H
#define ZTHROWABLESYSTEM_H

#include "xVec3.h"

struct xEnt;
struct xSweptSphere;
struct zShrapnelAsset;

struct zThrowableSystemTarget
{
    const xVec3* target;
    const xEnt* ent;
    F32 sortKey;
    U8 priority;
    bool lobAtMe;
};

typedef U32 (*zThrowableCollideCallback)(xEnt*, xEnt*, const xVec3*, const xVec3*, void*); // GUESSED NAME
#if IN_JUL19
typedef U32 (*zThrowableDestroyCallback)(xEnt*, void*); // GUESSED NAME
#else
typedef U32 (*zThrowableDestroyCallback)(xEnt*, void*, bool); // GUESSED NAME
#endif

struct zThrowableProperty
{
    F32 velocity;
    F32 dropVelocity;
    F32 rotationRate;
    F32 gravity;
    zThrowableCollideCallback collideCB;
    void* collideCBData;
    zThrowableDestroyCallback destroyCB;
    void* destroyCBData;
    zShrapnelAsset* shrapnel;
    S32 splashID;
    U32 flags;
    xVec3 preferOffset;
    xVec3 preferUp;
};

struct zThrowableSystemCollisionHandler
{
    virtual S32 operator()(xSweptSphere& sws) = 0;
};

void zThrowableSystemAddTarget(const xVec3* target, U8 priority, bool lobAtMe);
void zThrowableSystemRemoveTarget(const xVec3* target);
void zThrowableSystemClearAddedTargets();
void zThrowableSystemAddAdditionalCollisionHandler(zThrowableSystemCollisionHandler* handler);

inline void zThrowableSystemClearAdditionalCollisionHandler()
{
    zThrowableSystemAddAdditionalCollisionHandler(NULL);
}

S32 zThrowableSystemFindRunningThrow(const xEnt* object);
F32 zThrowableSystemTimeToTarget(S32 index);
void zThrowableSystemStartScenePrepare();
void zThrowableSystemUseStrongVel(bool strong);
void zThrowableSystemAddBasicTypes();
void zThrowableSystemRegister(U32 baseModel, U32 animCode, F32 strongVelocity, F32 weakVelocity, F32 dropVelocity,
                              F32 rotationRate, F32 gravity, zThrowableCollideCallback collide, void* collideData,
                              zThrowableDestroyCallback destroy, void* destroyData, zShrapnelAsset* shrapnel,
#if IN_JUL19
                              const char* splashName);
#else
                              const char* splashName, U32 flags, const xVec3* preferOffset, const xVec3* preferUp);
#endif
void zThrowableSystemFinishScenePrepare();
void zThrowableSystemReset();
U32 zThrowableSystemGetAnimCode(U32 model);
zThrowableProperty* zThrowableSystemGetProperty(U32 model);
bool zThrowableSystemModelAdded(U32 model);
F32 zThrowableSystemGetLaunchPointAngle(xEnt* thrower, xEnt* ent, const xEnt* target, const xVec3* point,
                                        const xVec3* velocity);
bool zThrowableSystemCalcTrajectory(xEnt* ent, const xVec3* point, F32 launchVelocity, F32 gravity, F32* angle,
                                    F32* time);
void zThrowableSystemLaunchPoint(xEnt* thrower, xEnt* ent, const xEnt* target, const xVec3* point,
                                 const xVec3* velocity, bool lobAtMe);
F32 zThrowableSystemGetLaunchDirAngle();
F32 zThrowableSystemGetLaunchVelocity(xEnt* ent);
void zThrowableSystemLaunchDirection(xEnt* ent, const xVec3* directionXZ);
void zThrowableSystemLaunchWithVelocity(xEnt* ent, const xVec3* velocity);
void zThrowableSystemDrop(xEnt* ent, const xVec3* direction);
#if IN_JUL19
void zThrowableSystemDestroy(xEnt* ent);
#else
void zThrowableSystemDestroy(xEnt* ent, bool impact);
#endif
void zThrowableSystemUpdate(F32 dt);
S32 zThrowableSystemFindTargets(const xEnt* thrown, const xVec3* direction, zThrowableSystemTarget* targets,
                                const xEnt* currentTarget, S32 targetSize);
U32 zThrowableSystemSmallCollideCB(xEnt* thrown, xEnt* hit, const xVec3* pos, const xVec3* velocity, void* userData);
U32 zThrowableSystemMediumCollideCB(xEnt* thrown, xEnt* hit, const xVec3* pos, const xVec3* velocity, void* userData);
U32 zThrowableSystemLargeCollideCB(xEnt* thrown, xEnt* hit, const xVec3* pos, const xVec3* velocity, void* userData);
U32 zThrowableSystemBotCollideCB(xEnt* thrown, xEnt* hit, const xVec3* pos, const xVec3* velocity, void* userData);
U32 zThrowableSystemLongmediumCollideCB(xEnt* thrown, xEnt* hit, const xVec3* pos, const xVec3* velocity,
                                        void* userData);
#if IN_JUL19
U32 zThrowableSystemDefaultDestroyCB(xEnt* ent, void*);
#else
U32 zThrowableSystemDefaultDestroyCB(xEnt* ent, void*, bool);
#endif

#endif
