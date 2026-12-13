#include "xCommon.h"
#include "zThrowableSystem.h"

#include "xutil.h"
#include "xBound.h"
#include "xClumpColl.h"
#include "xCollideSweptSphere.h"
#include "xDestructibleAsset.h"
#include "xEnt.h"
#include "xEvent.h"
#include "xMath.h"
#include "xMemory.h"
#include "xString.h"
#include "xstransvc.h"
#include "xTableAsset.h"
#include "zBase.h"
#include "zBomb.h"
#include "zCombat.h"
#include "zDestructible.h"
#include "zEntSimpleObj.h"
#include "zGlobals.h"
#include "zGrid.h"
#include "zHashes.h"
#include "zMain.h"
#include "zNPCTypes.h"
#include "zNPCVelocipod.h"
#include "zScene.h"
#include "zShrapnelAsset.h"
#include "zSplash.h"
#include "zSurface.h"
#include "zUIIncredibles.h"

#define runningThrowsMaxCount ((U32)8) // GUESSED NAME

namespace {

struct StaticThrowableProperty
{
    U32 animCode;
    F32 strongVelocity;
    F32 weakVelocity;
    F32 dropVelocity;
    F32 rotationRate;
    F32 gravity;
    zThrowableCollideCallback collideCB;
    zThrowableDestroyCallback destroyCB;
    const char* splashName;
#if !IN_JUL19
    U32 flags;
#endif
};

#if IN_JUL19
StaticThrowableProperty staticThrowableProperties[5] = {
    { HASH_Small, 30.0f, 30.0f, 3.0f, 6.0f * M_PI, 25.0f, zThrowableSystemSmallCollideCB, zThrowableSystemDefaultDestroyCB,
      "Small Thrown Object Splash" },
    { HASH_Medium, 20.0f, 20.0f, 3.0f, 4.0f * M_PI, 25.0f, zThrowableSystemMediumCollideCB, zThrowableSystemDefaultDestroyCB,
      "Medium Thrown Object Splash" },
    { HASH_Large, 10.0f, 10.0f, 3.0f, 2.0f * M_PI, 25.0f, zThrowableSystemLargeCollideCB, zThrowableSystemDefaultDestroyCB,
      "Large Thrown Object Splash" },
    { HASH_boT, 30.0f, 30.0f, 3.0f, 6.0f * M_PI, 25.0f, zThrowableSystemBotCollideCB, zThrowableSystemDefaultDestroyCB,
      "Melee Bot Splash" },
    { HASH_Medium, 50.0f, 50.0f, 3.0f, 4.0f * M_PI, 25.0f, zThrowableSystemLongmediumCollideCB,
      zThrowableSystemDefaultDestroyCB, "Long-Medium Thrown Object Splash" },
};
#else
StaticThrowableProperty staticThrowableProperties[6] = {
    { HASH_Small, 30.0f, 30.0f, 3.0f, 6.0f * M_PI, 25.0f, zThrowableSystemSmallCollideCB, zThrowableSystemDefaultDestroyCB,
      "Small Thrown Object Splash", 0 },
    { HASH_Medium, 20.0f, 20.0f, 3.0f, 4.0f * M_PI, 25.0f, zThrowableSystemMediumCollideCB, zThrowableSystemDefaultDestroyCB,
      "Medium Thrown Object Splash", 0 },
    { HASH_Large, 20.0f, 20.0f, 3.0f, 4.0f * M_PI, 25.0f, zThrowableSystemLargeCollideCB, zThrowableSystemDefaultDestroyCB,
      "Large Thrown Object Splash", 0 },
    { HASH_boT, 30.0f, 30.0f, 3.0f, 6.0f * M_PI, 25.0f, zThrowableSystemBotCollideCB, zThrowableSystemDefaultDestroyCB,
      "Melee Bot Splash", 0 },
    { HASH_Medium, 50.0f, 50.0f, 3.0f, 4.0f * M_PI, 25.0f, zThrowableSystemLongmediumCollideCB,
      zThrowableSystemDefaultDestroyCB, "Long-Medium Thrown Object Splash", 0 },
    { HASH_Medium, 50.0f, 50.0f, 3.0f, 4.0f * M_PI, 25.0f, zThrowableSystemMediumCollideCB, zThrowableSystemDefaultDestroyCB,
      "Medium Thrown Object Splash", 0 },
};
#endif

bool sUseStrongVel = true;

struct ThrowableModelMap
{
    U32 model;
    U32 property;
    U32 animCode;
};

struct ThrowableTableAssetRow
{
    U32 model;
    U32 type;
    U32 shrapnel;
    S32 damage;
#if !IN_JUL19
    F32 damageRadius;
#endif
};

struct ThrowableTableAsset : xTableAsset
{
    ThrowableTableAssetRow rows[];
};

ThrowableModelMap* throwModelMap;
U32 throwModelMapCount;
U32 throwModelMapMaxCount;

} // namespace

namespace {

#if IN_JUL19
struct ThrowableProperty
{
    // GUESSED NAMES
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
};

ThrowableProperty* throwProperties;
#else
zThrowableProperty* throwProperties;
#endif
U32 throwPropertiesCount;
U32 throwPropertiesMaxCount;

S32 UintCompare(U32 a, U32 b)
{
    if (a > b)
        return 1;
    if (a == b) {
        return 0;
    }
    return -1;
}

class BinaryMapCompare
{
public:
    S32 operator()(U32 a, const ThrowableModelMap& b) const { return UintCompare(a, b.model); }
};

#if IN_JUL19
ThrowableProperty* GetThrowableProperty(U32 id)
#else
zThrowableProperty* GetThrowableProperty(U32 id)
#endif
{
    if (id == 0xFFFFFFFF) {
        return NULL;
    }
    const ThrowableModelMap* entry = binary_find(throwModelMap, throwModelMap + throwModelMapCount, id, BinaryMapCompare());
    return entry != throwModelMap + throwModelMapCount ? &throwProperties[entry->property] : NULL;
}

F32 GetMaxThrowDistance(F32 velocity, F32 gravity)
{
    F32 time;
    xsqrtfast(time, 2.0f * (M_SQRT1_2 * velocity + 2.0f) / gravity);
    return M_SQRT1_2 * (time * velocity);
}

inline void InsertModelMap(U32 model, U32 property, U32 animCode)
{
    ThrowableModelMap* point = &throwModelMap[throwModelMapCount];
    point->model = model;
    point->property = property;
    point->animCode = animCode;
    throwModelMapCount++;
}

struct RunningThrow
{
    xEnt* object;
#if IN_JUL19
    const ThrowableProperty* property;
#else
    const zThrowableProperty* property;
#endif
    F32 time;
#if !IN_JUL19
    F32 targetTime; // GUESSED NAME
#endif
    F32 radius;
    F32 rotationRate;
    xVec3 startPosition;
    xVec3 velocity;
    xVec3 lastPosition;
    xVec3 collisionCenter;
    xVec3 rotationAxis;
#if !IN_JUL19
    xVec3 splashLoc;
#endif
    bool useDestroyCB;
#if !IN_JUL19
    bool splashed;
#endif
};

enum
{
    addedTargetsMaxCount = 16
};

struct PointTarget
{
    const xVec3* target;
    U8 priority;
    bool lobAtMe;
};

RunningThrow* runningThrows;
PointTarget* addedTargets;
U32 addedTargetsCount;
zThrowableSystemCollisionHandler* additionalCollisionHandler;

#if IN_JUL19
RunningThrow* AllocateThrow(xEnt* object, const ThrowableProperty* property)
#else
RunningThrow* AllocateThrow(xEnt* object, const zThrowableProperty* property)
#endif
{
    if (!property) {
        property = GetThrowableProperty(object->asset->modelInfoID);
    }

    S32 index = zThrowableSystemFindRunningThrow(NULL);

    object->bupdate(object, (xVec3*)&object->model->Mat->pos);

    RunningThrow* thr = &runningThrows[index];
    thr->object = object;
    thr->time = 0.0f;
#if !IN_JUL19
    thr->targetTime = 0.0f;
#endif
    thr->rotationRate = property->rotationRate;
    thr->property = property;
    thr->startPosition = *xBoundCenter(&object->bound);
    thr->lastPosition = *(xVec3*)&object->model->Mat->pos;
    thr->useDestroyCB = true;
#if !IN_JUL19
    thr->splashed = false;
    thr->splashLoc.x = HUGE;
#endif

    switch (object->bound.type) {
    case k_XBOUNDTYPE_SPHERE:
        thr->radius = object->bound.sph.r;
        xVec3Sub(&thr->collisionCenter, &object->bound.sph.center, &thr->startPosition);
        break;
    case k_XBOUNDTYPE_BOX:
    case k_XBOUNDTYPE_OBB:
    {
        F32 tx = object->bound.box.box.upper.x - object->bound.box.box.lower.x;
        F32 ty = object->bound.box.box.upper.z - object->bound.box.box.lower.y;
        F32 tz = object->bound.box.box.upper.z - object->bound.box.box.lower.z;
        // BUG: ty is added twice, tz never
        thr->radius = (tx + ty + ty) / 3.0f;
        xVec3Sub(&thr->collisionCenter, &object->bound.box.center, &thr->startPosition);
        break;
    }
    }

    return thr;
}

namespace {

#if IN_JUL19
bool CanHit(const xVec3& pos, const xVec3& target, const xVec3& direction, F32 launchVelocity, F32 gravity,
            F32 cos_max_angle, bool lobAtMe, F32* lengthReturn, F32* cosAngleReturn)
{
    xVec3 posToTargetXZ;
    xVec3Sub(&posToTargetXZ, &target, &pos);
    F32 dy = posToTargetXZ.y;
    posToTargetXZ.y = 0.0f;

    F32 lengthToTargetXZ = xVec3LengthFast(&posToTargetXZ);
    xVec3SMulBy(&posToTargetXZ, 1.0f / lengthToTargetXZ);

    F32 cosAngle = xVec3Dot(&posToTargetXZ, &direction);
    if (cosAngle < cos_max_angle) {
        return false;
    }

    F32 vxz, vy;
    if (lobAtMe) {
        vxz = 0.25881904f * launchVelocity;
        vy = 0.9659258f * launchVelocity;
    } else {
        vxz = 0.8660254f * launchVelocity;
        vy = 0.5f * launchVelocity;
    }

    F32 time = lengthToTargetXZ / vxz;
    if (dy > vy * time - 0.5f * gravity * time * time) {
        return false;
    }

    time = lengthToTargetXZ / launchVelocity;
    if (dy < -0.5f * gravity * time * time) {
        return false;
    }

    if (lengthToTargetXZ > -2.0f + GetMaxThrowDistance(launchVelocity, gravity)) {
        return false;
    }

    if (lengthReturn) {
        *lengthReturn = lengthToTargetXZ;
    }

    if (cosAngleReturn) {
        *cosAngleReturn = cosAngle;
    }

    return true;
}

} // namespace
#endif

bool CalcTrajectory(const xVec3* entCenter, const xVec3* point, F32 launchVelocity, F32 gravity, RunningThrow* thr,
#if IN_JUL19
                    F32* angle, F32* time)
#else
                    F32* angle, F32* time, bool enforceConstraints)
#endif
{
    xVec3 direction;
    xVec3Sub(&direction, point, entCenter);
    direction.y = 0.0f;
    xVec3Normalize(&direction, &direction);

    F32 h = point->y - entCenter->y;
    F32 d_x = point->x - entCenter->x;
    F32 d_z = point->z - entCenter->z;
    F32 d2 = xsqr(d_x) + xsqr(d_z);
    F32 V2 = xsqr(launchVelocity);
    F32 oog = 1.0f / gravity;
    F32 a = oog + oog * xsqr(h) / d2;
    F32 b = h - V2 * oog;
    F32 b2_4ac = xsqr(b) - 4.0f * a * (gravity * d2 / 4.0f);
    bool noSolution = false;
    F32 Vxz = 0.0f;
    F32 Vy = 0.0f;

    if (b2_4ac < 0.0f) {
        noSolution = true;
    } else {
        b2_4ac = xsqrt(b2_4ac);
        F32 Vxz1 = (-b + b2_4ac) / (2.0f * a);
        F32 Vxz2 = (-b - b2_4ac) / (2.0f * a);
        Vxz = MAX(Vxz1, Vxz2);
        Vy = V2 - Vxz;
#if !IN_JUL19
        if (Vy < 0.0001f) {
            noSolution = true;
        } else {
#endif
            Vxz = xsqrt(Vxz);
            Vy = xsqrt(Vy);
            if (Vxz / launchVelocity < 0.8660254f) {
                noSolution = true;
            }
            if (Vxz * (h * Vxz) + gravity * d2 / 2.0f < 0.0f) {
                Vy = -Vy;
            }
#if !IN_JUL19
        }
#endif
    }

#if !IN_JUL19
    if (enforceConstraints) {
        F32 tan = Vy / Vxz;
        if (tan > 0.57735026f || tan < -0.36397022f) {
            return false;
        }
        if (tan < -0.17632698f && d2 < xsqr(5.0f)) {
            return false;
        }
    }
#endif

    if (thr) {
        xVec3Cross(&thr->rotationAxis, &g_Y3, &direction);
        if (noSolution) {
            xVec3SMul(&thr->velocity, &direction, 0.8660254f * launchVelocity);
            thr->velocity.y = 0.5f * launchVelocity;
        } else {
            xVec3SMul(&thr->velocity, &direction, Vxz);
            thr->velocity.y = Vy;
        }
    }

    if (angle) {
        *angle = xDangleClamp(xatan2(Vy, Vxz));
    }

    if (time) {
        if (Vxz) {
            *time = xsqrt(d2) / Vxz;
        } else {
            *time = 0.0f;
        }
    }

    return !noSolution;
}

bool CalcTrajectoryLob(const xVec3* entCenter, const xVec3* point, F32 launchVelocity, F32 gravity, RunningThrow* thr,
                       F32* angle, F32* time)
{
    F32 vmax2 = xsqr(launchVelocity);
    F32 y0 = entCenter->y;
    F32 y1 = point->y;
    F32 dx = point->x - entCenter->x;
    F32 dy = y1 - y0;
    F32 dz = point->z - entCenter->z;

    F32 yvel2 = 2.0f * gravity * (1.0f + MAX(y0, y1) - y0);
    if (yvel2 > 0.93301266f * vmax2) {
        return false;
    }

    F32 yvel0 = xsqrt(yvel2);
    F32 rg = 1.0f / gravity;
    F32 yvel1 = xsqrt(yvel2 - 2.0f * gravity * dy);
    F32 t2 = rg * yvel1 + yvel0 * rg;
    F32 xzdist = xsqrt(xsqr(dx) + xsqr(dz));
    F32 xzvel = xzdist / t2;
    F32 xzvel2 = xsqr(xzvel);
    if (xzvel2 > vmax2 - yvel2) {
        return false;
    }

    if (xzvel2 < 0.0669873f * (yvel2 + xzvel2)) {
        return false;
    }

    if (angle) {
        *angle = xDangleClamp(xatan2(yvel0, xzvel));
    }

    if (time) {
        *time = t2;
    }

    if (thr) {
        F32 ixzdist = 1.0f / xzdist;
        F32 xdir = dx * ixzdist;
        F32 zdir = dz * ixzdist;
        thr->velocity.assign(xzvel * xdir, yvel0, xzvel * zdir);
        thr->rotationAxis.assign(zdir, 0.0f, -xdir);
    }

    return true;
}

#if !IN_JUL19
bool CanHit(const xVec3& pos, const xVec3& target, const xVec3& direction, F32 launchVelocity, F32 gravity,
            F32 cos_max_angle, bool lobAtMe, F32* lengthReturn, F32* cosAngleReturn)
{
    xVec3 posToTargetXZ;
    xVec3Sub(&posToTargetXZ, &target, &pos);
    posToTargetXZ.y = 0.0f;

    F32 lengthToTargetXZ = xVec3LengthFast(&posToTargetXZ);
    xVec3SMulBy(&posToTargetXZ, 1.0f / MAX(EPSILON, lengthToTargetXZ));

    F32 cosAngle = xVec3Dot(&posToTargetXZ, &direction);
    if (cosAngle < cos_max_angle) {
        return false;
    }

    bool result;
    if (lobAtMe) {
        result = CalcTrajectoryLob(&pos, &target, launchVelocity, gravity, NULL, NULL, NULL);
    } else {
        result = CalcTrajectory(&pos, &target, launchVelocity, gravity, NULL, NULL, NULL, true);
    }

    if (result) {
        if (lengthReturn) {
            *lengthReturn = lengthToTargetXZ;
        }

        if (cosAngleReturn) {
            *cosAngleReturn = cosAngle;
        }

        return true;
    }

    return false;
}

// GUESSED NAMES
struct hacked_target_list
{
    S32 scene;
    const U32* targets;
    S32 targets_size;
    F32 velocity_offset;
};

const U32 nj02_hacked_targets[] = {
    HASH_TUR_TOWER_NPC_01_A,
    HASH_TUR_TOWER_NPC_01_B,
    HASH_TUR_TOWER_NPC_01_C,
};

const hacked_target_list hacked_targets[] = {
    { IDTAG('N','J','0','2'), nj02_hacked_targets, ARRAY_LENGTH(nj02_hacked_targets), 10.0f },
};

void hack_throw_target(const xEnt* target, F32& velocity)
{
    if (!target) {
        return;
    }

    U32 id = target->id;
    for (S32 i = 0; i < (S32)ARRAY_LENGTH(hacked_targets); i++) {
        if ((S32)globals.sceneCur->sceneID != hacked_targets[i].scene) {
            return;
        }

        for (S32 j = 0; j < hacked_targets[i].targets_size; j++) {
            if (id == hacked_targets[i].targets[j]) {
                velocity += hacked_targets[i].velocity_offset;
                return;
            }
        }
    }
}

} // namespace
#endif

bool SafeCalcTrajectoryLob(const xVec3* entCenter, const xVec3* point, F32 launchVelocity, F32 gravity,
                           RunningThrow* thr, F32* angle, F32* time)
{
    if (CalcTrajectoryLob(entCenter, point, launchVelocity, gravity, thr, angle, time)) {
        return true;
    }

#if IN_JUL19
    CalcTrajectory(entCenter, point, launchVelocity, gravity, thr, angle, time);
#else
    CalcTrajectory(entCenter, point, launchVelocity, gravity, thr, angle, time, false);
#endif
    return false;
}

#if IN_JUL19
void DestroyThrow(RunningThrow& thr)
#else
void DestroyThrow(RunningThrow& thr, bool impact)
#endif
{
    xEnt* ent = thr.object;
    thr.object = NULL;

    if (thr.useDestroyCB) {
#if IN_JUL19
        U32 result = thr.property->destroyCB(ent, thr.property->destroyCBData);
        if ((result & 1) && thr.property->shrapnel) {
#else
        U32 result = thr.property->destroyCB(ent, thr.property->destroyCBData, impact);
        if (impact && (result & 1) && thr.property->shrapnel) {
#endif
            thr.property->shrapnel->initCB(thr.property->shrapnel, ent->model, NULL, NULL);
        }
    } else {
        ent->chkby |= k_XENT_COLLTYPE_PC;
    }
}

#if IN_JUL19
void CalcTrajectory(xEnt* thrower, xEnt* ent, const xEnt* target, const xVec3* point, const xVec3* velocity,
                    F32 launchVelocity, F32 gravity, RunningThrow* thr, F32* angle, bool lobAtMe)
#else
void LeadCalcTrajectory(xEnt* thrower, xEnt* ent, const xEnt* target, const xVec3* point, const xVec3* velocity,
                        F32 launchVelocity, F32 gravity, RunningThrow* thr, F32* angle, bool lobAtMe,
                        F32* timeReturn)
#endif
{
#if !IN_JUL19
    if (angle) {
        *angle = 0.5235988f;
    }

    if (timeReturn) {
        *timeReturn = 0.0f;
    }

    xVec3 dir = *point - *xBoundCenter(&ent->bound);
    dir.y = 0.0f;
    if (dir.length2() < 1.0f) {
        if (thr) {
            dir.safe_normalize(g_X3);
            xVec3Cross(&thr->rotationAxis, &g_Y3, &dir);
            xVec3SMul(&thr->velocity, &dir, 0.9396926f * launchVelocity);
            thr->velocity.y = -0.34202015f * launchVelocity;
        }
        return;
    }
#endif

    xVec3 last_point = *point;
    F32 miss_distance_2 = HUGE;
    S32 depth = 0;
    while (depth < 10 && miss_distance_2 > xsqr(0.5f)) {
        depth++;

        F32 time;
#if IN_JUL19
        if (lobAtMe) {
            SafeCalcTrajectoryLob(xBoundCenter(&ent->bound), &last_point, launchVelocity, gravity, thr, angle, &time);
        } else {
            CalcTrajectory(xBoundCenter(&ent->bound), &last_point, launchVelocity, gravity, thr, angle, &time);
        }
#else
        bool result;
        if (lobAtMe) {
            result = SafeCalcTrajectoryLob(xBoundCenter(&ent->bound), &last_point, launchVelocity, gravity, thr,
                                           angle, &time);
        } else {
            result = CalcTrajectory(xBoundCenter(&ent->bound), &last_point, launchVelocity, gravity, thr, angle,
                                    &time, false);
        }

        if (!result) {
            return;
        }
#endif

        xVec3 new_point;
#if IN_JUL19
        if (target && target->baseType == eBaseTypeNPC &&
            ((const zNPC::base*)target)->get_type() == NPC_TYPE_VELOCIPOD) {
            new_point = ((const zNPC::velocipod*)target)->get_future_position(time);
        } else {
#else
        if (target && target->baseType == eBaseTypeNPC &&
            (((const zNPC::base*)target)->get_type() == NPC_TYPE_VELOCIPOD ||
             ((const zNPC::base*)target)->get_type() == NPC_TYPE_HELIBOT)) {
            new_point = ((const zNPC::flying_npc_generic<zNPC::common>*)target)->get_future_position(time);
        } else {
#endif
            new_point = *point + *velocity * time;
        }

#if IN_JUL19
        if (!CanHit(*xBoundCenter(&thrower->bound), new_point, *(xVec3*)&thrower->model->Mat->at, launchVelocity,
                    gravity, 0.9396926f, lobAtMe, NULL, NULL)) {
            return;
        }
#endif

        miss_distance_2 = (new_point - last_point).length2();
        last_point = new_point;

#if !IN_JUL19
        if (timeReturn) {
            *timeReturn = time;
        }
#endif
    }
}

} // namespace

void zThrowableSystemAddTarget(const xVec3* target, U8 priority, bool lobAtMe)
{
    addedTargets[addedTargetsCount].target = target;
    addedTargets[addedTargetsCount].priority = priority;
    addedTargets[addedTargetsCount].lobAtMe = lobAtMe;
    addedTargetsCount++;
}

namespace {

template <class T>
inline void swap(T& data1, T& data2)
{
    T temp = data1;
    data1 = data2;
    data2 = temp;
}

} // namespace

void zThrowableSystemRemoveTarget(const xVec3* target)
{
    for (S32 i = 0; i < (S32)addedTargetsCount; i++) {
        if (addedTargets[i].target == target) {
            swap(addedTargets[i], addedTargets[--addedTargetsCount]);
            return;
        }
    }
}

void zThrowableSystemClearAddedTargets()
{
    xMemorySetV32A32(addedTargets, 0, sizeof(PointTarget) * addedTargetsMaxCount);
    addedTargetsCount = 0;
}

void zThrowableSystemAddAdditionalCollisionHandler(zThrowableSystemCollisionHandler* handler)
{
    additionalCollisionHandler = handler;
}

S32 zThrowableSystemFindRunningThrow(const xEnt* object)
{
    for (S32 i = 0; i < runningThrowsMaxCount; i++)
        if (runningThrows[i].object == object)
            return i;

    return -1;
}

#if !IN_JUL19
F32 zThrowableSystemTimeToTarget(S32 index)
{
    return runningThrows[index].targetTime - runningThrows[index].time;
}
#endif

void zThrowableSystemStartScenePrepare()
{
    throwModelMap = NULL;
    throwModelMapCount = 0;
    throwModelMapMaxCount = 0;
    throwProperties = NULL;
    throwPropertiesCount = 0;
    throwPropertiesMaxCount = 0;
    additionalCollisionHandler = NULL;
    runningThrows = NULL;
    addedTargets = (PointTarget*)xMEMALLOC(sizeof(PointTarget) * addedTargetsMaxCount, 0);
    zThrowableSystemClearAddedTargets();
}

void zThrowableSystemUseStrongVel(bool strong)
{
    sUseStrongVel = strong;
}

void zThrowableSystemAddBasicTypes()
{
    S32 count = xSTAssetCountByType('TRWT');
    throwPropertiesMaxCount = 0x30;
    throwModelMapMaxCount = 0x90;
    for (S32 i = 0; i < count; i++) {
        U32 size;
        ThrowableTableAsset* table = (ThrowableTableAsset*)xSTFindAssetByType('TRWT', i, &size);
        throwModelMapMaxCount += table->numRows * 2;
        throwPropertiesMaxCount += table->numRows;
    }

    throwModelMapCount = 0;
    throwModelMap = (ThrowableModelMap*)xMEMALLOC(throwModelMapMaxCount * sizeof(ThrowableModelMap), 0);

    throwPropertiesCount = 0;
#if IN_JUL19
    throwProperties = (ThrowableProperty*)xMEMALLOC(throwPropertiesMaxCount * sizeof(ThrowableProperty), 0);
    xMemorySetV32A32(throwProperties, 0, throwPropertiesMaxCount * sizeof(ThrowableProperty));
#else
    throwProperties = (zThrowableProperty*)xMEMALLOC(throwPropertiesMaxCount * sizeof(zThrowableProperty), 0);
    xMemorySetV32A32(throwProperties, 0, throwPropertiesMaxCount * sizeof(zThrowableProperty));
#endif

    for (S32 i = 0; i < count; i++) {
        ThrowableTableAsset* table = (ThrowableTableAsset*)xSTFindAssetByType('TRWT', i, NULL);
        for (U32 j = 0; j < table->numRows; j++) {
            const StaticThrowableProperty& staticProperties = staticThrowableProperties[table->rows[j].type];
            if (sUseStrongVel) {
                throwProperties[throwPropertiesCount].velocity = staticProperties.strongVelocity;
            } else {
                throwProperties[throwPropertiesCount].velocity = staticProperties.weakVelocity;
            }
            throwProperties[throwPropertiesCount].dropVelocity = staticProperties.dropVelocity;
            throwProperties[throwPropertiesCount].rotationRate = staticProperties.rotationRate;
            throwProperties[throwPropertiesCount].gravity = staticProperties.gravity;
            throwProperties[throwPropertiesCount].collideCB = staticProperties.collideCB;
            throwProperties[throwPropertiesCount].destroyCB = staticProperties.destroyCB;
            throwProperties[throwPropertiesCount].collideCBData = &table->rows[j];
#if !IN_JUL19
            throwProperties[throwPropertiesCount].destroyCBData = &table->rows[j];
#endif
            throwProperties[throwPropertiesCount].splashID = staticProperties.splashName ? zSplashFindType(staticProperties.splashName) : -1;
#if !IN_JUL19
            throwProperties[throwPropertiesCount].splashID = staticProperties.splashName ? zSplashFindType(staticProperties.splashName) : -1;
            throwProperties[throwPropertiesCount].flags = staticProperties.flags;
#endif
            if (table->rows[j].shrapnel) {
                throwProperties[throwPropertiesCount].shrapnel = (zShrapnelAsset*)xSTFindAsset(table->rows[j].shrapnel);
            }

            throwModelMap[throwModelMapCount].model = table->rows[j].model;
            throwModelMap[throwModelMapCount].property = throwPropertiesCount;
            throwModelMap[throwModelMapCount].animCode = staticProperties.animCode;
            throwModelMapCount++;

            throwModelMap[throwModelMapCount].model = xStrHashCat(table->rows[j].model, ".DFF");
            throwModelMap[throwModelMapCount].property = throwPropertiesCount;
            throwModelMap[throwModelMapCount].animCode = staticProperties.animCode;
            throwModelMapCount++;

            throwModelMap[throwModelMapCount].model = xStrHashCat(table->rows[j].model, ".MINF");
            throwModelMap[throwModelMapCount].property = throwPropertiesCount;
            throwModelMap[throwModelMapCount].animCode = staticProperties.animCode;
            throwModelMapCount++;

            throwPropertiesCount++;
        }
    }
}

void zThrowableSystemRegister(U32 baseModel, U32 animCode, F32 strongVelocity, F32 weakVelocity, F32 dropVelocity,
                              F32 rotationRate, F32 gravity, zThrowableCollideCallback collide, void* collideData,
                              zThrowableDestroyCallback destroy, void* destroyData, zShrapnelAsset* shrapnel,
#if IN_JUL19
                              const char* splashName)
#else
                              const char* splashName, U32 flags, const xVec3* preferOffset, const xVec3* preferUp)
#endif
{
    if (!throwModelMap) {
        return;
    }

#if IN_JUL19
    if (sUseStrongVel) {
        throwProperties[throwPropertiesCount].velocity = strongVelocity;
    } else {
        throwProperties[throwPropertiesCount].velocity = weakVelocity;
    }
    throwProperties[throwPropertiesCount].dropVelocity = dropVelocity;
    throwProperties[throwPropertiesCount].rotationRate = rotationRate;
    throwProperties[throwPropertiesCount].gravity = gravity;
    throwProperties[throwPropertiesCount].collideCB = collide;
    throwProperties[throwPropertiesCount].collideCBData = collideData;
    throwProperties[throwPropertiesCount].destroyCB = destroy;
    throwProperties[throwPropertiesCount].destroyCBData = destroyData;
    throwProperties[throwPropertiesCount].shrapnel = shrapnel;
    throwProperties[throwPropertiesCount].splashID = splashName ? zSplashFindType(splashName) : -1;
#else
    zThrowableProperty& props = throwProperties[throwPropertiesCount];
    if (sUseStrongVel) {
        props.velocity = strongVelocity;
    } else {
        props.velocity = weakVelocity;
    }
    props.dropVelocity = dropVelocity;
    props.rotationRate = rotationRate;
    props.gravity = gravity;
    props.collideCB = collide;
    props.collideCBData = collideData;
    props.destroyCB = destroy;
    props.destroyCBData = destroyData;
    props.shrapnel = shrapnel;
    props.splashID = splashName ? zSplashFindType(splashName) : -1;
    props.flags = flags;
    props.preferOffset = !preferOffset ? g_O3 : *preferOffset;
    props.preferUp = !preferUp ? g_Y3 : *preferUp;
#endif

    InsertModelMap(baseModel, throwPropertiesCount, animCode);
    InsertModelMap(xStrHashCat(baseModel, ".DFF"), throwPropertiesCount, animCode);
    InsertModelMap(xStrHashCat(baseModel, ".MINF"), throwPropertiesCount, animCode);

    throwPropertiesCount++;
}

void zThrowableSystemFinishScenePrepare()
{
    if (!throwModelMap) {
        return;
    }

    quicksort_uint(throwModelMap, throwModelMapCount, sizeof(ThrowableModelMap), 0);

    zScene* sc = globals.sceneCur;
    for (U32 i = 0; i < sc->num_base; i++) {
        xBase* base = sc->base[i];
        if (base && (base->baseType == eBaseTypeStatic || base->baseType == eBaseTypeNPC ||
                     base->baseType == eBaseTypeBoulder)) {
            xEnt* ent = (xEnt*)base;
            if (GetThrowableProperty(ent->asset->modelInfoID)) {
                ent->moreFlags |= k_MORE_FLAGS_THROWABLE;
                ent->asset->moreFlags |= k_MORE_FLAGS_THROWABLE;
            }
        }
    }

    runningThrows = (RunningThrow*)xMEMALLOC(sizeof(RunningThrow) * runningThrowsMaxCount, 0);
    xMemorySetV32A32(runningThrows, 0, sizeof(RunningThrow) * runningThrowsMaxCount);
}

void zThrowableSystemReset()
{
    if (throwModelMap)
        xMemorySetV32A32(runningThrows, 0, sizeof(RunningThrow) * runningThrowsMaxCount);
}

U32 zThrowableSystemGetAnimCode(U32 model)
{
    const ThrowableModelMap* entry = binary_find(throwModelMap, throwModelMap + throwModelMapCount, model, BinaryMapCompare());
    return entry != throwModelMap + throwModelMapCount ? entry->animCode : 0;
}

#if !IN_JUL19
zThrowableProperty* zThrowableSystemGetProperty(U32 model)
{
    return GetThrowableProperty(model);
}
#endif

bool zThrowableSystemModelAdded(U32 model)
{
    const ThrowableModelMap* entry = binary_find(throwModelMap, throwModelMap + throwModelMapCount, model, BinaryMapCompare());
    return entry != throwModelMap + throwModelMapCount;
}

static xEnt* lastTarget;

F32 zThrowableSystemGetLaunchPointAngle(xEnt* thrower, xEnt* ent, const xEnt* target, const xVec3* point,
                                        const xVec3* velocity)
{
    F32 angle;
#if IN_JUL19
    const ThrowableProperty* property = GetThrowableProperty(ent->asset->modelInfoID);
    CalcTrajectory(thrower, ent, target, point, velocity, property->velocity, property->gravity, NULL, &angle, false);
#else
    const zThrowableProperty* property = GetThrowableProperty(ent->asset->modelInfoID);
    LeadCalcTrajectory(thrower, ent, target, point, velocity, property->velocity, property->gravity, NULL, &angle,
                       false, NULL);
#endif
    return angle;
}

bool zThrowableSystemCalcTrajectory(xEnt* ent, const xVec3* point, F32 launchVelocity, F32 gravity, F32* angle,
                                    F32* time)
{
#if IN_JUL19
    return CalcTrajectory(xBoundCenter(&ent->bound), point, launchVelocity, gravity, NULL, angle, time);
#else
    return CalcTrajectory(xBoundCenter(&ent->bound), point, launchVelocity, gravity, NULL, angle, time, false);
#endif
}

void zThrowableSystemLaunchPoint(xEnt* thrower, xEnt* ent, const xEnt* target, const xVec3* point,
                                 const xVec3* velocity, bool lobAtMe)
{
#if IN_JUL19
    const ThrowableProperty* property = GetThrowableProperty(ent->asset->modelInfoID);
#else
    const zThrowableProperty* property = GetThrowableProperty(ent->asset->modelInfoID);
#endif
    RunningThrow* thr = AllocateThrow(ent, property);
#if IN_JUL19
    CalcTrajectory(thrower, ent, target, point, velocity, property->velocity, 25.0f, thr, NULL, lobAtMe);
#else
    F32 launchVelocity = property->velocity;
    hack_throw_target(target, launchVelocity);

    xMat4x3* frame = xEntGetFrame(ent);
    xVec3ScaleC(thr->velocity, frame->at, 0.8660254f * launchVelocity);
    xVec3 up;
    xVec3ScaleC(up, frame->up, 0.5f * launchVelocity);
    xVec3AddTo(thr->velocity, up);

    LeadCalcTrajectory(thrower, ent, target, point, velocity, launchVelocity, 25.0f, thr, NULL, lobAtMe,
                       &thr->targetTime);
#endif
}

F32 zThrowableSystemGetLaunchDirAngle()
{
    return 0.5235988f;
}

F32 zThrowableSystemGetLaunchVelocity(xEnt* ent)
{
#if IN_JUL19
    const ThrowableProperty* property = GetThrowableProperty(ent->asset->modelInfoID);
#else
    const zThrowableProperty* property = GetThrowableProperty(ent->asset->modelInfoID);
#endif
    return property->velocity;
}

void zThrowableSystemLaunchDirection(xEnt* ent, const xVec3* directionXZ)
{
    RunningThrow* thr = AllocateThrow(ent, NULL);
    xVec3SMul(&thr->velocity, directionXZ, 0.8660254f * thr->property->velocity);
    thr->velocity.y = 0.5f * thr->property->velocity;
    xVec3Cross(&thr->rotationAxis, &g_Y3, directionXZ);

    ZPLAYER->model->Anim->Single->BilinearLerp[0] = 0.6666667f;
}

void zThrowableSystemLaunchWithVelocity(xEnt* ent, const xVec3* velocity)
{
    RunningThrow* thr = AllocateThrow(ent, NULL);
    xVec3Copy(&thr->velocity, velocity);

    xVec3 directionXZ;
    xVec3Init(&directionXZ, velocity->x, 0.0f, velocity->z);
    F32 len = xVec3Length(&directionXZ);
    if (len < EPSILON) {
        xVec3Init(&directionXZ, 1.0f, 0.0f, 0.0f);
    } else {
        xVec3SMulBy(&directionXZ, 1.0f / len);
    }
    xVec3Cross(&thr->rotationAxis, &g_Y3, &directionXZ);

    stats::add("Throws", 1.0f);
    lastTarget = ent;

    ZPLAYER->model->Anim->Single->BilinearLerp[0] = 0.6666667f;
}

void zThrowableSystemDrop(xEnt* ent, const xVec3* direction)
{
    RunningThrow* thr = AllocateThrow(ent, NULL);
    xVec3SMul(&thr->velocity, direction, -0.8660254f * thr->property->dropVelocity);
    thr->velocity.y = 0.5f * thr->property->velocity;
    thr->rotationRate = 0.0f;
    thr->useDestroyCB = true;
}

#if IN_JUL19
void zThrowableSystemDestroy(xEnt* ent)
#else
void zThrowableSystemDestroy(xEnt* ent, bool impact)
#endif
{
    if (!runningThrows) {
        return;
    }

    S32 index = zThrowableSystemFindRunningThrow(ent);
    if (index != -1) {
        runningThrows[index].object = NULL;
    }

#if IN_JUL19
    const ThrowableProperty* property = GetThrowableProperty(ent->asset->modelInfoID);
#else
    const zThrowableProperty* property = GetThrowableProperty(ent->asset->modelInfoID);
#endif
    if (property) {
#if IN_JUL19
        U32 result = property->destroyCB(ent, property->destroyCBData);
#else
        U32 result = property->destroyCB(ent, property->destroyCBData, impact);
#endif
        if ((result & 1) && property->shrapnel) {
            property->shrapnel->initCB(property->shrapnel, ent->model, NULL, NULL);
        }
    }
}

void zThrowableSystemUpdate(F32 dt)
{
    if (!runningThrows) {
        return;
    }

    for (U32 i = 0; i < runningThrowsMaxCount; i++) {
        RunningThrow& thr = runningThrows[i];
        if (!thr.object) {
            continue;
        }

        thr.time += dt;
        if (thr.time > 10.0f) {
#if IN_JUL19
            DestroyThrow(thr);
#else
            DestroyThrow(thr, false);
#endif
            continue;
        }

        xVec3 currentPosition;
        xVec3SMul(&currentPosition, &thr.velocity, thr.time);
        xVec3Add(&currentPosition, &currentPosition, &thr.startPosition);
        currentPosition.y -= thr.property->gravity * thr.time * thr.time / 2.0f;

        xVec3 posToBoundCenter = g_O3;
        if (!xfeq0(thr.rotationRate)) {
            xMat3x3 rot;
            xMat3x3RotC(&rot, &thr.rotationAxis, thr.rotationRate * dt);

            const xVec3& position = thr.lastPosition;
            const xVec3& boundCenter = *xBoundCenter(&thr.object->bound);
            posToBoundCenter = boundCenter - position;

            xMat3x3RMulVec(&posToBoundCenter, &rot, &posToBoundCenter);

            currentPosition -= posToBoundCenter;

            xMat3x3Mul((xMat3x3*)thr.object->model->Mat, (xMat3x3*)thr.object->model->Mat, &rot);
        }

        xVec3 collStart, collEnd;
        xVec3Add(&collStart, &thr.lastPosition, &thr.collisionCenter);
        xVec3Add(&collStart, &collStart, &posToBoundCenter);
        xVec3Add(&collEnd, &currentPosition, &thr.collisionCenter);
        xVec3Add(&collEnd, &collEnd, &posToBoundCenter);

        xSweptSphere sws(collStart, collEnd, thr.radius);

        S32 result;
#if !IN_JUL19
        if ((thr.property->flags & 0x4) || globals.sceneCur->sceneID == IDTAG('H','S','0','1')) {
            U32 old_filter_flags = xClumpColl_SetFilterFlags(0, 0xc, 0xc);
            result = xSweptSphereToScene(&sws, globals.sceneCur, thr.object, k_XENT_COLLTYPE_PC, 0);
            xClumpColl_RestoreFilterFlags(old_filter_flags);
        } else {
#endif
            result = xSweptSphereToScene(&sws, globals.sceneCur, thr.object, k_XENT_COLLTYPE_PC, 0);
#if !IN_JUL19
        }
#endif

        if (additionalCollisionHandler) {
            result |= (*additionalCollisionHandler)(sws);
        }

        if (result) {
            xSweptSphereGetResults(&sws);

            xSurface* ground = zSurfaceGetSurface(&sws);
            zSurfaceProps* prop = NULL;
            if (ground) {
                prop = (zSurfaceProps*)ground->moprops;
            }

            if (prop && prop->asset && prop->asset->swimmable_surface) {
#if !IN_JUL19
                thr.splashed = true;
                thr.splashLoc.y = sws.worldContact.y;
#endif
                if (thr.property->splashID != -1) {
#if IN_JUL19
                    zSplashEmit(thr.property->splashID, sws.worldSpaceContact);
#else
                    F32 dx = sws.worldContact.x - thr.splashLoc.x;
                    F32 dz = sws.worldContact.z - thr.splashLoc.z;
                    F32 xzdist2 = xsqr(dx) + xsqr(dz);
                    if (xzdist2 >= xsqr(1.5f)) {
                        zSplashEmit(thr.property->splashID, sws.worldContact);
                        thr.splashLoc = sws.worldContact;
                    }
#endif
                }
            } else {
#if IN_JUL19
                U32 result = thr.property->collideCB(thr.object, (xEnt*)sws.optr, &sws.worldPos, &thr.velocity,
                                                     thr.property->collideCBData);
#else
                U32 result = thr.property->collideCB(thr.object, (xEnt*)sws.optr, &sws.worldContact, &thr.velocity,
                                                     thr.property->collideCBData);
#endif
                if (result & 1) {
                    if (sws.optr == lastTarget) {
                        stats::add("Throws Hit", 1.0f);
                    }
#if IN_JUL19
                    DestroyThrow(thr);
#else
                    DestroyThrow(thr, true);
#endif
                    continue;
                }
            }
        }

        thr.lastPosition = currentPosition;
        *(xVec3*)&thr.object->model->Mat->pos = currentPosition;

        if (thr.object->frame) {
            thr.object->frame->mat = *(xMat4x3*)thr.object->model->Mat;
        }

        thr.object->bupdate(thr.object, &thr.lastPosition);
        xModelEval(thr.object->model);
        RwMatrixUpdate(thr.object->model->Mat);
        if (thr.object->baseType == eBaseTypeStatic) {
            zEntSimpleObj_MoveUpdate((zEntSimpleObj*)thr.object);
        }

#if !IN_JUL19
        if (thr.splashed) {
            F32 ymin = thr.splashLoc.y - thr.radius;
            if (xEntGetCenter(thr.object)->y < ymin) {
                DestroyThrow(thr, false);
            }
        }
#endif
    }
}

namespace {

class TargetFind
{
public:
#if IN_JUL19
    TargetFind(const xEnt* thrown, const xEnt* currentTarget, zThrowableSystemTarget* targets, const xVec3* direction,
               S32 targetSize, S32* numFound, const ThrowableProperty* property);
#else
    TargetFind(const xEnt* thrown, const xEnt* currentTarget, zThrowableSystemTarget* targets, const xVec3* direction,
               S32 targetSize, S32* numFound, const zThrowableProperty* property);
#endif
    bool AddPossibleTarget(const xEnt* ent, const xVec3* pos, U8 priority, bool lobAtMe, F32 cosMaxAngle) const;

    bool operator()(xEnt& ent) const
    {
        if (*numFound >= targetSize) {
            return false;
        }

#if IN_JUL19
        if (!xEntIsVisible(&ent) || !xEntIsEnabled(&ent)) {
#else
        if (!xEntIsVisible(&ent) || !xEntIsEnabled(&ent) || &ent == thrown) {
#endif
            return true;
        }

        zDestructible* dest;
        if (ent.baseType != eBaseTypeNPC || ((zNPC::common*)&ent)->commonFlags.not_throw_target) {
            dest = zDestructibleGetFromEntity(&ent);
            if (!dest || dest->cur_hit_pts == dest->hit_pts) {
                return true;
            }
        }

        U8 priority;
        if (ent.baseType == eBaseTypeNPC) {
            priority = ((zNPC::common*)&ent)->get_target_priority();
        } else {
            priority = dest->asset->target_priority;
        }

#if IN_JUL19
        return AddPossibleTarget(&ent, xBoundCenter(&ent.bound), priority, false, 0.9396926f);
#else
        if (!priority) {
            return true;
        }

        return AddPossibleTarget(&ent, xBoundCenter(&ent.bound), priority, false, 0.707f);
#endif
    }

private:
#if !IN_JUL19
    xVec3 boundCenter;
#endif
    const xEnt* thrown;
    const xEnt* currentTarget;
    zThrowableSystemTarget* targets;
    const xVec3* direction;
    S32 targetSize;
    S32* numFound;
#if IN_JUL19
    const ThrowableProperty* property;
#else
    const zThrowableProperty* property;
#endif
};

class zThrowableSortFunctor
{
public:
    S32 operator()(const void* e1, const void* e2) const
    {
        const zThrowableSystemTarget* target1 = (const zThrowableSystemTarget*)e1;
        const zThrowableSystemTarget* target2 = (const zThrowableSystemTarget*)e2;

        if (target1->priority == target2->priority) {
            if (target1->sortKey > target2->sortKey) {
                return 1;
            } else if (target1->sortKey == target2->sortKey) {
                return 0;
            }
            return -1;
        }

        return target1->priority > target2->priority ? -1 : 1;
    }
};

} // namespace

S32 zThrowableSystemFindTargets(const xEnt* thrown, const xVec3* direction, zThrowableSystemTarget* targets,
                                const xEnt* currentTarget, S32 targetSize)
{
#if IN_JUL19
    const ThrowableProperty* property = GetThrowableProperty(thrown->asset->modelInfoID);
#else
    const zThrowableProperty* property = GetThrowableProperty(thrown->asset->modelInfoID);
#endif

    S32 numFound = 0;

    xSphere searchSphere;
    searchSphere.r = GetMaxThrowDistance(property->velocity, property->gravity);
    xVec3SMul(&searchSphere.center, direction, searchSphere.r);
    xVec3AddTo(&searchSphere.center, &ZPLAYER->frame->mat.pos);

    TargetFind findCB(thrown, currentTarget, targets, direction, targetSize, &numFound, property);

    S32 i;
#if !IN_JUL19
    for (i = 0; i < (S32)addedTargetsCount; i++) {
        findCB.AddPossibleTarget(NULL, addedTargets[i].target, addedTargets[i].priority, addedTargets[i].lobAtMe,
                                 0.707f);
    }
#endif

    xBound bound;
    xBoundFromSphere(bound, searchSphere);
    xGridCheckBound(colls_grid, bound, bound.qcd, findCB);
    xGridCheckBound(colls_oso_grid, bound, bound.qcd, findCB);
    xGridCheckBound(npcs_grid, bound, bound.qcd, findCB);

#if IN_JUL19
    for (i = 0; i < (S32)addedTargetsCount; i++) {
        findCB.AddPossibleTarget(NULL, addedTargets[i].target, addedTargets[i].priority, addedTargets[i].lobAtMe,
                                 0.9396926f);
    }
#endif

    zThrowableSortFunctor functor;
    quicksort(targets, numFound, sizeof(zThrowableSystemTarget), functor);

    return numFound;
}

namespace {

bool TargetFind::AddPossibleTarget(const xEnt* ent, const xVec3* pos, U8 priority, bool lobAtMe, F32 cosMaxAngle) const
{
    F32 lengthToTarget, cosAngle;
#if IN_JUL19
    if (!CanHit(*xBoundCenter(&thrown->bound), *pos, *direction, property->velocity, property->gravity, cosMaxAngle,
                lobAtMe, &lengthToTarget, &cosAngle)) {
#else
    F32 velocity = property->velocity;
    hack_throw_target(ent, velocity);

    if (!CanHit(boundCenter, *pos, *direction, velocity, property->gravity, cosMaxAngle, lobAtMe, &lengthToTarget,
                &cosAngle)) {
#endif
        return true;
    }

    targets[*numFound].target = pos;
    targets[*numFound].ent = ent;
    targets[*numFound].sortKey = lengthToTarget * (2.0f - cosAngle);
    targets[*numFound].priority = priority;
    targets[*numFound].lobAtMe = lobAtMe;
    return ++*numFound < targetSize;
}

TargetFind::TargetFind(const xEnt* thrown, const xEnt* currentTarget, zThrowableSystemTarget* targets,
#if IN_JUL19
                       const xVec3* direction, S32 targetSize, S32* numFound, const ThrowableProperty* property)
#else
                       const xVec3* direction, S32 targetSize, S32* numFound, const zThrowableProperty* property)
#endif
    : thrown(thrown), currentTarget(currentTarget), targets(targets), direction(direction), targetSize(targetSize),
      numFound(numFound), property(property)
{
#if !IN_JUL19
    xVec3Copy(&boundCenter, xBoundCenter(&thrown->bound));
#endif
}

} // namespace

#if !IN_JUL19
inline U32 zThrowableSystemGeneralCollideCB(xEnt* thrown, xEnt* hit, const xVec3* pos, const xVec3* velocity,
                                            void* userData, F32, S32 defaultDamage)
{
    S32 damage = defaultDamage;
    ThrowableTableAssetRow* row = (ThrowableTableAssetRow*)userData;
    if (row && row->damage != 0) {
        damage = row->damage;
    }

    xVec3 knockback;
    xVec3SMul(&knockback, velocity, 0.25f);
    knockback.y = 0.0f;

    if (row && !xfeq0(row->damageRadius)) {
        sphere_damage(thrown, *pos, row->damageRadius, 0, damage, knockback.length(), 0.0f);
    } else if (hit) {
        zCombatDamage(hit, zCombatDamageInfo(thrown, damage, zHS_THROW, zHT_GENERAL, knockback, *pos, xVec3::m_Null));
    }

    return 1;
}
#endif

U32 zThrowableSystemSmallCollideCB(xEnt* thrown, xEnt* hit, const xVec3* pos, const xVec3* velocity, void* userData)
{
#if IN_JUL19
    S32 damage = 10;
    ThrowableTableAssetRow* row = (ThrowableTableAssetRow*)userData;
    if (row && row->damage != 0) {
        damage = row->damage;
    }

    if (hit) {
        xVec3 knockback;
        xVec3SMul(&knockback, velocity, 0.25f);
        knockback.y = 0.0f;
        zCombatDamage(hit, zCombatDamageInfo(thrown, damage, zHS_THROW, zHT_GENERAL, knockback, *pos, xVec3::m_Null));
    }

    return 1;
#else
    return zThrowableSystemGeneralCollideCB(thrown, hit, pos, velocity, userData, 0.25f, 10);
#endif
}

U32 zThrowableSystemMediumCollideCB(xEnt* thrown, xEnt* hit, const xVec3* pos, const xVec3* velocity, void* userData)
{
#if IN_JUL19
    S32 damage = 25;
    ThrowableTableAssetRow* row = (ThrowableTableAssetRow*)userData;
    if (row && row->damage != 0) {
        damage = row->damage;
    }

    if (hit) {
        xVec3 knockback;
        xVec3SMul(&knockback, velocity, 0.3f);
        knockback.y = 0.0f;
        zCombatDamage(hit, zCombatDamageInfo(thrown, damage, zHS_THROW, zHT_GENERAL, knockback, *pos, xVec3::m_Null));
    }

    return 1;
#else
    return zThrowableSystemGeneralCollideCB(thrown, hit, pos, velocity, userData, 0.3f, 25);
#endif
}

U32 zThrowableSystemLargeCollideCB(xEnt* thrown, xEnt* hit, const xVec3* pos, const xVec3* velocity, void* userData)
{
#if IN_JUL19
    S32 damage = 50;
    ThrowableTableAssetRow* row = (ThrowableTableAssetRow*)userData;
    if (row && row->damage != 0) {
        damage = row->damage;
    }

    if (hit) {
        xVec3 knockback;
        xVec3SMul(&knockback, velocity, 0.5f);
        knockback.y = 0.0f;
        zCombatDamage(hit, zCombatDamageInfo(thrown, damage, zHS_THROW, zHT_GENERAL, knockback, *pos, xVec3::m_Null));
    }

    return 1;
#else
    return zThrowableSystemGeneralCollideCB(thrown, hit, pos, velocity, userData, 0.5f, 50);
#endif
}

U32 zThrowableSystemBotCollideCB(xEnt* thrown, xEnt* hit, const xVec3* pos, const xVec3* velocity, void* userData)
{
#if IN_JUL19
    S32 damage = 25;
    ThrowableTableAssetRow* row = (ThrowableTableAssetRow*)userData;
    if (row && row->damage != 0) {
        damage = row->damage;
    }

    if (hit) {
        xVec3 knockback;
        xVec3SMul(&knockback, velocity, 0.4f);
        knockback.y = 0.0f;
        zCombatDamage(hit, zCombatDamageInfo(thrown, damage, zHS_THROW, zHT_GENERAL, knockback, *pos, xVec3::m_Null));
    }

    return 1;
#else
    return zThrowableSystemGeneralCollideCB(thrown, hit, pos, velocity, userData, 0.4f, 25);
#endif
}

U32 zThrowableSystemLongmediumCollideCB(xEnt* thrown, xEnt* hit, const xVec3* pos, const xVec3* velocity,
                                        void* userData)
{
#if IN_JUL19
    S32 damage = 25;
    ThrowableTableAssetRow* row = (ThrowableTableAssetRow*)userData;
    if (row && row->damage != 0) {
        damage = row->damage;
    }

    if (hit) {
        xVec3 knockback;
        xVec3SMul(&knockback, velocity, 0.3f);
        knockback.y = 0.0f;
        zCombatDamage(hit, zCombatDamageInfo(thrown, damage, zHS_THROW, zHT_GENERAL, knockback, *pos, xVec3::m_Null));
    }

    return 1;
#else
    return zThrowableSystemGeneralCollideCB(thrown, hit, pos, velocity, userData, 0.3f, 25);
#endif
}

#if IN_JUL19
U32 zThrowableSystemDefaultDestroyCB(xEnt* ent, void*)
#else
U32 zThrowableSystemDefaultDestroyCB(xEnt* ent, void*, bool)
#endif
{
    if (ent->baseType == eBaseTypeStatic && ((zEntSimpleObj*)ent)->destructible) {
        F32 params[4] = { 10000000.0f };
        zEntEvent(ent, eEventHit, params);
        return 0;
    } else if (ent->baseType == eBaseTypeBoulder) {
        zEntEvent(ent, eEventKill);
        return 1;
    }

    ent->chkby &= (U8)~(k_XENT_COLLTYPE_NPC | k_XENT_COLLTYPE_PC);
    xEntHide(ent);

    if (ent->driver) {
        ent->driver->driving_count--;
        ent->driver = NULL;
    }

    zGridUpdateEnt(ent);
    return 1;
}
