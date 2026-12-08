#ifndef ZTHROWABLESYSTEM_H
#define ZTHROWABLESYSTEM_H

#include "types.h"

struct xEnt;
struct xVec3;
struct zShrapnelAsset;

typedef U32 (*zThrowableCollideCallback)(xEnt*, xEnt*, const xVec3*, const xVec3*, void*);
typedef U32 (*zThrowableDestroyCallback)(xEnt*, void*, bool);

S32 zThrowableSystemFindRunningThrow(const xEnt* object);
void zThrowableSystemRegister(U32 baseModel, U32 animCode, F32 strongVelocity, F32 weakVelocity, F32 dropVelocity,
                              F32 rotationRate, F32 gravity, zThrowableCollideCallback collide, void* collideData,
                              zThrowableDestroyCallback destroy, void* destroyData, zShrapnelAsset* shrapnel,
                              const char* splashName, U32 flags, const xVec3* preferOffset, const xVec3* preferUp);
bool zThrowableSystemModelAdded(U32 model);
bool zThrowableSystemCalcTrajectory(xEnt* ent, const xVec3* point, F32 launchVelocity, F32 gravity, F32* angle,
                                    F32* time);

#endif
