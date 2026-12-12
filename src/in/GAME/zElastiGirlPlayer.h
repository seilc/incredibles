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

    static U32 anGrabBeginCombatCheck(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zElastiGirlPlayer*)object)->GrabBeginCombatCheck(tran, anim); }
#if !IN_JUL19
    static U32 anGrabIsNullCB(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zElastiGirlPlayer*)object)->GrabIsNullCB(tran, anim); }
    static U32 anGrabIsNullCheck(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zElastiGirlPlayer*)object)->GrabIsNullCheck(tran, anim); }
#endif
    static U32 anGrabDoneForwardCB(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zElastiGirlPlayer*)object)->GrabDoneForwardCB(tran, anim); }
#if IN_JUL19
    static U32 anGrabDoneBackCB(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zElastiGirlPlayer*)object)->GrabDoneBackCB(tran, anim); }
#endif
    static U32 anGrabTossForwardCB(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zElastiGirlPlayer*)object)->GrabTossForwardCB(tran, anim); }
#if IN_JUL19
    static U32 anGrabTossForwardCheck(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zElastiGirlPlayer*)object)->GrabTossForwardCheck(tran, anim); }
    static U32 anGrabTossBackCB(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zElastiGirlPlayer*)object)->GrabTossBackCB(tran, anim); }
#endif
    static U32 anGrabRetractCB(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zElastiGirlPlayer*)object)->GrabRetractCB(tran, anim); }
    static U32 anGrabRetractCheck(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zElastiGirlPlayer*)object)->GrabRetractCheck(tran, anim); }
    static U32 anGrabExtendCB(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zElastiGirlPlayer*)object)->GrabExtendCB(tran, anim); }
    static U32 anGrabBeginCB(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zElastiGirlPlayer*)object)->GrabBeginCB(tran, anim); }
    static U32 anGrabBeginCheck(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zElastiGirlPlayer*)object)->GrabBeginCheck(tran, anim); }
    static U32 anCombatRunEnemyCheck(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zElastiGirlPlayer*)object)->CombatRunEnemyCheck(tran, anim); }
    static U32 anCombatRunNormalCheck(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zElastiGirlPlayer*)object)->CombatRunNormalCheck(tran, anim); }
    static U32 anCombatSlipCheck(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zElastiGirlPlayer*)object)->CombatSlipCheck(tran, anim); }
    static U32 anCombatWalkEnemyCheck(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zElastiGirlPlayer*)object)->CombatWalkEnemyCheck(tran, anim); }
    static U32 anCombatWalkNormalCheck(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zElastiGirlPlayer*)object)->CombatWalkNormalCheck(tran, anim); }
    static U32 anSpinEndCheck(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zElastiGirlPlayer*)object)->SpinEndCheck(tran, anim); }
    static U32 anSpinAgainCB(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zElastiGirlPlayer*)object)->SpinAgainCB(tran, anim); }
    static U32 anSpinAgainCheck(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zElastiGirlPlayer*)object)->SpinAgainCheck(tran, anim); }
    static U32 anPunchEndCB(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zElastiGirlPlayer*)object)->PunchEndCB(tran, anim); }
    static U32 anPunchEndCheck(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zElastiGirlPlayer*)object)->PunchEndCheck(tran, anim); }
    static U32 anPunchRetractCheck(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zElastiGirlPlayer*)object)->PunchRetractCheck(tran, anim); }
    static U32 anFPReturnCheck(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zElastiGirlPlayer*)object)->FPReturnCheck(tran, anim); }
    static U32 anGrappleEndCB(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zElastiGirlPlayer*)object)->GrappleEndCB(tran, anim); }
    static U32 anGrappleEndCheck(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zElastiGirlPlayer*)object)->GrappleEndCheck(tran, anim); }
    static U32 anGrappleHoldDoneCheck(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zElastiGirlPlayer*)object)->GrappleHoldDoneCheck(tran, anim); }
    static U32 anGrappleHoldCheck(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zElastiGirlPlayer*)object)->GrappleHoldCheck(tran, anim); }
    static U32 anGrappleSwitchCB(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zElastiGirlPlayer*)object)->GrappleSwitchCB(tran, anim); }
    static U32 anGrappleTranCheck(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zElastiGirlPlayer*)object)->GrappleTranCheck(tran, anim); }
    static U32 anGrappleGrabAirCB(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zElastiGirlPlayer*)object)->GrappleGrabAirCB(tran, anim); }
    static U32 anGrappleGrabGroundCB(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zElastiGirlPlayer*)object)->GrappleGrabGroundCB(tran, anim); }
    static U32 anGrappleGrabCheck(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zElastiGirlPlayer*)object)->GrappleGrabCheck(tran, anim); }
    static U32 anGrappleExtendAirCB(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zElastiGirlPlayer*)object)->GrappleExtendAirCB(tran, anim); }
    static U32 anGrappleExtendGroundCB(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zElastiGirlPlayer*)object)->GrappleExtendGroundCB(tran, anim); }
    static U32 anGrappleExtendCheck(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zElastiGirlPlayer*)object)->GrappleExtendCheck(tran, anim); }
    static U32 anFPPunchRightCheck(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zElastiGirlPlayer*)object)->FPPunchRightCheck(tran, anim); }
    static U32 anFPPunchLeftCheck(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zElastiGirlPlayer*)object)->FPPunchLeftCheck(tran, anim); }
    static U32 anFirstPersonCancelCB(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zElastiGirlPlayer*)object)->FirstPersonCancelCB(tran, anim); }
    static U32 anFirstPersonCancelCheck(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zElastiGirlPlayer*)object)->FirstPersonCancelCheck(tran, anim); }
    static U32 anFirstPersonCB(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zElastiGirlPlayer*)object)->FirstPersonCB(tran, anim); }
    static U32 anFirstPersonCheck(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zElastiGirlPlayer*)object)->FirstPersonCheck(tran, anim); }
#if !IN_JUL19
    static U32 anEGirlEmergencyExitCB(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zElastiGirlPlayer*)object)->EGirlEmergencyExitCB(tran, anim); }
#endif
    static U32 anEGirlTakeDamageCB(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zElastiGirlPlayer*)object)->EGirlTakeDamageCB(tran, anim); }
    static U32 anEGirlDeathCB(xAnimTransition* tran, xAnimSingle* anim, void* object) { return ((zElastiGirlPlayer*)object)->EGirlDeathCB(tran, anim); }
    static void anPunchRightBefore(xAnimPlay* play, xAnimState* state, void* object) { ((zElastiGirlPlayer*)object)->PunchRightBefore(play, state); }
    static void anPunchRetractBefore(xAnimPlay* play, xAnimState* state, void* object) { ((zElastiGirlPlayer*)object)->PunchRetractBefore(play, state); }
    static void anPunchLeftBefore(xAnimPlay* play, xAnimState* state, void* object) { ((zElastiGirlPlayer*)object)->PunchLeftBefore(play, state); }
#if IN_JUL19
    static void anWheelEndBefore(xAnimPlay* play, xAnimState* state, void* object) { ((zElastiGirlPlayer*)object)->WheelEndBefore(play, state); }
    static void anWheelBefore(xAnimPlay* play, xAnimState* state, void* object) { ((zElastiGirlPlayer*)object)->WheelBefore(play, state); }
#endif
    static void anSpinEndBefore(xAnimPlay* play, xAnimState* state, void* object) { ((zElastiGirlPlayer*)object)->SpinEndBefore(play, state); }
    static void anSpinState(xAnimState* state, xAnimSingle* single, void* object) { ((zElastiGirlPlayer*)object)->SpinState(state, single); }
    static void anSpinBefore(xAnimPlay* play, xAnimState* state, void* object) { ((zElastiGirlPlayer*)object)->SpinBefore(play, state); }
    static void anLeftLimbPicker(xAnimPlay* play, xAnimState* state, void* object) { ((zElastiGirlPlayer*)object)->LeftLimbPicker(play, state); }
    static void anLimbPicker(xAnimPlay* play, xAnimState* state, void* object) { ((zElastiGirlPlayer*)object)->LimbPicker(play, state); }

#if IN_JUL19
    virtual xEnt* Carrying() { return grabTarget; }
#else
    virtual xEnt* GetCarriedEntity() { return !egirlFlags.grabbing ? NULL : grabTarget; }
#endif
};

#endif
