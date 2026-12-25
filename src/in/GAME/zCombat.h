#ifndef ZCOMBAT_H
#define ZCOMBAT_H

#include "zHitParameters.h"
#include "xHierarchyBound.h"
#include "zCombatEffects.h"
#include "xSkyDome.h"

struct zAnimCacheEntry;
struct zShrapnelAsset;

// GUESSED NAMES
#define MAX_HIT_BONES 4
#define MAX_EFFECT_BONES 2

// xAnimState::UserFlags
// GUESSED NAMES
#define COMBATANIM_ATTACK 0x4000000
#define COMBATANIM_ATTACK_CONTINUE 0x8000000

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

enum zAttackHitEffect
{
    zAHE_NONE,
    zAHE_PUNCH_SMALL,
    zAHE_PUNCH_NORMAL,
    zAHE_PUNCH_HUGE,
    zAHE_KICK_SMALL,
    zAHE_KICK_NORMAL,
    zAHE_KICK_HUGE,
    zAHE_DOWN_SMASH_SMALL,
    zAHE_DOWN_SMASH_NORMAL,
    zAHE_DOWN_SMASH_HUGE,
    zAHE_COUNT
};

enum zAttackEffect
{
    zAE_NONE = 0x0,
    zAE_SIMPLE_STREAK = 0x1,
    zAE_BODY_SLAM_RINGS = 0x2,
    zAE_BODY_SLAM_DROP = 0x4,
    zAE_BODY_SLAM_LAND = 0x8,
    zAE_FIST_CONE = 0x10,
    zAE_TWO_BONE_STREAK = 0x20,
    zAE_PARTICLE_TRAIL = 0x40,
    zAE_COUNT = 0x41
};

// zAttackTableState::flags
// GUESSED NAMES, except zASF_USE_ENV_COLLISION_CB
#define zASF_DAMAGE_FALLOFF 0x1
#define zASF_STREAK_FOLLOWS_ATTACKER 0x2
#define zASF_USE_ENV_COLLISION_CB 0x4
#define zASF_MULTI_HIT 0x10
#define zASF_DRAIN_POWER 0x20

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
    hitBoneInfo hitBone[MAX_HIT_BONES];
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

// zCombatDamageInfo::flags
#define k_ZCOMBATDAMAGEINFO_FORCE_KNOCKBACK 0x1 // GUESSED NAME

struct zCombatDamageInfo
{
#if IN_JUL19
    zCombatDamageInfo() {}
    zCombatDamageInfo(xBase* from, S32 damage, zHitSource source, zHitTarget target, const xVec3& knockback, const xVec3& hitLocation, const xVec3& direction)
        : from(from), damage(damage), source(source), target(target), knockback(knockback), hitLocation(hitLocation), direction(direction)
#else
    zCombatDamageInfo() : flags(0) {}
    zCombatDamageInfo(xBase* from, S32 damage, zHitSource source, zHitTarget target, const xVec3& knockback, const xVec3& hitLocation, const xVec3& direction, S32 flags = 0)
        : flags(flags), from(from), damage(damage), source(source), target(target), knockback(knockback), hitLocation(hitLocation), direction(direction)
#endif
    {
    }

#if !IN_JUL19
    S32 flags;
#endif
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

    class CheckForCollisionWrapper
    {
    public:
        CheckForCollisionWrapper(xEnt* _attacker, xSweptSphere* _sphere, zCombat* _combat, const xVec3* _move_dir)
            : attacker(_attacker), sphere(_sphere), combat(_combat), move_dir(_move_dir)
        {
        }

        bool operator()(xEnt& ent) const;

    private:
        xEnt* attacker;
        xSweptSphere* sphere;
        zCombat* combat;
        const xVec3* move_dir;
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
    bool runningEffect;
    bool runningBlur;
    bool hitting;
    bool hitEnv;
#if !IN_JUL19 && !IN_AUG05 && !IN_AUG10
    bool hitObject;
#endif
    U8 hitObjectCount;
    xEnt* hitObjects[MAX_HIT_OBJECTS];
    S16 currentDamage;
    S16 lastHitDamage;
    zHitSource lastHitSource;
    zHitTarget lastHitTarget;
    sphereInfo location[MAX_HIT_BONES];
    S32 (*envCollisionCB)(xEnt*, xSweptSphere*, xEnv*);
    zCombatEffects::PunchEffect punchEffect;
    U32 effectParam;
    MoveState moveState;
    xVec3 moveStateVelocity;

    void Init(const xHierarchyBoundInitData* initHierarchy, F32 masterRadius, const zAttackTableState* stateTable,
              U16 stateTableSize, S32 hitPoints, const char*, const char**, S32, F32 scale);
    void PreUpdate(xEnt* ent, F32);
    bool ShouldRunEffect();
    zAttackTableState* FindAttackState(U32 id);
    void PostUpdate(xEnt* ent, F32 dt);
    void UpdateSphere(xSphere* sphere, S32 boneNumber, const xMat4x3* mats, const xVec3* boneOffset);
    void UpdateBounds(xEnt* ent);
    void SendObjectHit(xEnt* attacker, xEnt* target, xSurface* surface, zHitTarget hitTarget, const xVec3* direction,
                       const xVec3* hit_loc, const xVec3* hit_norm, const xVec3* move_dir, bool hitEffect);
    void CheckForCollision(xEnt* attacker, xEnt* target, xSweptSphere* sphere, const xVec3* hitDirection);
    void CheckForCollisionEnv(xEnt* attacker, xEnv* env, xSweptSphere* sphere, const xVec3* hitDirection);
    void SweepSphere(xEnt* attacker, xVec3* pos1, xVec3* pos2, F32 radius);
    void CheckForHit(xEnt* attacker);
    void StartEffect(xEnt* attacker);
    void StopEffect(xEnt*);
    void RenderEffectModel(xEnt*);
    void RenderAfterEffect(xEnt*);
    void UpdateEffect(xEnt* attacker, F32 dt);
    void ContinueEffect();
    void StartBlur(xEnt* attacker);
    void StopBlur(xEnt* attacker);
    void UpdateBlur(xEnt* attacker, F32);
};

void zCombatInit();
zCombatDamageInfo* zCombatGetActiveDamageInfo();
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
