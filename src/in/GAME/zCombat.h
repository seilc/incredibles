#ifndef ZCOMBAT_H
#define ZCOMBAT_H

#include "xBase.h"
#include "xMath3.h"
#include "zHitParameters.h"
#include "xHierarchyBound.h"
#include "zShrapnel.h"
#include "zAnimCache.h"
#include "zCombatEffects.h"
#include "xSkyDome.h"

struct xEnv;
struct xSweptSphere;

#define MAX_EFFECT_BONES 2

enum zAttackTableInput
{
    zATI_NONE,
    zATI_TAP1,
    zATI_TAP2,
    zATI_TAP3,
    zATI_TAP4,
    zATI_REL1,
    zATI_REL2,
    zATI_REL3,
    zATI_REL4,
    zATI_NOPOWER,
    zATI_ADEF,
    zATI_COUNT
};

struct zAttackTableState
{
    struct hitBoneInfo
    {
        U16 bone;
        xVec3 boneOffset;
        S16 atomic;
    };

    struct effectBone
    {
        U16 bone;
        xVec3* pos;
    };

    U32 state;
    F32 moveDistanceZ;
    F32 moveDistanceY;
    F32 moveTime;
    F32 attackStart;
    F32 attackEnd;
    F32 attackRadius;
    hitBoneInfo hitBone[4];
    S16 damage;
    U16 source;
    U16 effect;
    U16 hitEffect;
    F32 effectStart;
    F32 effectEnd;
    effectBone effectBoneOutside[MAX_EFFECT_BONES];
    effectBone effectBoneInside[MAX_EFFECT_BONES];
    zAnimCacheEntry* bonePositions[2];
    F32 rumbleStartTime;
    U32 rumbleEmitterID;
    U32 shrapID;
    zShrapnelAsset* shrapAsset;
    F32 shrapStartTime;
    F32 velocityUp;
    F32 velocityAway;
    U32 flags;
    F32 holdTime;
    F32 jumpBreakTime;
    F32 crouchBreakTime;
    F32 turnLockStart;
    F32 turnLockStop;
    F32 climaxTime;
    xVec3 climaxOffset;
    F32 drainRate;
    F32 blurStart;
    F32 blurEnd;
    F32 blurLife;
    F32 blurAlpha;
    F32 blurFadeInTime;
    F32 blurFadeOutTime;
    S16 flashAlpha;
    F32 flashTime;
    F32 comboBonus;
    S16 comboType;
    S16 powerBonus;
};

struct zAttackTableSection
{
    U32 section;
    U16 start;
    U16 count;
};

struct zAttackTableEntry
{
    U32 animationStateID;
    xAnimState* animationState;
    U16 animationStart;
    U16 animationCount;
    U16 start;
    U16 count;
    U16 onFlags;
    U16 offFlags;
    U8 input;
    U8 power;
    U8 pad0;
    U8 pad1;
    F32 startTime;
};

struct zAttackTableTransition
{
    U32 sourceState;
    U32 destinationState;
    F32 sourceTime;
    F32 throughTime;
    F32 destinationTime;
    F32 blendTime;
    U32 flags;
};

struct zAttackTableAsset
{
    U16 sectionCount;
    U16 entryCount;
    U16 transitionCount;
    U16 stateCount;
};

struct zAttackStateRunTimeData
{
    struct ProcEffectData
    {
        xVec3 oldPos;
        xVec3 oldVel;
        xVec3 currPos;
        xVec3 currVel;
    };

    ProcEffectData bonePosVel[2];
};

struct zCombatDamageInfo
{
    zCombatDamageInfo() : flags(0) {}
    zCombatDamageInfo(xBase* from, S32 damage, zHitSource source, zHitTarget target, const xVec3& knockback, const xVec3& hitLocation, const xVec3& direction, S32 flags)
        : flags(flags), from(from), damage(damage), source(source), target(target), knockback(knockback), hitLocation(hitLocation), direction(direction)
    {
    }

    S32 flags;
    xBase* from;
    S32 damage;
    zHitSource source;
    zHitTarget target;
    xVec3 knockback;
    xVec3 hitLocation;
    xVec3 direction;
};

struct zCombat
{
    struct sphereInfo
    {
        xSphere sphere;
        xSphere previousSphere;
    };

    enum MoveState
    {
        MS_NONE,
        MS_HOLD,
        MS_SETVEL
    };

    static const S32 MAX_HIT_OBJECTS = 24;

    xHierarchyBound bounds;
    U32 lastBoundUpdateTime;
    S16 currentHitPoints;
    S16 maximumHitPoints;
    U16 stateTableSize;
    const zAttackTableState* stateTable;
    const xAnimState* animationState;
    const zAttackTableState* runningAttack;
    F32 runningAttackTimer;
    zAttackStateRunTimeData runningAttackData;
    xEnt* lastNPCDamaged;
    bool disableMovement;
    U8 runningEffect;
    U8 runningBlur;
    U8 hitting;
    U8 hitEnv;
    U8 hitObjectCount;
    xEnt* hitObjects[MAX_HIT_OBJECTS];
    S16 currentDamage;
    S16 lastHitDamage;
    zHitSource lastHitSource;
    zHitTarget lastHitTarget;
    sphereInfo location[4];
    S32 (*envCollisionCB)(xEnt*, xSweptSphere*, xEnv*);
    zCombatEffects::PunchEffect punchEffect;
    U32 effectParam;
    MoveState moveState;
    xVec3 moveStateVelocity;

    void Init(const xHierarchyBoundInitData* initHierarchy, F32 masterRadius, const zAttackTableState* stateTable,
              U16 stateTableSize, S32 hitPoints, const char*, const char**, S32, F32 scale);
    void PreUpdate(xEnt* ent, F32);
    void PostUpdate(xEnt* ent, F32 dt);
    void RenderEffectModel(xEnt*);
    void RenderAfterEffect(xEnt*);
};

void zCombatDamage(xEnt* ent, const zCombatDamageInfo& damageInfo);

inline zCombat* zCombatGetFrom(xEnt* ent)
{
    if (xSkyDome_EntityIsSkyDome(ent)) {
        return NULL;
    }

    return (zCombat*)ent->user_data;
}

inline zCombat* zCombatGetFrom(const xEnt* ent)
{
    if (xSkyDome_EntityIsSkyDome(ent)) {
        return NULL;
    }

    return (zCombat*)ent->user_data;
}

#endif
