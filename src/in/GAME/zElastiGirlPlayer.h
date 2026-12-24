#ifndef ZELASTIGIRLPLAYER_H
#define ZELASTIGIRLPLAYER_H

#include "zCommonPlayer.h"
#include "zCamFP.h"
#include "zCamSwing.h"

struct zGrapplePoint;

struct zElasticSection
{
    xVec3 verts[6];
    S32 boneIndex;
    S32 toBoneIndex;
    xVec3 boneDir;
    xModelTag tags[6];
    xModelInstance* atomic;
};

struct zElasticBoneDir
{
    S32 boneIndex;
    xVec3 offset;
    xVec3 dir;
};

struct zElasticLimb
{
    U32 flags;
    zElasticSection begin;
    zElasticSection end;
    zElasticBoneDir anchor;
    U32 id;
    F32 beginParam;
    F32 endParam;
    F32 amplitude;
    xFuncPiece func[3][5];
    xModelInstance* limbAtomic;
    RwRaster* rast;
    xVec3 touchPoint;
    F32 currTime;
    F32 targTime;
    xVec3 origTP;
    xVec3 targTP;
    xFuncPiece interpFunc[2];
    F32 factor;
    F32 factorSpeed;
    xVec3 section[2][6];
    xMat4x3 basis[2];
    xFuncPiece baseFunc[3];
    S32 numVerts;
    S32 numTris;
};

struct zElasticSpin
{
    xVec3 center;
    xVec3 vel;
    xVec3 posSpringDisp;
    F32 lastYaw;
    F32 radius;
    F32 speed;
    S32 numSpins;
    F32 maxRadius;
    S32 maxSpins;
};

struct zElastiGirlPlayer : zCommonPlayer
{
    struct
    {
        U32 swinging : 3;
        U32 grabbing : 3;
        U32 stillHolding : 1;
        U32 firstPerson : 1;
        bool throwTargetLob : 1;
        U32 dummy : 23;
    } egirlFlags;
#if !IN_JUL19
    U32* atomics_order;
    U32 atomics_count;
#endif
    zElasticLimb leftArm;
    zElasticLimb rightArm;
    U32 activeLimbID;
    xVec3 grapLastPos;
    xVec3 grapPntVel;
    xVec3 grapVel;
    F32 grapDist;
    zCamFP fpCam;
    zCamSwing swingCam;
    xEnt* grabTarget;
    xVec3 grabTargetVel;
    xEnt* throwTarget;
    xVec3* throwTargetPos;
    S32 npcGrabBone;
    xVec3 npcGrabOffset;
    F32 stretchFactor;
    F32 stretchFactorVel;
    zGrapplePoint* currGrapple;
    zGrapplePoint* grappleTarget;
    void* lastTarget;
    xEnt* punchTarget;
#if !IN_JUL19
    xEnt* targetToPunch;
#endif
    zElasticSpin spinInfo;
    S32 throwDamage;
#if !IN_JUL19
    // GUESSED NAMES
    F32 lastLerp;
    F32 currLerp;
#endif
    F32 lerpVel;
#if IN_JUL19
    xSndGroupHandle hAttackSpinLoopGroup;
    xSndGroupHandle hAttackWheelLoopGroup;
    iSndHandle hAttackSpinLoop;
    iSndHandle hAttackWheelLoop;
#else
    // GUESSED NAMES
    xSndGroupHandle hSwingGrabReleaseGroup;
    xSndGroupHandle hSwingForwardGroup;
    xSndGroupHandle hSwingBackGroup;
#endif

    virtual void ParseIni();
    virtual void Init(xEntAsset* asset);
#if !IN_JUL19
    void InitAtomicRenderOrder();
#endif
    virtual void SceneSetup();
    virtual void Reset();
    virtual void BoundUpdate(xVec3*);
#if !IN_JUL19
    virtual void HandleEvent(xBase* from, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID);
#endif
    virtual void Update(F32 dt);
#if !IN_JUL19
    virtual void AttackHit(bool hitEnv);
#endif
    S32 CalcTangentPoint(xVec3* result, xVec3* p, xVec3* vel, xVec3* center, F32 radius);
    F32 CalcSwingLerp(xVec3* pos, F32 mag);
    virtual bool CollisionResponse(const xVec3&, const SphereCollisionResults& scene_collide, xVec3& response_dpos);
    virtual S32 SwingUpdate(F32 mag, F32 angle, F32 dt);
    void FindGrabTarget();
    void FindThrowTargets();
    void GrabUpdate(F32 dt);
    void GrabEndUpdate(F32 dt);
#if !IN_JUL19
    void StopGrabbing();
    virtual bool Damage(const zCombatDamageInfo& damageInfo);
#endif
    void StretchRangeUpdate(F32 dt);
    void StretchRangeDecrease();
    F32 GetStretchRange();
    virtual void EndUpdate(F32 dt);
#if !IN_JUL19
    virtual S32* GetHeadBones();
#endif
    virtual void Render();
    virtual void Move(xScene* s, F32 dt, xEntFrame* frame);
    virtual xHierarchyBoundInitData* GetHierarchyBoundInitData() const;
    virtual F32 GetHierarchyMasterRadius() const;
    virtual void AddStates(xAnimTable* table);
    virtual void AddTransitions(xAnimTable* table);
    zGrapplePoint* FindGrappleTarget();
    void BeginLimbExtension(zElasticLimb* limb, xVec3* target, F32* time);
    void BeginLimbRetract(zElasticLimb* limb, xVec3* target, F32* time);
    U32 FirstPersonCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 FirstPersonCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 FPReturnCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 FPPunchLeftCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 FPPunchRightCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 FirstPersonCancelCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 FirstPersonCancelCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 GrappleExtendCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 GrappleExtendGroundCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 GrappleExtendAirCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 GrappleGrabCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 GrappleGrabGroundCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 GrappleGrabAirCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 GrappleTranCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 GrappleSwitchCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 GrappleHoldCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 GrappleHoldDoneCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 GrappleEndCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 EGirlDeathCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 GrappleEndCB(xAnimTransition* tran, xAnimSingle* anim);
    void PunchLeftBefore(xAnimPlay* play, xAnimState* state);
    void PunchRightBefore(xAnimPlay* play, xAnimState* state);
    U32 PunchEndCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 PunchEndCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 PunchRetractCheck(xAnimTransition* tran, xAnimSingle* anim);
    void PunchRetractBefore(xAnimPlay* play, xAnimState* state);
    U32 GrabBeginCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 GrabBeginCombatCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 GrabBeginCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 GrabExtendCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 GrabRetractCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 GrabRetractCB(xAnimTransition* tran, xAnimSingle* anim);
#if IN_JUL19
    U32 GrabTossBackCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 GrabTossForwardCheck(xAnimTransition* tran, xAnimSingle* anim);
#endif
    U32 GrabTossForwardCB(xAnimTransition* tran, xAnimSingle* anim);
#if IN_JUL19
    U32 GrabDoneBackCB(xAnimTransition* tran, xAnimSingle* anim);
#endif
    U32 GrabDoneForwardCB(xAnimTransition* tran, xAnimSingle* anim);
#if !IN_JUL19
    U32 GrabIsNullCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 GrabIsNullCB(xAnimTransition* tran, xAnimSingle* anim);
#endif
    void LimbPicker(xAnimPlay* play, xAnimState* state);
    void LeftLimbPicker(xAnimPlay* play, xAnimState* state);
    U32 SpinAgainCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 SpinAgainCB(xAnimTransition* tran, xAnimSingle* anim);
    U32 SpinEndCheck(xAnimTransition* tran, xAnimSingle* anim);
    void SpinBefore(xAnimPlay* play, xAnimState* state);
    void SpinEndBefore(xAnimPlay* play, xAnimState* state);
    void SpinState(xAnimState* state, xAnimSingle* single);
#if IN_JUL19
    void WheelBefore(xAnimPlay* play, xAnimState* state);
    void WheelEndBefore(xAnimPlay* play, xAnimState* state);
#endif
    U32 EGirlTakeDamageCB(xAnimTransition* tran, xAnimSingle* anim);
#if !IN_JUL19
    U32 EGirlEmergencyExitCB(xAnimTransition* tran, xAnimSingle* anim);
#endif
    U32 CombatWalkNormalCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 CombatWalkEnemyCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 CombatSlipCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 CombatRunNormalCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 CombatRunEnemyCheck(xAnimTransition* tran, xAnimSingle* anim);
    void SeedLimbPattern(zElasticLimb* limb);
    void LimbUpdate(zElasticLimb* limb, F32 dt);
    void Vec2VecMat(xMat3x3* mat, xVec3* from, xVec3* to);
    F32 StepLength(F32 length);
    void GetLitNormal(xVec3* norm, U8* r, U8* g, U8* b);
    void LimbRender(zElasticLimb* limb);
    void LimbTurnOn(zElasticLimb* limb);
    void LimbTurnOff(zElasticLimb* limb);

    ANIM_CALLBACK(zElastiGirlPlayer, GrabBeginCombatCheck)
#if !IN_JUL19
    ANIM_CALLBACK(zElastiGirlPlayer, GrabIsNullCB)
    ANIM_CALLBACK(zElastiGirlPlayer, GrabIsNullCheck)
#endif
    ANIM_CALLBACK(zElastiGirlPlayer, GrabDoneForwardCB)
#if IN_JUL19
    ANIM_CALLBACK(zElastiGirlPlayer, GrabDoneBackCB)
#endif
    ANIM_CALLBACK(zElastiGirlPlayer, GrabTossForwardCB)
#if IN_JUL19
    ANIM_CALLBACK(zElastiGirlPlayer, GrabTossForwardCheck)
    ANIM_CALLBACK(zElastiGirlPlayer, GrabTossBackCB)
#endif
    ANIM_CALLBACK(zElastiGirlPlayer, GrabRetractCB)
    ANIM_CALLBACK(zElastiGirlPlayer, GrabRetractCheck)
    ANIM_CALLBACK(zElastiGirlPlayer, GrabExtendCB)
    ANIM_CALLBACK(zElastiGirlPlayer, GrabBeginCB)
    ANIM_CALLBACK(zElastiGirlPlayer, GrabBeginCheck)
    ANIM_CALLBACK(zElastiGirlPlayer, CombatRunEnemyCheck)
    ANIM_CALLBACK(zElastiGirlPlayer, CombatRunNormalCheck)
    ANIM_CALLBACK(zElastiGirlPlayer, CombatSlipCheck)
    ANIM_CALLBACK(zElastiGirlPlayer, CombatWalkEnemyCheck)
    ANIM_CALLBACK(zElastiGirlPlayer, CombatWalkNormalCheck)
    ANIM_CALLBACK(zElastiGirlPlayer, SpinEndCheck)
    ANIM_CALLBACK(zElastiGirlPlayer, SpinAgainCB)
    ANIM_CALLBACK(zElastiGirlPlayer, SpinAgainCheck)
    ANIM_CALLBACK(zElastiGirlPlayer, PunchEndCB)
    ANIM_CALLBACK(zElastiGirlPlayer, PunchEndCheck)
    ANIM_CALLBACK(zElastiGirlPlayer, PunchRetractCheck)
    ANIM_CALLBACK(zElastiGirlPlayer, FPReturnCheck)
    ANIM_CALLBACK(zElastiGirlPlayer, GrappleEndCB)
    ANIM_CALLBACK(zElastiGirlPlayer, GrappleEndCheck)
    ANIM_CALLBACK(zElastiGirlPlayer, GrappleHoldDoneCheck)
    ANIM_CALLBACK(zElastiGirlPlayer, GrappleHoldCheck)
    ANIM_CALLBACK(zElastiGirlPlayer, GrappleSwitchCB)
    ANIM_CALLBACK(zElastiGirlPlayer, GrappleTranCheck)
    ANIM_CALLBACK(zElastiGirlPlayer, GrappleGrabAirCB)
    ANIM_CALLBACK(zElastiGirlPlayer, GrappleGrabGroundCB)
    ANIM_CALLBACK(zElastiGirlPlayer, GrappleGrabCheck)
    ANIM_CALLBACK(zElastiGirlPlayer, GrappleExtendAirCB)
    ANIM_CALLBACK(zElastiGirlPlayer, GrappleExtendGroundCB)
    ANIM_CALLBACK(zElastiGirlPlayer, GrappleExtendCheck)
    ANIM_CALLBACK(zElastiGirlPlayer, FPPunchRightCheck)
    ANIM_CALLBACK(zElastiGirlPlayer, FPPunchLeftCheck)
    ANIM_CALLBACK(zElastiGirlPlayer, FirstPersonCancelCB)
    ANIM_CALLBACK(zElastiGirlPlayer, FirstPersonCancelCheck)
    ANIM_CALLBACK(zElastiGirlPlayer, FirstPersonCB)
    ANIM_CALLBACK(zElastiGirlPlayer, FirstPersonCheck)
#if !IN_JUL19
    ANIM_CALLBACK(zElastiGirlPlayer, EGirlEmergencyExitCB)
#endif
    ANIM_CALLBACK(zElastiGirlPlayer, EGirlTakeDamageCB)
    ANIM_CALLBACK(zElastiGirlPlayer, EGirlDeathCB)
    ANIM_BEFORE_ENTER(zElastiGirlPlayer, PunchRightBefore)
    ANIM_BEFORE_ENTER(zElastiGirlPlayer, PunchRetractBefore)
    ANIM_BEFORE_ENTER(zElastiGirlPlayer, PunchLeftBefore)
#if IN_JUL19
    ANIM_BEFORE_ENTER(zElastiGirlPlayer, WheelEndBefore)
    ANIM_BEFORE_ENTER(zElastiGirlPlayer, WheelBefore)
#endif
    ANIM_BEFORE_ENTER(zElastiGirlPlayer, SpinEndBefore)
    ANIM_STATE_CALLBACK(zElastiGirlPlayer, SpinState)
    ANIM_BEFORE_ENTER(zElastiGirlPlayer, SpinBefore)
    ANIM_BEFORE_ENTER(zElastiGirlPlayer, LeftLimbPicker)
    ANIM_BEFORE_ENTER(zElastiGirlPlayer, LimbPicker)

#if IN_JUL19
    virtual xEnt* Carrying() { return grabTarget; }
#elif IN_AUG05 || IN_AUG10
    virtual xEnt* Carrying() { return !egirlFlags.grabbing ? NULL : grabTarget; }
#else
    virtual xEnt* GetCarriedEntity() { return !egirlFlags.grabbing ? NULL : grabTarget; }
#endif
};

#endif
